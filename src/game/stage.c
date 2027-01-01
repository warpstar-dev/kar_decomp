#include "types.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbarchive.h"
#include "game/stage.h"
#include "game/gmglobal.h"
#include "game/ground.h"
#include "game/grglobal.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/grlib.h"
#include "game/gryakulib.h"
#include "game/itdata.h"
#include "game/legendarymachine.h"
#include "game/grzgene.h"

/* stage.c's status ("sp->kind == St_Kind_None"; -1 = St_Kind_None) */
typedef struct StStatus {
    s32 kind;
} StStatus;
StKindData** stData;
StStatus stStatus;

s32 stGetGroundId(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return (*stData)[kind].ground_id;
}

void stLoadData(void) {
    lbLoadArchive(0, "Stage.dat", &stData, "stData", 0);
}

void stInit(void) {
    stStatus.kind = -1;
    grInit();
}

void stLoadStageKind(s32 kind) {
    StStatus* sp = &stStatus;
    BOOL ok;
    if (sp->kind != -1) {
        __assert("stage.c", 0x80, "sp->kind == St_Kind_None");
    }
    sp->kind = kind;
    ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    grLoadStage((*stData)[kind].ground_id);
    if (!(s8)gmGetLaps()) {
        gmSetLaps((s8)stGetCurrentLapNum());
    }
}

void stFree(void) {
    HSD_GObjFree(grGlobalP->main);
    stStatus.kind = -1;
}

s32 stGetCurrentStageKind(void)
{
    return stStatus.kind;
}

s32 stGetCurrentBgmId(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][1];
}

s32 stGetCurrentUraBgmId(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][2];
}

s32 stGetCurrentUraBgmChanceRate(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][3];
}

s32 stGetCurrentStartAnim(s32 i) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    {
        StKindData* sk = &(*stData)[kind];
        StKindEntry* e;
        if (sk == NULL) return 0;
        if (sk->start_entries == NULL) return 0;
        e = &sk->start_entries[i];
        if (e != NULL) return e->start_anim;
        return 0;
    }
}

s32 stGetCurrentStarCamAnim(s32 i) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    { StKindData* sk = &(*stData)[kind]; return sk->start_entries[i].star_cam_anim; }
}

s32 stGetCurrentWheelCamAnim(s32 i) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    { StKindData* sk = &(*stData)[kind]; return sk->start_entries[i].wheel_cam_anim; }
}

s32 stGetCurrentStartposNum(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][6];
}

s32 stGetCurrentStartposId(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][7];
}

s32 stGetCurrentEnemyposId(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][8];
}

s32 stGetCurrentItemposId(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][9];
}

s32 stGetCurrentItemAreaposId(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][10];
}

s32 stGetCurrentVehicleposId(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][11];
}

s32 stGetCity(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][12];
}

s32 stGetCurrentLapNum(void) {
    s32 kind = stStatus.kind;
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][13];
}

s32 stGetLapNum(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][13];
}

s32 stGetItem(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][14];
}

s32 stGetYakumono(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][15];
}

s32 stGetEnemyKinds(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][16];
}

s32 stGetUraBgmUnlock(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][4];
}

s32 fn_stGetAllMachines(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][17];
}

s32 stGetVsDededeMachine(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][18];
}

s32 stGetKirby(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][19];
}

s32 stGetDedede(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][20];
}

s32 stGetWalk(s32 kind) {
    BOOL ok = 0;
    if (kind > St_Kind_None && kind < St_Kind_Terminate) ok = 1;
    if (!ok) {
        OSReport("kind = %d\n", kind);
        __assert("stage.c", 0x30, "St_Kind_None < kind && kind < St_Kind_Terminate");
    }
    return ((s32(*)[0x16])*stData)[kind][21];
}

void Preload_StageFiles(s32 a) {
    grPreloadStageFiles(a);
    grPreloadYakumono(a);
    rdLoadStageKinds(a);
    vcPreloadStageArchives(a);
    grZGenePreloadEnemies(a);
    itPreloadCommon(a);
    LegendaryMachine_PreloadAssemblyArchives(a);
}
