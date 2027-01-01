#include "types.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakucatchzone.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuReleaseZone_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
};

/* kind 18: the zone (zone kind 19) in which a gondola lets its rider go */
GroundYakuFuncs var_grYakuReleaseZone_Funcs = { var_grYakuReleaseZone_StateTable, NULL, NULL, NULL, NULL };

void fn_grYakuReleaseZone_Create(struct HSD_GObj* ground, s32 data_kind) {
    fn_grYakuReleaseZone_Init(grYakuCreate(0x12, data_kind), ground);
}

void fn_grYakuReleaseZone_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    GroundYakuCommonParam* d = u->data->param.common;
    u->lc.common.zone = grcoll_FindZone(&grGlobalP->coll, o->partsAll.parts[d->joint_index].jobj, 0);
    u->lc.common.zone->voidPtr = u->gobj;
    fn_grYakuReleaseZone_Enter(gobj);
}

void fn_grYakuReleaseZone_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 0, -1, u->data->param.common->joint_index, 0, 0.0f, 0.0f, 0.0f);
}
