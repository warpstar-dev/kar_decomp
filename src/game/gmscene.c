#include "types.h"
#include "msl/string.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/initialize.h"
#include "sysdolphin/baselib/sislib.h"
#include "game/gmglobal.h"
#include "game/gmscene.h"
#include "game/lbaudio.h"
#include "game/lbdvd.h"
#include "game/stage.h"
#include "game/lbheap.h"
#include "game/lbnet.h"
#include "game/lbmemcard.h"
#include "game/dbcpu.h"

GmSceneData* gmGetSceneData(void) {
    return &gmGetGlobalP()->scene_data;
}

void gmExitMajor(void) {
    GmGlobal* gm = gmGetGlobalP();
    gm->scene_data.mode_exit = 1;
}

void gmClearModeExit(void) {
    GmGlobal* gm = gmGetGlobalP();
    gm->scene_data.mode_exit = 0;
}

void gmClearSceneData(void) {
    memset(&gmGetGlobalP()->scene_data, 0, 3);
}

void gmSetNextMajor(s8 id) {
    gmGetGlobalP()->scene_data.mode_next = id;
}

static inline GmModeEntry* getEntry(s8 scene) {
    GmModeEntry* e;
    s32 i;
    s8 id;
    gmGetGlobalP();
    id = scene;
    e = gmModeTable;
    for (i = 0; i < 0x14; i++) {
        if (e->id == id) {
            return e;
        }
        e++;
    }
    OSReport("gmmode erorr.\n");
    return NULL;
}

/* the first scene of a mode, -1 without one */
static inline s8 getArg(s8 mode) {
    GmModeEntry* e = getEntry(mode);
    if (e != NULL) {
        return e->arg;
    }
    return -1;
}

void gmMainLoop(void) {
    GmGlobal* g;
    GmGlobal* g2;
    GmModeEntry* e;
    ResetState* p;
    u32 dtv;
    u32 btn;
    s32 i;

    memset(&gmGetGlobalP()->scene_data, 0, 3);
    gmInitMinorData();
    dtv = VIGetDTVStatus();
    PadAlarm_RenewMasterStatus();
    btn = 0;
    for (i = 0; i < 4; i++) {
        btn |= HSD_PadMasterStatus[i].button;
    }
    if (dtv != 0 && ((btn & 0x200) || OSGetProgressiveMode() == 1)) {
        g = gmGetGlobalP();
        g->scene_data.mode_next = 0xD;
    } else {
        OSSetProgressiveMode(0);
        g = gmGetGlobalP();
        g->scene_data.mode_next = 0x12;
    }
    p = &gmResetState;
    for (;;) {
        g = gmGetGlobalP();
        g->scene_data.mode_cur = g->scene_data.mode_next;
        g->scene_data.mode_next = getEntry(g->scene_data.mode_cur)->next;
        g = gmGetGlobalP();
        g->scene_data.mode_exit = 0;
        g = gmGetGlobalP();
        gmSetNextMinor(getArg(gmGetGlobalP()->scene_data.mode_cur));
        e = getEntry(gmGetGlobalP()->scene_data.mode_cur);
        if (e != NULL && e->enter != NULL) {
            e->enter();
        }
        while (!g->scene_data.mode_exit) {
            gmRunScene();
            g2 = gmGetGlobalP();
            if ((gmGetCurrentMajor() == 0x12 || gmGetCurrentMinor() != 0x26) && p->reset_request == 0) {
                e = getEntry(g2->scene_data.mode_cur);
                if (e != NULL && e->leave != NULL) {
                    e->leave();
                }
            }
        }
        if (p->reset_request != 0) {
            p->reset_request = 0;
        }
    }
}

s8* gmGetMinorData(void) {
    return &gmGetGlobalP()->scene_cur;
}

void gmInitMinorData(void) {
    memset(&gmGetGlobalP()->scene_cur, 0, 2);
}

void gmSetNextMinor(s8 minor) {
    gmGetGlobalP()->scene_next = minor;
}

s8 gmGetNextMinor(void) {
    return gmGetGlobalP()->scene_next;
}

