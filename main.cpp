#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/other/Widgets.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.2.2, Drezz, net.drezzswipecam)

namespace
{
    bool g_invertSwipeCam = false;
    bool g_swipeLookLeft = false;
    bool g_swipeLookRight = false;
    bool g_holdLookLeft = false;
    bool g_holdLookRight = false;
    bool g_cameraTouchWasDown = false;
    bool g_arrowTexturesReady = false;
    bool g_arrowLeftReady = false;
    bool g_arrowRightReady = false;
    float g_arrowOffset = 48.0f;
    CSprite2d g_arrowLeft;
    CSprite2d g_arrowRight;
    unsigned int g_swipeLeftCount = 0;
    unsigned int g_swipeRightCount = 0;

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player && player->bInVehicle;
    }

    void LoadArrowTextures(CWidget* cameraWidget)
    {
        if (g_arrowTexturesReady || !cameraWidget)
            return;

        // CWidget::SetTexture resolves names through GTA's loaded touch/mobile texture database.
        cameraWidget->SetTexture(g_arrowLeft, const_cast<char*>("TVArrow_Left"), true);
        cameraWidget->SetTexture(g_arrowRight, const_cast<char*>("TVAroow_Right"), true);

        g_arrowLeftReady = g_arrowLeft.m_pTexture != nullptr;
        g_arrowRightReady = g_arrowRight.m_pTexture != nullptr;
        g_arrowTexturesReady = true;

        logger->Info("Arrow texture lookup: TVArrow_Left=%d TVAroow_Right=%d",
            g_arrowLeftReady ? 1 : 0, g_arrowRightReady ? 1 : 0);
    }
}

// Read the actual camera widget's own gesture state. Keep the direction latched
// until the same touch slot is released, even if the finger moves outside the button.
DECL_HOOK(void, CTouchInterface__Update)
{
    CTouchInterface__Update();

    CWidget* cameraWidget = CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_CAM_TOGGLE];
    if (!IsPlayerInVehicle() || !cameraWidget)
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
        g_swipeLookLeft = false;
        g_swipeLookRight = false;
        return;
    }

    // Reuse the same static camera-widget swipe API from 0.1.6,
    // which was confirmed by the user's in-game diagnostic.
    const bool touchDown = CTouchInterface::IsTouchDown(cameraWidget->m_nTouchIndex);
    const bool swipedLeft =
        CTouchInterface::IsSwipedLeft(CTouchInterface::WIDGET_CAM_TOGGLE, 0);
    const bool swipedRight =
        CTouchInterface::IsSwipedRight(CTouchInterface::WIDGET_CAM_TOGGLE, 0);

    // Remember that this finger was active before the swipe threshold was
    // crossed. This avoids relying on the widget's transient touch index.
    if (touchDown)
        g_cameraTouchWasDown = true;

    // Start/refresh the look direction when GTA reports a camera-widget swipe.
    // Do not require touchDown on this exact frame: some builds report the
    // swipe event on the transition frame.
    if (swipedLeft != swipedRight)
    {
        if (g_invertSwipeCam)
        {
            g_holdLookLeft = swipedRight;
            g_holdLookRight = swipedLeft;
        }
        else
        {
            g_holdLookLeft = swipedLeft;
            g_holdLookRight = swipedRight;
        }

        if (swipedLeft) ++g_swipeLeftCount;
        if (swipedRight) ++g_swipeRightCount;
    }

    // Release only after a previously observed touch has actually ended.
    // This keeps look input active throughout the held swipe.
    if (!touchDown && g_cameraTouchWasDown)
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
        g_cameraTouchWasDown = false;
    }
    g_swipeLookLeft = g_holdLookLeft && !g_holdLookRight;
    g_swipeLookRight = g_holdLookRight && !g_holdLookLeft;
}

// Draw arrow feedback around the existing camera widget, without creating a control.
DECL_HOOK(void, CTouchInterface__DrawAll, bool enabled)
{
    CTouchInterface__DrawAll(enabled);

    if (!enabled || (!g_swipeLookLeft && !g_swipeLookRight))
        return;

    CWidget* cameraWidget = CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_CAM_TOGGLE];
    if (!cameraWidget)
        return;

    LoadArrowTextures(cameraWidget);

    const CRect& bounds = cameraWidget->m_RectScreen;
    const float centerY = (bounds.top + bounds.bottom) * 0.5f;
    const float arrowSize = 32.0f;
    const float centerX = (bounds.left + bounds.right) * 0.5f;
    const float halfButtonWidth = (bounds.right - bounds.left) * 0.5f;
    const float gap = g_arrowOffset;
    const CRGBA white(255, 255, 255, 255);

    if (g_swipeLookLeft && g_arrowLeftReady)
    {
        const float x = centerX - halfButtonWidth - gap - arrowSize;
        g_arrowLeft.Draw(x, centerY - arrowSize * 0.5f, arrowSize, arrowSize, white);
    }
    else if (g_swipeLookRight && g_arrowRightReady)
    {
        const float x = centerX + halfButtonWidth + gap;
        g_arrowRight.Draw(x, centerY - arrowSize * 0.5f, arrowSize, arrowSize, white);
    }
}

// Preserve physical/controller input and add the swipe as a native look input.
DECL_HOOK(bool, CPad__GetLookLeft, CPad* self, bool bCheckWidget)
{
    return CPad__GetLookLeft(self, bCheckWidget) || g_swipeLookLeft;
}

DECL_HOOK(bool, CPad__GetLookRight, CPad* self, bool bCheckWidget)
{
    return CPad__GetLookRight(self, bCheckWidget) || g_swipeLookRight;
}

ON_MOD_LOAD()
{
    logger->SetTag("SwipeCam");
    g_invertSwipeCam = cfg->GetBool("Invert Swipe Cam", false, "SwipeCam");
    g_arrowOffset = cfg->GetFloat("Arrow Offset", 48.0f, "SwipeCam");
    if (g_arrowOffset < 0.0f) g_arrowOffset = 0.0f;
    if (g_arrowOffset > 300.0f) g_arrowOffset = 300.0f;
    cfg->Save();

    HOOK(CTouchInterface__Update, CTouchInterface::Update);
    HOOK(CTouchInterface__DrawAll, CTouchInterface::DrawAll);
    HOOKSYM(CPad__GetLookLeft, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad11GetLookLeftEb");
    HOOKSYM(CPad__GetLookRight, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad12GetLookRightEb");

    logger->Info("SwipeCam 0.2.2 loaded. Invert=%d ArrowOffset=%.1f",
        g_invertSwipeCam ? 1 : 0, g_arrowOffset);
}
