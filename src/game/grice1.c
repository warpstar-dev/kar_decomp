#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grswitch.h"
#include "game/gryakuanimfloor.h"
#include "game/gryakubreakfloor.h"
#include "game/gryakubreakicicle.h"
#include "game/gryakulasergate.h"
#include "game/gryakulighttunnel.h"
#include "game/gryakupushoutwall.h"
#include "game/gryakupillar.h"
#include "game/gryakucatchzone.h"

#define GrIce1_FgmCounterNum 10

void grIce1_Init(HSD_GObj* gobj);
void grIce1_CreateYaku(HSD_GObj* gobj);
void grIce1_Update(HSD_GObj* gobj);
void grIce1_TriggerPushOutWallCtrl(HSD_GObj* gobj, s32 idx);
void grIce1_TriggerLightTunnel(HSD_GObj* gobj, s32 idx);
void grIce1_TriggerLaserGateCtrl(HSD_GObj* gobj, s32 idx);

GrStageFuncs grIce1_StageFuncs = { grIce1_Init, grIce1_CreateYaku, grIce1_Update };
GrSwitchFunc grIce1_SwitchFuncs[3] = { grIce1_TriggerPushOutWallCtrl, grIce1_TriggerLightTunnel, grIce1_TriggerLaserGateCtrl };

void grIce1_Init(HSD_GObj* gobj) {
    GrGlobal* u;
    GrIce1IndiviParam* indiviParam;
    s32 i;
    u = gobj->user_data;
    indiviParam = (GrIce1IndiviParam*)u->data->indiviParam;
    grSetSwitchZoneFuncs(u, grIce1_SwitchFuncs, 3);
    if (indiviParam->indiviFgmAll->indiviFgmNum > GrIce1_FgmCounterNum) {
        __assert("grice1.c", 0x3C, "indiviParam->indiviFgmAll->indiviFgmNum <= GrIce1_FgmCounterNum");
    }
    for (i = 0; i < indiviParam->indiviFgmAll->indiviFgmNum; i++) {
        u->indivi_fgm_frame[i] = indiviParam->indiviFgmAll->params[i].first_wait;
    }
}

void grIce1_CreateYaku(HSD_GObj* gobj) {
    grYakuPushOutWall_Create(gobj, 0);
    grYakuPushOutWall_Create(gobj, 1);
    grYakuPushOutWall_Create(gobj, 2);
    grYakuPushOutWall_Create(gobj, 3);
    grYakuPushOutWall_Create(gobj, 4);
    grYakuPushOutWall_Create(gobj, 5);
    grYakuPushOutWallCtrl_Create(gobj, 6);
    grYakuContactZone_Create(gobj, 7);
    grYakuContactZone_Create(gobj, 8);
    grYakuContactZone_Create(gobj, 9);
    grYakuContactZone_Create(gobj, 10);
    grYakuContactZone_Create(gobj, 11);
    grYakuContactZone_Create(gobj, 12);
    grYakuContactZone_Create(gobj, 13);
    grYakuContactZone_Create(gobj, 14);
    grYakuContactZone_Create(gobj, 15);
    grYakuContactZone_Create(gobj, 16);
    grYakuAnimFloor_Create(gobj, 17);
    grYakuAnimFloor_Create(gobj, 18);
    grYakuAnimFloor_Create(gobj, 19);
    grYakuLaserGate_Create(gobj, 20);
    grYakuLaserGate_Create(gobj, 21);
    grYakuLaserGate_Create(gobj, 22);
    grYakuLaserGate_Create(gobj, 23);
    grYakuLaserGateCtrl_Create(gobj, 24);
    grYakuBreakFloor_Create(gobj, 25);
    grYakuBreakFloor_Create(gobj, 26);
    grYakuBreakFloor_Create(gobj, 27);
    grYakuBreakFloor_Create(gobj, 28);
    grYakuBreakFloor_Create(gobj, 29);
    grYakuBreakFloor_Create(gobj, 30);
    grYakuBreakIcicle_Create(gobj, 31);
    grYakuBreakIcicle_Create(gobj, 32);
    grYakuBreakIcicle_Create(gobj, 33);
    grYakuBreakIcicle_Create(gobj, 34);
    grYakuBreakIcicle_Create(gobj, 35);
    grYakuBreakIcicle_Create(gobj, 36);
    fn_grYakuIcePillar_Create(gobj, 37);
    fn_grYakuIcePillar_Create(gobj, 38);
    fn_grYakuIcePillar_Create(gobj, 39);
    fn_grYakuIcePillar_Create(gobj, 40);
    grYakuLightTunnel_Create(gobj, 41);
}

void grIce1_Update(HSD_GObj* gobj) {
    GrGlobal* u = gobj->user_data;
    GrIce1IndiviParam* d = (GrIce1IndiviParam*)u->data->indiviParam;
    graudio_ConfigureIndividualFgmEmitters(u, d->indiviFgmAll);
    graudio_UpdateIndividualFgmTimers(u, d->indiviFgmAll, u->indivi_fgm_frame, 10);
}

void grIce1_TriggerPushOutWallCtrl(HSD_GObj* gobj, s32 idx) {
    struct HSD_GObj* p = grGlobalP->switchAll.zone[idx].gobj;
    if (p != NULL) {
        grYakuPushOutWallCtrl_Trigger(p);
    }
}

void grIce1_TriggerLightTunnel(HSD_GObj* gobj, s32 idx) {
    struct HSD_GObj* p = grGlobalP->switchAll.zone[idx].gobj;
    if (p != NULL) {
        grYakuLightTunnel_Trigger(p);
    }
}

void grIce1_TriggerLaserGateCtrl(HSD_GObj* gobj, s32 idx) {
    struct HSD_GObj* p = grGlobalP->switchAll.zone[idx].gobj;
    if (p != NULL) {
        grYakuLaserGateCtrl_Trigger(p);
    }
}
