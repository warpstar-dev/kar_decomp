#include "types.h"
#include "game/wnlib.h"
#include "game/lbvector.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/grlib.h"
#include "game/wnwork.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/efrequest.h"
#include "dolphin/mtx.h"
#include <sysdolphin/baselib/jobj.h>

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnGordo_StateTable[] = {
    { 0, 0, { wnGordoHold_Anim, wnGordoHold_Phys, wnGordoHold_Coll, wnGordoHold_PostColl } },
    { 1, 0x113, { wnGordoFall_Anim, wnGordoFall_Phys, wnGordoFall_Coll, wnGordoFall_PostColl } },
    { 1, 0x113, { wnGordoGround_Anim, wnGordoGround_Phys, wnGordoGround_Coll, wnGordoGround_PostColl } },
    { -1, 0, { wnGordoVanish_Anim, wnGordoVanish_Phys, wnGordoVanish_Coll, wnGordoVanish_PostColl } },
};

WnKindDesc wnGordo_KindDesc = {
    wnGordo_StateTable, NULL, wnGordo_Create, wnGordo_CopyAttr, wnGordo_ReloadParam, wnGordo_Free, wnGordoHold_Enter, wnGordo_Hit, wnGordo_Expire,
};

void wnGordo_Create(WnWork* p)
{
}

void wnGordo_CopyAttr(WnWork* p) {
    *p->params.gordo = *p->data->params.gordo;
}

void wnGordo_ReloadParam(WnWork* p) {
    *p->params.gordo = *p->data->params.gordo;
}

void wnGordoHold_Enter(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    p->lifetime = 0;
    p->kind_tail.gordo.scale_max = p->params.gordo->scale_max / p->common.model_scale;
    p->kind_tail.gordo.scale_step = p->kind_tail.gordo.scale_max / (f32)p->params.gordo->grow_frames;
    wnAttachToOwner(p, 1);
}

void wnGordoHold_Anim(WnWork* p)
{
}

void wnGordoHold_Phys(WnWork* p)
{
}

void wnGordoHold_Coll(WnWork* p)
{
}

void wnGordoHold_PostColl(WnWork* p) {
    RiderGObj_GetCenter(p->owner, &p->pos);
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
}

void wnGordo_Throw(HSD_GObj* g, Vec3* a, Vec3* b) {
    Vec3 d;
    Vec3 t;
    WnGordoParams* q;
    f32 s;
    WnWork* p = g->user_data;
    p->pos = *b;
    p->prev_pos = p->pos;
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
    t.x = p->forward.x;
    t.y = p->forward.y;
    t.z = p->forward.z;
    wnDetachFromOwner(p, 1);
    p->vel = *a;
    p->kind_tail.gordo.rotate_axis = 2;
    p->kind_tail.gordo.rotation = t;
    q = p->params.gordo;
    { f32 r = HSD_Randf(); p->kind_tail.gordo.rotate_angle = 0.017453292f * (r * (q->rotate_angle_max - q->rotate_angle_min) + p->params.gordo->rotate_angle_min); }
    if (HSD_Randi(2) != 0) {
        p->kind_tail.gordo.rotate_angle = -p->kind_tail.gordo.rotate_angle;
    }
    grGetGravity(&p->pos, &d);
    s = p->params.gordo->accel;
    p->accel.x = d.x * s;
    p->accel.y = d.y * s;
    p->accel.z = d.z * s;
    wnSetState(p, 1, 1, 0.0f, 1.0f, 0.0f);
    wnGordo_EnforceMaxActive();
    p->lifetime = p->common.lifetime;
    wnRebuildCollShape(p);
}

void wnGordoFall_Anim(WnWork* p) {
    if (p->scale != p->kind_tail.gordo.scale_max) {
        p->scale = p->scale + p->kind_tail.gordo.scale_step;
        if (p->scale > p->kind_tail.gordo.scale_max) {
            p->scale = p->kind_tail.gordo.scale_max;
        }
    }
}

void wnGordoFall_Phys(WnWork* p) {
    Vec3 d;
    f32 s;
    f32 x;
    f32 y;
    f32 z;
    grGetGravity(&p->pos, &d);
    s = p->params.gordo->accel_add;
    x = d.x * s;
    y = d.y * s;
    z = d.z * s;
    p->accel.x += x;
    p->accel.y += y;
    p->accel.z += z;
    lbVector_Rotate(&p->kind_tail.gordo.rotation, p->kind_tail.gordo.rotate_axis, p->kind_tail.gordo.rotate_angle);
    HSD_JObjSetRotationX(p->joints[2], p->kind_tail.gordo.rotation.x);
    HSD_JObjSetRotationY(p->joints[2], p->kind_tail.gordo.rotation.y);
    HSD_JObjSetRotationZ(p->joints[2], p->kind_tail.gordo.rotation.z);
}

