#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/gryakucatchzone.h"

void grPlants1_CreateYaku(HSD_GObj* gobj);

static void grPlants1_Init(HSD_GObj* gobj) {
}

GrStageFuncs grPlants1_StageFuncs = { grPlants1_Init, grPlants1_CreateYaku, NULL };

void grPlants1_CreateYaku(HSD_GObj* gobj) {
    grYakuContactZone_Create(gobj, 0);
    grYakuContactZone_Create(gobj, 1);
    grYakuContactZone_Create(gobj, 2);
}
