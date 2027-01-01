#include "types.h"
#include "game/flagbits.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "sysdolphin/baselib/random.h"
#include "game/itmap.h"
#include "game/itdata.h"
#include "game/hitcoll.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "msl/string.h"
#include "dolphin/mtxtypes.h"
#include "game/plclearcheckerlib.h"
#include "sysdolphin/baselib/mobj.h"
#include "game/clobject.h"
#include "sysdolphin/baselib/jobj.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itBox_StateTable[] = {
    { -1, { itBoxSpawn_Anim, itBoxSpawn_Phys, itBoxSpawn_Coll, NULL } },
    { 0, { itBoxGround_Anim, itBoxGround_Phys, itBoxGround_Coll, itBoxGround_PostColl } },
    { 0, { fn_80257860, fn_ItemGObj_ClampFallSpeed, fn_ItemGObj_BoxEnvColl, fn_802578C4 } },
    { 0, { itBoxFall_Anim, itBoxFall_Phys, itBoxFall_Coll, itBoxFall_PostColl } },
    { 0, { fn_itBoxHit_Anim, fn_itBoxHit_Phys, fn_itBoxHit_Coll, fn_itBoxHit_PostColl } },
};

ItKindDesc itBox_KindDesc = {
    itBox_StateTable, NULL, itBox_Create, itBox_CopyAttr, itBox_ReloadParam, itBox_Free, itBoxSpawn_Enter,
};

static inline s32 iabs(s32 x)
{
    return x < 0 ? -x : x;
}

static inline s32 randDiff(s32 a, s32 b)
{
    return HSD_Randi(iabs(b - a));
}

void itBox_Create(HSD_GObj* g) {
    ItWork* p = g->user_data;
    ItBoxParams* d = p->data->params;
    p->var_bumpable = 1;
    p->damage_cb = Box_OnTakeDamage;
    p->content_kind = -1;
    p->hp = d->hp_min + randDiff(d->hp_min, d->hp_max);
    Item_DisablePickup(g);
    p->var_no_pickup = 1;
    p->last_bounce_num = 0;
    itSetBounceStraight(p);
}

void itBox_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *(ItBoxParams*)p->kind_work = *(ItBoxParams*)p->data->params;
}

void itBox_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *(ItBoxParams*)p->kind_work = *(ItBoxParams*)p->data->params;
}

void itBox_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itBoxSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    HurtData_BeginIntangibility(p->coll);
    fn_Item_SetSpawned(p);
    Box_SetSpawnAlpha(p, 0.05f);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itBoxSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    if (Box_FadeAlpha(g) == 0) {
        Item_ShowModel(g);
        fn_Item_ReleaseBoxGeneratorSlot(p);
        if (p->coll_mode == 0) {
            itBoxGround_Enter(g);
            return;
        }
        itBoxFall_Enter(g);
    }
}

void itBoxSpawn_Phys(HSD_GObj* gobj)
{
}

void itBoxSpawn_Coll(HSD_GObj* gobj)
{
}

void itBoxGround_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    HurtData_EndIntangibility(p->coll);
    Item_ClearDespawnPauseFlag(p);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void Box_OnLandCallback(HSD_GObj* g) {
    ItWork* p = g->user_data;
    HSD_JObj* j = GObj_GetJObjAtIndex(g, 1);
    itSetGrounded(p);
    Item_AlignToGround(p, 5.0f, 1.0f);
    Item_ClearJObjMtxFlags(p, j);
    Item_ClearMotionAccelAndVelocity(p);
    HurtData_EndIntangibility(p->coll);
    Item_ClearDespawnPauseFlag(p);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itBoxGround_Anim(HSD_GObj* gobj)
{
}

void itBoxGround_Phys(HSD_GObj* g) {
    if (itIsEventActive(0x10) != 0 && Item_GetBoxContentKind(g) == -1) {
        ItWork* p = g->user_data;
        ItBoxParams* q = (ItBoxParams*)p->kind_work;
        Item_RotateOrientationAxes(p, 1, 0.017453292f * q->idle_spin_speed);
    }
}

void itBoxGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itBoxFall_Enter);
}

