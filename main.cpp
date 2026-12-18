#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/base/Timer.h>
#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>
#include <aml-psdk/game_sa/other/Widgets.h>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.1.0, Drezz, net.drezzswipecam)

namespace
{
    bool g_invertSwipeCam = false;

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player && player->bInVehicle;
    }

    void InjectCameraShoulderInput(bool swipeRight)
    {
        CPad* pad = CPad::GetPad(0);
        if (!pad)
            return;

        // GTA SA maps the vehicle camera step controls to the shoulder buttons.
        // Feed a one-frame native input instead of replacing the camera system.
        if (swipeRight)
            pad->NewState.RightShoulder2 = 255;
        else
            pad->NewState.LeftShoulder2 = 255;
    }

    void PollCameraSwipe()
    {
        if (!IsPlayerInVehicle())
            return;

        const bool swipedLeft =
            CTouchInterface::IsSwipedLeft(CTouchInterface::WIDGET_CAM_TOGGLE, 0);
        const bool swipedRight =
            CTouchInterface::IsSwipedRight(CTouchInterface::WIDGET_CAM_TOGGLE, 0);

        if (swipedLeft == swipedRight)
            return;

        bool cameraRight = swipedRight;
        if (g_invertSwipeCam)
            cameraRight = !cameraRight;

        InjectCameraShoulderInput(cameraRight);
    }
}

DECL_HOOKv(CTimer__Update)
{
    CTimer__Update();
    PollCameraSwipe();
}

ON_MOD_LOAD()
{
    logger->SetTag("SwipeCam");
    g_invertSwipeCam = cfg->GetBool("Invert Swipe Cam", false, "SwipeCam");
    cfg->Save();

    HOOK(CTimer__Update, CTimer::Update);

    logger->Info("SwipeCam 0.1.0 loaded. invertSwipeCam=%d",
        g_invertSwipeCam ? 1 : 0);
}
