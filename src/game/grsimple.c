#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/lbarealight.h"
#include "game/gryakurecoveryzone.h"

void grSimple_CreateYaku(HSD_GObj* gobj);

/* This stage's indiviParam is two segment area-light descs (no loopAnimAll head). */
static void grSimple_Init(HSD_GObj* gobj) {
    LbAreaLightDesc* d = (LbAreaLightDesc*)((GrGlobal*)gobj->user_data)->data->indiviParam;
    lbarealight_CreateLine(&d[0]);
    lbarealight_CreateLine(&d[1]);
}

GrStageFuncs grSimple_StageFuncs = { grSimple_Init, grSimple_CreateYaku, NULL };

void grSimple_CreateYaku(HSD_GObj* gobj) {
    grYakuRotJumpHill_Create(gobj, 0, 1);
}
