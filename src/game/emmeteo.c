#include "types.h"
#include "game/sfxid.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"
#include "game/efdata.h"
#include "game/flagbits.h"
#include "game/lbvector.h"
#include "game/lbarealight.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/debug.h"
#include "game/efrequest.h"
#include "game/efglobal.h"
#include "sysdolphin/baselib/random.h"
#include "game/enemy.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/itdata.h"
#include "game/gryakulib.h"
#include "game/greventgenerator.h"
#include "game/lbkdtree.h"
#include "game/lbquake.h"
#include "game/simpleshadow.h"
#include "game/clobject.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/vecinline.h"

#define SETST(n, A, B) Enemy_ActionStateChange(p, n, A, 0, B, A)
#define ST3(n) SETST(n, 0.0f, 1.0f)

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emMeteo_StateTable[] = {
    { -1, { emMeteoSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emMeteoFall_Anim, NULL, emMeteoFall_Coll, emMeteo_UpdateShadow } },
    { 15, { emMeteoHit_Anim, NULL, emMeteoHit_Coll, emMeteo_UpdateShadow } },
    { 16, { emMeteoLanding_Anim, NULL, emMeteoLanding_Coll, emMeteo_UpdateShadow } },
};

EmKindDesc emMeteo_KindDesc = {
    emMeteo_StateTable, NULL, emMeteo_Create, emMeteo_CopyAttr, emMeteo_ReloadParam, emMeteo_Free, emMeteoSpawn_Enter, NULL, NULL, fn_emMeteo_Resume,
};

void emMeteo_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    EventActor_DisableRendering(p->gobj);
    p->damage_cb = p->var_default_damage_cb = emMeteo_OnDamage;
    Enemy_Hide(p->gobj);
    p->kind_tail.meteo.area_light = 0;
    p->kind_tail.meteo.xB78 = 0;
}

void emMeteo_CopyAttr(EmWork* p) {
    *p->kind_work.meteo = *p->data->params.meteo;
}

void emMeteo_ReloadParam(EmWork* p) {
    *p->kind_work.meteo = *p->data->params.meteo;
}

void emMeteo_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void fn_emMeteo_Resume(EmWork* em) {
    Meteor_BehaviorInit(em);
}

void emMeteoSpawn_Enter(EmWork* p) {
    Enemy_FreeEnvSphere(p);
    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    p->ground_or_air = 1;
    EventActor_DisableRendering(p->gobj);
    ST3(0xE);
    p->kind_tail.meteo.start_pos = p->pos;
    p->kind_tail.meteo.in_bounds = 0;
}

void emMeteoSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    p->kind_tail.meteo.xB48 = 0;
    Meteor_BehaviorInit(p);
}

void Meteor_BehaviorInit(EmWork* em) {
    EmWork* p = em;
    EmMeteoParams* prm;
    f32 ang;
    Vec3 v;
    f32 b;
    f32 a;

    prm = p->data->params.meteo;
    Enemy_ClearAccelAndVelocity(em);
    EventActor_DisableRendering(p->gobj);
    Enemy_ActionStateChange(em, 0xF, 0.0f, 0, 1.0f, 0.0f);
    grEventMeteor_GetFallParam((u8)p->spawn_param, &p->kind_tail.meteo.height, &b, &a);
    grEventMeteor_GetAngle((p->spawn_param >> 8) & 0xFF, &a);
    ang = 0.017453292f * (f32)((u32)p->spawn_param >> 22);
    p->dir = var_emFwdVec;
    p->up = var_emUpVec;
    if (0.0f == a) {
        p->pos.y = p->kind_tail.meteo.start_pos.y + p->kind_tail.meteo.height;
        p->vel.y = -b;
    } else {
        lbvector_RotateAboutAxis(&p->dir, &p->up, ang);
        lbvector_CrossNormalize(&p->up, &p->dir, &v);
        lbvector_RotateAboutAxis(&p->up, &v, a);
        vecScale(&p->vel, &p->up, -b);
        vecAddScaled(&p->pos, &p->up, p->kind_tail.meteo.height);
        lbvector_CrossNormalize(&v, &p->up, &p->dir);
    }
    p->kind_tail.meteo.timer = 0;
    Meteor_CreateAreaLight(em, 0);
    p->kind_tail.meteo.model_scale.x = p->kind_tail.meteo.model_scale.y = p->kind_tail.meteo.model_scale.z = prm->model_scale;
    p->kind_tail.meteo.sfx_played = 0;
    EventActor_SharedUpdate(em);
    clobject_RefreshSegmentsAndSlots(p->coll);
}

