#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>
#include <aml-psdk/game_sa/other/Widgets.h>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.1.2, Drezz, net.drezzswipecam)

namespace
{
    bool g_invertSwipeCam = false;

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player && player->bInVehicle;
    }

    bool IsSwipeLookLeft()
    {
        if (!IsPlayerInVehicle())
            return false;

        // Frame count 1 asks the native widget system to keep the camera
        // button active while its swipe gesture is being evaluated.
        const bool swipedLeft =
            CTouchInterface::IsSwipedLeft(CTouchInterface::WIDGET_CAM_TOGGLE, 1);
        const bool swipedRight =
            CTouchInterface::IsSwipedRight(CTouchInterface::WIDGET_CAM_TOGGLE, 1);

        if (swipedLeft == swipedRight)
            return false;

        return g_invertSwipeCam ? swipedRight : swipedLeft;
    }

    bool IsSwipeLookRight()
    {
        if (!IsPlayerInVehicle())
            return false;

        const bool swipedLeft =
            CTouchInterface::IsSwipedLeft(CTouchInterface::WIDGET_CAM_TOGGLE, 1);
        const bool swipedRight =
            CTouchInterface::IsSwipedRight(CTouchInterface::WIDGET_CAM_TOGGLE, 1);

        if (swipedLeft == swipedRight)
            return false;

        return g_invertSwipeCam ? swipedLeft : swipedRight;
    }
}

// Feed the gesture into the same native look-input functions used by the
// vehicle's left/right look controls. No weapon firing or camera-mode toggle.
DECL_HOOK(bool, CPad__GetLookLeft, CPad* self, bool bCheckWidget)
{
    if (CPad__GetLookLeft(self, bCheckWidget))
        return true;

    return IsSwipeLookLeft();
}

DECL_HOOK(bool, CPad__GetLookRight, CPad* self, bool bCheckWidget)
{
    if (CPad__GetLookRight(self, bCheckWidget))
        return true;

    return IsSwipeLookRight();
}

ON_MOD_LOAD()
{
    logger->SetTag("SwipeCam");
    g_invertSwipeCam = cfg->GetBool("Invert Swipe Cam", false, "SwipeCam");
    cfg->Save();

    HOOK(CPad__GetLookLeft, CPad::GetLookLeft);
    HOOK(CPad__GetLookRight, CPad::GetLookRight);

    logger->Info("SwipeCam 0.1.2 loaded. invertSwipeCam=%d",
        g_invertSwipeCam ? 1 : 0);
}
