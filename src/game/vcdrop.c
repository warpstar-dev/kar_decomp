#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "game/vcdata.h"
#include "game/grlib.h"

s32 vcDrop_CheckEnter(VcWork* p) {
    if (!p->floor_contact && p->ground_contact) {
        vcDrop_Enter(p);
        return 1;
    }
    return 0;
}

s32 vcDropMotions[] = { 14, 15, 16, 0 };

void vcDrop_Enter(VcWork* p)
{
    Vec3 e;
    Vec3 d;
    Vec3 c;
    Vec3 up;
    Vec3 hit;
    f32 dot;
    s32 idx;
    s32 r;
    s32 kind;

    dot = (p->ground_normal.x * p->vel.x + p->ground_normal.y * p->vel.y +
            p->ground_normal.z * p->vel.z);
    dot = -dot;
    if (dot < p->param.drop_speed1) {
        r = 0;
    } else if (dot < p->param.drop_speed2) {
        r = 1;
    } else {
        r = 2;
    }
    p->drop_level = r;
    idx = vcDropMotions[p->drop_level];
    p->mv.drop.anim_len = vcGetAnimFrames(p, idx);
    if (vcKindDescTable[p->kind]->drop_enter != NULL) {
        vcKindDescTable[p->kind]->drop_enter(p, idx);
    }
    p->mv.drop.timer = 0;
    p->bad_landing = 1;
    up = p->ground_normal;
    r = vcIsOnCourse(p) ? vcGetCourseDir(p, &p->pos, &hit) : 0;
    if (r != 0) {
        lbvector_ProjectOntoPlane(&up, &hit, &c);
    } else {
        lbvector_ProjectOntoPlane(&up, &p->forward, &c);
        if (PSVECMag(&c) < 9.99999975e-06f) {
            lbvector_GetNonParallel(&p->forward, &c);
        }
    }
    lbvector_CrossNormalize(&up, &c, &d);
    lbvector_CrossNormalize(&c, &d, &e);
    vcSetOrientation(p, &c, &e);
    if (!p->charge_max) {
        vcResetCharge(p);
    }
    vcStartRumble(p, 3, 0);
    idx = p->ground_material;
    kind = grGetMaterialEffectColumn(idx);
    vcRequestLandingEffect(p, kind);
    vcRequestQuakeEffect(p, 1);
    vcPlayGroundLandingSFX(p, idx);
    vcPlaySFXOnTrack(p, p->landing_track, (p->drop_level == 2 ? 0x20024 : 0x20023), 1.0f);
    vcDrop_BounceOffGround(p);
}

s32 vcDrop_CheckEnd(VcWork* p)
{
    if (p->mv.drop.timer != 0) {
        p->mv.drop.timer = p->mv.drop.timer - 1;
        if (p->mv.drop.timer == 0) {
            return 1;
        }
    } else if (p->motion.ended) {
        p->mv.drop.timer = stc_vcCommonParam->drop_wait_frames;
    }
    return 0;
}

void vcDrop_BounceOffGround(VcWork* p) {
    f32 r;
    r = p->motion.frame / p->mv.drop.anim_len;
    if (r > 1.0f) r = 0.0f; else r = 1.0f - r;
    vcBounceOffGround(p, r * p->param.drop_bounce);
}

void vcDrop_UpdatePitch(VcWork* p)
{
    vcUpdateGlidePitch(p, 0.0f, 0.0f,
                0.017453292f * stc_vcCommonParam->drop_pitch_return_speed);
}

void vcDrop_UpdateRoll(VcWork* p)
{
    vcUpdateRoll(p, 0.0f,
                0.017453292f * stc_vcCommonParam->drop_roll_return_speed);
}
