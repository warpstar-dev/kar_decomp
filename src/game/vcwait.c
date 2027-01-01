#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcdata.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"

void vcCallWaitEnter(VcWork* o) {
    VcWorkFn f = vcKindDescTable[o->kind]->wait_enter;
    if (f != NULL) {
        f(o);
    }
}

void vcEnterWait(VcWork* o) {
    VcWorkFn f;
    if (o->adhered) {
        return;
    }
    vcClearTempEffects(o);
    vcUpdateParam(o);
    vcEndCandy(o);
    f = vcKindDescTable[o->kind]->wait_enter;
    if (f != NULL) {
        f(o);
    }
}

void vcWaitRun_Phys(VcWork* p) {
    vcApplyBrake(p, stc_vcCommonParam->wait_run_brake);
}

void vcWait_DisableFeatures(VcWork* p) {
    p->no_trail |= 1;
    p->no_body_attack |= 1;
    p->no_zones = 1;
    p->no_rail_attach = 1;
    p->engine_off = 1;
    vcResetCharge(p);
    p->mv.wait.stop_armed = 0;
}

s32 vcWaitStop_CanEnter(VcWork* p) {
    if (p->mv.wait.stop_armed != 0 && p->ground_or_air == 0 && !p->damaged &&
        PSVECMag((Vec3*)&p->pos_delta.x) < (0.0405f)) {
        return 1;
    }
    p->mv.wait.stop_armed = 1;
    return 0;
}

void vcWaitStop_Enter(VcWork* p) {
    vcClearAllVel(p);
    vcSetGrounded(p);
    vcWait_DisableFeatures(p);
    p->wait_stop = 1;
    vcClearBumpOffset(p);
    vcClearSkidOffset(p);
}

s32 vcHasMoved(VcWork* p) {
    Vec3 v;
    if (p->damaged) {
        return 1;
    }
    v.x = p->pos.x - p->prev_pos.x;
    v.y = p->pos.y - p->prev_pos.y;
    v.z = p->pos.z - p->prev_pos.z;
    if (PSVECMag(&v)) {
        return 1;
    }
    return 0;
}

void vcWaitRun_Enter(VcWork* p) {
    vcSetGrounded(p);
    vcWait_DisableFeatures(p);
}

void vcWait_EnterAir(VcWork* p) {
    vcSetAirborne(p);
    vcWait_DisableFeatures(p);
}

s32 vcWaitVanish_CheckEnter(VcWork* p) {
    if (!p->damaged && !p->knocked_away && vcTickSlotTimer(p) == 0) {
        vcWaitVanish_Enter(p);
        return 1;
    }
    return 0;
}

s32 vcHasGroundContact(VcWork* p) {
    return p->ground_contact != 0;
}
