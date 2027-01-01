#include "types.h"
#include "game/sfxid.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "game/efrequest.h"
#include "game/efglobal.h"
#include "game/lbvector.h"
#include "game/rider.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "dolphin/mtx.h"
#include "game/grlib.h"
#include "game/wnwork.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/lbarealight.h"
#include "game/efdata.h"
#include "game/hitcoll.h"
#include "game/grairflow.h"
#include <sysdolphin/baselib/jobj.h>

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnBomb_StateTable[] = {
    { 0, 0x108, { wnBombHold_Anim, wnBombHold_Phys, wnBombHold_Coll, wnBombHold_PostColl } },
    { 1, 0x108, { wnBombFall_Anim, wnBombFall_Phys, wnBombFall_Coll, wnBombFall_PostColl } },
    { 2, 0x108, { wnBombGround_Anim, wnBombGround_Phys, wnBombGround_Coll, wnBombGround_PostColl } },
    { 3, 0x108, { wnBombBlast_Anim, wnBombBlast_Phys, wnBombBlast_Coll, wnBombBlast_PostColl } },
};

WnKindDesc wnBomb_KindDesc = {
    wnBomb_StateTable, NULL, wnBomb_Create, wnBomb_CopyAttr, wnBomb_ReloadParam, wnBomb_Free, wnBombHold_Enter, wnBomb_Hit, NULL,
};

void wnBomb_Create(WnWork* p) {
    p->kind_tail.bomb.effect_key = 0;
    p->kind_tail.bomb.area_light = NULL;
}

void wnBomb_CopyAttr(WnWork* p) {
    *p->params.bomb = *p->data->params.bomb;
}

void wnBomb_ReloadParam(WnWork* p) {
    *p->params.bomb = *p->data->params.bomb;
}

void wnBombBlast_Think(WnWork* p) {
    WeaponGObj_NewAttackSerial(p->gobj);
}

void wnBombHold_Enter(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    wnAttachToOwner(p, 1);
    p->kind_tail.bomb.effect_key = efRequest(p->gobj, EfKind_P_1_WeponBombLine, p->ef_group[0], 0xCD, p->joints[4]);
}

void wnBombHold_Anim(WnWork* p)
{
}

void wnBombHold_Phys(WnWork* p)
{
}

void wnBombHold_Coll(WnWork* p)
{
}

void wnBombHold_PostColl(WnWork* p) {
    RiderGObj_GetCenter(p->owner, &p->pos);
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
}

void wnBomb_Throw(HSD_GObj* g, Vec3* a, Vec3* b) {
    WnWork* p = g->user_data;
    HSD_JObj* jobj = p->joints[2];
    Vec3 v2;
    Vec3 v1;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);
    p->pos.x = m[0][3];
    p->pos.y = m[1][3];
    p->pos.z = m[2][3];
    p->prev_pos = p->pos;
    v1.x = m[0][2];
    v1.y = m[1][2];
    v1.z = m[2][2];
    v2.x = m[0][1];
    v2.y = m[1][1];
    v2.z = m[2][1];
    wnSetOrientation(p, &v1, &v2);
    wnDetachFromOwner(p, 1);
    p->vel = *a;
    wnSetState(p, 1, 1, 0.0f, 1.0f, 0.0f);
    wnRebuildCollShape(p);
    if (b != NULL) {
        p->kind_tail.bomb.has_target = 1;
        p->kind_tail.bomb.target = *b;
        efRequest(p->gobj, EfKind_Bombpoint, p->ef_group[1], 100, b);
    } else {
        p->kind_tail.bomb.has_target = 0;
    }
}

void wnBombFall_Anim(WnWork* p)
{
}

static inline void vscale(Vec3* v, f32 s) {
    v->x = v->x * s;
    v->y = v->y * s;
    v->z = v->z * s;
}

void wnBombFall_Phys(WnWork* p) {
    Vec3 dir;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    Vec3 t3;
    f32 len;
    f32 len2;
    f32 t;
    f32 s;
    f32 dot;
    f32 lim;
    s = grGetGravity(&p->pos, &dir);
    t3.x = dir.x * s;
    t3.y = dir.y * s;
    t3.z = dir.z * s;
    p->accel.x = p->accel.x + t3.x;
    p->accel.y = p->accel.y + t3.y;
    p->accel.z = p->accel.z + t3.z;
    if (p->kind_tail.bomb.has_target != 0) {
        a.x = p->accel.x + p->vel.x;
        a.y = p->accel.y + p->vel.y;
        a.z = p->accel.z + p->vel.z;
        len = PSVECMag(&a);
        if (len > 1e-05f) {
            vscale(&a, 1.0f / len);
            b.x = p->kind_tail.bomb.target.x - p->pos.x;
            b.y = p->kind_tail.bomb.target.y - p->pos.y;
            b.z = p->kind_tail.bomb.target.z - p->pos.z;
            len2 = PSVECMag(&b);
            lbvector_ProjectOntoPlane(&dir, &b, &c);
            t = PSVECMag(&c);
            if (len2 > 1e-05f && t <= p->params.bomb->homing_dist) {
                vscale(&b, 1.0f / len2);
                dot = lbvector_AngleBetweenUnit(&b, &a);
                lim = 0.017453292f * p->params.bomb->homing_angle;
                if (dot > lim) {
                    lbvector_Slerp(&a, &b, lim / dot, &d);
                    t = PSVECMag(&d);
                } else {
                    d = b;
                    t = 1.0f;
                }
                s = len / t;
                a.x = d.x * s;
                a.y = d.y * s;
                a.z = d.z * s;
                p->accel.x = a.x - p->vel.x;
                p->accel.y = a.y - p->vel.y;
                p->accel.z = a.z - p->vel.z;
            }
        }
    }
}

