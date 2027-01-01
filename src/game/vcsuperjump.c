#include "types.h"
#include "game/mpcoll.h"
#include "game/vcwork.h"
#include "game/grlib.h"
#include "game/plclearcheckerlib.h"
#include "game/machine.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtxtypes.h"
#include "game/vcdata.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbairride.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"

s32 vcCheckSuperJump(VcWork* p) {
    s32 h;
    if (!p->super_jump && !p->on_rail) {
        f32 f;
        struct HSD_AnimJoint* a;
        s32 b, c;
        h = mpGetSuperJumpZone(p->env_sphere, &f);
        if (grIsInvalidZone(h) == 0) {
            grGetSuperJumpZoneParam(h, &a, &b, &c);
            vcSuperJump_Enter(p, a, c, b, 0, f);
            plRecordLift(vcGetRiderPly(p), h);
            return 1;
        }
    }
    if (p->ground_contact) {
        struct HSD_AnimJoint* a;
        s32 b, c;
        h = mpGetJumpZone(p->env_sphere);
        if (grIsInvalidZone(h) == 0) {
            grGetJumpZoneParam(h, &a, &b, &c);
            fn_vcEnterSuperJump(p, a, c, b, 0);
            plRecordLift(vcGetRiderPly(p), h);
            return 1;
        }
    }
    return 0;
}

void vcSuperJump_Enter(VcWork* o, struct HSD_AnimJoint* a, s32 b, s32 c, s32 d, f32 e) {
    void (*f)(VcWork*, struct HSD_AnimJoint*, s32, s32, s32, f32) = vcKindDescTable[o->kind]->superjump_enter;
    if (f != NULL) {
        f(o, a, b, c, d, e);
    }
}

void fn_vcEnterSuperJump(VcWork* o, struct HSD_AnimJoint* a, s32 b, s32 c, s32 d) {
    void (*f)(VcWork*, struct HSD_AnimJoint*, s32, s32, s32, f32) = vcKindDescTable[o->kind]->superjump_enter;
    if (f != NULL) {
        f(o, a, b, c, d, 0.0f);
    }
}

void vcSuperJump_Init(VcWork* p, struct HSD_AnimJoint* path_anim, s32 jump_cam, s32 c, s32 d, f32 f) {
    p->state_on_interrupt = vcSuperJumpRemovePath;
    p->no_hit_coll = 1;
    p->no_trail |= 1;
    p->super_jump = 1;
    p->jump_cam = jump_cam;
    vcClearAllVel(p);
    p->mv.superjump.path_anim = path_anim;
    p->mv.superjump.path_jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
    HSD_JObjAddAnim(p->mv.superjump.path_jobj, path_anim, 0, 0);
    HSD_JObjReqAnimByFlags(p->mv.superjump.path_jobj, 1, f);
    HSD_AObjSetRate(p->mv.superjump.path_jobj->aobj, 1.0f);
    HSD_JObjAnimAll(p->mv.superjump.path_jobj);
    grGetScaledJObjTranslation(p->mv.superjump.path_jobj, &p->mv.superjump.path_pos);
    p->mv.superjump.blend_frames = stc_vcCommonParam->superjump_blend_frames;
    p->mv.superjump.jump_cam = jump_cam;
    p->mv.superjump.var_strong = d;
    vcPlaySFX(p, c, 1.0f);
    if (d != 0) {
        vcApplyStateColAnim(p, 0x21, 0);
        vcStartRumble(p, 3, 0);
        vcRequestQuakeEffect(p, 2);
        if (p->rider_gobj != NULL) {
            vcApplyCamFlash(p, 1, 0, 0, vcGetRiderPly(p));
        }
    } else {
        vcApplyStateColAnim(p, 0x20, 0);
    }
}

void vcSuperJump_InitFromSave(VcWork* p, VcWorkSave* save) {
    f32 f31 = save->mv.superjump.anim_frame;
    struct HSD_AnimJoint* r29 = save->mv.superjump.path_anim;
    s32 v = save->mv.superjump.jump_cam;

    p->state_on_interrupt = vcSuperJumpRemovePath;
    p->no_hit_coll = 1;
    p->no_trail |= 1;
    p->super_jump = 1;
    p->jump_cam = v;
    vcClearAllVel(p);
    p->mv.superjump.path_anim = r29;
    p->mv.superjump.path_jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
    HSD_JObjAddAnim(p->mv.superjump.path_jobj, r29, 0, 0);
    HSD_JObjReqAnimByFlags(p->mv.superjump.path_jobj, 1, f31);
    HSD_AObjSetRate(p->mv.superjump.path_jobj->aobj, 1.0f);
    HSD_JObjAnimAll(p->mv.superjump.path_jobj);
    p->mv.superjump.path_pos = save->mv.superjump.path_pos;
    p->mv.superjump.blend_frames = save->mv.superjump.blend_frames;
    if (save->mv.superjump.var_strong != 0) {
        vcApplyStateColAnim(p, 0x21, 0);
        return;
    }
    vcApplyStateColAnim(p, 0x20, 0);
}

s32 vcAnimSuperJumpPath(VcWork* p) {
    if (JObj_IsAnimPlaying(p->mv.superjump.path_jobj) == 0) {
        HSD_JObjRemove(p->mv.superjump.path_jobj);
        return 1;
    }
    HSD_JObjAnimAll(p->mv.superjump.path_jobj);
    return 0;
}

void vcFollowSuperJumpPath(VcWork* p) {
    Mtx m;
    Quaternion q;
    HSD_JObj* obj;
    Vec3 a;
    Vec3 b;
    Vec3 pos;
    f32 t;
    obj = p->mv.superjump.path_jobj;
    HSD_JObjGetRotation(obj, &q);
    HSD_MkRotationMtx(m, &q);
    a.x = m[0][2];
    a.y = m[1][2];
    a.z = m[2][2];
    b.x = m[0][1];
    b.y = m[1][1];
    b.z = m[2][1];
    if (p->mv.superjump.blend_frames != 0) {
        p->mv.superjump.blend_frames--;
        t = (f32)p->mv.superjump.blend_frames / (f32)stc_vcCommonParam->superjump_blend_frames;
    } else {
        t = 0.0f;
    }
    if (t) {
        lbvector_Slerp(&b, &p->up, t, &b);
        lbvector_SlerpAboutAxis(&a, &p->forward, &b, &a, t);
    }
    vcSetOrientation(p, &a, &b);
    grGetScaledJObjTranslation(p->mv.superjump.path_jobj, &pos);
    p->vel.x = pos.x - p->mv.superjump.path_pos.x;
    p->vel.y = pos.y - p->mv.superjump.path_pos.y;
    p->vel.z = pos.z - p->mv.superjump.path_pos.z;
    p->mv.superjump.path_pos = pos;
}

void vcSuperJump_Coll(struct VcWork* p) {
    vcAirEnvColl(p);
}

/* the super-jump cleanup (VcWork.state_on_interrupt, installed by vcSuperJump_Init / vcSuperJump_InitFromSave): removes the jump's joint. */
void vcSuperJumpRemovePath(VcWork* p) {
    HSD_JObjRemove(p->mv.superjump.path_jobj);
}
