#include "game/enemy.h"
#include "types.h"
#include "game/emcommonstate.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/emwork.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/grlib.h"
#include "game/empass.h"
#include "sysdolphin/baselib/mtx.h"

void emSuperJump_Enter(EmWork* p, struct HSD_AnimJoint* anim, s32 id, f32 frame) {
    if (p->kind < EMKIND_TAC) {
        p->superjump_phase = 1;
        p->ground_or_air = 1;
        Enemy_ClearAccelAndVelocity(p);
        Enemy_ActionStateChange(p, 0xB, 0.0f, 0x12, 1.0f, 0.0f);
        if (p->super_jump_anim != -1) {
            Enemy_SetAnim(p, p->super_jump_anim, 0.0f, 1.0f);
        }
        p->extra_jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
        HSD_JObjAddAnim(p->extra_jobj, anim, NULL, NULL);
        HSD_JObjReqAnimByFlags(p->extra_jobj, 1, frame);
        HSD_AObjSetRate(p->extra_jobj->aobj, 1.0f);
        HSD_JObjAnimAll(p->extra_jobj);
        grGetScaledJObjTranslation(p->extra_jobj, &p->move_target);
        Enemy_PlaySFX(p, id, 0);
        p->superjump_coll_delay = 8;
        if (p->linked_enemy != NULL) {
            Enemy_ActionStateChange(p->linked_enemy->user_data, 0xE, 0.0f, 0, 1.0f, 0.0f);
        }
    }
}

void emSuperJump_Anim(EmWork* p) {
    f32 s;
    if (p->extra_jobj != NULL) {
        if (JObj_IsAnimPlaying(p->extra_jobj) == 0) {
            Enemy_UpdateGravity(p);
            s = p->attr.speed / 2.0f;
            p->vel.x = p->dir.x * s;
            p->vel.y = p->dir.y * s;
            p->vel.z = p->dir.z * s;
            s = p->pass.gravity;
            p->accel.x = p->gravity_dir.x * s;
            p->accel.y = p->gravity_dir.y * s;
            p->accel.z = p->gravity_dir.z * s;
            p->move_target = p->pos;
            p->superjump_phase = 2;
            emSuperJump_End(p);
        } else {
            HSD_JObjAnimAll(p->extra_jobj);
        }
    }
}

void emSuperJump_Phys(EmWork* p) {
    Mtx m;
    Vec3 pos;
    Quaternion q;
    HSD_JObj* obj;
    Vec3 a;
    Vec3 b;

    obj = p->extra_jobj;
    if (obj != NULL) {
        HSD_JObjGetRotation(obj, &q);
        HSD_MkRotationMtx(m, &q);
        a.x = m[0][2];
        a.y = m[1][2];
        a.z = m[2][2];
        b.x = m[0][1];
        b.y = m[1][1];
        b.z = m[2][1];
        lbvector_Slerp(&p->dir, &a, 0.2f, &a);
        lbvector_Slerp(&p->up, &b, 0.2f, &b);
        Enemy_SetOrientation(p, &a, &b);
        grGetScaledJObjTranslation(p->extra_jobj, &pos);
        p->vel.x = pos.x - p->move_target.x;
        p->vel.y = pos.y - p->move_target.y;
        p->vel.z = pos.z - p->move_target.z;
        p->move_target = pos;
    } else if (p->superjump_phase != 1) {
        Enemy_ClampFallSpeed(p, &p->accel, p->attr.max_fall_speed);
    }
}

void emSuperJump_Coll(EmWork* p) {
    s32 r;
    if (p->superjump_coll_delay <= 0) {
        r = 0;
        if (1.0f == (f32)p->attr.var_gimmick_mode) {
            if (EnemyPath_CheckLandBounce(p) != 0) {
                r = 1;
            }
        } else if (EnemyPath_CheckLand(p) != 0) {
            r = 1;
        }
        if (r != 0) {
            emSuperJump_End(p);
            return;
        }
        if (EnemyPath_IsNearGoal(p, &p->move_target) == 0) {
            EventActor_Destroy(p->gobj);
        }
    } else {
        p->superjump_coll_delay = p->superjump_coll_delay - 1;
    }
    Enemy_UpdateEnvSphere(p);
}

void emSuperJump_End(EmWork* p) {
    f32 s;
    void (*cb)(EmWork*);
    p->no_lock_on = 0;
    HSD_JObjUnref(p->extra_jobj);
    p->extra_jobj = NULL;
    p->superjump_phase = 0;
    EnemyPath_Init(p);
    if (p->ground_or_air == 1) {
        Enemy_UpdateGravity(p);
        s = p->attr.gravity;
        p->accel.x = p->gravity_dir.x * s;
        p->accel.y = p->gravity_dir.y * s;
        p->accel.z = p->gravity_dir.z * s;
    }
    cb = p->var_superjump_end_cb;
    if (cb != NULL) {
        cb(p);
    } else {
        EventActor_Destroy(p->gobj);
    }
}