static inline GmSceneEntry* getConfig(s32 id) {
    GmSceneEntry* c;
    s32 i;
    gmGetGlobalP();
    c = (GmSceneEntry*)gmSceneTable;
    for (i = 0x29; i != 0; i--) {
        if (c->id == id) {
            return c;
        }
        c++;
    }
    OSReport("gmscene erorr.\n");
    return NULL;
}

void gmInitHeaps(void) {
    GmGlobal* work;
    s8 selected_scene;
    GmSceneEntry* config;
    PreloadScene* load_config;

    work = gmGetGlobalP();
    if (work->scene_cur == 0x26) {
        selected_scene = work->scene_next;
    } else {
        selected_scene = work->scene_cur;
    }

    if (fn_gmIsDebugMode() != 0) {
        lbDvd_SetPersistentHeaps(0);
        HSD_SisLib_CreateHeap(0x4800);
        return;
    }

    config = getConfig(selected_scene);
    if (config == NULL) {
        return;
    }

    if (lbDvd_GetPersistentHeaps() == 5 && config->kdcoll_mode == 4) {
        lbDvd_SetPersistentHeaps(5);
    } else if (fn_gmIsRace3DAutoDemo() != 0) {
        lbDvd_SetPersistentHeaps(2);
    } else {
        lbDvd_SetPersistentHeaps(config->kdcoll_mode);
    }

    HSD_SisLib_CreateHeap(0x4800);
    if (gmIsTitleMode() != 0 && (s8)gmGetAutoDemoKind() == 3) {
        gmPreloadTopRideCourse();
    }

    load_config = lbDvd_GetPreloadCacheScene();
    if (lbheap_GetStatus(LbHeapKind_Init) == LbHeapStatus_Create) {
        load_config->is_heap_persistent[0] = 1;
    }
    lbDvd_PreloadUpdate();
    lbDvd_WaitPreload(0x80);

    if (gmGetCurrentMajor() != 3) {
        if (lbheap_GetStatus(LbHeapKind_AllA) == LbHeapStatus_Create) {
            load_config->is_heap_persistent[3] = 1;
        }
        lbDvd_PreloadUpdate();
        if (lbheap_GetStatus(LbHeapKind_Stay) == LbHeapStatus_Create) {
            load_config->is_heap_persistent[1] = 1;
        }
        if (lbheap_GetStatus(LbHeapKind_Stay2d) == LbHeapStatus_Create) {
            load_config->is_heap_persistent[2] = 1;
        }
        lbDvd_PreloadUpdate();
    }

    stLoadData();
    gmLoadData();
}

static inline GmSceneEntry* findEntry(s8 id) {
    GmSceneEntry* e;
    s32 i;
    gmGetGlobalP();
    e = gmSceneTable;
    for (i = 0; i < 0x29; i++) {
        if (e->id == id) {
            return e;
        }
        e++;
    }
    OSReport("gmscene erorr.\n");
    return NULL;
}

static inline void advanceScene(void) {
    GmGlobal* g = gmGetGlobalP();
    g->scene_cur = g->scene_next;
    g->scene_next = findEntry(g->scene_cur)->next;
}

void gmRunScene(void) {
    GmGlobal* g;
    GmSceneEntry* e;
    ResetState* p;
    s8 v;

    dbResetRandSeed();
    v = gmGetGlobalP()->scene_next;
    if (v == 0x1F) {
        advanceScene();
    } else if ((s32)lbNetIsInitialized()) {
        advanceScene();
    } else if (lbMemCardNeedsCheck() == 0) {
        advanceScene();
    } else {
        g = gmGetGlobalP();
        g->scene_cur = 0x26;
    }
    gmInitHeaps();
    {
        gmInitMinorScene(&findEntry(gmGetGlobalP()->scene_cur)->procs);
        e = findEntry(gmGetGlobalP()->scene_cur);
        if (e != NULL) {
            HSD_SetPixelFormat(e->pixel_format, 0);
            if (e->enter != NULL) {
                e->enter();
            }
        }
        gmRunMinorLoop();
        g = gmGetGlobalP();
        p = &gmResetState;
        if (p->reset_request != 0) {
            s8 sc = g->scene_cur;
            if (sc == 0x13 || sc == 0x14) {
                Race2D_Term();
            }
        } else {
            e = findEntry(g->scene_cur);
            if (e != NULL && e->leave != NULL) {
                e->leave();
            }
        }
        if (gmResetState.reset_request != 0) {
            gmResetGame();
        }
    }
}

