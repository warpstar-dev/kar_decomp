#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "game/lbarealight.h"
#include "game/efrequest.h"
#include "game/efglobal.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "game/grairflow.h"
#include "game/grlib.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/hitcoll.h"
#include "game/efdata.h"
#include "game/lbairride.h"
#include "game/wnwork.h"
#include "game/rider.h"
#include <sysdolphin/baselib/jobj.h>
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"

/* the time bomb's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnTimeBomb_StateTable[] = {
    { 0, 0x112, { wnTimeBombHold_Anim, wnTimeBombHold_Phys, wnTimeBombHold_Coll, wnTimeBombHold_PostColl } },
    { 1, 0x112, { wnTimeBombFall_Anim, wnTimeBombFall_Phys, wnTimeBombFall_Coll, wnTimeBombFall_PostColl } },
    { 2, 0x112, { wnTimeBombGround_Anim, wnTimeBombGround_Phys, wnTimeBombGround_Coll, wnTimeBombGround_PostColl } },
    { 3, 0x112, { wnTimeBombBlast_Anim, wnTimeBombBlast_Phys, wnTimeBombBlast_Coll, wnTimeBombBlast_PostColl } },
    { 2, 0, { wnTimeBombVanish_Anim, wnTimeBombVanish_Phys, wnTimeBombVanish_Coll, wnTimeBombVanish_PostColl } },
};

WnKindDesc wnTimeBomb_KindDesc = {
    wnTimeBomb_StateTable, NULL, wnTimeBomb_Create, wnTimeBomb_CopyAttr, wnTimeBomb_ReloadParam, wnTimeBomb_Free, wnTimeBombHold_Enter, wnTimeBomb_Hit, NULL,
};

void wnTimeBomb_Create(WnWork* p) {
    p->kind_tail.timebomb.area_light = NULL;
}

void wnTimeBomb_CopyAttr(WnWork* p) {
    *p->params.timebomb = *p->data->params.timebomb;
}

void wnTimeBomb_ReloadParam(WnWork* p) {
    *p->params.timebomb = *p->data->params.timebomb;
}

void wnTimeBombBlast_Think(WnWork* p) {
    WeaponGObj_NewAttackSerial(p->gobj);
}

void wnTimeBombHold_Enter(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    wnAttachToOwner(p, 1);
    p->owner_can_hit = 1;
    p->kind_tail.timebomb.timer = p->params.timebomb->timer;
    p->kind_tail.timebomb.tick_timer = p->params.timebomb->timer / p->params.timebomb->tick_count;
    p->kind_tail.timebomb.tick_angle = 0.017453292f * (360.0f / (f32)p->params.timebomb->tick_count);
    p->kind_tail.timebomb.anim_rate = 1.0f;
    p->kind_tail.timebomb.air_effect_key = efRequest(p->gobj, EfKind_P_1_WeponBombLine, p->ef_group[1], 0xCD, p->joints[4]);
    p->kind_tail.timebomb.ground_effect_key = 0;
    HurtData_BeginIntangibility(p->coll);
}

void wnTimeBombHold_Anim(WnWork* p) {
    wnTimeBomb_UpdateFuse(p);
}

void wnTimeBombHold_Phys(WnWork* p)
{
}

void wnTimeBombHold_Coll(WnWork* p)
{
}

void wnTimeBombHold_PostColl(WnWork* p) {
    RiderGObj_GetCenter(p->owner, &p->pos);
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
}

void wnTimeBomb_Throw(HSD_GObj* g, Vec3* v) {
    WnWork* p = g->user_data;
    if (p->kind_tail.timebomb.timer != 0) {
        wnTimeBomb_Detach(p);
        p->vel = *v;
        wnSetState(p, 1, 1, 0.0f, 1.0f, 0.0f);
        HurtData_EndIntangibility(p->coll);
        p->damage_cb = (WnDamageFn)wnTimeBomb_OnDamage;
        p->hits_own_weapons = p->hits_team = 1;
        wnRebuildCollShape(p);
        wnTimeBomb_LimitActive();
    }
}

void wnTimeBombFall_Anim(WnWork* p) {
    wnTimeBomb_UpdateFuse(p);
}

void wnTimeBombFall_Phys(WnWork* p) {
    Vec3 v;
    f32 s = grGetGravity(&p->pos, &v);
    f32 x = v.x * s;
    f32 y = v.y * s;
    f32 z = v.z * s;
    p->accel.x += x;
    p->accel.y += y;
    p->accel.z += z;
}

void wnTimeBombFall_Coll(WnWork* p) {
    wnUpdateDefaultEnvColl(p);
    if (p->env_contact) {
        p->vel.x = p->vel.z = p->accel.x = p->accel.z = 0.0f;
        if (wnHasUnderContact(p) != 0) {
            wnTimeBombGround_Enter(p);
        }
    }
}

void wnTimeBombFall_PostColl(WnWork* p)
{
}

void wnTimeBombGround_Enter(WnWork* w) {
    Vec3 b;
    Vec3 a;
    f32 s;
    wnStopSFX(w);
    efRequest(w->gobj, EfKind_QuakeSAll, w->ef_group[0], 0x1FE, 0, &w->pos);
    wnClearAccelVel(w);
    wnSetState(w, 2, 1, 0.0f, 1.0f, 0.0f);
    w->model_hidden = 1;
    w->kind_tail.timebomb.arm_delay = w->params.timebomb->arm_delay;
    w->trigger_cb = wnTimeBombGround_Trigger;
    wnGetUnderContactNormal(w, &w->kind_tail.timebomb.dir);
    a.x = w->pos.x;
    a.y = w->pos.y - w->common.radius;
    a.z = w->pos.z;
    lbvector_CrossNormalize(&w->kind_tail.timebomb.dir, &w->side, &b);
    s = w->kind_tail.timebomb.anim_rate;
    w->kind_tail.timebomb.ground_effect_key = efRequest(w->gobj, EfKind_Timebomb, w->ef_group[0], 0x6D, &a, &b, &w->kind_tail.timebomb.dir, &s);
    if (efIsEffectKeyActive(w->kind_tail.timebomb.air_effect_key) != 0) {
        efDestroyByKey(w->kind_tail.timebomb.air_effect_key);
        w->kind_tail.timebomb.air_effect_key = 0;
    }
}

void wnTimeBombGround_Anim(WnWork* p) {
    Vec3 b;
    Vec3 a;
    f32 s;
    wnTimeBomb_UpdateFuse(p);
    if (p->kind_tail.timebomb.ground_effect_key != 0 && efIsEffectKeyActive(p->kind_tail.timebomb.ground_effect_key) == 0 && p->kind_tail.timebomb.anim_rate != p->params.timebomb->anim_rate_end) {
        a.x = p->pos.x;
        a.y = p->pos.y - p->common.radius;
        a.z = p->pos.z;
        lbvector_CrossNormalize(&p->kind_tail.timebomb.dir, &p->side, &b);
        s = p->kind_tail.timebomb.anim_rate;
        p->kind_tail.timebomb.ground_effect_key = efRequest(p->gobj, EfKind_Timebomb, p->ef_group[0], 0x6D, &a, &b, &p->kind_tail.timebomb.dir, &s);
    }
}

void wnTimeBombGround_Phys(WnWork* p)
{
}

void wnTimeBombGround_Coll(WnWork* p) {
    wnUpdateUnderEnvColl(p);
}

void wnTimeBombGround_PostColl(WnWork* p)
{
}

void wnTimeBombGround_Trigger(WnWork* p) {
    HSD_GObj* q;
    Vec3 v;
    s32 t = p->kind_tail.timebomb.arm_delay;
    if (t != 0) {
        p->kind_tail.timebomb.arm_delay = t - 1;
        return;
    }
    for (q = HSD_GObjPLinkHead[10]; q != NULL; q = q->next) {
        RiderGObj_GetPly(q);
        RiderGObj_GetCenter(q, &v);
        if (PSVECDistance(&p->joint_pos, &v) < p->params.timebomb->trigger_radius) {
            p->kind_tail.timebomb.timer = 0;
            wnTimeBombBlast_Enter(p);
            return;
        }
    }
}

static void wnTimeBomb_BlastEffectThink(HSD_GObj* gobj) {
    EfUser* p = gobj->user_data;
    HSD_JObj* jobj = p->blast.joint;
    Vec3 v;
    f32 s = 2.0f * ((WnWork*)p->ep->owner->user_data)->kind_tail.timebomb.blast_scale;
    v.z = s;
    v.y = s;
    v.x = s;
    HSD_JObjSetScale(jobj, &v);
}

static void wnTimeBomb_BlastEffectCallback(EfObj* g) {
    EfUser* q = g->u.gobj->user_data;
    WnWork* p = g->owner->user_data;
    HSD_JObj* jobj;
    Vec3 v;
    f32 s;
    jobj = GObj_GetJObjAtIndex(g->u.gobj, 1);
    q->blast.joint = GObj_GetJObjAtIndex(g->u.gobj, 4);
    s = 2.0f * p->params.timebomb->blast_scale_max;
    v.z = s;
    v.y = s;
    v.x = s;
    HSD_JObjSetScale(jobj, &v);
    HSD_GObj_SetupProc(g->u.gobj, wnTimeBomb_BlastEffectThink, 0xB);
    EffectModel_AttachToJObj(g, p->joints[0], 1);
}

/* the blast: state 3 (wnTimeBombGround_Trigger, wnTimeBomb_OnDamage) */
static inline void blast(WnWork* p) {
    Vec3 v;
    wnStopSFX(p);
    if (efIsEffectKeyActive(p->kind_tail.timebomb.ground_effect_key) != 0) {
        efDestroyByKey(p->kind_tail.timebomb.ground_effect_key);
    }
    if (efIsEffectKeyActive(p->kind_tail.timebomb.air_effect_key) != 0) {
        efDestroyByKey(p->kind_tail.timebomb.air_effect_key);
    }
    wnSetState(p, 3, 0, 0.0f, 1.0f, 0.0f);
    wnClearAccelVel(p);
    p->model_hidden = 1;
    p->kind_tail.timebomb.effect_key = efRequest(p->gobj, EfKind_Timebombbreak, p->ef_group[0], 1, wnTimeBomb_BlastEffectCallback);
    p->kind_tail.timebomb.blast_scale = p->coll->slots->init.scale;
    p->kind_tail.timebomb.blast_scale_vel = 0.0f;
    p->kind_tail.timebomb.quake_scale = p->params.timebomb->quake_scale;
    p->kind_tail.timebomb.light_timer = p->params.timebomb->light_time;
    wnTimeBomb_CreateAirflow(p);
    p->kind_tail.timebomb.quake_key = efRequest(p->gobj, EfKind_QuakeLoopAll, p->ef_group[0], 0x1FE, 0, &p->pos);
    p->kind_tail.timebomb.light_fade = 0.0f;
    if (p->kind_tail.timebomb.area_light == NULL) {
        p->kind_tail.timebomb.area_light = lbarealight_CreateSphere(&p->params.timebomb->light);
        if (p->kind_tail.timebomb.area_light != NULL) {
            v = *&p->pos;
            v.y += p->params.timebomb->light_offset_y;
            lbarealight_SetSpherePos(p->kind_tail.timebomb.area_light, &v);
        }
    }
    p->think = wnTimeBombBlast_Think;
    HurtData_BeginIntangibility(p->coll);
    p->own_weapons_can_hit = p->team_can_hit = 1;
}

