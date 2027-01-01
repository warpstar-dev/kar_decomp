#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grairflow.h"
#include "game/greventgenerator.h"
#include "game/grswitch.h"
#include "game/gryakubreakhpcoll.h"
#include "game/gryakuanimfloor.h"
#include "game/gryakubreakcoral.h"
#include "game/gryakubreakfan.h"
#include "game/gryakubreakfloor.h"
#include "game/gryakubreakhouse.h"
#include "game/gryakubreakicicle.h"
#include "game/gryakucannon.h"
#include "game/gryakucatchzone.h"
#include "game/gryakugondola.h"
#include "game/gryakulasergate.h"
#include "game/gryakurecoveryzone.h"
#include "game/gryakubreakcoll.h"
#include "game/gryakuinvisibleball.h"
#include "game/gryakudownforcezone.h"
#include "game/gryakurisingcube.h"

void grSimple2_CreateAirflow(HSD_GObj* gobj) {
    GrGlobal* u = gobj->user_data;
    Vec3 a = { 0.0f, 15.0f, 0.0f };
    Vec3 b = { 0.0f, 15.0f, 0.0f };

    if (u->airflow.n < 8) {
        u->airflow.objs[u->airflow.n] = grairflow_CreateExternalGobj(gobj);
        a.z = 420.0f;
        grairflow_SetExternalPoint(u->airflow.objs[u->airflow.n], &a);
        grairflow_SetPointStrengthRange(u->airflow.objs[u->airflow.n], 2.0f, 1.0f);
        grairflow_SetPointRadius(u->airflow.objs[u->airflow.n], 15.0f);
        u->airflow.n++;
    }
    if (u->airflow.n < 8) {
        u->airflow.objs[u->airflow.n] = grairflow_CreateExternalGobj(gobj);
        a.z = 390.0f;
        b.z = 330.0f;
        grairflow_SetExternalLineSpread(u->airflow.objs[u->airflow.n], &a, &b);
        grairflow_SetLineSpreadStrengthRange(u->airflow.objs[u->airflow.n], 2.0f, 1.0f);
        grairflow_SetLineSpreadRadius(u->airflow.objs[u->airflow.n], 15.0f);
        u->airflow.n++;
    }
    if (u->airflow.n < 8) {
        u->airflow.objs[u->airflow.n] = grairflow_CreateExternalGobj(gobj);
        a.z = 360.0f;
        b.z = 240.0f;
        grairflow_SetExternalLineParallel(u->airflow.objs[u->airflow.n], &a, &b);
        grairflow_SetLineParallelStrengthRange(u->airflow.objs[u->airflow.n], 2.0f, 1.0f);
        grairflow_SetLineParallelRadius(u->airflow.objs[u->airflow.n], 15.0f);
        u->airflow.n++;
    }
    if (u->airflow.n < 8) {
        u->airflow.objs[u->airflow.n] = grairflow_CreateExternalGobj(gobj);
        a.z = 280.0f;
        b.z = 200.0f;
        grairflow_SetExternalStarSlip(u->airflow.objs[u->airflow.n], &a, &b);
        grairflow_SetStarSlipStrengthRange(u->airflow.objs[u->airflow.n], 1.0f, 2.0f);
        grairflow_SetStarSlipRadius(u->airflow.objs[u->airflow.n], 15.0f);
        u->airflow.n++;
    }
}

void grSimple2_Init(HSD_GObj* gobj);
void grSimple2_CreateYaku(HSD_GObj* gobj);
void grSimple2_Update(HSD_GObj* gobj);
void grSimple2_TriggerRisingCubeFirst(HSD_GObj* gobj, s32 idx);
void grSimple2_TriggerRisingCubeSecond(HSD_GObj* gobj, s32 idx);
void fn_80110148(HSD_GObj* gobj, s32 idx);
void fn_8011014C(HSD_GObj* gobj, s32 idx);
void fn_80110150(HSD_GObj* gobj, s32 idx);
void grSimple2_TriggerLaserGateCtrl(HSD_GObj* gobj, s32 idx);

