#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grswitch.h"
#include "game/gryakuinvisibleball.h"
#include "game/grglobal.h"
#include "game/gryakurisingcube.h"

void grZeroyon1_Init(HSD_GObj* gobj);
void grZeroyon1_CreateYaku(HSD_GObj* gobj);

GrStageFuncs grZeroyon1_StageFuncs = { grZeroyon1_Init, grZeroyon1_CreateYaku, NULL };
GrSwitchFunc grZeroyon1_SwitchFuncs[2] = { grZeroyon1_TriggerRisingCubeFirst, grZeroyon1_TriggerRisingCubeSecond };

void grZeroyon1_Init(HSD_GObj* gobj) {
    grSetSwitchZoneFuncs(gobj->user_data, grZeroyon1_SwitchFuncs, 2);
}

void grZeroyon1_CreateYaku(HSD_GObj* gobj) {
    grYakuRisingCube_Create(gobj, 0);
    grYakuRisingCube_Create(gobj, 1);
}

void grZeroyon1_TriggerRisingCubeFirst(HSD_GObj* gobj, s32 idx) {
    grYakuRisingCube_Trigger(grGlobalP->switchAll.zone[idx].gobj);
}

void grZeroyon1_TriggerRisingCubeSecond(HSD_GObj* gobj, s32 idx) {
    grYakuRisingCube_Trigger(grGlobalP->switchAll.zone[idx].gobj);
}