void wnTimeBombBlast_Enter(WnWork* p) {
    blast(p);
}

static inline void freeAreaLight(WnWork* p) {
    if (p->kind_tail.timebomb.area_light != NULL) {
        lbarealight_FreeSphere(p->kind_tail.timebomb.area_light);
        p->kind_tail.timebomb.area_light = NULL;
    }
}

void wnTimeBombBlast_Anim(WnWork* p) {
    WnTimeBombParams* q;
    f32 r;
    if (p->attached) {
        wnTimeBomb_Detach(p);
        wnClearAccelVel(p);
    }
    p->kind_tail.timebomb.blast_scale += p->kind_tail.timebomb.blast_scale_vel;
    if (p->kind_tail.timebomb.blast_scale > p->params.timebomb->blast_scale_max) {
        p->kind_tail.timebomb.blast_scale = p->params.timebomb->blast_scale_max;
    }
    q = p->params.timebomb;
    r = q->blast_scale_max - p->kind_tail.timebomb.blast_scale; p->kind_tail.timebomb.blast_scale_vel = r * q->blast_spring;
    p->coll->slots->init.scale = p->kind_tail.timebomb.blast_scale;
    if (p->kind_tail.timebomb.light_timer > 0) {
        p->kind_tail.timebomb.light_timer = p->kind_tail.timebomb.light_timer - 1;
        if (p->kind_tail.timebomb.area_light != NULL) {
            q = p->params.timebomb;
            if (p->kind_tail.timebomb.light_timer > q->light_fade_time) {
                lbarealight_SetSphereRadius(p->kind_tail.timebomb.area_light, p->kind_tail.timebomb.blast_scale * q->light_radius);
            } else {
                r = lbarealight_GetSphereRadius(p->kind_tail.timebomb.area_light);
                if (p->kind_tail.timebomb.light_fade <= 0.0f) {
                    p->kind_tail.timebomb.light_fade = 0.5f * r / (f32)p->params.timebomb->light_fade_time;
                }
                lbarealight_SetSphereRadius(p->kind_tail.timebomb.area_light, r - p->kind_tail.timebomb.light_fade);
            }
        }
    }
    if (p->kind_tail.timebomb.effect_key != 0 && efIsEffectKeyActive(p->kind_tail.timebomb.effect_key) == 0) {
        HSD_GObjFree(p->kind_tail.timebomb.airflow_gobj);
        if (p->kind_tail.timebomb.area_light != NULL) {
            freeAreaLight(p);
            HSD_GObjFree(p->gobj);
            return;
        }
    }
    if (p->kind_tail.timebomb.quake_scale > 0.0f) {
        p->kind_tail.timebomb.quake_scale = p->kind_tail.timebomb.quake_scale - p->params.timebomb->quake_decay;
        if (p->kind_tail.timebomb.quake_scale <= 0.0f) {
            p->kind_tail.timebomb.quake_scale = 0.0f;
        }
        efSetQuakeScale(p->kind_tail.timebomb.quake_key, 0.0f, p->kind_tail.timebomb.quake_scale);
    }
}

