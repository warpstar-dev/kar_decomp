#include "types.h"
#include "game/mpcoll.h"
#include "sysdolphin/baselib/debug.h"
#include "game/efrequest.h"
#include "game/plclearcheckerlib.h"
#include "game/rider.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/vcwork.h"
#include "game/vcdata.h"
#include "game/lbvector.h"
#include "game/grlib.h"
#include "game/machine.h"
#include "game/vcdevice.h"

static inline VcParam* vcGetParam(VcWork* vp) { return &vp->param; }

s32 vcUpdateZoneContacts(VcWork* vp) {
    Vec3 n;
    Vec3 v;
    s32 code;
    f32 out;
    f32 k;
    f32 damage;
    s32 r;
    s32 id;
    s32 t;
    s32 kind;
    f32 res;

    vp->no_takeoff = 0;
    vp->jump_cam_zone = 0;
    vp->b02 = 0;
    vp->b01 = 0;
    vp->cannon_cam_zone = 0;
    vp->gondola_exit = 0;
    if (!vp->wait_stop && !vp->no_zones) {
    if (vcCheckSuperJump(vp) != 0) {
        return 1;
    }
    r = mpGetContactZone(vp->env_sphere);
    if (grIsInvalidZone(r) == 0) {
        fn_mpTouchContactZone(vp->env_sphere, r);
    }
    vcUpdateFloorSwitchZone(vp);
    vcUpdateSwitchZone(vp);
    if (grIsInvalidZone(fn_80247284(vp->env_sphere)) == 0) {
        vp->b02 = 1;
    }
    if (grIsInvalidZone(fn_80247678(vp->env_sphere)) == 0) {
        vp->b01 = 1;
    }
    if (vp->ground_contact) {
        r = vp->cur_ground_tri;
    } else {
        r = vp->probe_tri;
    }
    if (r != -1) {
        grTriggerAnimFloor(r);
    }
    k = 0.0f;
    if (vp->ground_contact) {
        r = vp->cur_ground_tri;
        k = stc_vcCommonParam->var_ground_reach_extra;
    } else {
        r = vp->probe_tri;
    }
    if (r != -1 && grIsSwingFloorFace(r) != 0) {
        lbvector_NormalizeWithAxisFallback(&vp->gravity_dir, (Vec3*)&n);
        n.y = n.y * (vp->gravity * vp->param.weight + k);
        mpPushSwingFloor(r, &vp->pos, &n);
    }
    r = mpGetCopyWheelZone(vp->env_sphere);
    if (grIsInvalidZone(r) == 0) {
        if (r != vp->copy_wheel_zone) {
            vp->copy_wheel_zone = r;
            if (vp->rider_gobj != NULL) {
                Rider_GiveRandomAbility(vp->rider_gobj);
            }
            plIncrementCopyWheelZoneNum(vcGetRiderPly(vp));
        }
    } else {
        vp->copy_wheel_zone = -1;
    }
    if (grIsInvalidZone(mpGetNoTakeoffZone(vp->env_sphere)) == 0) {
        vp->no_takeoff = 1;
    }
    r = mpGetDownforceZone(vp->env_sphere);
    if (grIsInvalidZone(r) == 0) {
        k = fn_grGetDownforce(r, &v, &code);
        vp->vel.x = v.x * k + vp->vel.x;
        vp->vel.y = v.y * k + vp->vel.y;
        vp->vel.z = v.z * k + vp->vel.z;
        switch (code) {
        case EfKind_P_2_WaterFall:
        case EfKind_P_2_SandFall:
            efRequest(vp->gobj, code, vp->ef_group[0], 0xCA,
                        vp->joints[stc_vcDataKind[vp->kind]->param->center_joint].jobj);
            break;
        }
        fn_mpHandleDownforceZoneAudio(vp->env_sphere, r);
        vp->no_takeoff = 1;
        if (r != vp->downforce_zone) {
            vp->downforce_zone = r;
            plIncrementDownforceZoneNum(vcGetRiderPly(vp));
        }
    } else {
        vp->downforce_zone = -1;
    }
    r = mpGetFgmZone(vp->env_sphere);
    if (grIsInvalidZone(r) == 0) {
        mpPlayZoneFgm(vp->env_sphere, r);
    }
    id = mpGetHealZone(vp->env_sphere);
    if (grIsInvalidZone(id) == 0) {
        r = vcGetRiderPly(vp);
        if (r != 5) {
            damage = vp->param.hp_max - vp->hp - vp->heal_pending;
            if (!(damage <= vcGetParam(vp)->hp_max)) {
                __assert("vcdevice.c", 0x10F, "damage <= vcGetParam(vp)->hp_max");
            }
            res = fn_grUpdateRecovery(id, r, damage);
            if (res) {
                vcStartHeal(vp, res, 1);
            }
        }
    }
    vcGetRiderPly(vp);
    if (grGetLighthouseHeal(&vp->pos, &out, vp->param.hp_max - vp->hp - vp->heal_pending) != 0 && out) {
        vcStartHeal(vp, out, 1);
    }
    if (grIsInvalidZone(mpGetCastleChamberZone(vp->env_sphere)) == 0 && (kind = vcGetRiderPly(vp)) != 5) {
        plSetCastleChamber(kind);
    }
    if (grIsInvalidZone(mpGetJumpCamZone(vp->env_sphere)) == 0) {
        vp->jump_cam_zone = 1;
    }
    if (!vp->riding_yaku) {
        if (grIsInvalidZone(mpGetCannonCamZone(vp->env_sphere)) == 0) {
            vp->cannon_cam_zone = 1;
        }
    }
    if (vp->in_gondola) {
        if (grIsInvalidZone(mpGetGondolaExitZone(vp->env_sphere)) == 0) {
            vp->gondola_exit = 1;
        }
    }
    if (!vp->riding_yaku) {
        t = mpGetCatchZone(vp->env_sphere);
        if (grIsInvalidZone(t) == 0) {
            vp->yaku_gobj = fn_grFindCatchYaku(t, vp->gobj);
        } else {
            vp->yaku_gobj = NULL;
        }
    }
    }
    return 0;
}