void emMeteoFall_Anim(EmWork* p) {
    if (p->kind_tail.meteo.sfx_played == 0 && p->pos.y < 4e+02f) {
        Enemy_PlaySFXWithVolume(p, SFX_event_meteo_lp, 0xFF, 1);
        p->kind_tail.meteo.sfx_played = 1;
    }
}

void emMeteoFall_Coll(EmWork* p) {
    EmMeteoParams* prm;
    s32 n;
    f32 r;
    Vec3 v;

    prm = p->data->params.meteo;
    if (p->kind_tail.meteo.in_bounds == 0) {
        n = 0;
        r = p->attr.sphere_radius * p->scale;
        if (-3e+02f < p->pos.x + r && p->pos.x - r < 1e+02f) {
            n = 1;
        }
        if (-2e+02f < p->pos.z + r && p->pos.z - r < 2e+02f) {
            n++;
        }
        if (n == 2) {
            if (p->pos.y + r < 2.5e+02f) {
                p->kind_tail.meteo.in_bounds = 1;
            }
        } else {
            if (p->pos.y + r < 5e+02f) {
                p->kind_tail.meteo.in_bounds = 1;
            }
        }
        if (p->kind_tail.meteo.in_bounds != 0) {
            Enemy_AllocEnvSphere(p);
            Enemy_InitEnvSphere(p);
            p->coll_response = 1;
            p->pass.var_moving = 1;
            Enemy_SetEnvFaceEnabled(p, 1);
        }
    }
    if (p->kind_tail.meteo.in_bounds != 0) {
        Enemy_UpdateEnvColl(p);
        if (Enemy_HasEnvContact(p)) {
            Meteor_HitTransition(p);
        }
    }
    v = var_emZeroVec;
    switch (p->kind_tail.meteo.timer) {
    case 2:
        Enemy_RequestEffect(p, EfKind_P_1_MeteoA, 0, -1, &v, &v, prm->effect_scale);
        break;
    case 6:
        Enemy_RequestEffect(p, EfKind_P_1_MeteoB, 0, -1, &v, &v, prm->effect_scale);
        break;
    }
    p->kind_tail.meteo.timer = (p->kind_tail.meteo.timer + 1) % 8;
}

void emMeteo_UpdateShadow(EmWork* p) {
    Vec3 pos;
    Vec3 out;
    Vec3 d;
    Vec3 s;
    f32 len;
    f32 lim;
    f32 t;

    pos = p->pos;
    Enemy_GetPointBelow(&pos, &out);
    SimpleShadow_SetEndpoints(p->shadow_gobj, &pos, &out);
    SimpleShadow_SetUp(p->shadow_gobj, &var_emFwdVec);
    d.x = pos.x - p->kind_tail.meteo.start_pos.x;
    d.y = pos.y - p->kind_tail.meteo.start_pos.y;
    d.z = pos.z - p->kind_tail.meteo.start_pos.z;
    len = PSVECMag(&d);
    switch (p->state) {
    case 0xF:
        lim = 0.8f * p->kind_tail.meteo.height;
        if (lim < 0.0f) {
            lim = -lim;
        }
        if (len < lim && p->visible != 0) {
            t = (lim - len) / lim;
            s = var_emUpVec;
            { f32 k = p->data->attr->effect_scale * (p->scale * p->hold_scale); s.x = s.y = s.z = k * t; }
            SimpleShadow_SetExtents(p->shadow_gobj, &s);
            EventActor_SetShadowActive(p);
        } else {
            s.x = s.y = s.z = 1.0f;
            SimpleShadow_SetExtents(p->shadow_gobj, &s);
            EventActor_ClearShadowActive(p);
        }
        break;
    default:
        s.x = s.y = s.z = 1.0f;
        SimpleShadow_SetExtents(p->shadow_gobj, &s);
        EventActor_ClearShadowActive(p);
        break;
    }
    if (p->kind_tail.meteo.area_light != NULL) {
        lbarealight_SetSpherePos(p->kind_tail.meteo.area_light, &p->pos);
        lbarealight_SetSphereRadius(p->kind_tail.meteo.area_light, p->kind_tail.meteo.model_scale.x * (p->data->attr->effect_scale * (p->scale * p->hold_scale)));
    }
}