void wnTimeBombBlast_Phys(WnWork* p) {
    wnTimeBomb_UpdateAirflow(p);
}

void wnTimeBombBlast_Coll(WnWork* p)
{
}

void wnTimeBombBlast_PostColl(WnWork* p)
{
}

void wnTimeBombVanish_Anim(WnWork* p) {
    if (efIsEffectKeyActive(p->kind_tail.timebomb.ground_effect_key) == 0) {
        HSD_GObjFree(p->gobj);
    }
}

void wnTimeBombVanish_Phys(WnWork* p)
{
}

void wnTimeBombVanish_Coll(WnWork* p)
{
}

void wnTimeBombVanish_PostColl(WnWork* p)
{
}

void wnTimeBomb_Free(WnWork* p) {
    if (p->kind_tail.timebomb.quake_key != 0) {
        efDestroyByKey(p->kind_tail.timebomb.quake_key);
        p->kind_tail.timebomb.quake_key = 0;
    }
    if (p->kind_tail.timebomb.area_light != NULL) {
        lbarealight_FreeSphere(p->kind_tail.timebomb.area_light);
        p->kind_tail.timebomb.area_light = NULL;
    }
}

s32 wnTimeBomb_OnDamage(WnWork* p) {
    if (p->kind_tail.timebomb.timer != 0) {
        p->kind_tail.timebomb.timer = 0;
        blast(p);
    }
    return 0;
}