void itBoxGround_PostColl(HSD_GObj* gobj)
{
}

/* |hp - damage| */
static inline s32 hpLeft(ItWork* p)
{
    s32 d = p->hp - p->damage;
    if (d < 0) {
        d = -(p->hp - p->damage);
    }
    return d;
}

void Box_OnTakeDamage(HSD_GObj* g, HitDamage* hit)
{
    ItWork* p = g->user_data;
    ItBoxParams* q = (ItBoxParams*)p->kind_work;
    HSD_JObj* jobj = GObj_GetJObjAtIndex(g, 1);
    Vec3 fwd;
    Vec3 side;
    Vec3 n;
    Vec3 axis;
    f32 best;
    f32 dot;
    f32 r;
    f32 frame;
    s32 i;
    s32 d;
    HSD_JObj* model;

    Item_ShowModel(g);
    Item_SetDespawnPauseFlag(p);
    Item_ClearJObjMtxFlags(p, jobj);
    if (p->damage < p->hp) {
        fwd = p->forward;
        n = p->coll->damage.knockback_dir;
        lbvector_CrossNormalize(&p->up, &fwd, &side);
        r = lbvector_AngleBetween(&p->up, &n);
        if (0.0f == r || 3.1415927f == r) {
            memset(&n, 0, sizeof(Vec3));
        } else {
            lbvector_CrossNormalize(&p->up, &n, &axis);
            lbvector_CrossNormalize(&axis, &p->up, &n);
            lbvector_RotateAboutAxis(&n, &p->up, 3.1415927f);
        }
        if (0.0f == PSVECMag(&n)) {
            best = 0.0f;
        } else {
            best = 1.5707964f;
            for (i = 0; i < 4; i++) {
                r = lbvector_AngleBetween(&fwd, &n);
                if (r < best) {
                    best = r;
                    lbvector_CrossNormalize(&p->up, &fwd, &side);
                    dot = n.x * side.x + n.y * side.y + n.z * side.z;
                }
                lbvector_RotateAboutAxis(&fwd, &p->up, 1.5707964f);
            }
        }
        r = 57.29578f * best;
        if (r < 5.0f) {
            p->hit_tilt = 0.0f;
            p->hit_tilt_end = 0.0f;
            p->hit_tilt_speed = 0.0f;
            p->hit_tilt_decel = 0.0f;
            p->tilt_done = 1;
        } else {
            p->hit_tilt = 0.0f;
            p->hit_tilt_end = r;
            r = 1.0f + hit->taken / (f32)p->hp;
            p->hit_tilt_speed = q->hit_tilt_step;
            p->hit_tilt_decel = q->hit_tilt_decel * r;
            if (dot < 0.0f) {
                p->hit_tilt_decel *= -1.0f;
            }
            p->tilt_done = 0;
        }
        if (p->bounce_num != 0 && hit->taken >= (f32)q->var_relaunch_damage_min) {
            p->coll_mode = 3;
            p->vel.x = -p->gravity_dir.x * q->bounce_speed;
            p->vel.y = -p->gravity_dir.y * q->bounce_speed;
            p->vel.z = -p->gravity_dir.z * q->bounce_speed;
            p->accel.x = p->gravity_dir.x * q->bounce_accel;
            p->accel.y = p->gravity_dir.y * q->bounce_accel;
            p->accel.z = p->gravity_dir.z * q->bounce_accel;
            CityItem_SetShadowUpdate(p);
            itSetAirborne(p);
            p->landed = 0;
        } else if (p->is_airborne == 0) {
            p->landed = 1;
        } else {
            p->landed = 0;
            p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
            p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
            p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
        }
        frame = 0.0f;
        model = (HSD_JObj*)g->hsd_obj;
        r = (f32)p->damage / (f32)p->hp;
        if (r >= 0.25f) {
            frame += 1.0f;
        }
        if (r >= 0.5f) {
            frame += 1.0f;
        }
        if (r >= 0.75f || (f32)hpLeft(p) <= 1.0f) {
            frame += 1.0f;
        }
        p->damage_frame = frame;
        Item_ActionStateChange(g, 7, 0, p->damage_frame, 1.0f, 0.0f);
        HSD_JObjAnimAll(model);
        p->effect_key = Box_RequestHitEffect(g, 0);
        Box_PlayHitSFX(p);
        if (p->content_kind <= -1) {
            p->lifetime = itCommonParam->lifetime_min;
        }
        HurtData_UpdateIntangibility(p->coll, q->hurt_intangibility);
    } else {
        plIncrementBoxCollectNum(p->attacker_ply, p->kind);
        Box_Break(g);
    }
}

