#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"

static void grTest_Init(HSD_GObj* gobj) {
}

GrStageFuncs grTest_StageFuncs = { grTest_Init, NULL, NULL };