/* the modes, by id */
GmModeEntry gmModeTable[] = {
    { 0, 3, 0, 0, NULL, NULL },
    { 1, 0, 1, 0, NULL, NULL },
    { 2, 0, 1, 0, TitleScreen_MajorEnter, TitleScreen_MajorExit },
    { 3, 4, 2, 0, MainMenu_MajorEnter, MainMenu_MajorExit },
    { 4, 4, 3, 0, AirRide_MajorEnter, AirRide_MajorExit },
    { 5, 5, 4, 0, TopRide_MajorEnter, TopRide_MajorExit },
    { 6, 6, 18, 0, CityTrial_MajorEnter, CityTrial_MajorExit },
    { 7, 16, 18, 0, NULL, Race3D_MajorExit },
    { 8, 16, 20, 0, NULL, NULL },
    { 9, 0, -1, 0, SpecialMovie_MajorEnter, NULL },
    { 10, 0, 28, 0, NULL, NULL },
    { 11, 0, 29, 0, NULL, NULL },
    { 12, 0, 30, 0, NULL, NULL },
    { 13, 18, 31, 0, NULL, NULL },
    { 14, 3, 32, 0, NULL, NULL },
    { 15, 3, 35, 0, NULL, NULL },
    { 16, 7, 39, 0, NULL, NULL },
    { 17, 0, -1, 0, NULL, NULL },
    { 18, 2, 38, 0, CardPrompt_MajorEnter, CardPrompt_MajorExit },
    { 19, 19, 40, 0, LAN_MajorEnter, LAN_MajorExit },
    { 20, 255, -1, 0, NULL, NULL },
};

