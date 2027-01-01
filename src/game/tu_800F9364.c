#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryaku.h"
#include "game/grwork.h"
#include "game/grglobal.h"
#include "game/gryakuaudio.h"
#include "game/gryakueffect.h"
#include "game/gryakulib.h"
#include "game/grcoll.h"
#include "game/gryakufuncs.h"

void fn_grYakuDashZoneShort_Init(HSD_GObj*);

void fn_grYakuDashZoneShort_Phys(HSD_GObj* gobj);

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuDashZoneShort_StateTable[] = {
    { { NULL, fn_grYakuDashZoneShort_Phys, NULL, NULL } },
};

/* kinds 2 / 3: a dash zone along the machine's own direction, the short dash (GrCommon.dat dashZone row 1, 13 frames) */
GroundYakuFuncs var_grYakuDashZoneShort_Funcs = { var_grYakuDashZoneShort_StateTable, NULL, NULL, NULL, NULL };

HSD_GObj* fn_grYakuDashZoneShort_Create(HSD_GObj* gobj, s32 kind, s32 data_kind) {
    HSD_GObj* g = gryaku_CreateCommonYakuByKind(kind, data_kind);
    grYakuSetupFixed(g->user_data);
    fn_grYakuDashZoneShort_Init(g);
    return g;
}

HSD_GObj* fn_grYakuDashZoneShort_CreateMoving(HSD_GObj* gobj, s32 kind, s32 data_kind) {
    HSD_GObj* g = gryaku_CreateCommonYakuByKind(kind, data_kind);
    grYakuSetupMoving(g->user_data);
    fn_grYakuDashZoneShort_Init(g);
    return g;
}

void fn_grYakuDashZoneShort_Init(HSD_GObj* gobj) {
    GroundYaku* d = gobj->user_data;
    GroundYakuData* info = d->data;
    GroundYakuCommonParam* desc = info->param.common;
    d->lc.common.zone = grcoll_FindZone(&d->coll, d->partsAll.parts[desc->joint_index].jobj, NULL);
    d->lc.common.zone->voidPtr = d->gobj;
    if (desc->anchor_index != -1) {
        grSyncIndexedAnchorJobjMatrix(d, desc->anchor_index);
    }
    if (d->data->fgm_param != NULL) {
        gryakuaudio_UpdateScaledJointFgmEmitter(gobj, desc->joint_index);
    }
    Gr_StateChange(d, 0, 0, -1, 0, 0.0f, 1.0f, 0.0f);
}

void fn_grYakuDashZoneShort_Phys(HSD_GObj* gobj) {
    GroundYaku* d = gobj->user_data;
    GroundYakuCommonParam* desc = d->data->param.common;
    if (d->sync_anchor && desc->anchor_index != -1) {
        grSyncIndexedAnchorJobjMatrix(d, desc->anchor_index);
    }
    if (d->data->fgm_param != NULL) {
        gryakuaudio_UpdateScaledJointFgmEmitter(gobj, desc->joint_index);
    }
}
