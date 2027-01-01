#include "types.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/mnmenu.h"
#include "game/gmscene.h"
#include "game/mnlib.h"

void Checklist_MinorThink(void) {
    s32 v;

    switch (mnclearchecker_GetState()) {
    case 11:
        gmSetNextMinor(-1);
        gmExitMinor();
        break;
    case 12:
        lbaudio_PlaySFXFullVolume(SFX_info_cck_move);
        v = gmGetCurrentMinor() + 1;
        gmSetNextMinor(v <= 0x22 ? v : 0x20);
        gmExitMinor();
        break;
    case 13:
        lbaudio_PlaySFXFullVolume(SFX_info_cck_move);
        v = gmGetCurrentMinor() - 1;
        gmSetNextMinor(v >= 0x20 ? v : 0x22);
        gmExitMinor();
        break;
    case 14:
        gmClearSoundTestSong();
        switch (gmGetCurrentMinor()) {
        case 32:
            gmSetNextMinor(0x1C);
            break;
        case 33:
            gmSetNextMinor(0x1D);
            break;
        case 34:
            gmSetNextMinor(0x1E);
            break;
        }
        gmExitMinor();
        break;
    }
}

void Checklist_MinorLoad(void) {
    GmGlobal* g = gmGetGlobalP();
    s32 flag;
    mnInitClearchecker();
    flag = g->clearchecker_flag == 0 ? TRUE : FALSE;
    mnclearchecker_CreateScreenAndSisResources(gmGetCurrentMinor() - 0x20, flag);
    if (gmGetCurrentMajor() == 3) {
        MainMenu_PlayBGM();
    }
}

void Checklist_MinorExit(void) {
    mnExitClearchecker();
}
