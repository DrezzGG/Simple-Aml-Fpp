#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/other/Widgets.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.1.8, Drezz, net.drezzswipecam)

namespace
{
    bool g_invertSwipeCam = false;
    bool g_swipeLookLeft = false;
    bool g_swipeLookRight = false;
    bool g_holdLookLeft = false;
    bool g_holdLookRight = false;
    bool g_arrowTexturesReady = false;
    float g_arrowOffset = 48.0f;
    CSprite2d g_arrowLeft;
    CSprite2d g_arrowRight;

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player && player->bInVehicle;
    }

    void LoadArrowTextures()
    {
        if (g_arrowTexturesReady)
            return;

        // These names are looked up in the game's loaded mobile texture database.
        g_arrowLeft.SetTexture("TVArrow_Left");
        g_arrowRight.SetTexture("TVAroow_Right");
        g_arrowTexturesReady = true;

        logger->Info("Arrow texture lookup: left=%d right=%d",
            g_arrowLeft.m_pTexture != nullptr,
            g_arrowRight.m_pTexture != nullptr);
    }
}

// Latch the swipe direction until the originating touch is released.
DECL_HOOK(void, CTouchInterface__Update)
{
    CTouchInterface__Update();

    if (!IsPlayerInVehicle())
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
        g_swipeLookLeft = false;
        g_swipeLookRight = false;
        return;
    }

    const bool touchDown = CTouchInterface::IsTouchDown(0);
    if (!touchDown)
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
    }
    else
    {
        const bool swipedLeft =
            CTouchInterface::IsSwipedLeft(CTouchInterface::WIDGET_CAM_TOGGLE, 0);
        const bool swipedRight =
            CTouchInterface::IsSwipedRight(CTouchInterface::WIDGET_CAM_TOGGLE, 0);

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
        }
    }

    g_swipeLookLeft = g_holdLookLeft && !g_holdLookRight;
    g_swipeLookRight = g_holdLookRight && !g_holdLookLeft;
}

// Draw the directional feedback beside the existing camera widget.
DECL_HOOK(void, CTouchInterface__DrawAll, bool enabled)
{
    CTouchInterface__DrawAll(enabled);

    if (!enabled || (!g_swipeLookLeft && !g_swipeLookRight))
        return;

    CWidget* cameraWidget = CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_CAM_TOGGLE];
    if (!cameraWidget)
        return;

    LoadArrowTextures();

    const CRect& bounds = cameraWidget->m_RectScreen;
    const float centerY = (bounds.top + bounds.bottom) * 0.5f;
    const float arrowSize = 32.0f;
    const float centerX = (bounds.left + bounds.right) * 0.5f;
    const float halfButtonWidth = (bounds.right - bounds.left) * 0.5f;
    const float gap = g_arrowOffset;

    const CRGBA white(255, 255, 255, 255);
    if (g_swipeLookLeft && g_arrowLeft.m_pTexture)
    {
        const float x = centerX - halfButtonWidth - gap - arrowSize;
        g_arrowLeft.Draw(x, centerY - arrowSize * 0.5f, arrowSize, arrowSize, white);
    }
    else if (g_swipeLookRight && g_arrowRight.m_pTexture)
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

    logger->Info("SwipeCam 0.1.8 loaded. Invert=%d ArrowOffset=%.1f",
        g_invertSwipeCam ? 1 : 0, g_arrowOffset);
}