s32 wnTimeBomb_Hit(WnWork* p, HitDealt* hit) { return 0; }

/* the airflow segment follows the blast: from pos straight up by blast_scale, radius scaled with it */
static inline void airflowUpdate(WnWork* p) {
    Vec3 v;
    HSD_GObj* o = p->kind_tail.timebomb.airflow_gobj;
    f32 s = p->kind_tail.timebomb.blast_scale;
    v.x = p->pos.x;
    v.y = p->pos.y + s;
    v.z = p->pos.z;
    grairflow_SetExternalLineParallel(o, &p->pos, &v);
    grairflow_SetLineParallelRadius(o, s * p->params.timebomb->airflow_radius);
}

void wnTimeBomb_UpdateAirflow(WnWork* p) {
    airflowUpdate(p);
}

void wnTimeBomb_CreateAirflow(WnWork* p) {
    HSD_GObj* o = grairflow_CreateExternalGobj(p->gobj);
    p->kind_tail.timebomb.airflow_gobj = o;
    airflowUpdate(p);
    grairflow_SetLineParallelStrengthRange(o, p->params.timebomb->airflow_strength_min, p->params.timebomb->airflow_strength_max);
}

void wnTimeBomb_Detach(WnWork* p) {
    HSD_JObj* jobj = p->joints[0];
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);
    Vec3 a;
    Vec3 b;
    p->pos.x = m[0][3];
    p->pos.y = m[1][3];
    p->pos.z = m[2][3];
    p->prev_pos = p->pos;
    a.x = m[0][2];
    a.y = m[1][2];
    a.z = m[2][2];
    b.x = m[0][1];
    b.y = m[1][1];
    b.z = m[2][1];
    wnSetOrientation(p, &a, &b);
    wnDetachFromOwner(p, 1);
}

