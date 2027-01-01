#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/lbnet.h"
#include "game/mnlib.h"
#include "game/plclearchecker.h"
#include "game/lbdvd.h"
#include "game/mnmenu.h"
#include "game/plwork.h"
#include "game/effect.h"
#include "game/cpdata.h"
#include "game/ent.h"
#include "game/pltrick.h"
#include "game/stage.h"
#include "game/gmracecommon.h"
#include "game/gmscene.h"

void MnRadar_InputThink(void) {
    GmGlobal* g = gmGetGlobalP();
    GmGlobal* g2 = gmGetGlobalP();
    GmGlobalEntryAC8* pl = g2->ply_desc;
    s32 i;
    s32 j;
    GmGlobalEntryAC8* p;

    if (gmIsBeforeMinorFrame(0xA) == 1) {
        return;
    }
    if (gmGetMinorExitTimer() != 0xFFFFFFFF) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    }
    if (gmGetMinorFrame() == 0xA) {
        MnRadar_CreateRadarctLoading();
    }
    if (g->var_radar_load_done == 0) {
        if (lbDvd_PollPreload(0xFF) == 2 || g2->city.from_debug_menu != 0) {
            g->var_radar_load_done = 1;
            MnRadar_StartLeave();
            for (i = 0; i < 4; i++) {
                if (gmGetPlyPKind(i) == 0 || gmGetPlyPKind(i) == 1) {
                    plCreateSelectMachine(i);
                }
            }
        } else if ((s32)lbNetIsLinked() == 0) {
            return;
        }
    }
    for (j = 0, p = pl; j < 4; j++, p++) {
        if (p->p_kind == 0 &&
            (HSD_PadCopyStatus[(u8)j].trigger & 0x1360)) {
            lbaudio_PlayKetteiSFX();
            gmStoreDirectionPort(j);
            gmStoreDirection(0x100);
            gmExitMinor();
        }
    }
}

/* how far below its radar spot a machine stands, by kind. A plain static: it is compiled ahead of MnRadar_InitPlayers,
 * whose pool its 0.175f opens; the linker drops the out-of-line copy. */
static f32 getMachineHeight(s32 isBike, s32 kind)
{
    f32 stars[19] = { 5.87f, 5.87f, 5.87f, 5.87f, 3.6f, 5.2f, 5.87f, 5.87f, 6.0f, 8.4f, 5.87f, 6.87f, 5.87f, 5.87f };
    f32 bikes[7] = { 0.0f, 0.0f, 8.0f, 12.0f, 9.0f };
    f32 h;

    if (isBike == 0) {
        h = stars[kind];
    } else {
        h = bikes[kind];
    }
    h *= 0.175f;
    return h;
}

void MnRadar_InitPlayers(void) {
    s32 i;
    s32 k;
    Vec3 pos[4];
    GmCitySettings* g = &gmGetGlobalP()->city;
    Vec3 v;
    Vec3 a = { 0.0f, 0.0f, 1.0f };
    Vec3 b = { 0.0f, 1.0f, 0.0f };

    lbaudio_ResetTracksAndGroups();
    ghClearRecorder();
    cpClearInputSampleBuffer();
    gmInitMenuObjects();
    mnGetRadarctPosViewNum();
    for (i = 0; i < 4; i++) {
        pos[i].x = pos[i].y = pos[i].z = 0.0f;
        pos[i].x += 100.0f * i;
    }
    for (i = 0; i < 4; i++) {
        if (gmGetPlyPKind(i) == 0 || gmGetPlyPKind(i) == 1) {
            for (k = 0; k < 4; k++) {
                if (i == mnGetRadarctPosPlayers(k)) {
                    v = pos[k];
                    if (mnGetRadarctPosViewNum() == 2) {
                        v.x += 200.0f;
                    }
                    v.y -= getMachineHeight(g->is_bike[i], g->machine_kind[i]);
                    break;
                }
            }
            plStorePosition(i, &v);
            plStoreForwardAndUpVector(i, &a, &b);
            plSetControllerIndex(i, i);
            plSetPKind(i, 2);
            
            plSetIsBike(i, g->is_bike[i]);
            plSetMachineKind(i, g->machine_kind[i]);
            plSetOwnLod(i, 0);
            plSetOtherLod(i, 0);
        }
    }
}

static inline void setup(void) {
    EntSet set;
    GmGlobal* g = gmGetGlobalP();
    s32 i;
    GmGlobalEntryAC8* p;
    PreloadEntry_InitAll(set.e);
    for (i = 0, p = g->ply_desc; i < 4; i++, p++) {
        PreloadEntry_SetVcKind(set.e, i, ((s8*)p)[2]);
        PreloadEntry_SetMachineKind(set.e, i, ((s8*)p)[3]);
    }
    Preload_CommitEntries(&set);
}

void MnRadar_Init(void) {
    GmGlobal* g = gmGetGlobalP();
    GmStadiumDesc* t;
    mnInitRadarct();
    mnCreateRadarct();
    MnRadar_InitPlayers();
    g->var_radar_load_done = 0;
    lbaudio_PlayPrimaryBGM(0x3A);
    gmLoadData();
    t = gmGetDataAll()->stadium_desc;
    lbDvd_SetPreloadGrKind((s8)t[gmGetCurrentStadiumKind()].map);
    setup();
    lbDvd_PreloadUpdate();
    lbaudio_LoadStageFGM(stGetGroundId(gmGetMap()));
}

void MnRadar_MinorExit(void) {
    lbaudio_StopBGM();
    mnExitRadarct();
}

void MnRadar_MinorThink(void) {
    MnRadar_InputThink();
}
