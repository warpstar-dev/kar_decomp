#include "types.h"
#include "game/gmscene.h"
#include "game/gmglobal.h"
#include "game/lbdebug.h"

void Game_MinorThink(void) {
    Game_UpdatePause();
}

void Game_MinorFrame(void) {
    db_RunEveryFrame();
}

void Race3D_MajorExit(void) {
    GmSettings354* p = gmGetAirRideData();
    if ((s8)p->from_debug_menu != 0) {
        p->from_debug_menu = 0;
    }
    gmSetNextMajor(0x10);
    gmExitMajor();
}
