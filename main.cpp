#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/base/Timer.h>
#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/entity/Camera.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>
#include <aml-psdk/game_sa/other/Widgets.h>
#include <aml-psdk/game_sa/enum/Camera.h>

MYMODCFGNAME(net.drezzsimplefpp, Simple AML FPP, 0.1.0, Drezz, net.drezzsimplefpp)

namespace
{
    constexpr int kDefaultHoldMs = 500;
    constexpr int kDefaultTapIntervalMs = 300;

    int  g_touchMode = 1;
    int  g_holdDurationMs = kDefaultHoldMs;
    int  g_tapIntervalMs = kDefaultTapIntervalMs;
    int  g_gamepadCustomButton = 4;
    bool g_cameraButtonOnFoot = false;
    bool g_resetOnVehicleExit = true;
    bool g_debugLog = false;

    bool g_fppActive = false;
    bool g_havePreviousMode = false;
    eCamMode g_previousMode = MODE_BEHINDCAR;

    unsigned int g_holdStartedAt = 0;
    bool g_holdTriggered = false;
    unsigned int g_lastTapAt = 0;
    int g_tapCount = 0;
    bool g_releaseLatch = false;
    bool g_gamepadLatch = false;
    uintptr_t g_gameLibrary = 0;

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player && player->bInVehicle;
    }

    eCamMode GetFppMode()
    {
        return IsPlayerInVehicle() ? MODE_1STPERSON_RUNABOUT : MODE_1STPERSON;
    }

    void SetFpp(bool enabled, const char* reason)
    {
        if (enabled == g_fppActive)
            return;

        if (enabled)
        {
            if (!IsPlayerInVehicle() && !g_cameraButtonOnFoot)
                return;

            g_previousMode = TheCamera.GetActiveMode();
            g_havePreviousMode = true;
            TheCamera.SetActiveMode(GetFppMode());
            g_fppActive = true;

            if (g_debugLog)
                logger->Info("FPP enabled (%s), previous camera mode=%d", reason, (int)g_previousMode);
            return;
        }

        if (g_havePreviousMode)
            TheCamera.SetActiveMode(g_previousMode);

        g_fppActive = false;
        g_havePreviousMode = false;

        if (g_debugLog)
            logger->Info("FPP disabled (%s)", reason);
    }

    void ToggleFpp(const char* reason)
    {
        SetFpp(!g_fppActive, reason);
    }

    bool IsCustomGamepadButtonPressed(const CControllerState& state)
    {
        switch (g_gamepadCustomButton)
        {
            case 1: return state.ButtonSquare > 0;
            case 2: return state.ButtonTriangle > 0;
            case 3: return state.ButtonCross > 0;
            case 4: return state.ButtonCircle > 0;
            default: return state.ButtonCircle > 0;
        }
    }

    void PollGamepad()
    {
        CPad* pad = CPad::GetPad(0);
        if (!pad)
            return;

        const bool comboPressed =
            pad->NewState.Select > 0 &&
            IsCustomGamepadButtonPressed(pad->NewState);

        if (comboPressed && !g_gamepadLatch)
            ToggleFpp("gamepad SELECT+CUSTOM");

        g_gamepadLatch = comboPressed;
    }

    void PollTouch()
    {
        const unsigned int now = CTimer::GetTimeInMS();
        const bool inVehicle = IsPlayerInVehicle();
        const bool held = CTouchInterface::IsHeldDown(CTouchInterface::WIDGET_CAM_TOGGLE, 0);

        CVector2D releasedPosition;
        const bool released = CTouchInterface::IsReleased(
            CTouchInterface::WIDGET_CAM_TOGGLE, &releasedPosition, 0);

        if (!inVehicle)
        {
            if (g_cameraButtonOnFoot && released && !g_releaseLatch)
                ToggleFpp("camera button on foot");

            g_releaseLatch = released;
            g_holdStartedAt = 0;
            g_holdTriggered = false;
            g_tapCount = 0;
            g_lastTapAt = 0;
            return;
        }

        if (g_touchMode == 1)
        {
            if (held)
            {
                if (g_holdStartedAt == 0)
                    g_holdStartedAt = now;

                if (!g_holdTriggered && (now - g_holdStartedAt) >= (unsigned int)g_holdDurationMs)
                {
                    ToggleFpp("camera button hold");
                    g_holdTriggered = true;
                }
            }
            else
            {
                g_holdStartedAt = 0;
                g_holdTriggered = false;
            }
        }
        else if (g_touchMode == 2)
        {
            if (CTouchInterface::IsDoubleTapped(CTouchInterface::WIDGET_CAM_TOGGLE, true, 0))
                ToggleFpp("camera button double tap");
        }
        else if (g_touchMode == 3)
        {
            if (released && !g_releaseLatch)
            {
                if (g_lastTapAt != 0 && (now - g_lastTapAt) <= (unsigned int)g_tapIntervalMs)
                    ++g_tapCount;
                else
                    g_tapCount = 1;

                g_lastTapAt = now;

                if (g_tapCount >= 3)
                {
                    ToggleFpp("camera button triple tap");
                    g_tapCount = 0;
                    g_lastTapAt = 0;
                }
            }
            else if (g_tapCount > 0 && g_lastTapAt != 0 &&
                     (now - g_lastTapAt) > (unsigned int)g_tapIntervalMs)
            {
                g_tapCount = 0;
                g_lastTapAt = 0;
            }
        }

        g_releaseLatch = released;
    }

    void EnforceFppCameraMode()
    {
        if (!g_fppActive)
            return;

        const bool inVehicle = IsPlayerInVehicle();

        if (!inVehicle && g_resetOnVehicleExit)
        {
            SetFpp(false, "vehicle exit");
            return;
        }

        if (!inVehicle && !g_cameraButtonOnFoot)
            return;

        const eCamMode wantedMode = GetFppMode();
        if (TheCamera.GetActiveMode() != wantedMode)
            TheCamera.SetActiveMode(wantedMode);
    }
}