void wnBombFall_Coll(WnWork* p) {
    wnUpdateEnvColl(p);
    if (p->env_contact) {
        wnBombGround_Enter(p);
    }
}

void wnBombFall_PostColl(WnWork* p)
{
}

void wnBombGround_Enter(WnWork* p) {
    f32 s;
    efRequest(p->gobj, EfKind_QuakeSAll, p->ef_group[0], 0x1FE, 0, &p->pos);
    s = p->params.bomb->blast_scale_end;
    efRequest(p->gobj, EfKind_P_2_BombFlash, p->ef_group[0], 0x67, &p->pos, &s);
    wnPlaySFX(p, SFX_cp_bomb_tyak, 1);
    wnClearAccelVel(p);
    wnSetState(p, 2, 0, 0.0f, 1.0f, 0.0f);
    p->kind_tail.bomb.fuse_timer = p->params.bomb->fuse_time;
}

void wnBombGround_Anim(WnWork* p) {
    p->kind_tail.bomb.fuse_timer = p->kind_tail.bomb.fuse_timer - 1;
    if (p->kind_tail.bomb.fuse_timer == 0) {
        wnBombBlast_Enter(p);
    }
}

void wnBombGround_Phys(WnWork* p)
{
}

void wnBombGround_Coll(WnWork* p)
{
}

void wnBombGround_PostColl(WnWork* p)
{
}

void wnBomb_BlastEffectThink(HSD_GObj* gobj) {
    EfUser* p = gobj->user_data;
    HSD_JObj* jobj = p->blast.joint;
    Vec3 v;
    f32 s = 2.0f * ((WnWork*)p->ep->owner->user_data)->kind_tail.bomb.blast_scale;
    v.z = s;
    v.y = s;
    v.x = s;
    HSD_JObjSetScale(jobj, &v);
}

void wnBomb_BlastEffectCallback(EfObj* g) {
    EfUser* q = g->u.gobj->user_data;
    WnWork* p = g->owner->user_data;
    HSD_JObj* jobj;
    Vec3 v;
    f32 s;
    jobj = GObj_GetJObjAtIndex(g->u.gobj, 1);
    q->blast.joint = GObj_GetJObjAtIndex(g->u.gobj, 4);
    s = p->params.bomb->blast_scale_end;
    v.z = s;
    v.y = s;
    v.x = s;
    HSD_JObjSetScale(jobj, &v);
    HSD_GObj_SetupProc(g->u.gobj, wnBomb_BlastEffectThink, 0xB);
    EffectModel_AttachToJObj(g, p->joints[0], 1);

}

void wnBombBlast_Enter(WnWork* o) {
    Vec3 v;

    wnSetState(o, 3, 0, 0.0f, 1.0f, 0.0f);
    if (o->kind_tail.bomb.effect_key != 0) {
        efDestroyByKey(o->kind_tail.bomb.effect_key);
        o->kind_tail.bomb.effect_key = 0;
    }
    o->model_hidden = 1;
    wnSetNoShadow(o);
    o->kind_tail.bomb.blast_key = efRequest(o->gobj, EfKind_Copybomb1, o->ef_group[0], 1, wnBomb_BlastEffectCallback);
    o->kind_tail.bomb.slot0_scale = o->coll->slots->init.scale;
    o->kind_tail.bomb.slot1_scale = o->coll->slots[1].init.scale;
    o->kind_tail.bomb.owner_hit_delay = o->params.bomb->owner_hit_delay;
    o->kind_tail.bomb.grow_timer = o->params.bomb->grow_time;
    o->kind_tail.bomb.blast_scale = o->params.bomb->blast_scale_start;
    o->kind_tail.bomb.blast_scale_vel = (o->params.bomb->blast_scale_end - o->kind_tail.bomb.blast_scale) / (f32)o->kind_tail.bomb.grow_timer;
    o->kind_tail.bomb.quake_scale = o->params.bomb->quake_scale;
    o->kind_tail.bomb.light_fade = 0.0f;
    wnBomb_CreateAirflow(o);
    o->kind_tail.bomb.quake_key = efRequest(o->gobj, EfKind_QuakeLoopAll, o->ef_group[0], 0x1fe, 0, &o->pos);
    o->kind_tail.bomb.area_light = lbarealight_CreateSphere(&o->params.bomb->light);
    if (o->kind_tail.bomb.area_light != NULL) {
        v = o->pos;
        v.y += o->params.bomb->light_offset_y;
        lbarealight_SetSpherePos(o->kind_tail.bomb.area_light, &v);
    }
    o->think = wnBombBlast_Think;
}

