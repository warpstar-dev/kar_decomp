#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grswitch.h"
#include "game/gryakugondola.h"
#include "game/gryakuinvisibleball.h"
#include "game/grglobal.h"

void grDedede1_Init(HSD_GObj* gobj);
void grDedede1_CreateYaku(HSD_GObj* gobj);

GrStageFuncs grDedede1_StageFuncs = { grDedede1_Init, grDedede1_CreateYaku, NULL };
GrSwitchFunc grDedede1_SwitchFuncs[1] = { grDedede1_TriggerRisingCubeCtrl };

void grDedede1_Init(HSD_GObj* gobj) {
    grSetSwitchZoneFuncs(gobj->user_data, grDedede1_SwitchFuncs, 1);
}

void grDedede1_CreateYaku(HSD_GObj* gobj) {
    grYakuRisingCube_Create(gobj, 0);
    grYakuRisingCube_Create(gobj, 1);
    grYakuRisingCubeCtrl_Create(gobj, 2);
}

void grDedede1_TriggerRisingCubeCtrl(HSD_GObj* gobj, s32 idx) {
    grYakuRisingCubeCtrl_Trigger(grGlobalP->switchAll.zone[idx].gobj);
}
