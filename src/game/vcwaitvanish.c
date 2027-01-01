#include "types.h"
#include "game/vccommonstate.h"
#include "game/sfxid.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/efrequest.h"
#include "game/vcstate.h"
#include "game/vcdata.h"
#include "game/machine.h"
#include "game/efdata.h"
#include "game/vcwork.h"

void vcWaitVanish_Enter(VcWork* p) {
    Machine_ActionStateChange(p, 3, -1, 0x20, 0.0f, 1.0f);
    vcSetAirborne(p);
    vcWait_DisableFeatures(p);
    vcDisableColl(p);
    p->no_trail |= 1;
    p->vanishing = 1;
    p->mv.shared3.timer = stc_vcCommonParam->vanish_frames;
    p->mv.shared3.effect = 0;
    p->vel.x = p->vel.z = 0.0f;
    p->vel.y = stc_vcCommonParam->vanish_vel;
    vcPlaySFX(p, SFX_vehicle_nora_takeoff, 1.0f);
}

void vcWaitVanish_Anim(VcWork* p) {
    if (p->mv.shared3.timer) {
        p->mv.shared3.timer = p->mv.shared3.timer - 1.0f;
    }
    if (p->mv.shared3.timer <= 0.0f) {
        if (efIsEffectKeyActive(p->mv.shared3.effect) == 0) {
            HSD_GObjFree(p->gobj);
        } else {
            p->model_hidden = 1;
        }
    } else {
        p->mv.shared3.effect = efRequest(p->gobj, EfKind_P_2_RocketSmoke, p->ef_group[0], 0xCA, p->joints[0].jobj);
    }
}

void vcWaitVanish_Input(struct VcWork* p)
{
}

void vcWaitVanish_Phys(VcWork* p) {
    vcUprightKeepHeading(p);
    p->accel.x = p->accel.z = 0.0f;
    p->accel.y = stc_vcCommonParam->vanish_accel;
    if (p->vel.y > stc_vcCommonParam->vanish_vel_max) {
        p->vel.y = stc_vcCommonParam->vanish_vel_max;
    }
}

void vcWaitVanish_Coll(struct VcWork* p)
{
}