void wnTimeBomb_UpdateFuse(WnWork* p) {
    WnTimeBombParams* q;
    f32 t;
    Vec3 v;
    if (p->kind_tail.timebomb.timer != 0) {
        p->kind_tail.timebomb.timer--;
        if (p->kind_tail.timebomb.tick_timer != 0) {
            p->kind_tail.timebomb.tick_timer--;
            if (p->kind_tail.timebomb.tick_timer == 0) {
                f32 r = HSD_JObjGetRotationZ(p->joints[6]);
                p->kind_tail.timebomb.tick_timer = p->params.timebomb->timer / p->params.timebomb->tick_count;
                r += p->kind_tail.timebomb.tick_angle;
                HSD_JObjSetRotationZ(p->joints[6], r);
            }
        }
        q = p->params.timebomb;
        t = (f32)(q->timer - p->kind_tail.timebomb.timer) / (f32)q->anim_rate_frames;
        if (t > 1.0f) {
            t = 1.0f;
        }
        p->kind_tail.timebomb.anim_rate = t * (q->anim_rate_end - q->anim_rate_start) + q->anim_rate_start;
        wnSetAnimRate(p, p->kind_tail.timebomb.anim_rate);
        if (p->kind_tail.timebomb.timer == 0) {
            wnStopSFX(p);
            if (efIsEffectKeyActive(p->kind_tail.timebomb.ground_effect_key) != 0) {
                efDestroyByKey(p->kind_tail.timebomb.ground_effect_key);
            }
            if (efIsEffectKeyActive(p->kind_tail.timebomb.air_effect_key) != 0) {
                efDestroyByKey(p->kind_tail.timebomb.air_effect_key);
            }
            wnSetState(p, 3, 0, 0.0f, 1.0f, 0.0f);
            wnClearAccelVel(p);
            p->model_hidden = 1;
            p->kind_tail.timebomb.effect_key = efRequest(p->gobj, EfKind_Timebombbreak, p->ef_group[0], 1, wnTimeBomb_BlastEffectCallback);
            p->kind_tail.timebomb.blast_scale = p->coll->slots->init.scale;
            p->kind_tail.timebomb.blast_scale_vel = 0.0f;
            p->kind_tail.timebomb.quake_scale = p->params.timebomb->quake_scale;
            p->kind_tail.timebomb.light_timer = p->params.timebomb->light_time;
            wnTimeBomb_CreateAirflow(p);
            p->kind_tail.timebomb.quake_key = efRequest(p->gobj, EfKind_QuakeLoopAll, p->ef_group[0], 0x1FE, 0, &p->pos);
            p->kind_tail.timebomb.light_fade = 0.0f;
            if (p->kind_tail.timebomb.area_light == NULL) {
                p->kind_tail.timebomb.area_light = lbarealight_CreateSphere(&p->params.timebomb->light);
                if (p->kind_tail.timebomb.area_light != NULL) {
                    v = *&p->pos;
                    v.y += p->params.timebomb->light_offset_y;
                    lbarealight_SetSpherePos(p->kind_tail.timebomb.area_light, &v);
                }
            }
            p->think = wnTimeBombBlast_Think;
            HurtData_BeginIntangibility(p->coll);
            p->own_weapons_can_hit = p->team_can_hit = 1;
        }
    }
}

BOOL wnTimeBomb_IsBlastAttached(HSD_GObj* g) {
    WnWork* p = g->user_data;
    if (p->state == 3 && p->attached) {
        return TRUE;
    }
    return FALSE;
}

void wnTimeBomb_LimitActive(void) {
    HSD_GObj* g;
    s32 n;
    WnWork* p;

    n = 0;
    for (g = plinklow_gobjs[14]; g != NULL; g = g->prev) {
        p = g->user_data;
        if (p->kind == 0xF && p->state != 0 && p->state != 3) {
            n++;
            if (n > p->params.timebomb->max_active && p->state != 4) {
                wnClearAccelVel(p);
                wnSetState(p, 4, 1, 0.0f, 1.0f, 0.0f);
                p->model_hidden = 1;
                if (efIsEffectKeyActive(p->kind_tail.timebomb.air_effect_key) != 0) {
                    efDestroyByKey(p->kind_tail.timebomb.air_effect_key);
                    p->kind_tail.timebomb.air_effect_key = 0;
                }
            }
        }
    }
}
