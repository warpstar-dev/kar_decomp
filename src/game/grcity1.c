#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gryakucommon.h"
#include "game/stage.h"
#include "game/grglobal.h"
#include "game/granim.h"
#include "game/gryakubreakhpcoll.h"
#include "game/lbvector.h"
#include "game/plclearchecker.h"
#include "game/grlib.h"
#include "game/gryakubreakcoll.h"
#include "game/gryakulib.h"
#include "game/grcommon.h"
#include "game/gryakubreakfloor.h"
#include "game/gryakucatchzone.h"
#include "game/gryakugondola.h"
#include "game/gryakubreakcoral.h"
#include "game/gryaku.h"
#include "game/grfog.h"
#include "game/gryakuwhispywoods.h"
#include "game/greventgenerator.h"
#include "game/grcity1.h"

void grCity1_Init(HSD_GObj* gobj);
void grCity1_CreateYaku(HSD_GObj* gobj);

GrStageFuncs grCity1_StageFuncs = { grCity1_Init, grCity1_CreateYaku, NULL };
s32 var_grCity1FogIndices[4] = { 0, 10, 11, 12 };

void grCity1_Init(HSD_GObj* gobj) {
    GrGlobal* u = gobj->user_data;
    GrSkyIndiviParam* d = (GrSkyIndiviParam*)u->data->indiviParam;
    s32 kind;
    if (d != NULL && d->loopAnimAll != NULL) {
        granim_StartLoopAnims(u, d->loopAnimAll);
    }
    kind = stGetCurrentStageKind();
    d = (GrSkyIndiviParam*)u->data->indiviParam;
    switch (kind) {
    case 9:
        grHidePart(u, d->death4_part);
        grHidePart(u, d->death5_part);
        grfog_SetDefaultIdx(u, var_grCity1FogIndices[grRollWeightedIndex(((GrSkyIndiviParam*)u->data->indiviParam)->fog_weights, 4)]);
        break;
    case 0x16:
        grHidePart(u, d->death5_part);
        grfog_SetDefaultIdx(u, 0xF);
        break;
    case 0x17:
        grHidePart(u, d->death4_part);
        grfog_SetDefaultIdx(u, 0x10);
        break;
    case 0x34:
        grHidePart(u, d->death4_part);
        grHidePart(u, d->death5_part);
        grfog_SetDefaultIdx(u, 0);
        break;
    default:
        __assert("grcity1.c", 0x6A, "0");
        break;
    }
    grApplyFogEntry(u);
}

void grCity1_CreateYaku(HSD_GObj* gobj) {
    grYakuCatchZone_Create(gobj, 0);
    fn_grYakuReleaseZone_Create(gobj, 1);
    grYakuGondola_Create(gobj, 2);
    grYakuGondola_Create(gobj, 3);
    grYakuGondola_Create(gobj, 4);
    grYakuGondola_Create(gobj, 5);
    grYakuGondola_Create(gobj, 6);
    grYakuGondola_Create(gobj, 7);
    grYakuGondola_Create(gobj, 8);
    grYakuGondola_Create(gobj, 9);
    grYakuGondola_Create(gobj, 10);
    grYakuGondola_Create(gobj, 11);
    grYakuGondola_Create(gobj, 12);
    grYakuGondola_Create(gobj, 13);
    grYakuGondola_Create(gobj, 14);
    grYakuGondola_Create(gobj, 15);
    grYakuGondola_Create(gobj, 16);
    grYakuGondola_Create(gobj, 17);
    grYakuTimedMotion_Create(gobj, 18);
    grYakuTimedMotion_Create(gobj, 19);
    Lighthouse_Create(gobj, 20);
    grYakuWhispyWoods_Create(gobj, 21);
    grYakuBreakFloor_Create(gobj, 22);
    grYakuBreakFloor_Create(gobj, 23);
    fn_grYakuBreakHpCollDoorAlt_Create(gobj, 24);
    grYakuBreakHpCollDoor_Create(gobj, 25);
    grYakuBreakHpCollHouse_Create(gobj, 26);
    grYakuBreakCollCoral_Create(gobj, 27);
    grYakuBreakCollTree_Create(gobj, 28);
    grYakuBreakCollStone_Create(gobj, 29);
    grYakuBreakCoralStar_Create(gobj, 30);
}

/* gryakubreakhpcoll.h types the three vectors s32 (they go on to the effect request) */
typedef void (*GrBreakTargetFn)(HSD_GObj*, s32, Vec3*, Vec3*, Vec3*, s32);

