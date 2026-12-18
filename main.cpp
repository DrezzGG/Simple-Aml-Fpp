#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>
#include <aml-psdk/game_sa/other/Widgets.h>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.1.1, Drezz, net.drezzswipecam)

namespace
{
    bool g_invertSwipeCam = false;
    bool g_swipeLatched = false;

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player && player->bInVehicle;
    }

    void InjectLookInput(bool lookRight)
    {
        CPad* pad = CPad::GetPad(0);
        if (!pad)
            return;

        // Inject after the native pad update so GTA can consume this input
        // during the current game frame through GetLookLeft/GetLookRight.
        if (lookRight)
            pad->NewState.RightShoulder2 = 255;
        else
            pad->NewState.LeftShoulder2 = 255;
    }

    void PollCameraSwipe()
    {
        if (!IsPlayerInVehicle())
        {
            g_swipeLatched = false;
            return;
        }

        const bool swipedLeft =
            CTouchInterface::IsSwipedLeft(CTouchInterface::WIDGET_CAM_TOGGLE, 0);
        const bool swipedRight =
            CTouchInterface::IsSwipedRight(CTouchInterface::WIDGET_CAM_TOGGLE, 0);

        // Ignore ambiguous input and wait for the gesture to end before
        // accepting another swipe. This prevents repeated shoulder pulses.
        if (swipedLeft == swipedRight)
        {
            g_swipeLatched = false;
            return;
        }

        if (g_swipeLatched)
            return;

        bool lookRight = swipedRight;
        if (g_invertSwipeCam)
            lookRight = !lookRight;

        InjectLookInput(lookRight);
        g_swipeLatched = true;

        logger->Info("Camera swipe: %s (invert=%d)",
            lookRight ? "LOOK_RIGHT" : "LOOK_LEFT",
            g_invertSwipeCam ? 1 : 0);
    }
}

DECL_HOOKv(CPad__UpdatePads)
{
    CPad__UpdatePads();
    PollCameraSwipe();
}

ON_MOD_LOAD()
{
    logger->SetTag("SwipeCam");
    g_invertSwipeCam = cfg->GetBool("Invert Swipe Cam", false, "SwipeCam");
    cfg->Save();

    HOOK(CPad__UpdatePads, CPad::UpdatePads);

    logger->Info("SwipeCam 0.1.1 loaded. invertSwipeCam=%d",
        g_invertSwipeCam ? 1 : 0);
}
