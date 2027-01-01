#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"

static void grColosseum5_Init(HSD_GObj* gobj) {
}

static void grColosseum5_CreateYaku(HSD_GObj* gobj) {
}

GrStageFuncs grColosseum5_StageFuncs = { grColosseum5_Init, grColosseum5_CreateYaku, NULL };