DECL_HOOKv(CTimer__Update)
{
    CTimer__Update();
    PollTouch();
    PollGamepad();
}

DECL_HOOKv(CCamera__CamControl, CCamera* self)
{
    CCamera__CamControl(self);
    EnforceFppCameraMode();
}

ON_MOD_LOAD()
{
    logger->SetTag("SimpleAmlFpp");

    g_touchMode = cfg->GetInt("Fpp Touch Mode", 1, "Fpp Control");
    g_holdDurationMs = cfg->GetInt("Touch Hold Duration (ms)", kDefaultHoldMs, "Fpp Control");
    g_tapIntervalMs = cfg->GetInt("Touch Tap Interval (ms)", kDefaultTapIntervalMs, "Fpp Control");
    g_cameraButtonOnFoot = cfg->GetBool("Camera Button On Foot", false, "Fpp Control");
    g_gamepadCustomButton = cfg->GetInt("Gamepad Custom Button", 4, "Fpp Control");
    g_resetOnVehicleExit = cfg->GetBool("FPP Reset On Vehicle Exit", true, "Fpp Control");
    g_debugLog = cfg->GetBool("Debug Log", false, "Fpp Control");

    if (g_touchMode < 1 || g_touchMode > 3)
        g_touchMode = 1;

    if (g_holdDurationMs < 100)
        g_holdDurationMs = 100;
    if (g_holdDurationMs > 3000)
        g_holdDurationMs = 3000;

    if (g_tapIntervalMs < 100)
        g_tapIntervalMs = 100;
    if (g_tapIntervalMs > 1000)
        g_tapIntervalMs = 1000;

    if (g_gamepadCustomButton < 1 || g_gamepadCustomButton > 4)
        g_gamepadCustomButton = 4;

    cfg->Save();

    g_gameLibrary = aml->GetLib("libGTASA.so");
    if (!g_gameLibrary)
    {
        logger->Error("libGTASA.so not found; camera hook was not installed");
        return;
    }

    HOOK(CTimer__Update, CTimer::Update);
    HOOKSYM(CCamera__CamControl, g_gameLibrary, "_ZN7CCamera10CamControlEv");

    logger->Info("Loaded. touchMode=%d hold=%dms tapInterval=%dms onFoot=%d",
        g_touchMode, g_holdDurationMs, g_tapIntervalMs, g_cameraButtonOnFoot ? 1 : 0);
}
