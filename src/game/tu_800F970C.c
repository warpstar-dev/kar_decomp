#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryaku.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/grglobal.h"
#include "game/gryakuaudio.h"
#include "game/gryakueffect.h"
#include "game/gryakulib.h"
#include "game/gryakufuncs.h"

extern void fn_grYakuDashZoneDirShort_Init(HSD_GObj*);

void fn_grYakuDashZoneDirShort_Phys(HSD_GObj* gobj);

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuDashZoneDirShort_StateTable[] = {
    { { NULL, fn_grYakuDashZoneDirShort_Phys, NULL, NULL } },
};

/* kinds 6 / 7: a dash zone along its own axis (zone kind 1), the short dash (GrCommon.dat dashZone row 1) */
GroundYakuFuncs var_grYakuDashZoneDirShort_Funcs = { var_grYakuDashZoneDirShort_StateTable, NULL, NULL, NULL, NULL };

HSD_GObj* fn_grYakuDashZoneDirShort_Create(HSD_GObj* ground, s32 kind, s32 data_kind) {
    HSD_GObj* gobj = gryaku_CreateCommonYakuByKind(kind, data_kind);
    grYakuSetupFixed(gobj->user_data);
    fn_grYakuDashZoneDirShort_Init(gobj);
    return gobj;
}

HSD_GObj* fn_grYakuDashZoneDirShort_CreateMoving(HSD_GObj* ground, s32 kind, s32 data_kind) {
    HSD_GObj* gobj = gryaku_CreateCommonYakuByKind(kind, data_kind);
    grYakuSetupMoving(gobj->user_data);
    fn_grYakuDashZoneDirShort_Init(gobj);
    return gobj;
}

void fn_grYakuDashZoneDirShort_Init(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuCommonParam* d = u->data->param.common;
    u->lc.common.zone = grcoll_FindZone(&u->coll, u->partsAll.parts[d->joint_index].jobj, 0);
    u->lc.common.zone->voidPtr = u->gobj;
    if (d->anchor_index != -1) {
        grSyncIndexedAnchorJobjMatrix(u, d->anchor_index);
    }
    if (u->data->fgm_param != NULL) {
        gryakuaudio_UpdateScaledJointFgmEmitter(gobj, d->joint_index);
    }
    Gr_StateChange(u, 0, 0, -1, 0, 0.0f, 1.0f, 0.0f);
}

void fn_grYakuDashZoneDirShort_Phys(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuCommonParam* d = u->data->param.common;
    if (u->sync_anchor && d->anchor_index != -1) {
        grSyncIndexedAnchorJobjMatrix(u, d->anchor_index);
    }
    if (u->data->fgm_param != NULL) {
        gryakuaudio_UpdateScaledJointFgmEmitter(gobj, d->joint_index);
    }
}
