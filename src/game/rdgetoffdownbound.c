#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/rdcommonstate.h"
#include "game/sfxid.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/lbvector.h"
#include "game/efrequest.h"
#include "game/rdstate.h"
#include "game/lbairride.h"
#include "game/gmglobal.h"

/* the bounce's hit effect and sound (Enter and Coll) */
static inline void spawnEffect(RdWork* p) {
    Vec3 pos;
    Vec3 off;

    off.x = off.y = off.z = 0.0f;
    if (Rider_CanWalk(p) != 0 && Rider_IsInWater(p) != 0) {
        JObj_GetWorldPosition(p->parts[5].jobj, &off, &pos);
        efRequest(p->gobj, EfKind_P_2_KibySplashAll, p->ef_group[0], 0x64, &pos);
        Rider_RequestWaterRippleEffect(p);
        Rider_PlaySFX(p, SFX_kirby_tyak_water, 1.0f);
    }
}

/* The landing slide: the velocity projected onto the ground and halved. A plain static, compiled ahead of
 * rdGetOffDownBound_Enter, so its 0.5f is pooled before Enter's 1.0f (as in the DOL); auto-inlined into Enter, the copy
 * stripped by mwld. */
static void halveGroundVelocity(RdWork* p) {
    Vec3 n;
    Vec3 v;
    f32 m;

    p->knockback_vel.y = 0.0f;
    v = p->vel;
    v.y = 0.0f;
    Rider_GetGroundNormal(p, &n);
    lbvector_ProjectOntoPlane(&n, &v, &p->vel);
    m = PSVECMag(&v);
    if (m) {
        f32 half = 0.5f;
        p->vel.x = v.x * half;
        p->vel.y = v.y * half;
        p->vel.z = v.z * half;
    }
}

void rdGetOffDownBound_Enter(RdWork* p) {
    p->cmd_vars[0] = 0;
    Rider_ActionStateChange(p, RDSTATE_GETOFFDOWNBOUND, -1, 4, 0.0f, 1.0f,
                               0.0f);
    Rider_SetNullCallbacks(p);
    Rider_ClearAccel(p);
    halveGroundVelocity(p);
    Rider_SetLanding(p);
    p->no_bump = 1;
    Rider_ClearMoveDirs(p);
    spawnEffect(p);
    p->unable_ability = 1;
}

void rdGetOffDownBound_Anim(RdWork* p) {
    rdGetOffDamage_UpdateTimer(p, 0);
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (!p->is_boss && gmIsDestructionDerby() != 0) {
            rdDeathReturn_Enter(p);
            return;
        }
        if (((!p->mv.co.move_stick_x && !p->mv.co.move_stick_y) ||
             rdKirbyDownStand_CheckEnter(p) == 0) &&
            Rider_DeadCrawlCheck(p) == 0)
        {
            if (rdGetOffDownWait_CheckEnter(p, 1) != 0) {
                return;
            }
        }
    }
}

void rdGetOffDownBound_Input(RdWork* p) {
    Rider_UpdateMoveStick(p);
}

void rdGetOffDownBound_Phys(RdWork* p) {
    Rider_DownPhys(p);
}

void rdGetOffDownBound_Coll(RdWork* p) {
    f32 f = p->anim_frame;
    if ((f >= 1.0f && f <= 2.0f) ||
        (f >= 24.0f && f <= 25.0f) ||
        (f >= 39.0f && f <= 42.0f))
    {
        Rider_GroundColl(p, rdGetOffDamageFall_Start);
        if (p->ground_or_air == 0) {
            spawnEffect(p);
        }
    } else {
        Rider_GroundColl(p, NULL);
    }
}

void rdGetOffDownBound_PostColl(RdWork* p)
{
}

void rdGetOffDownBound_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
