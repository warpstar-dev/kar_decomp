#include "game/grwork.h"
#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryaku.h"
#include "game/gryakulib.h"
#include "game/gryakufuncs.h"

extern void fn_grYakuCopyWheelZone_Enter(HSD_GObj*);

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuCopyWheelZone_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
};

/* kinds 12 / 13: the copy wheel zone (zone kind 15), the question mark panel */
GroundYakuFuncs var_grYakuCopyWheelZone_Funcs = { var_grYakuCopyWheelZone_StateTable, NULL, NULL, NULL, NULL };

HSD_GObj* fn_grYakuCopyWheelZone_Create(HSD_GObj* ground, s32 kind, s32 data_kind) {
    HSD_GObj* gobj = gryaku_CreateCommonYakuByKind(kind, data_kind);
    grYakuSetupFixed(gobj->user_data);
    fn_grYakuCopyWheelZone_Enter(gobj);
    return gobj;
}

HSD_GObj* fn_grYakuCopyWheelZone_CreateMoving(HSD_GObj* ground, s32 kind, s32 data_kind) {
    HSD_GObj* gobj = gryaku_CreateCommonYakuByKind(kind, data_kind);
    grYakuSetupMoving(gobj->user_data);
    fn_grYakuCopyWheelZone_Enter(gobj);
    return gobj;
}

void fn_grYakuCopyWheelZone_Enter(HSD_GObj* gobj) {
    Gr_StateChange(gobj->user_data, 0, 0, -1, 0, 0.0f, 1.0f, 0.0f);
}
