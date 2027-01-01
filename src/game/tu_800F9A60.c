#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryaku.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/grglobal.h"
#include "game/gryakuaudio.h"
#include "game/gryakulib.h"
#include "game/gryakufuncs.h"

extern void fn_grYakuSpinZoneRight_Init(HSD_GObj*);

void fn_grYakuSpinZoneRight_Phys(HSD_GObj* gobj);

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuSpinZoneRight_StateTable[] = {
    { { NULL, fn_grYakuSpinZoneRight_Phys, NULL, NULL } },
};

/* kinds 10 / 11: a spin zone (GrCZK_Spin) whose model turns to the right (-Y); its zone
 * has row 1 like the other spin zone (Yakumono.dat 0x1000000A), so both spin a machine the same way (grGetSpinZoneParam) */
GroundYakuFuncs var_grYakuSpinZoneRight_Funcs = { var_grYakuSpinZoneRight_StateTable, NULL, NULL, NULL, NULL };

HSD_GObj* fn_grYakuSpinZoneRight_Create(HSD_GObj* ground, s32 kind, s32 data_kind) {
    HSD_GObj* gobj = gryaku_CreateCommonYakuByKind(kind, data_kind);
    grYakuSetupFixed(gobj->user_data);
    fn_grYakuSpinZoneRight_Init(gobj);
    return gobj;
}

HSD_GObj* fn_grYakuSpinZoneRight_CreateMoving(HSD_GObj* ground, s32 kind, s32 data_kind) {
    HSD_GObj* gobj = gryaku_CreateCommonYakuByKind(kind, data_kind);
    grYakuSetupMoving(gobj->user_data);
    fn_grYakuSpinZoneRight_Init(gobj);
    return gobj;
}

void fn_grYakuSpinZoneRight_Init(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    GroundYakuCommonParam* d = u->data->param.common;
    u->lc.common.zone = grcoll_FindZoneByKind(&u->coll, u->partsAll.parts[d->joint_index].jobj, 10, 0);
    u->lc.common.zone->voidPtr = u->gobj;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_UpdateScaledJointFgmEmitter(gobj, d->joint_index);
    }
    Gr_StateChange(u, 0, 0, -1, 0, 0.0f, 1.0f, 0.0f);
}

void fn_grYakuSpinZoneRight_Phys(HSD_GObj* gobj) {
    GroundYakuData* data = ((GroundYaku*) gobj->user_data)->data;
    GroundYakuCommonParam* d = data->param.common;
    if (data->fgm_param != NULL) {
        gryakuaudio_UpdateScaledJointFgmEmitter(gobj, d->joint_index);
    }
}
