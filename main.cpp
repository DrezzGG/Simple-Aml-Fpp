#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/other/Widgets.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>
#include <aml-psdk/game_sa/entity/Camera.h>
#include "isautils.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.4.6, Drezz, net.drezzswipecam)

BEGIN_DEPLIST()
ADD_DEPENDENCY_VER(net.rusjj.aml, 1.2)
ADD_DEPENDENCY_VER(net.rusjj.gtasa.utils, 1.6)
END_DEPLIST()

namespace
{
    void EnsureDefaultConfigHeader()
    {
        if (!aml || !aml->GetConfigPath())
            return;

        char path[512];
        std::snprintf(path, sizeof(path), "%s/net.drezzswipecam.ini", aml->GetConfigPath());

        char existing[8192] = {};
        const int length = static_cast<int>(aml->ReadFileToBuffer(path, existing, sizeof(existing) - 1));
        if (length <= 0)
            return;

        static const char header[] =
            "; SwipeCam Configuration\n"
            "; Author  : Drezz\n"
            "; Credits : Rusjj, ChatGPT, GitHub\n\n";

        const char* section = std::strstr(existing, "[SwipeCam]");
        if (section)
        {
            const size_t headerLength = static_cast<size_t>(section - existing);
            std::string currentHeader(existing, headerLength);
            if (currentHeader.find("\\\\n") != std::string::npos)
            {
                std::string fixedHeader;
                fixedHeader.reserve(currentHeader.size());
                for (size_t i = 0; i < currentHeader.size(); ++i)
                {
                    if (currentHeader[i] == '\\\\' && i + 1 < currentHeader.size() && currentHeader[i + 1] == 'n')
                    {
                        fixedHeader.push_back('\n');
                        ++i;
                    }
                    else fixedHeader.push_back(currentHeader[i]);
                }
                std::string repaired = fixedHeader;
                repaired.append(section, static_cast<size_t>((existing + length) - section));
                if (aml->WriteBufferToFile(path, repaired.data(), repaired.size()))
                    logger->Info("Malformed config header repaired");
                return;
            }

            if (currentHeader.find("; SwipeCam Configuration") == 0)
                return;
        }

        std::string updated(header);
        updated.append(existing, static_cast<size_t>(length));
        if (aml->WriteBufferToFile(path, updated.data(), updated.size()))
            logger->Info("Default config header added");
        else
            logger->Print(LogP_Warn, "Unable to add default config header");
    }

    ISAUtils* g_sautils = nullptr;
    bool g_invertSwipeCam = false;
    int g_modeSwipe = 1;
    bool g_cameraTouchActive = false;
    bool g_swipeTriggeredDuringTouch = false;
    bool g_swipeLookLeft = false;
    bool g_swipeLookRight = false;
    bool g_arrowLookLeft = false;
    bool g_arrowLookRight = false;
    bool g_swipeArrowLatchedLeft = false;
    bool g_swipeArrowLatchedRight = false;
    bool g_holdLookLeft = false;
    bool g_holdLookRight = false;
    bool g_arrowTexturesReady = false;
    bool g_arrowLeftReady = false;
    bool g_arrowRightReady = false;
    float g_swipeDistance = 60.0f;
    float g_arrowOffset = 30.0f;
    float g_arrowSize = 55.0f;
    int g_arrowOpacity = 100;
    int g_delayHoldMs = 0;
    int g_delaySwipeMs = 0;
    bool g_holdReturnPending = false;
    bool g_swipeReturnPending = false;
    bool g_swipeDelayDirectionActive = false;
    bool g_swipeDelayLookLeft = false;
    bool g_swipeDelayLookRight = false;
    float g_previousTouchX = 0.0f;
    bool g_previousTouchValid = false;
    std::chrono::steady_clock::time_point g_holdReturnDeadline;
    std::chrono::steady_clock::time_point g_swipeReturnDeadline;
    CSprite2d g_arrowLeft;
    CSprite2d g_arrowRight;
    unsigned int g_swipeLeftCount = 0;
    unsigned int g_swipeRightCount = 0;