GrStageFuncs grSimple2_StageFuncs = { grSimple2_Init, grSimple2_CreateYaku, grSimple2_Update };
GrSwitchFunc grSimple2_SwitchFuncs[6] = { grSimple2_TriggerRisingCubeFirst, grSimple2_TriggerRisingCubeSecond, fn_80110148, fn_8011014C, fn_80110150, grSimple2_TriggerLaserGateCtrl };

void grSimple2_Init(HSD_GObj* gobj) {
    GrGlobal* u = gobj->user_data;
    u32 i;
    for (i = 0; i < 9; i++) {
        u->airflow_slot[i] = 0;
    }
    grSetSwitchZoneFuncs(u, grSimple2_SwitchFuncs, 6);
    grSimple2_CreateAirflow(gobj);
}

void grSimple2_CreateYaku(HSD_GObj* gobj) {
    grYakuDownForceZone_Create(gobj, 0);
    grYakuCatchZone_Create(gobj, 1);
    grYakuCatchZone_Create(gobj, 2);
    fn_grYakuReleaseZone_Create(gobj, 3);
    grYakuContactZone_Create(gobj, 4);
    grYakuContactZone_Create(gobj, 5);
    grYakuContactZone_Create(gobj, 6);
    grYakuContactZone_Create(gobj, 7);
    gryakurecoveryzone_CreateStageLinkedRecoveryzoneYaku(gobj, 8);
    grYakuRotJumpHill_Create(gobj, 9, 0);
    grYakuRotJumpHill_Create(gobj, 10, 0);
    grYakuRotJumpHill_Create(gobj, 11, 0);
    grYakuRotJumpHill_Create(gobj, 12, 0);
    grYakuRotJumpHill_Create(gobj, 13, 0);
    grYakuRotJumpHillCtrl_Create(gobj, 14);
    grYakuRisingCube_Create(gobj, 15);
    grYakuRisingCube_Create(gobj, 16);
    grYakuGondola_Create(gobj, 17);
    grYakuCannon_Create(gobj, 18);
    grYakuAnimFloor_Create(gobj, 19);
    grYakuAnimFloor_Create(gobj, 20);
    grYakuSwingFloor_Create(gobj, 21);
    grYakuTimedGate_Create(gobj, 22);
    grYakuLaserGate_Create(gobj, 23);
    grYakuLaserGateCtrl_Create(gobj, 24);
    grYakuBreakFloor_Create(gobj, 25);
    grYakuBreakIcicle_Create(gobj, 26);
    grYakuBreakHouse_Create(gobj, 27);
    grYakuBreakCoral_Create(gobj, 28);
    grYakuBreakFan_Create(gobj, 29);
    grYakuBreakFan_Create(gobj, 30);
    grYakuBreakFan_Create(gobj, 31);
    grYakuBreakCollCoral_Create(gobj, 32);
    grYakuBreakCollTree_Create(gobj, 33);
    grYakuBreakHpCollHouse_Create(gobj, 34);
}

void grSimple2_Update(HSD_GObj* gobj) {
}

void grSimple2_TriggerRisingCubeFirst(HSD_GObj* gobj, s32 idx) {
    grYakuRisingCube_Trigger(grGlobalP->switchAll.zone[idx].gobj);
}

void grSimple2_TriggerRisingCubeSecond(HSD_GObj* gobj, s32 idx) {
    grYakuRisingCube_Trigger(grGlobalP->switchAll.zone[idx].gobj);
}

void fn_80110148(HSD_GObj* gobj, s32 idx) {
}

void fn_8011014C(HSD_GObj* gobj, s32 idx) {
}

void fn_80110150(HSD_GObj* gobj, s32 idx) {
}

void grSimple2_TriggerLaserGateCtrl(HSD_GObj* gobj, s32 idx) {
    grYakuLaserGateCtrl_Trigger(grGlobalP->switchAll.zone[idx].gobj);
}
