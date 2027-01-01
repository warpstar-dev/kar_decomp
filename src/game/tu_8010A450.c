#include "game/grwork.h"
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/gryaku.h"
#include "game/gryakulib.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuAirGliderMarker_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
};

/* kind 64 */
GroundYakuFuncs var_grYakuAirGliderMarker_Funcs = { var_grYakuAirGliderMarker_StateTable, NULL, NULL, NULL, NULL };

void fn_grYakuAirGliderMarker_Create(s32 arg0, s32 data_kind, Vec3* pos)
{
    HSD_GObj* gobj = grYakuCreate(0x40, data_kind);
    GroundYaku* data = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    grYakuForceVisible(data);
    HSD_JObjSetTranslate(jobj, pos);
    Gr_StateChange(data, 0, 0, -1, 0, 0.0f, 1.0f, 0.0f);
}