void fn_itBoxHit_Anim(HSD_GObj* gobj)
{
}

void fn_itBoxHit_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    ItBoxParams* q = (ItBoxParams*)p->kind_work;
    f32 d;
    if (!p->tilt_done) {
        if (p->hit_tilt <= p->hit_tilt_end) {
            d = q->hit_tilt_step;
            if (p->hit_tilt + d > p->hit_tilt_end) {
                d -= p->hit_tilt + d - p->hit_tilt_end;
            }
            if (p->hit_tilt_decel < 0.0f) {
                Item_RotateOrientationAxes(p, 1, -(0.017453292f * d));
            } else {
                Item_RotateOrientationAxes(p, 1, 0.017453292f * d);
            }
            p->hit_tilt_speed -= p->hit_tilt_decel;
            if (p->hit_tilt_speed < p->hit_tilt_decel) {
                p->hit_tilt_speed = p->hit_tilt_decel;
            }
            p->hit_tilt += p->hit_tilt_speed;
        } else {
            p->tilt_done = 1;
        }
    }
    if (!p->landed) {
        Item_ClampFallSpeed(p, q->fall_speed_max);
    }
}

void fn_itBoxHit_Coll(HSD_GObj* g) {
    ItWork* p = g->user_data;
    if (!p->landed && Item_UpdateEnvColl(g) == 1) {
        p->landed = 1;
    }
    if (p->tilt_done && p->landed) {
        Box_OnLandCallback(g);
    }
}

void fn_itBoxHit_PostColl(HSD_GObj* gobj)
{
}

void fn_80257860(HSD_GObj* gobj)
{
}

void fn_ItemGObj_ClampFallSpeed(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void fn_ItemGObj_BoxEnvColl(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, Box_OnLandCallback);
}

void fn_802578C4(HSD_GObj* gobj)
{
}

void itBoxFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    HurtData_EndIntangibility(p->coll);
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    itBoxFall_StartSpin(p, 0);
    Item_ActionStateChange(g, 6, 0, 0.0f, 1.0f, 0.0f);
}

void itBoxFall_Anim(HSD_GObj* gobj)
{
}

void itBoxFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itBoxFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, Box_OnLandCallback);
}

