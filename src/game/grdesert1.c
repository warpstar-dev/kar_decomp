#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/granim.h"
#include "game/grswitch.h"
#include "game/gryakubreakcoral.h"
#include "game/gryakuinvisibleball.h"
#include "game/gryakupillar.h"
#include "game/gryakudownforcezone.h"
#include "game/gryakucatchzone.h"
#include "game/gryakucommon.h"
#include "game/gryakuwhispywoods.h"
#include "game/grdesert1.h"

void grDesert1_Init(HSD_GObj* gobj);
void grDesert1_CreateYaku(HSD_GObj* gobj);

GrStageFuncs grDesert1_StageFuncs = { grDesert1_Init, grDesert1_CreateYaku, NULL };
GrSwitchFunc grDesert1_SwitchFuncs[2] = { grDesert1_TriggerInvisibleBall, grDesert1_TriggerPillarCtrl };

void grDesert1_Init(HSD_GObj* gobj) {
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
        __assert("grdesert1.c", 0x31, "indiviParam && indiviParam->loopAnimAll");
    }
    granim_StartLoopAnims(u, indiviParam->loopAnimAll);
    grSetSwitchZoneFuncs(u, grDesert1_SwitchFuncs, 2);
}

void grDesert1_CreateYaku(HSD_GObj* gobj) {
    grYakuDownForceZone_Create(gobj, 0);
    grYakuDownForceZone_Create(gobj, 1);
    grYakuDownForceZone_Create(gobj, 2);
    grYakuDownForceZone_Create(gobj, 3);
    grYakuDownForceZone_Create(gobj, 4);
    grYakuDownForceZone_Create(gobj, 5);
    grYakuDownForceZone_Create(gobj, 6);
    grYakuContactZone_Create(gobj, 7);
    grYakuInvisibleBall_Create(gobj, 8);
    grYakuPillar_Create(gobj, 9);
    grYakuPillar_Create(gobj, 10);
    grYakuPillar_Create(gobj, 11);
    grYakuPillar_Create(gobj, 12);
    grYakuPillar_Create(gobj, 13);
    grYakuPillar_Create(gobj, 14);
    grYakuPillar_Create(gobj, 15);
    grYakuPillarCtrl_Create(gobj, 16);
    grYakuBreakCoral_Create(gobj, 17);
    grYakuBreakCoral_Create(gobj, 18);
    grYakuBreakCoral_Create(gobj, 19);
    grYakuBreakCoral_Create(gobj, 20);
    grYakuBreakCoral_Create(gobj, 21);
    grYakuBreakCoral_Create(gobj, 22);
    grYakuBreakCoral_Create(gobj, 23);
    grYakuBreakCoral_Create(gobj, 24);
    grYakuBreakCoral_Create(gobj, 25);
    grYakuBreakCoral_Create(gobj, 26);
    grYakuBreakCoral_Create(gobj, 27);
    grYakuBreakCoral_Create(gobj, 28);
    grYakuBreakCoral_Create(gobj, 29);
}

void grDesert1_TriggerInvisibleBall(HSD_GObj* gobj, s32 idx) {
    grYakuInvisibleBall_Trigger(grGlobalP->switchAll.zone[idx].gobj, gobj);
}

void grDesert1_TriggerPillarCtrl(HSD_GObj* gobj, s32 idx) {
    grYakuPillarCtrl_Trigger(grGlobalP->switchAll.zone[idx].gobj, gobj);
}

s32 grdesert1_GetYakuNum(s32 key) {
    GrKeyTbl* p = grGlobalP->data->indiviParam->var_yakuNumTbl;
    if (p != NULL) {
        return gryakucommon_LookupKeyTbl(p, key);
    }
    return 0;
}