static inline void notify(GrKindIdList* s, s32 j, Vec3* p, Vec3* dir) {
    s32 kind;
    HSD_GObj* g;
    s32 k;
    kind = s->kind;
    for (k = 0; k < 5; k++) {
        if (plGetPKind(k) != 4) {
            break;
        }
    }
    for (g = plinklow_gobjs[8]; g != NULL; g = g->prev) {
        if (kind == grYakuGetKind(g)) {
            switch (kind) {
            case 0x26:
                ((GrBreakTargetFn) gryakubreakhpcoll_BreakTargetByIndexWithCredit)(g, j, p, dir, dir, k);
                break;
            case 0x21:
            case 0x22:
            case 0x23:
                gryakubreakcoll_BreakTargetByIndex(g, j, dir, k);
                break;
            }
        }
    }
}

void grCity1_BreakNearbyTargets(Vec3* pos, f32 radius) {
    Vec3 p;
    GrKindIdTbl* grp;
    Vec3 dir;
    s32 i;
    GrKindIdList* s;
    s32 j;

    grp = grGlobalP->data->indiviParam->var_break_parts;
    if (grp != NULL) {
        for (i = 0; i < grp->num; i++) {
            s = &grp->lists[i];
            for (j = 0; j < s->num; j++) {
                grGetPartsTranslate(s->ids[j], &p);
                dir.x = p.x - pos->x;
                dir.y = p.y - pos->y;
                dir.z = p.z - pos->z;
                if (PSVECMag(&dir) <= radius) {
                    lbvector_NormalizeWithAxisFallback(&dir, &dir);
                    notify(s, j, &p, &dir);
                }
            }
        }
    }
}

s32 grcity1_GetYakuNum(s32 key) {
    void* p = grGlobalP->data->indiviParam->var_break_parts;
    if (p != NULL) {
        return gryakucommon_LookupKeyTbl(p, key);
    }
    return 0;
}

u8* grCity1_GetLiftBits(void) {
    return grBuildBitCounter(grGlobalP, grGlobalP->data->indiviParam->bitCounterIdAll, 0);
}

u8* grCity1_GetPlainsHoleBits(void) {
    return grBuildBitCounter(grGlobalP, grGlobalP->data->indiviParam->bitCounterIdAll, 1);
}

u8* grCity1_GetDoyoLiftBits(void) {
    return grBuildBitCounter(grGlobalP, grGlobalP->data->indiviParam->bitCounterIdAll, 2);
}

u8* grCity1_GetKanseiLiftBits(void) {
    return grBuildBitCounter(grGlobalP, grGlobalP->data->indiviParam->bitCounterIdAll, 3);
}

u8* grCity1_GetCraterRailBits(void) {
    return grBuildRailBitCounter(grGlobalP, grGlobalP->data->indiviParam->bitCounterIdAll, 4);
}

u8* grCity1_GetStationFireRailBits(void) {
    return grBuildRailBitCounter(grGlobalP, grGlobalP->data->indiviParam->bitCounterIdAll, 5);
}

static inline s32 contains(GrIdList* l, s32 id) {
    s32 i;
    for (i = 0; i < l->num; i++) {
        if (id == l->ids[i]) {
            return 1;
        }
    }
    return 0;
}

#define GrBitCounterIdParamCity1_RapidRiverRail 6
s32 grCity1_IsRapidRiverRail(s32 id) {
    GrData8* indiviParam = grGlobalP->data->indiviParam;
    if (indiviParam->bitCounterIdAll->idParamNum <= GrBitCounterIdParamCity1_RapidRiverRail) {
        __assert("grcity1.c", 0x1C3, "indiviParam->bitCounterIdAll->idParamNum > GrBitCounterIdParamCity1_RapidRiverRail");
    }
    return contains(&indiviParam->bitCounterIdAll->lists[6], id);
}

void grSetupCityEventData(GrData* gp) {
    GrEventDataAllCity1* a;
    GrData40* yaku;
    grLoadCityEventArchive(&a);
    gp->event = a->event;
    yaku = gp->yaku;
    yaku->yaku_data[31] = a->yaku->yaku_data[0];
    yaku->yaku_data[32] = a->yaku->yaku_data[1];
    yaku->yaku_static_data = a->yaku->yaku_static_data;
    yaku->yaku_static_data_num = a->yaku->yaku_static_data_num;
}