/* the scenes, by id (scene 39 stands in front of 38) */
GmSceneEntry gmSceneTable[] = {
    { 0, 255, 0, 0, TitleScreen_MinorLoad, TitleScreen_MinorExit, { TitleScreen_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 1, 255, 0, 0, OpeningMovie_MinorLoad, OpeningMovie_MinorExit, { OpeningMovie_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 2, 255, 0, 0, MainMenu_MinorLoad, MainMenu_MinorExit, { MainMenu_MinorThink, NULL, NULL, NULL, NULL }, 7 },
    { 3, 255, 0, 0, AirRideSettings_MinorLoad, AirRideSettings_MinorExit, { AirRideSettings_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 4, 255, 0, 0, TopRideSettings_MinorLoad, TopRideSettings_MinorExit, { TopRideSettings_MinorThink, NULL, NULL, NULL, NULL }, 6 },
    { 5, 255, 0, 0, CitySettings_MinorLoad, CitySettings_MinorExit, { CitySettings_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 6, 255, 0, 0, AirRideSelect_Init, AirRideSelect_MinorExit, { AirRideSelect_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 7, 255, 0, 0, TopRideSelect_MinorLoad, TopRideSelect_MinorExit, { TopRideSelect_MinorThink, NULL, NULL, NULL, NULL }, 6 },
    { 8, 255, 0, 0, CSS_airRide_MinorLoad, CSS_airRide_MinorExit, { CSS_airRide_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 9, 255, 0, 0, CSS_topRide_MinorLoad, CSS_topRide_MinorExit, { CSS_topRide_MinorThink, NULL, NULL, NULL, NULL }, 6 },
    { 10, 255, 0, 0, CitySelect_MinorLoad, CitySelect_MinorExit, { CitySelect_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 11, 255, 0, 0, AirRideResult_MinorLoad, AirRideResult_MinorExit, { AirRideResult_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 12, 255, 0, 0, TopRideResult_MinorLoad, TopRideResult_MinorExit, { TopRideResult_MinorThink, NULL, NULL, NULL, NULL }, 6 },
    { 13, 255, 0, 0, ResultScreen_MinorLoad, ResultScreen_MinorExit, { ResultScreen_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 14, 255, 0, 0, fn_800425B0, fn_800425D0, { NULL, NULL, NULL, NULL, NULL }, 4 },
    { 15, 255, 0, 0, fn_80042570, fn_80042590, { NULL, NULL, NULL, NULL, NULL }, 4 },
    { 16, 255, 0, 0, MnRadar_Init, MnRadar_MinorExit, { MnRadar_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 17, 255, 0, 0, LoadingStadium_MinorLoad, LoadingStadium_MinorExit, { LoadingStadium_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 18, 255, 1, 0, Game_MinorLoad, Game_MinorExit, { Game_MinorThink, NULL, Game_MinorFrame, NULL, NULL }, 4 },
    { 19, 255, 0, 0, Race2D_MinorLoad, Race2D_MinorExit, { Race2D_Update, Race2D_MinorThink, NULL, Race2D_DrawPre, Race2D_DrawPost }, 6 },
    { 20, 255, 0, 0, Race2DDebug_MinorLoad, Race2D_MinorExit, { Race2D_Update, Race2D_MinorThink, NULL, Race2D_DrawPre, Race2D_DrawPost }, 6 },
    { 21, 255, 0, 0, StadiumSelect_MinorLoad, StadiumSelect_MinorExit, { StadiumSelect_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 22, 255, 0, 0, HowToPlay_MinorLoad, SpecialMovie_MinorExit, { SpecialMovie_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 23, 255, 0, 0, HowToAirRide_MinorLoad, SpecialMovie_MinorExit, { SpecialMovie_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 24, 255, 0, 0, HowToTopRide_MinorLoad, SpecialMovie_MinorExit, { SpecialMovie_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 25, 255, 0, 0, HowToCityTrial_MinorLoad, SpecialMovie_MinorExit, { SpecialMovie_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 26, 255, 0, 0, SpecNormal_MinorLoad, SpecialMovie_MinorExit, { SpecialMovie_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 27, 255, 0, 0, SpecHidden_MinorLoad, SpecialMovie_MinorExit, { SpecialMovie_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 28, 255, 0, 0, Ending3D_MinorLoad, Ending3D_MinorExit, { Ending3D_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 29, 255, 0, 0, Ending2D_MinorLoad, Ending2D_MinorExit, { Ending2D_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 30, 255, 0, 0, EndingCity_MinorLoad, EndingCity_MinorExit, { EndingCity_MinorThink, NULL, NULL, EndingCity_DrawPre, NULL }, 1 },
    { 31, 255, 0, 0, Progressive_MinorLoad, Progressive_MinorExit, { Progressive_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 32, 255, 0, 0, Checklist_MinorLoad, Checklist_MinorExit, { NULL, Checklist_MinorThink, NULL, NULL, NULL }, 4 },
    { 33, 255, 0, 0, Checklist_MinorLoad, Checklist_MinorExit, { NULL, Checklist_MinorThink, NULL, NULL, NULL }, 6 },
    { 34, 255, 0, 0, Checklist_MinorLoad, Checklist_MinorExit, { NULL, Checklist_MinorThink, NULL, NULL, NULL }, 4 },
    { 35, 255, 0, 0, SboardAirRide_MinorLoad, Sboard_MinorExit, { Sboard_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 36, 255, 0, 0, SboardTopRide_MinorLoad, Sboard_MinorExit, { Sboard_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 37, 255, 0, 0, SboardStadium_MinorLoad, Sboard_MinorExit, { Sboard_MinorThink, NULL, NULL, NULL, NULL }, 4 },
    { 39, 255, 0, 0, DebugMenu_MinorLoad, DebugMenu_MinorExit, { NULL, NULL, NULL, NULL, NULL }, 7 },
    { 38, 1, 0, 0, CardPrompt_MinorLoad, CardPrompt_MinorExit, { CardPrompt_MinorThink, NULL, NULL, NULL, NULL }, 1 },
    { 40, 255, 0, 0, LAN_MinorLoad, LAN_MinorExit, { LAN_MinorThink, NULL, NULL, NULL, NULL }, 5 },
    { 41, 255, 0, 0, NULL, NULL, { NULL, NULL, NULL, NULL, NULL }, 0 },
};
