#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"

static void grDummy_Init(HSD_GObj* gobj) {
}

GrStageFuncs grDummy_StageFuncs = { grDummy_Init, NULL, NULL };