void wnGordoFall_Coll(WnWork* p) {
    Vec3 v;
    f32 f;
    wnGordo_GetProbeOffset(p, &v, &f);
    wnUpdateEnvCollAtOffset(p, &v, f);
    if (p->lifetime != 0 && p->env_contact) {
        p->vel.x = p->vel.z = p->accel.x = p->accel.z = 0.0f;
        if (wnHasUnderContact(p) != 0) {
            efRequest(p->gobj, EfKind_P_enemy_EmyBreakAll, p->ef_group[0], 0xCB, p->joints[1]);
            wnGordoGround_Enter(p);
            wnGordo_BounceOrStop(p);
        }
    }
}

void wnGordoFall_PostColl(WnWork* p)
{
}

void wnGordoGround_Enter(WnWork* p) {
    f32 half = 0.5f;
    wnSetState(p, 2, 1, 0.0f, 1.0f, 0.0f);
    p->kind_tail.gordo.rotate_angle = p->kind_tail.gordo.rotate_angle * half;
    HSD_JObjSetRotationX(p->joints[2], p->kind_tail.gordo.rotation.x);
    HSD_JObjSetRotationY(p->joints[2], p->kind_tail.gordo.rotation.y);
    HSD_JObjSetRotationZ(p->joints[2], p->kind_tail.gordo.rotation.z);
    p->at_rest = 0;
    p->kind_tail.gordo.timer = p->params.gordo->timer;
}

void wnGordoGround_Anim(WnWork* p) {
    if (p->kind_tail.gordo.timer != 0) {
        p->kind_tail.gordo.timer--;
        if (p->kind_tail.gordo.timer == 0) {
            p->owner_can_hit = p->hits_owner = 1;
        }
    }
}

void wnGordoGround_Phys(WnWork* p) {
    Vec3 d;
    f32 s;
    f32 x;
    f32 y;
    f32 z;
    f32 old;
    s32 a;
    s32 b;
    if (!p->at_rest) {
        s = grGetGravity(&p->pos, &d);
        x = d.x * s;
        y = d.y * s;
        z = d.z * s;
        p->accel.x += x;
        p->accel.y += y;
        p->accel.z += z;
        old = p->kind_tail.gordo.rotation.x;
        if (0.0f != old) {
            lbVector_Rotate(&p->kind_tail.gordo.rotation, p->kind_tail.gordo.rotate_axis, p->kind_tail.gordo.rotate_angle);
            a = (p->kind_tail.gordo.rotation.x < 0.0f) ? -1 : 1;
            b = (old < 0.0f) ? -1 : 1;
            if (b != a) {
                p->kind_tail.gordo.rotation.x = 0.0f;
            }
            HSD_JObjSetRotationX(p->joints[2], p->kind_tail.gordo.rotation.x);
            HSD_JObjSetRotationY(p->joints[2], p->kind_tail.gordo.rotation.y);
            HSD_JObjSetRotationZ(p->joints[2], p->kind_tail.gordo.rotation.z);
        }
    }
}

void wnGordoGround_Coll(WnWork* p) {
    Vec3 v;
    f32 f;
    f32 half = 0.5f;
    if (!p->at_rest) {
        wnGordo_GetProbeOffset(p, &v, &f);
        wnUpdateEnvCollAtOffset(p, &v, f);
        if (p->env_contact && wnHasUnderContact(p) != 0) {
            if (wnGordo_BounceOrStop(p) == 0) {
                p->at_rest = 1;
            } else {
                p->kind_tail.gordo.rotate_angle = p->kind_tail.gordo.rotate_angle * half;
            }
        }
    }
}

void wnGordoGround_PostColl(WnWork* p)
{
}

void wnGordo_Expire(WnWork* p) {
    wnSetState(p, 3, 0, 0.0f, 1.0f, 0.0f);
    p->lifetime = 0;
    p->kind_tail.gordo.blink_timer = 0;
    p->kind_tail.gordo.blink_count = 0;
    wnClearAccelVel(p);
}

void wnGordoVanish_Anim(WnWork* p) {
    if (wnGordo_TickBlink(p, 2, 10) == 0) {
        HSD_GObjFree(p->gobj);
    }
}

void wnGordoVanish_Phys(WnWork* p)
{
}

void wnGordoVanish_Coll(WnWork* p)
{
}

