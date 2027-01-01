#include "types.h"
#include "sysdolphin/baselib/memory.h"
#include "game/gmglobal.h"
#include "game/machine.h"
#include "game/vcwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "game/plwork.h"
#include "game/vcdata.h"
#include "game/hitcoll.h"

struct HSD_GObj** vcFormationMachines;

void vcFormationInit(void) {
    if (gmGetVehicleReq() != 0) {
        vcFormationMachines = HSD_Alloc(0x14);
        vcFormationMachines[0] = 0;
        vcFormationMachines[1] = 0;
        vcFormationMachines[2] = 0;
        vcFormationMachines[3] = 0;
        vcFormationMachines[4] = 0;
    } else {
        vcFormationMachines = NULL;
    }
}

s32 vcFormationCreateMachine(s32 kind, Vec3* a, Vec3* b, Vec3* c) {
    VcDesc d;
    HSD_GObj* g;
    vcSplitKind(kind, &d.is_bike, &d.machine_kind);
    d.pos = *a;
    d.forward = *b;
    d.up = *c;
    d.replaced = 0;
    d.is_demo = 0;
    d.snap_to_ground = 0;
    d.model_scale = 1.0f;
    d.hp = 0.0f;
    d.hp_max = 0.0f;
    d.timed_vanish = 1;
    d.stats.a[0] = 0.0f;
    d.stats.a[1] = 0.0f;
    d.stats.a[2] = 0.0f;
    d.stats.a[3] = 0.0f;
    d.stats.a[4] = 0.0f;
    d.stats.a[5] = 0.0f;
    d.stats.a[6] = 0.0f;
    d.stats.a[7] = 0.0f;
    d.stats.a[8] = 0.0f;
    d.matanim_frame = 0;
    g = Machine_Create(&d);
    vcFormationNum++;
    vcJoinFormation(((HSD_GObj*)g)->user_data);
    return 1;
}

void vcJoinFormation(VcWork* p) {
    s32 i;
    if (vcFormationMachines != NULL) {
        for (i = 0; i < 5; i++) {
            if (vcFormationMachines[i] == NULL) {
                break;
            }
        }
        p->formation_slot = i;
        p->model_scale = stc_vcCommonParam->slot_model_scale;
        vcFormationMachines[p->formation_slot] = p->gobj;
        p->in_formation = 1;
        vcBlueImpulseWait_Enter(p);
    }
}

void vcLeaveFormation(VcWork* p) {
    if (p->formation_slot != 5) {
        p->model_scale = p->model_scale_default;
        vcFormationMachines[p->formation_slot] = NULL;
        p->formation_slot = 5;
        p->in_formation = 0;
        p->formation_slot = 5;
        HurtData_EndIntangibility(p->coll);
        vcFormationNum--;
    }
}

void vcLeaveFormationToWait(VcWork* p) {
    if (p->formation_slot != 5) {
        vcLeaveFormation(p);
        vcAllocSlot(p, p->gen_area, p->gen_index);
        vcEnterWait(p);
    }
}

struct HSD_GObj* vcGetFormationMachine(s32 i) {
    if (vcFormationMachines != NULL) {
        return vcFormationMachines[i];
    }
    return NULL;
}

s32 vcFormationIsByeSfxPlayed(void) {
    s32 r = 0;
    s32 i;
    if (vcFormationMachines != NULL) {
        for (i = 0; i < 5; i++) {
            if (vcFormationMachines[i] != NULL && MachineGObj_IsByeSfxPlayed(vcFormationMachines[i]) != 0) {
                r = 1;
            }
        }
    } else {
        r = 1;
    }
    return r;
}
