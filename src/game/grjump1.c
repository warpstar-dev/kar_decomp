#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"

static void grJump1_Init(HSD_GObj* gobj) {
}

GrStageFuncs grJump1_StageFuncs = { grJump1_Init, NULL, NULL };
