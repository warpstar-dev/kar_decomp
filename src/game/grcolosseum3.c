#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/efrequest.h"
#include "game/grglobal.h"
#include "game/grparts.h"

void grColosseum3_Init(HSD_GObj* gobj);

GrStageFuncs grColosseum3_StageFuncs = { grColosseum3_Init, NULL, NULL };

void grColosseum3_Init(HSD_GObj* gobj) {
    GrGlobal* u = gobj->user_data;
    efRequest(gobj, EfKind_P_hinoko02, 4, 0xCF, u->partsAll.parts[((GrColosseum3IndiviParam*)u->data->indiviParam)->parts_idx].jobj);
}