void wnGordoVanish_PostColl(WnWork* p)
{
}

void wnGordo_Free(WnWork* p)
{
}

s32 wnGordo_Hit(WnWork* p, HitDealt* hit) {
    if (p->state == 1) {
        p->vel.x = p->vel.z = p->accel.x = p->accel.z = 0.0f;
    }
    return 0;
}

s32 wnGordo_BounceOrStop(WnWork* p) {
    if (wnGordo_Bounce(p) == 0) {
        wnClearAccelVel(p);
        return 0;
    }
    return 1;
}

s32 wnGordo_Bounce(WnWork* p) {
    Vec3 dir;
    Vec3 c;
    Vec3 g;
    Vec3 a;
    Vec3 e;
    s32 r;
    s32 t;
    f32 len;
    f32 s;
    f32 ang;
    WnGordoParams* q;
    f32 flip = -1.0f;

    r = 0;
    len = PSVECMag(&p->vel);
    if (len < 1e-05f && len > -1e-05f) {
        t = 1;
    } else {
        t = 0;
    }
    if (t == 0) {
        wnGetUnderContactNormal(p, &a);
        r = wnGetUnderContactFaceId(p);
        PSVECReflect(&p->vel, &a, &dir);
        s = len * grGetCollisionFaceReflectFactor(r);
        dir.x = dir.x * s;
        dir.y = dir.y * s;
        dir.z = dir.z * s;
        lbvector_ProjectOntoPlane(&a, &dir, &c);
        dir.x = dir.x - c.x;
        dir.y = dir.y - c.y;
        dir.z = dir.z - c.z;
        s = p->params.gordo->bounce;
        dir.x = dir.x * s;
        dir.y = dir.y * s;
        dir.z = dir.z * s;
        len = PSVECMag(&dir);
        q = p->params.gordo;
        if (len < q->bounce_min) {
            r = 0;
            p->vel = c;
        } else {
            if (len > q->bounce_max) {
                len = q->bounce_max;
            }
            s = (len - q->bounce_min) / len;
            dir.x = dir.x * s;
            dir.y = dir.y * s;
            dir.z = dir.z * s;
            p->vel.x = dir.x + c.x;
            p->vel.y = dir.y + c.y;
            p->vel.z = dir.z + c.z;
            ang = grGetGravity(&p->pos, &e);
            g.x = e.x * flip;
            g.y = e.y * flip;
            g.z = e.z * flip;
            lbvector_NormalizeWithAxisFallback(&p->vel, &p->vel);
            lbvector_Slerp(&g, &p->vel, p->params.gordo->bounce_dir_share, &p->vel);
            r = 1;
            p->vel.x = p->vel.x * len;
            p->vel.y = p->vel.y * len;
            p->vel.z = p->vel.z * len;
            p->accel.x = e.x * ang;
            p->accel.y = e.y * ang;
            p->accel.z = e.z * ang;
        }
    }
    return r;
}

s32 wnGordo_TickBlink(WnWork* p, s32 reset, s32 max) {
    if (p->kind_tail.gordo.blink_count >= max) {
        return 0;
    }
    if (p->kind_tail.gordo.blink_timer > 0) {
        p->kind_tail.gordo.blink_timer = p->kind_tail.gordo.blink_timer - 1;
    } else {
        p->kind_tail.gordo.blink_timer = reset;
        p->model_hidden ^= 1;
        if (p->model_hidden) {
            p->kind_tail.gordo.blink_count = p->kind_tail.gordo.blink_count + 1;
        }
    }
    return 1;
}

extern u8* plinklow_gobjs;

void wnGordo_EnforceMaxActive(void) {
    HSD_GObj* g;
    s32 n;
    WnWork* p;

    n = 0;
    for (g = *(HSD_GObj**)(plinklow_gobjs + 0x38); g != NULL; g = g->prev) {
        p = g->user_data;
        if (p->kind == 0x10 && p->state != 0) {
            n++;
            if (n > p->params.gordo->max_active && p->state != 3) {
                wnSetState(p, 3, 0, 0.0f, 1.0f, 0.0f);
                p->lifetime = 0;
                p->kind_tail.gordo.blink_timer = 0;
                p->kind_tail.gordo.blink_count = 0;
                wnClearAccelVel(p);
            }
        }
    }
}

void wnGordo_GetProbeOffset(WnWork* p, Vec3* v, f32* out) {
    f32 half = 0.5f;
    f32 t = p->data->sphere->radius * p->scale;
    *out = t * half;
    v->x = 0.0f;
    v->y = -*out;
    v->z = 0.0f;
}