    void SaveIntConfig(const char* key, int value)
    {
        ConfigEntry* entry = cfg->Bind(key, value, "SwipeCam");
        if (entry) { entry->SetInt(value); cfg->Save(); delete entry; }
    }

    void SaveFloatConfig(const char* key, float value)
    {
        ConfigEntry* entry = cfg->Bind(key, value, "SwipeCam");
        if (entry) { entry->SetFloat(value); cfg->Save(); delete entry; }
    }

    void OnInvertChanged(int, int value, void*)
    {
        g_invertSwipeCam = value != 0;
        ConfigEntry* entry = cfg->Bind("Invert Swipe Cam", false, "SwipeCam");
        if (entry) { entry->SetBool(g_invertSwipeCam); cfg->Save(); delete entry; }
    }

    void OnModeSwipeChanged(int, int value, void*)
    {
        g_modeSwipe = value ? 1 : 0;
        SaveIntConfig("Mode Swipe", g_modeSwipe);
        g_holdLookLeft = g_holdLookRight = false;
        g_swipeLookLeft = g_swipeLookRight = false;
        g_arrowLookLeft = g_arrowLookRight = false;
        g_swipeArrowLatchedLeft = g_swipeArrowLatchedRight = false;
        g_holdReturnPending = false;
        g_swipeReturnPending = false;
        g_swipeDelayDirectionActive = false;
        g_swipeDelayLookLeft = g_swipeDelayLookRight = false;
    }

    void OnSwipeDistanceChanged(int, int value, void*) { g_swipeDistance = (float)value; SaveFloatConfig("Swipe Distance", g_swipeDistance); }
    void OnArrowOffsetChanged(int, int value, void*) { g_arrowOffset = (float)value; SaveFloatConfig("Arrow Offset", g_arrowOffset); }
    void OnArrowSizeChanged(int, int value, void*) { g_arrowSize = (float)value; SaveFloatConfig("Arrow Size", g_arrowSize); }
    void OnArrowOpacityChanged(int, int value, void*) { g_arrowOpacity = value; SaveIntConfig("Arrow Opacity", g_arrowOpacity); }

    void RegisterSautilsSettings()
    {
        g_sautils = reinterpret_cast<ISAUtils*>(GetInterface("SAUtils"));
        if (!g_sautils) { logger->Info("SAUtils unavailable; menu settings skipped"); return; }
        static const char* onOff[] = { "OFF", "ON" };
        static const char* modes[] = { "HOLD", "SWIPE" };
        g_sautils->AddClickableItem(SetType_Mods, "Invert Camera Swipe", g_invertSwipeCam ? 1 : 0, 0, 1, onOff, OnInvertChanged, nullptr);
        g_sautils->AddClickableItem(SetType_Mods, "Mode Camera Swipe", g_modeSwipe, 0, 1, modes, OnModeSwipeChanged, nullptr);
        g_sautils->AddSliderItem(SetType_Mods, "Swipe Distance", (int)g_swipeDistance, 1, 200, OnSwipeDistanceChanged, nullptr, nullptr);
        g_sautils->AddSliderItem(SetType_Mods, "Arrow Offset", (int)g_arrowOffset, 0, 300, OnArrowOffsetChanged, nullptr, nullptr);
        g_sautils->AddSliderItem(SetType_Mods, "Arrow Size", (int)g_arrowSize, 8, 128, OnArrowSizeChanged, nullptr, nullptr);
        g_sautils->AddSliderItem(SetType_Mods, "Arrow Opacity", g_arrowOpacity, 0, 255, OnArrowOpacityChanged, nullptr, nullptr);
    }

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
        if (CWidget::m_pInitialTouchWidget[touchIndex] != cameraWidget ||
            !CTouchInterface::IsTouchDown(touchIndex))
            return false;

