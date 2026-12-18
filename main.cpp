#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/other/Widgets.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.1.3, Drezz, net.drezzswipecam)

namespace
{
    unsigned int g_leftSwipeEvents = 0;
    unsigned int g_rightSwipeEvents = 0;

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player && player->bInVehicle;
    }
}

// Diagnostic only: observe the existing camera widget after the game's
// touch-interface update. No camera input is injected and no camera mode
// is changed by this build.
DECL_HOOK(void, CTouchInterface__Update)
{
    CTouchInterface__Update();

    // The second argument is the touch index, not a frame duration.
    // Touch index zero is the primary finger used for this gesture.
    const bool swipedLeft =
        CTouchInterface::IsSwipedLeft(CTouchInterface::WIDGET_CAM_TOGGLE, 0);
    const bool swipedRight =
        CTouchInterface::IsSwipedRight(CTouchInterface::WIDGET_CAM_TOGGLE, 0);

    if (swipedLeft && !swipedRight)
    {
        ++g_leftSwipeEvents;
        logger->Info("DIAG swipe=LEFT widget=CAM_TOGGLE(18) touch=0 inVehicle=%d leftCount=%u",
            IsPlayerInVehicle() ? 1 : 0, g_leftSwipeEvents);
    }
    else if (swipedRight && !swipedLeft)
    {
        ++g_rightSwipeEvents;
        logger->Info("DIAG swipe=RIGHT widget=CAM_TOGGLE(18) touch=0 inVehicle=%d rightCount=%u",
            IsPlayerInVehicle() ? 1 : 0, g_rightSwipeEvents);
    }
}

ON_MOD_LOAD()
{
    logger->SetTag("SwipeCam-DIAG");
    HOOK(CTouchInterface__Update, CTouchInterface::Update);
    logger->Info("DIAG loaded: observing camera widget swipes only; no camera control is modified.");
}
