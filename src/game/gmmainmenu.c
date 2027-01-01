#include "types.h"
#include "game/gmglobal.h"
#include "game/lbmemcard.h"
#include "game/gmscene.h"

void MainMenu_MajorEnter(void) {
    GmGlobal* g = gmGetGlobalP();
    g->clearchecker_flag = 0;
    gmSetNextMinor(2);
    lbMemCardReqSave();
}

__declspec(section ".data") s8 MainMenu_OptionSceneMinorTable[0x14] = {
    0x02, 0x03, 0x04, 0x05, 0x23, 0x24, 0x25, 0x20, 0x21, 0x22, -1, -1,
    -1, 0x01, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B,
};

void MainMenu_MajorExit(void) {
    GmGlobal* g;
    s32 inp;
    s8 r;

    g = gmGetGlobalP();
    inp = gmGetDirection();
    switch (g->clearchecker_flag) {
    case 0:
        if (inp & 0x100) {
            if (MainMenu_GetMajorKind() == 3) {
                g->clearchecker_flag = MainMenu_GetOptionScene();
                gmSetNextMinor(MainMenu_OptionSceneMinorTable[g->clearchecker_flag]);
                return;
            }
            gmSetNextMajor(MainMenu_GetMajorKind());
            gmExitMajor();
            return;
        }
        if (inp & 0x200) {
            TitleScreen_SetSkipOpMovieFlag(1);
            gmSetNextMajor(2);
            gmExitMajor();
            return;
        }
        if (inp & 0x10) {
            gmSetNextMajor(0x13);
            gmExitMajor();
            gmExitMinor();
            return;
        }
        break;
    case 1:
    case 2:
    case 3:
        g->clearchecker_flag = 0;
        gmSetNextMinor(2);
        return;
    case 4:
    case 5:
    case 6:
        if (gmGetNextMinor() == -1) {
            g->clearchecker_flag = 0;
            gmSetNextMinor(2);
        }
        return;
    case 7:
    case 8:
    case 9:
        r = gmGetNextMinor();
        switch (r) {
        case 0x1C:
            g->clearchecker_flag = 0xA;
            break;
        case 0x1D:
            g->clearchecker_flag = 0xB;
            break;
        case 0x1E:
            g->clearchecker_flag = 0xC;
            break;
        case -1:
            g->clearchecker_flag = 0;
            gmSetNextMinor(2);
            break;
        }
        return;
    case 10:
        g->clearchecker_flag = 7;
        gmSetNextMinor(0x20);
        return;
    case 11:
        g->clearchecker_flag = 8;
        gmSetNextMinor(0x21);
        return;
    case 12:
        g->clearchecker_flag = 9;
        gmSetNextMinor(0x22);
        return;
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        g->clearchecker_flag = 0;
        gmSetNextMinor(2);
        break;
    }
}

s8 MainMenu_GetSoundTestSong(void) {
    return gmGetGlobalP()->main_menu.song;
}

void MainMenu_SetSoundTestSong(s8 song) {
    GmGlobal* g = gmGetGlobalP();
    g->main_menu.song = song;
}

void MainMenu_ClearSoundTestSong(void) {
    GmGlobal* g = gmGetGlobalP();
    g->main_menu.song = -1;
}

s8 MainMenu_GetMajorKind(void) {
    return gmGetGlobalP()->main_menu.major_kind;
}

u8 MainMenu_GetOptionScene(void) {
    return gmGetGlobalP()->main_menu.option_scene;
}