        const CVector2D current = CTouchInterface::GetTouchPosition(touchIndex);
        const CVector2D anchor = CWidget::m_vecTouchAnchor[touchIndex];
        return current.x < anchor.x - g_swipeDistance;
    }

    bool IsCameraSwipeRight(CWidget* cameraWidget)
    {
        const int touchIndex = cameraWidget->m_nTouchIndex;
        if (touchIndex < 0 || touchIndex >= CTouchInterface::m_nMaxTouches)
            return false;
        if (CWidget::m_pInitialTouchWidget[touchIndex] != cameraWidget ||
            !CTouchInterface::IsTouchDown(touchIndex))
            return false;

        const CVector2D current = CTouchInterface::GetTouchPosition(touchIndex);
        const CVector2D anchor = CWidget::m_vecTouchAnchor[touchIndex];
        return current.x > anchor.x + g_swipeDistance;
    }
}

// Track the camera widget's initial touch slot and its release event.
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
        g_arrowLookLeft = false;
        g_arrowLookRight = false;
        g_swipeArrowLatchedLeft = false;
        g_swipeArrowLatchedRight = false;
        g_cameraTouchActive = false;
        g_swipeTriggeredDuringTouch = false;
        g_holdReturnPending = false;
        g_swipeReturnPending = false;
        g_swipeDelayDirectionActive = false;
        g_swipeDelayLookLeft = g_swipeDelayLookRight = false;
        g_previousTouchValid = false;
        return;
    }

    const int touchIndex = cameraWidget->m_nTouchIndex;
    const bool ownsTouch = touchIndex >= 0 && touchIndex < CTouchInterface::m_nMaxTouches &&
        CWidget::m_pInitialTouchWidget[touchIndex] == cameraWidget && CTouchInterface::IsTouchDown(touchIndex);
    const auto now = std::chrono::steady_clock::now();
    if (ownsTouch && !g_cameraTouchActive)
    {
        g_cameraTouchActive = true;
        g_swipeTriggeredDuringTouch = false;
        g_holdReturnPending = false;
        g_swipeReturnPending = false;
        g_swipeDelayDirectionActive = false;
        g_swipeDelayLookLeft = g_swipeDelayLookRight = false;
        if (touchIndex >= 0 && touchIndex < CTouchInterface::m_nMaxTouches)
        {
            g_previousTouchX = CTouchInterface::GetTouchPosition(touchIndex).x;
            g_previousTouchValid = true;
        }
    }

    if (g_holdReturnPending && now >= g_holdReturnDeadline)
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
        g_holdReturnPending = false;
    }
    if (g_swipeReturnPending && now >= g_swipeReturnDeadline)
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
        g_swipeLookLeft = false;
        g_swipeLookRight = false;
        TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
        g_swipeReturnPending = false;
        g_swipeArrowLatchedLeft = false;
        g_swipeArrowLatchedRight = false;
        g_swipeDelayDirectionActive = false;
        g_swipeDelayLookLeft = g_swipeDelayLookRight = false;
        logger->Info("Delay Swipe finished; camera return requested");
    }
    const bool swipedLeft = IsCameraSwipeLeft(cameraWidget);
    const bool swipedRight = IsCameraSwipeRight(cameraWidget);
    if (swipedLeft || swipedRight) g_swipeTriggeredDuringTouch = true;
    g_arrowLookLeft = swipedLeft;
    g_arrowLookRight = swipedRight;
    // SWIPE mode keeps the last physical swipe arrow visible after finger release.
    // HOLD mode uses only the live touch state and hides the arrow on release.
    if (g_modeSwipe == 1 && swipedLeft != swipedRight)
    {
        g_swipeArrowLatchedLeft = swipedLeft;
        g_swipeArrowLatchedRight = swipedRight;
    }
    else if (g_modeSwipe == 1 && ownsTouch)
    {
        // The finger returned to the camera button's neutral center zone.
        // Clear the persistent arrow because the camera is back to its normal view.
        g_swipeArrowLatchedLeft = false;
        g_swipeArrowLatchedRight = false;
    }

    // HOLD follows the finger's offset from the camera button anchor.
    // SWIPE follows horizontal finger movement only, so stopping or lifting
    // the finger stops camera rotation while preserving the reached angle.
    bool swipeMotionLeft = false;
    bool swipeMotionRight = false;
    if (ownsTouch && touchIndex >= 0 && touchIndex < CTouchInterface::m_nMaxTouches)
    {
        const CVector2D currentPosition = CTouchInterface::GetTouchPosition(touchIndex);
        const CVector2D touchAnchor = CWidget::m_vecTouchAnchor[touchIndex];
        const float deltaX = g_previousTouchValid ? currentPosition.x - g_previousTouchX : 0.0f;
        const bool pastSwipeThreshold = std::fabs(currentPosition.x - touchAnchor.x) >= g_swipeDistance;
        if (pastSwipeThreshold)
        {
            swipeMotionLeft = deltaX < -0.5f;
            swipeMotionRight = deltaX > 0.5f;
        }
        g_previousTouchX = currentPosition.x;
        g_previousTouchValid = true;
    }
    else
    {
        g_previousTouchValid = false;
    }

    if (g_modeSwipe == 0)
    {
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
        else if (ownsTouch)
        {
            g_holdLookLeft = false;
            g_holdLookRight = false;
        }
    }
    else
    {
        // Only feed look input while the finger is actually moving beyond
        // the configured swipe threshold. A stationary finger is not HOLD.
        if (swipeMotionLeft != swipeMotionRight)
        {
            if (g_invertSwipeCam)
            {
                g_holdLookLeft = swipeMotionRight;
                g_holdLookRight = swipeMotionLeft;
            }
            else
            {
                g_holdLookLeft = swipeMotionLeft;
                g_holdLookRight = swipeMotionRight;
            }
            g_swipeDelayDirectionActive = true;
            g_swipeDelayLookLeft = g_holdLookLeft;
            g_swipeDelayLookRight = g_holdLookRight;
        }
        else
        {
            g_holdLookLeft = false;
            g_holdLookRight = false;
        }
    }

    // Keep the two modes on separate release paths:
    // HOLD uses widget ownership transition (reliable on the camera touch slot).
    // SWIPE retains the original 0.3.7 GTA release-event path and its latched
    // camera angle; only its arrow remains visible after the finger is lifted.
    CVector2D releasePosition;
    // Use the camera widget ownership transition for both modes.
    // IsReleased() can be missed in SWIPE mode on some touch-release paths,
    // which prevents Delay Swipe's millisecond timer from ever starting.
    const bool touchReleased = !ownsTouch && g_cameraTouchActive;

    if (touchReleased)
    {
        g_arrowLookLeft = false;
        g_arrowLookRight = false;

        if (g_modeSwipe == 0)
        {
            g_swipeArrowLatchedLeft = false;
            g_swipeArrowLatchedRight = false;
            if (g_delayHoldMs > 0 && (g_holdLookLeft || g_holdLookRight))
            {
                g_holdReturnPending = true;
                g_holdReturnDeadline = now + std::chrono::milliseconds(g_delayHoldMs);
            }
            else
            {
                g_holdLookLeft = false;
                g_holdLookRight = false;
                g_holdReturnPending = false;
            }
        }
        else
        {
            // SWIPE never keeps the look input held after release. The camera
            // stays at its reached angle; Delay Swipe only schedules a later
            // return to the normal forward view.
            g_holdLookLeft = false;
            g_holdLookRight = false;
            if (g_delaySwipeMs > 0 && g_swipeDelayDirectionActive)
            {
                g_swipeReturnPending = true;
                g_swipeReturnDeadline = now + std::chrono::milliseconds(g_delaySwipeMs);
                logger->Info("Delay Swipe scheduled: %d ms", g_delaySwipeMs);
            }
            else
            {
                g_swipeReturnPending = false;
                g_swipeDelayDirectionActive = false;
                g_swipeDelayLookLeft = g_swipeDelayLookRight = false;
            }
        }

        g_cameraTouchActive = false;
        g_swipeTriggeredDuringTouch = false;
    }

    g_swipeLookLeft = g_holdLookLeft && !g_holdLookRight;
    g_swipeLookRight = g_holdLookRight && !g_holdLookLeft;
}

