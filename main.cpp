#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/other/Widgets.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.1.7, Drezz, net.drezzswipecam)

namespace
{
    bool g_invertSwipeCam = false;
    bool g_swipeLookLeft = false;
    bool g_swipeLookRight = false;
    bool g_wasSwipedLeft = false;
    bool g_wasSwipedRight = false;

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player && player->bInVehicle;
    }
}

// Capture the native camera-widget gesture once per touch-interface update.
// The resulting one-frame flags are consumed by GTA's normal look-input path.
DECL_HOOK(void, CTouchInterface__Update)
{
    CTouchInterface__Update();

    g_swipeLookLeft = false;
    g_swipeLookRight = false;

    if (!IsPlayerInVehicle())
    {
        g_wasSwipedLeft = false;
        g_wasSwipedRight = false;
        return;
    }

    const bool swipedLeft =
        CTouchInterface::IsSwipedLeft(CTouchInterface::WIDGET_CAM_TOGGLE, 0);
    const bool swipedRight =
        CTouchInterface::IsSwipedRight(CTouchInterface::WIDGET_CAM_TOGGLE, 0);

    // Convert a held native swipe state into a single-frame pulse. This avoids
    // keeping GTA's look input active while the finger remains inside the widget.
    const bool swipeLeftStarted = swipedLeft && !g_wasSwipedLeft;
    const bool swipeRightStarted = swipedRight && !g_wasSwipedRight;

    g_wasSwipedLeft = swipedLeft;
    g_wasSwipedRight = swipedRight;

    if (swipeLeftStarted == swipeRightStarted)
        return;

    if (g_invertSwipeCam)
    {
        g_swipeLookLeft = swipeRightStarted;
        g_swipeLookRight = swipeLeftStarted;
    }
    else
    {
        g_swipeLookLeft = swipeLeftStarted;
        g_swipeLookRight = swipeRightStarted;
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
    cfg->Save();

    HOOK(CTouchInterface__Update, CTouchInterface::Update);
    HOOKSYM(CPad__GetLookLeft, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad11GetLookLeftEb");
    HOOKSYM(CPad__GetLookRight, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad12GetLookRightEb");

    logger->Info("SwipeCam 0.1.7 loaded. Invert Swipe Cam=%d",
        g_invertSwipeCam ? 1 : 0);
}
