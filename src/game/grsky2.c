#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/granim.h"
#include "game/gryakucatchzone.h"
#include "game/gryakugondola.h"
#include "game/gryakuanimfloor.h"

void grSky2_Init(HSD_GObj* gobj);
void grSky2_CreateYaku(HSD_GObj* gobj);

GrStageFuncs grSky2_StageFuncs = { grSky2_Init, grSky2_CreateYaku, NULL };

void grSky2_Init(HSD_GObj* gobj) {
    GrGlobal* u;
    GrData8* indiviParam;
    s32 ok;
    u = gobj->user_data;
    indiviParam = u->data->indiviParam;
    ok = 0;
    if (indiviParam != NULL && indiviParam->loopAnimAll != NULL) {
        ok = 1;
    }
    if (!ok) {
        __assert("grsky2.c", 0x28, "indiviParam && indiviParam->loopAnimAll");
    }
    granim_StartLoopAnims(u, indiviParam->loopAnimAll);
}

void grSky2_CreateYaku(HSD_GObj* gobj) {
    grYakuCatchZone_Create(gobj, 0);
    fn_grYakuReleaseZone_Create(gobj, 1);
    grYakuGondola_Create(gobj, 2);
    grYakuGondola_Create(gobj, 3);
    grYakuGondola_Create(gobj, 4);
    grYakuGondola_Create(gobj, 5);
    grYakuGondola_Create(gobj, 6);
    grYakuGondola_Create(gobj, 7);
    grYakuGondola_Create(gobj, 8);
    grYakuGondola_Create(gobj, 9);
    grYakuGondolaCtrl_Create(gobj, 10);
    grYakuSwingFloor_Create(gobj, 11);
}