// Draw arrow feedback around the existing camera widget, without creating a control.
DECL_HOOK(void, CTouchInterface__DrawAll, bool enabled)
{
    CTouchInterface__DrawAll(enabled);

    const bool showLeftArrow = g_arrowLookLeft || (g_modeSwipe == 1 && g_swipeArrowLatchedLeft);
    const bool showRightArrow = g_arrowLookRight || (g_modeSwipe == 1 && g_swipeArrowLatchedRight);
    if (!enabled || (!showLeftArrow && !showRightArrow))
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

    if (showLeftArrow && g_arrowLeftReady)
    {
        const float x = centerX - halfButtonWidth - gap - arrowSize;
        g_arrowLeft.Draw(x, centerY - arrowSize * 0.5f, arrowSize, arrowSize, arrowColor);
    }
    else if (showRightArrow && g_arrowRightReady)
    {
        const float x = centerX + halfButtonWidth + gap;
        g_arrowRight.Draw(x, centerY - arrowSize * 0.5f, arrowSize, arrowSize, arrowColor);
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
    g_modeSwipe = cfg->GetInt("Mode Swipe", 1, "SwipeCam") != 0 ? 1 : 0;
    g_swipeDistance = cfg->GetFloat("Swipe Distance", 60.0f, "SwipeCam");
    g_arrowOffset = cfg->GetFloat("Arrow Offset", 30.0f, "SwipeCam");
    g_arrowSize = cfg->GetFloat("Arrow Size", 55.0f, "SwipeCam");
    g_arrowOpacity = cfg->GetInt("Arrow Opacity", 100, "SwipeCam");
    g_delayHoldMs = cfg->GetInt("Delay Hold", 0, "SwipeCam");
    g_delaySwipeMs = cfg->GetInt("Delay Swipe", 0, "SwipeCam");
    if (g_swipeDistance < 1.0f) g_swipeDistance = 1.0f;
    if (g_swipeDistance > 200.0f) g_swipeDistance = 200.0f;
    if (g_arrowOffset < 0.0f) g_arrowOffset = 0.0f;
    if (g_arrowOffset > 300.0f) g_arrowOffset = 300.0f;
    if (g_arrowSize < 8.0f) g_arrowSize = 8.0f;
    if (g_arrowSize > 128.0f) g_arrowSize = 128.0f;
    if (g_arrowOpacity < 0) g_arrowOpacity = 0;
    if (g_arrowOpacity > 255) g_arrowOpacity = 255;
    if (g_delayHoldMs < 0) g_delayHoldMs = 0;
    if (g_delayHoldMs > 10000) g_delayHoldMs = 10000;
    if (g_delaySwipeMs < 0) g_delaySwipeMs = 0;
    if (g_delaySwipeMs > 60000) g_delaySwipeMs = 60000;
    cfg->Save();
    EnsureDefaultConfigHeader();

    RegisterSautilsSettings();

    HOOK(CTouchInterface__Update, CTouchInterface::Update);
    HOOK(CTouchInterface__DrawAll, CTouchInterface::DrawAll);
    HOOKSYM(CPad__GetLookLeft, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad11GetLookLeftEb");
    HOOKSYM(CPad__GetLookRight, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad12GetLookRightEb");

    logger->Info("SwipeCam 0.4.6 loaded. Invert=%d ModeSwipe=%d SAUtils=%d SwipeDistance=%.1f DelayHold=%d DelaySwipe=%d ArrowOffset=%.1f ArrowSize=%.1f ArrowOpacity=%d",
        g_invertSwipeCam ? 1 : 0, g_modeSwipe, g_sautils ? 1 : 0, g_swipeDistance, g_delayHoldMs, g_delaySwipeMs, g_arrowOffset, g_arrowSize, g_arrowOpacity);
}