void Meteor_HitTransition(EmWork* o) {
    Vec3 v;
    EmMeteoParams* d;
    f32 s;

    d = o->data->params.meteo;
    v = o->vel;
    lbvector_NormalizeWithAxisFallback(&v, &v);
    s = d->fall_speed_scale * (0.1f * (o->data->attr->size * o->scale)) / (f32)d->impact_frames;
    o->vel.x = v.x * s;
    o->vel.y = v.y * s;
    o->vel.z = v.z * s;
    Enemy_ActionStateChange(o, 0x10, o->frame, 0, 0.2f, 0.0f);
    EventActor_DisableRendering(o->gobj);
    HurtData_BeginIntangibility(o->coll);
    o->kind_tail.meteo.model_scale.x = o->kind_tail.meteo.model_scale.y = o->kind_tail.meteo.model_scale.z = d->model_scale;
    o->kind_tail.meteo.timer = 0;
    Enemy_ApplyColAnim(o, 0x1d, d->impact_frames);
    o->effect_key = efRequest(o->gobj, EfKind_QuakeLoopAll, o->ef_group[0], 0x1fe, 0, &o->pos);
    if (o->effect_key != 0) {
        lbQuakeSetSrcScale(o->effect_key, 255.0f, 255.0f);
    }
}

void emMeteoHit_Anim(EmWork* p)
{
}

void emMeteoHit_Coll(EmWork* p) {
    EmMeteoParams* prm = p->data->params.meteo;
    p->kind_tail.meteo.timer++;
    if (p->kind_tail.meteo.timer > prm->impact_frames) {
        if (p->effect_key != 0) {
            efDestroyByKey(p->effect_key);
        }
        Enemy_ResetColAnim(p);
        Meteor_Landing(p);
    }
}

void emMeteo_OnDamage(EmWork* p, HitDamage* damage) {
    if ((f32)p->damage_total >= (f32)p->attr.hp_threshold) {
        Enemy_PlaySFX(p, SFX_cheer_kansei_m, 0);
        Meteor_Landing(p);
    } else {
        Enemy_PlaySFX(p, SFX_cheer_doyo_s, 0);
        Enemy_ApplyColAnim(p, 0x1c, 0x14);
    }
}

void Meteor_Landing(EmWork* p) {
    EmMeteoParams* prm;
    s32 i;
    Vec3 v;

    prm = p->data->params.meteo;
    Enemy_ClearAccelAndVelocity(p);
    ST3(0x11);
    EventActor_DisableRendering(p->gobj);
    HurtData_BeginIntangibility(p->coll);
    Enemy_Hide(p->gobj);
    emMeteo_ThrowItems(p);
    v = var_emZeroVec;
    Enemy_RequestEffect(p, EfKind_P_1_MeteoBreakA, 0, -1, &v, &v, prm->effect_scale);
    Enemy_RequestEffect(p, EfKind_P_1_MeteoBreakB, 0, -1, &v, &v, prm->effect_scale);
    Enemy_StopSFX(p, 0);
    p->kind_tail.meteo.timer = 0;
    p->kind_tail.meteo.model_scale.x = p->kind_tail.meteo.model_scale.y = p->kind_tail.meteo.model_scale.z = prm->model_scale;
    p->kind_tail.meteo.effect_key = efRequest(p->gobj, EfKind_Timebombbreak, p->ef_group[0], 1, emMeteoLandEffect_OnCreate);
    for (i = 0; i < 4; i++) {
        if (EnemyActor_DistToPlayer(i, &p->pos) < prm->rumble_dist) {
            EnemyActor_RumblePlayer(i, 4, 0x1E);
        }
    }
    Meteor_DestroyAreaLight(p);
    Meteor_CreateAreaLight(p, 1);
    gryakulib_BreakNearbyCityTargets(&p->pos, p->data->attr->effect_scale * (p->scale * p->hold_scale));
}

void emMeteoLanding_Anim(EmWork* p) {
    EmMeteoParams* prm = p->data->params.meteo;
    if (p->kind_tail.meteo.timer < prm->xC + prm->x10 && p->kind_tail.meteo.area_light != NULL) {
        lbarealight_SetSpherePos(p->kind_tail.meteo.area_light, &p->pos);
        lbarealight_SetSphereRadius(p->kind_tail.meteo.area_light, p->kind_tail.meteo.model_scale.x * (p->data->attr->effect_scale * (p->scale * p->hold_scale)));
    }
}

