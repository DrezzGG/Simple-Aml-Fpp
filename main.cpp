#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/other/Widgets.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.2.4, Drezz, net.drezzswipecam)

namespace
{
    bool g_invertSwipeCam = false;
    bool g_swipeLookLeft = false;
    bool g_swipeLookRight = false;
    bool g_holdLookLeft = false;
    bool g_holdLookRight = false;
    bool g_arrowTexturesReady = false;
    bool g_arrowLeftReady = false;
    bool g_arrowRightReady = false;
    float g_swipeDistance = 22.0f;
    float g_arrowOffset = 48.0f;
    float g_arrowSize = 32.0f;
    int g_arrowOpacity = 220;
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
        cameraWidget->SetTexture(g_arrowRight, const_cast<char*>("TVArrow_Right"), true);

        g_arrowLeftReady = g_arrowLeft.m_pTexture != nullptr;
        g_arrowRightReady = g_arrowRight.m_pTexture != nullptr;
        g_arrowTexturesReady = g_arrowLeftReady && g_arrowRightReady;

        logger->Info("Arrow texture lookup: TVArrow_Left=%d TVArrow_Right=%d",
            g_arrowLeftReady ? 1 : 0, g_arrowRightReady ? 1 : 0);
    }

    bool IsCameraSwipeLeft(CWidget* cameraWidget)
    {
        const int touchIndex = cameraWidget->m_nTouchIndex;
        if (touchIndex < 0 || touchIndex >= CTouchInterface::m_nMaxTouches)
            return false;
        if (CTouchInterface::m_pInitialTouchWidget[touchIndex] != cameraWidget ||
            !CTouchInterface::IsTouchDown(touchIndex))
            return false;

        const CVector2D current = CTouchInterface::GetTouchPosition(touchIndex);
        const CVector2D anchor = CTouchInterface::m_vecTouchAnchor[touchIndex];
        return current.x < anchor.x - g_swipeDistance;
    }

    bool IsCameraSwipeRight(CWidget* cameraWidget)
    {
        const int touchIndex = cameraWidget->m_nTouchIndex;
        if (touchIndex < 0 || touchIndex >= CTouchInterface::m_nMaxTouches)
            return false;
        if (CTouchInterface::m_pSwipedWidget[touchIndex] != cameraWidget)
            return false;

        const CVector2D current = CTouchInterface::GetTouchPosition(touchIndex);
        const CVector2D anchor = CTouchInterface::m_vecTouchAnchor[touchIndex];
        return current.x > anchor.x + g_swipeDistance;
    }
}

// Read GTA's camera-widget held state. This is widget-level state, not a raw
// touch-slot lookup, so it remains tied to CAM_TOGGLE during a swipe.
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
    const bool swipedLeft = IsCameraSwipeLeft(cameraWidget);
    const bool swipedRight = IsCameraSwipeRight(cameraWidget);

    // Use GTA's widget ownership and touch anchor, with a configurable
    // threshold that affects only the camera widget.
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

    // Clear the latched look input on GTA's actual camera-widget release event.
    CVector2D releasePosition;
    if (CTouchInterface::IsReleased(
            CTouchInterface::WIDGET_CAM_TOGGLE, &releasePosition, 0))
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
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
    const float arrowSize = g_arrowSize;
    const float centerX = (bounds.left + bounds.right) * 0.5f;
    const float halfButtonWidth = (bounds.right - bounds.left) * 0.5f;
    const float gap = g_arrowOffset;
    const CRGBA arrowColor(255, 255, 255, static_cast<unsigned char>(g_arrowOpacity));

    if (g_swipeLookLeft && g_arrowLeftReady)
    {
        const float x = centerX - halfButtonWidth - gap - arrowSize;
        g_arrowLeft.Draw(x, centerY - arrowSize * 0.5f, arrowSize, arrowSize, arrowColor);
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
    g_swipeDistance = cfg->GetFloat("Swipe Distance", 22.0f, "SwipeCam");
    g_arrowOffset = cfg->GetFloat("Arrow Offset", 48.0f, "SwipeCam");
    g_arrowSize = cfg->GetFloat("Arrow Size", 32.0f, "SwipeCam");
    g_arrowOpacity = static_cast<int>(cfg->GetFloat("Arrow Opacity", 220.0f, "SwipeCam"));
    if (g_swipeDistance < 1.0f) g_swipeDistance = 1.0f;
    if (g_swipeDistance > 200.0f) g_swipeDistance = 200.0f;
    if (g_arrowOffset < 0.0f) g_arrowOffset = 0.0f;
    if (g_arrowOffset > 300.0f) g_arrowOffset = 300.0f;
    if (g_arrowSize < 8.0f) g_arrowSize = 8.0f;
    if (g_arrowSize > 128.0f) g_arrowSize = 128.0f;
    if (g_arrowOpacity < 0) g_arrowOpacity = 0;
    if (g_arrowOpacity > 255) g_arrowOpacity = 255;
    cfg->Save();

    HOOK(CTouchInterface__Update, CTouchInterface::Update);
    HOOK(CTouchInterface__DrawAll, CTouchInterface::DrawAll);
    HOOKSYM(CPad__GetLookLeft, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad11GetLookLeftEb");
    HOOKSYM(CPad__GetLookRight, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad12GetLookRightEb");

    logger->Info("SwipeCam 0.2.4 loaded. Invert=%d SwipeDistance=%.1f ArrowOffset=%.1f ArrowSize=%.1f ArrowOpacity=%d",
        g_invertSwipeCam ? 1 : 0, g_swipeDistance, g_arrowOffset, g_arrowSize, g_arrowOpacity);
}