#define F_0 0.0f

void wnBombBlast_Anim(WnWork* p) {
    f32 s;
    f32 t;

    if (p->kind_tail.bomb.owner_hit_delay > 0) {
        p->kind_tail.bomb.owner_hit_delay--;
    }
    if (!p->owner_can_hit && p->kind_tail.bomb.owner_hit_delay <= 0) {
        p->owner_can_hit = 1;
    }
    if (p->kind_tail.bomb.grow_timer > 0) {
        p->kind_tail.bomb.grow_timer--;
        p->kind_tail.bomb.blast_scale += p->kind_tail.bomb.blast_scale_vel;
        s = p->kind_tail.bomb.blast_scale;
        p->coll->slots[0].init.scale = p->kind_tail.bomb.slot0_scale * s;
        p->coll->slots[1].init.scale = p->kind_tail.bomb.slot1_scale * s;
        if (p->kind_tail.bomb.area_light != NULL) {
            if (p->kind_tail.bomb.grow_timer > p->params.bomb->light_fade_frames) {
                lbarealight_SetSphereRadius(p->kind_tail.bomb.area_light, s * (p->kind_tail.bomb.slot1_scale * p->params.bomb->light_radius_scale));
            } else {
                t = lbarealight_GetSphereRadius(p->kind_tail.bomb.area_light);
                if (p->kind_tail.bomb.light_fade <= F_0) {
                    p->kind_tail.bomb.light_fade = (0.5f * t) / (f32)p->params.bomb->light_fade_frames;
                }
                lbarealight_SetSphereRadius(p->kind_tail.bomb.area_light, t - p->kind_tail.bomb.light_fade);
            }
        }
    }
    if (efIsEffectKeyActive(p->kind_tail.bomb.blast_key) == 0) {
        HSD_GObjFree(p->kind_tail.bomb.airflow_gobj);
        if (p->kind_tail.bomb.area_light != NULL) {
            lbarealight_FreeSphere(p->kind_tail.bomb.area_light);
        }
        HSD_GObjFree(p->gobj);
        return;
    }
    if (p->kind_tail.bomb.quake_scale > F_0) {
        p->kind_tail.bomb.quake_scale -= p->params.bomb->quake_decay;
        if (p->kind_tail.bomb.quake_scale <= F_0) {
            p->kind_tail.bomb.quake_scale = F_0;
        }
        efSetQuakeScale(p->kind_tail.bomb.quake_key, F_0, p->kind_tail.bomb.quake_scale);
    }
}

void wnBombBlast_Phys(WnWork* p) {
    wnBomb_UpdateAirflow(p);
}

void wnBombBlast_Coll(WnWork* p)
{
}

void wnBombBlast_PostColl(WnWork* p)
{
}

void wnBomb_Free(WnWork* p) {
    if (p->kind_tail.bomb.quake_key != 0) {
        efDestroyByKey(p->kind_tail.bomb.quake_key);
        p->kind_tail.bomb.quake_key = 0;
    }
}

s32 wnBomb_Hit(WnWork* p, HitDealt* hit) { return 0; }

void wnBomb_UpdateAirflow(WnWork* p) {
    Vec3 v;
    HSD_GObj* o = p->kind_tail.bomb.airflow_gobj;
    f32 s = p->kind_tail.bomb.slot1_scale * p->kind_tail.bomb.blast_scale;
    v.x = p->pos.x;
    v.y = p->pos.y + s;
    v.z = p->pos.z;
    grairflow_SetExternalLineParallel(o, &p->pos, &v);
    grairflow_SetLineParallelRadius(o, s * p->params.bomb->airflow_radius_scale);
}

void wnBomb_CreateAirflow(WnWork* p) {
    HSD_GObj* o = grairflow_CreateExternalGobj(p->gobj);
    p->kind_tail.bomb.airflow_gobj = o;
    wnBomb_UpdateAirflow(p);
    grairflow_SetLineParallelStrengthRange(o, p->params.bomb->airflow_strength_min, p->params.bomb->airflow_strength_max);
}

s32 wnBomb_IsBlast(HSD_GObj* g) {
    WnWork* p = g->user_data;
    return p->state == 3;
}
