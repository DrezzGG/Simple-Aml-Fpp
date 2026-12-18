#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/other/Widgets.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>

#include <stdio.h>

MYMODCFGNAME(net.drezzswipecam, SwipeCam, 0.1.4, Drezz, net.drezzswipecam)

namespace
{
    unsigned int g_leftSwipeEvents = 0;
    unsigned int g_rightSwipeEvents = 0;
    char g_logPath[1024] = {};

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player && player->bInVehicle;
    }

    void AppendDiagnostic(const char* message)
    {
        if (!g_logPath[0])
        {
            const char* dataPath = aml ? aml->GetAndroidDataPath() : nullptr;
            if (!dataPath || !dataPath[0])
                return;

            snprintf(g_logPath, sizeof(g_logPath), "%s/SwipeCam.log", dataPath);
        }

        FILE* file = fopen(g_logPath, "a");
        if (!file)
            return;

        fprintf(file, "%s\n", message);
        fflush(file);
        fclose(file);
    }
}

// Diagnostic only: observe the existing camera widget after the game's
// touch-interface update. No camera input is injected and no camera mode
// is changed by this build.
DECL_HOOK(void, CTouchInterface__Update)
{
    CTouchInterface__Update();

    // Touch index zero is used for the primary finger in this diagnostic.
    const bool swipedLeft =
        CTouchInterface::IsSwipedLeft(CTouchInterface::WIDGET_CAM_TOGGLE, 0);
    const bool swipedRight =
        CTouchInterface::IsSwipedRight(CTouchInterface::WIDGET_CAM_TOGGLE, 0);

    if (swipedLeft && !swipedRight)
    {
        ++g_leftSwipeEvents;
        char line[256];
        snprintf(line, sizeof(line),
            "DIAG swipe=LEFT widget=CAM_TOGGLE(18) touch=0 inVehicle=%d leftCount=%u",
            IsPlayerInVehicle() ? 1 : 0, g_leftSwipeEvents);
        AppendDiagnostic(line);
        logger->Info("%s", line);
    }
    else if (swipedRight && !swipedLeft)
    {
        ++g_rightSwipeEvents;
        char line[256];
        snprintf(line, sizeof(line),
            "DIAG swipe=RIGHT widget=CAM_TOGGLE(18) touch=0 inVehicle=%d rightCount=%u",
            IsPlayerInVehicle() ? 1 : 0, g_rightSwipeEvents);
        AppendDiagnostic(line);
        logger->Info("%s", line);
    }
}

ON_MOD_LOAD()
{
    logger->SetTag("SwipeCam-DIAG");

    const char* dataPath = aml ? aml->GetAndroidDataPath() : nullptr;
    if (dataPath && dataPath[0])
    {
        snprintf(g_logPath, sizeof(g_logPath), "%s/SwipeCam.log", dataPath);
        AppendDiagnostic("DIAG loaded: observing camera widget swipes only; no camera control is modified.");
        logger->Info("Diagnostic file: %s", g_logPath);
    }
    else
    {
        logger->Error("Could not get Android data path; diagnostic file unavailable.");
    }

    HOOK(CTouchInterface__Update, CTouchInterface::Update);
}
