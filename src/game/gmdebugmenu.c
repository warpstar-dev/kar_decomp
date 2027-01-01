#include "types.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/dbmenu.h"
#include "game/gmscene.h"
#include "game/lbdebug.h"

s32 debug_quit(s32 ev) {
    if (ev == 0) {
        lbaudio_PlayCancelSFX();
        TitleScreen_SetSkipOpMovieFlag(1);
        gmSetNextMajor(2);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

void DebugMenu_MinorLoad(void) {
    GmGlobal* g = gmGetGlobalP();
    lbaudio_SetFGMOn(1);
    lbaudio_SetBGMOn(1);
    lbaudio_SetStreamVolume(0xFF);
    lbaudio_AdjustFGMVolume(0xFF);
    lbaudio_AdjustBGMVolume(0xFF);
    dbSoundTestInit();
    g->debug_menu = dbTopMenuItems;
    g->debug_menu_cb = debug_quit;
    db_Setup();
    dbCreateSmmenuCanvas();
    dbCreateSmmenuText();
    debug_openSubMenu(0, g->debug_menu, 10, 10);
    dbMenuSetCallback(dbMenuGetCurrent(), g->debug_menu_cb);
}

void DebugMenu_MinorExit(void) {
    gmGetGlobalP();
    dbDestroySmmenuText();
}