void emMeteoLanding_Coll(EmWork* p) {
    p->kind_tail.meteo.timer++;
    if (efIsEffectKeyActive(p->kind_tail.meteo.effect_key) == 0) {
        if (p->kind_tail.meteo.area_light != NULL) {
            Meteor_DestroyAreaLight(p);
        }
        Enemy_DestroyStateEfGroup(p);
        Enemy_DestroyEfGroup(p);
        if (p->kind_tail.meteo.xB78 != NULL) {
            HSD_GObjFree(p->kind_tail.meteo.xB78);
        }
        EventActor_Destroy(p->gobj);
    }
}

/* efRequest callback of the meteo model effect (Meteor_HitTransition): scales the model like emMeteoLandEffect_Think
   and follows the owner's first joint. g is the argument once more, for the original's registers. */
void emMeteoLandEffect_OnCreate(EfObj* arg)
{
    EfObj* g;
    Vec3 v;
    EfUser* q;
    EmWork* p;
    HSD_JObj* jobj;
    f32 s;

    g = (EfObj*)(u32)arg;
    q = g->u.gobj->user_data;
    p = g->owner->user_data;
    jobj = GObj_GetJObjAtIndex(g->u.gobj, 1);
    q->blast.joint = GObj_GetJObjAtIndex(g->u.gobj, 4);
    s = 8.0f * (p->data->attr->effect_scale * (p->scale * p->hold_scale));
    v.z = s;
    v.y = s;
    v.x = s;
    HSD_JObjSetScale(jobj, &v);
    HSD_JObjSetScale(q->blast.joint, &v);
    HSD_GObj_SetupProc(g->u.gobj, emMeteoLandEffect_Think, 0xB);
    EffectModel_AttachToJObj(g, p->joints[0], 1);
}

void emMeteoLandEffect_Think(HSD_GObj* gobj) {
    EfUser* p = gobj->user_data;
    HSD_JObj* jobj = p->blast.joint;
    EmWork* q = p->ep->owner->user_data;
    Vec3 scale;
    f32 s;

    s = q->data->attr->effect_scale * (q->scale * q->hold_scale);
    scale.x = q->kind_tail.meteo.model_scale.x * s;
    scale.y = q->kind_tail.meteo.model_scale.y * s;
    scale.z = q->kind_tail.meteo.model_scale.z * s;
    HSD_JObjSetScale(jobj, &scale);
}

void emMeteo_ThrowItems(EmWork* o) {
    Vec3 v;
    EmMeteoParams* d;
    s32 i;
    s32 count;
    s32 id;
    f32 s;
    f32 a;

    d = o->data->params.meteo;
    count = ((u32)o->spawn_param >> 16) & 0x3f;
    v = o->dir;
    v.y = 0.0f;
    a = 6.283185307179586 * HSD_Randf();
    lbvector_RotateAboutAxis(&v, &var_emUpVec, a);
    lbvector_NormalizeWithAxisFallback(&v, &v);
    s = 0.017453292f * (f32)d->var_item_angle;
    for (i = 0; i < count; i++) {
        id = CityItem_GetEventItem(2);
        if (id != -1) {
            lbvector_RotateAboutAxis(&v, &var_emUpVec, 6.283185307179586 / (f32)count);
            itlib_SpawnThrowItemWithPickupWait(id, 6, &o->pos, &v, 1, s, 0.05f * o->coll_scale + d->item_speed_add);
        }
    }
}

void Meteor_CreateAreaLight(EmWork* p, s32 flag) {
    EmMeteoParams* t = p->data->params.meteo;
    if (flag == 0) {
        p->kind_tail.meteo.area_light = lbarealight_CreateSphere(&t->light0);
    } else {
        p->kind_tail.meteo.area_light = lbarealight_CreateSphere(&t->light1);
    }
    if (p->kind_tail.meteo.area_light != NULL) {
        lbarealight_SetSpherePos(p->kind_tail.meteo.area_light, &p->pos);
        lbarealight_SetSphereRadius(p->kind_tail.meteo.area_light, p->kind_tail.meteo.model_scale.x * (p->data->attr->effect_scale * (p->scale * p->hold_scale)));
    }
}

void Meteor_DestroyAreaLight(EmWork* p) {
    if (p->kind_tail.meteo.area_light != NULL) {
        lbarealight_FreeSphere(p->kind_tail.meteo.area_light);
        p->kind_tail.meteo.area_light = NULL;
    }
}
