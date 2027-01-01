#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grswitch.h"
#include "game/gryakurecoveryzone.h"
#include "game/gryakuinvisibleball.h"
#include "game/gryakucatchzone.h"
#include "game/grglobal.h"
#include "game/gryakurisingcube.h"

void grCheck2_Init(HSD_GObj* gobj);
void grCheck2_CreateYaku(HSD_GObj* gobj);

GrStageFuncs grCheck2_StageFuncs = { grCheck2_Init, grCheck2_CreateYaku, NULL };
GrSwitchFunc grCheck2_SwitchFuncs[1] = { grCheck2_TriggerRisingCube };

void grCheck2_Init(HSD_GObj* gobj) {
    grSetSwitchZoneFuncs(gobj->user_data, grCheck2_SwitchFuncs, 1);
}

void grCheck2_CreateYaku(HSD_GObj* gobj) {
    grYakuRotJumpHill_Create(gobj, 0, 0);
    grYakuRotJumpHill_Create(gobj, 1, 0);
    grYakuRotJumpHill_Create(gobj, 2, 0);
    grYakuRotJumpHill_Create(gobj, 3, 0);
    grYakuRotJumpHill_Create(gobj, 4, 0);
    grYakuRotJumpHill_Create(gobj, 5, 0);
    grYakuRotJumpHill_Create(gobj, 6, 0);
    grYakuRotJumpHill_Create(gobj, 7, 0);
    grYakuRotJumpHill_Create(gobj, 8, 0);
    grYakuRotJumpHill_Create(gobj, 9, 0);
    grYakuRotJumpHill_Create(gobj, 10, 0);
    grYakuRotJumpHill_Create(gobj, 11, 0);
    grYakuRotJumpHill_Create(gobj, 12, 0);
    grYakuRotJumpHill_Create(gobj, 13, 0);
    grYakuRotJumpHill_Create(gobj, 14, 0);
    grYakuRotJumpHill_Create(gobj, 15, 0);
    grYakuRotJumpHill_Create(gobj, 16, 0);
    grYakuRotJumpHill_Create(gobj, 17, 0);
    grYakuRotJumpHillCtrl_Create(gobj, 18);
    grYakuBreakDoor_Create(gobj, 19);
    grYakuBreakDoor_Create(gobj, 20);
    grYakuRisingCube_Create(gobj, 21);
    grYakuContactZone_Create(gobj, 22);
    grYakuContactZone_Create(gobj, 23);
}

void grCheck2_TriggerRisingCube(HSD_GObj* gobj, s32 idx) {
    grYakuRisingCube_Trigger(grGlobalP->switchAll.zone[idx].gobj);
}