void itBoxFall_PostColl(HSD_GObj* gobj)
{
    Vec3 a;
    Vec3 b;
    Vec3 c;
    ItWork* it = gobj->user_data;
    HSD_JObj* jobj = GObj_GetJObjAtIndex(gobj, 1);
    f32 len;

    if (it->last_bounce_num != it->bounce_num) {
        if (it->last_bounce_num == 0) {
            it->spin_step *= -((ItBoxParams*)it->kind_work)->bounce_spin_damp;
        } else {
            it->spin_step *= -1.0f;
        }
        itBoxFall_StartSpin(it, 1);
        len = fn_itGetBoxSpinSpeedMin(it);
        if (PSVECMag(&it->vel) < len) {
            it->var_tilting = 0;
        }
        it->last_bounce_num = it->bounce_num;
    }
    if (it->var_tilting) {
        a = it->up;
        b = it->forward;
        lbvector_CrossNormalize(&a, &b, &c);
        lbvector_RotateAboutAxis(&b, &a, 0.017453292f * it->fall_yaw);
        lbvector_NormalizeWithAxisFallback(&b, &b);
        lbvector_RotateAboutAxis(&b, &c, 0.017453292f * it->fall_tilt);
        lbvector_NormalizeWithAxisFallback(&b, &b);
        lbvector_CrossNormalize(&c, &b, &a);
        it->fall_tilt = it->fall_tilt + it->spin_step;
        if (it->fall_tilt >= 360.0f) {
            it->fall_tilt = (s32)it->fall_tilt % 360;
        }
        if (it->fall_tilt <= 0.0f) {
            it->fall_tilt += 360.0f;
        }
        Item_SetJObjOrientation(it, jobj, &a, &b);
    } else if (it->last_bounce_num != -1) {
        Item_ClearJObjMtxFlags(it, jobj);
        it->last_bounce_num = -1;
    }
}

static inline void __bi1(ItBoxParams* r, s32 lo, ItWork* p, s32 idx) {
    s32 span;
    s32 v;
    span = r->fall_spin_max - lo;
    if (span < 0) {
        span = -(r->fall_spin_max - lo);
    }
    p->fall_tilt = 0.0f;
    if (HSD_Randi(2) != 0) {
        v = -HSD_Randi(0x2D);
    } else {
        v = HSD_Randi(0x2D);
    }
    p->fall_yaw = (f32)v;
    p->x390 = 0.0f;
    if (idx == 0) {
        if (HSD_Randi(2) != 0) {
            v = -(lo + HSD_Randi(span));
        } else {
            v = lo + HSD_Randi(span);
        }
        p->spin_step = (f32)v;
    }
}

void itBoxFall_StartSpin(ItWork* p, s32 idx) {
    ItBoxParams* r = p->data->params;
    s32 lo;
    
    

    GObj_GetJObjAtIndex(p->gobj, 1);
    lo = r->fall_spin_min;
    __bi1(r, lo, p, idx);
    p->var_tilting = 1;
}

void Box_SetSpawnAlpha(ItWork* p, f32 alpha_step) {
    Item_ShowModel(p->gobj);
    p->alpha = 0.0f;
    p->alpha_step = alpha_step;
    Box_ApplyAlpha(p->gobj->hsd_obj, p->alpha);
}

void Box_ApplyAlpha(HSD_JObj* j, f32 a) {
    HSD_DObj* d;
    for (; j; j = j->child) {
        for (d = j->u.dobj; d; d = d->next) {
            if (d->mobj != NULL) {
                HSD_MObjSetFlags(d->mobj, 0x40000000);
                HSD_MObjSetAlpha(d->mobj, a);
            }
        }
        if (j->next != NULL) {
            Box_ApplyAlpha(j->next, a);
        }
    }
}

void Box_ClearAlpha(HSD_JObj* j) {
    HSD_DObj* d;
    for (; j; j = j->child) {
        for (d = j->u.dobj; d; d = d->next) {
            if (d->mobj != NULL) {
                HSD_MObjClearFlags(d->mobj, 0x40000000);
                HSD_MObjSetAlpha(d->mobj, 1.0f);
            }
        }
        if (j->next != NULL) {
            Box_ClearAlpha(j->next);
        }
    }
}

s32 Box_FadeAlpha(HSD_GObj* g) {
    ItWork* p = g->user_data;
    if (p->alpha < 1.0f) {
        Box_ApplyAlpha(g->hsd_obj, p->alpha);
        p->alpha = p->alpha + p->alpha_step;
        return 1;
    }
    Box_ClearAlpha(g->hsd_obj);
    return 0;
}
