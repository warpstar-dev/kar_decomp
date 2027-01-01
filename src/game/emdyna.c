#include "game/enemy.h"
#include "game/sfxid.h"
#include "game/lbarealight.h"
#include "game/itdata.h"
#include "types.h"
#include "game/mpcoll.h"
#include "game/emwork.h"
#include "game/efrequest.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/mtxtypes.h"
#include "game/hitcoll.h"
#include "game/grcoll.h"
#include "game/lbairride.h"
#include "game/clobject.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnlib.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/efdata.h"
#include "game/rider.h"
#include "game/gryakulib.h"
#include "game/lbarealightzone.h"
#include "game/simpleshadow.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emDyna_StateTable[] = {
    { -1, { emDynaSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emDynaDescend_Anim, NULL, emDynaDescend_Coll, emDyna_UpdateShadow } },
    { 15, { emDynaLand_Anim, NULL, emDynaLand_Coll, emDyna_UpdateShadow } },
    { 16, { emDynaIdle_Anim, NULL, emDynaIdle_Coll, emDyna_UpdateShadow } },
    { 17, { fn_emDynaIdleAction_Anim, NULL, emDynaIdle_Coll, emDyna_UpdateShadow } },
    { 18, { emDynaLeave_Anim, NULL, emDynaLeave_Coll, emDyna_UpdateShadowAtJoint } },
    { 19, { NULL, NULL, emDynaFlyAway_Coll, emDyna_UpdateShadow } },
    { 20, { emDynaDamage_Anim, NULL, emDynaDamage_Coll, emDyna_UpdateShadow } },
};

EmKindDesc emDyna_KindDesc = {
    emDyna_StateTable, NULL, emDyna_Create, emDyna_CopyAttr, emDyna_ReloadParam, emDyna_Free, emDynaSpawn_Enter, NULL, NULL, fn_emDyna_Resume,
};

void emDyna_Create(EmWork* p) {
    EmDynaParams* prm = p->data->params.dyna;
    Enemy_SnapToGround(p, p->attr.ground_offset);
    EventActor_DisableRendering(p->gobj);
    p->damage_cb = p->var_default_damage_cb = emDyna_OnDamage;
    Enemy_Hide(p->gobj);
    p->kind_tail.dyna.area_light = NULL;
    p->kind_tail.dyna.area_light = lbarealight_CreateLine(&prm->light);
}

void emDyna_CopyAttr(EmWork* p) {
    *p->kind_work.dyna = *p->data->params.dyna;
}

void emDyna_ReloadParam(EmWork* p) {
    *p->kind_work.dyna = *p->data->params.dyna;
}

void emDyna_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void fn_emDyna_Resume(EmWork* p) {
    emDynaIdle_Enter(p);
}

/* The damage-total test of the Dyna Blade states (count_limit <= 0), a plain static: compiled here, so its int-to-float
 * magic heads the pool ahead of emDynaSpawn_Enter's literals; inlined into its six callers, the unreferenced copy stripped
 * by the linker. */
static BOOL damageAtThreshold(EmWork* fp) {
    return (f32)fp->damage_total >= (f32)fp->attr.hp_threshold;
}

void emDynaSpawn_Enter(EmWork* p) {

    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    p->ground_or_air = 1;
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.dyna.home_pos = p->pos;
}

void emDynaSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    p->kind_tail.dyna.hit_count = 0;
    p->kind_tail.dyna.exit_mode = 0;
    emDynaDescend_Enter(p);
}

void emDynaDescend_Enter(EmWork* p) {
    EmDynaParams* prm = p->data->params.dyna;
    f32 t;
    f32 h;
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    HurtData_BeginIntangibility(p->coll);
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    t = Enemy_GetJointAnimEndFrame(p);
    t = t * p->attr.max_fall_speed;
    h = t * (1.0f + prm->height / t);
    p->pos.y = p->kind_tail.dyna.home_pos.y + h;
    p->vel.y = -p->attr.max_fall_speed;
    p->kind_tail.dyna.var_stay_frames = p->kind_tail.dyna.frames = p->kind_tail.dyna.xB5A = 0;
    EventActor_SharedUpdate(p);
    clobject_RefreshSegmentsAndSlots(p->coll);
}

void emDynaDescend_Anim(EmWork* p) {
    HurtData_BeginIntangibility(p->coll);
}

void emDynaDescend_Coll(EmWork* p) {
    if (p->pos.y <= p->kind_tail.dyna.home_pos.y) {
        Enemy_ClearAccelAndVelocity(p);
        p->pos = p->kind_tail.dyna.home_pos;
        if (EventActor_JObjCheck(p)) {
            emDynaLand_Enter(p);
        }
    }
    p->kind_tail.dyna.frames++;
}

void emDyna_UpdateShadow(EmWork* p) {
    emDyna_UpdateShadowAt(p, (Vec3*)(&p->pos));
}

void emDyna_UpdateShadowAtJoint(EmWork* p) {
    Vec3 v;
    JObj_GetWorldPosition(p->joints[1], 0, &v);
    emDyna_UpdateShadowAt(p, &v);
}

void emDyna_UpdateShadowAt(EmWork* p, Vec3* in)
{
    Vec3 c;
    Vec3 b;
    Vec3 pos;
    Vec3 scale;
    EmDynaParams* prm = p->data->params.dyna;
    f32 dist;
    f32 r;
    f32 v;

    p->kind_tail.dyna.volume_scale = -1.0f;
    p->kind_tail.dyna.var_shadow_dist = -1.0f;
    pos = *in; b = *in; c = *in;
    pos.y = p->kind_tail.dyna.home_pos.y;
    c.y += 3e+01f;
    b.y -= 2e+03f;
    SimpleShadow_SetEndpoints(p->shadow_gobj, &c, &b);
    SimpleShadow_SetUp(p->shadow_gobj, &var_emFwdVec);
    dist = PSVECDistance(&c, &pos);
    r = 0.8f * prm->height;
    if (r < 0.0f) {
        r = -r;
    }
    if (dist < r) {
        p->kind_tail.dyna.volume_scale = p->data->attr->effect_scale * (p->scale * p->hold_scale) * ((r - dist) / r);
        p->kind_tail.dyna.var_shadow_dist = dist;
        p->kind_tail.dyna.var_shadow_pos = c;
        scale.x = scale.y = scale.z = p->kind_tail.dyna.volume_scale;
        SimpleShadow_SetExtents(p->shadow_gobj, &scale);
        EventActor_SetShadowActive(p);
        if (p->kind_tail.dyna.area_light != NULL) {
            lbarealight_SetLinePos(p->kind_tail.dyna.area_light, &c, &b);
            lbarealight_SetLineRadius(p->kind_tail.dyna.area_light, 0.5f * p->kind_tail.dyna.volume_scale);
        }
    } else {
        scale.x = scale.y = scale.z = 1.0f;
        SimpleShadow_SetExtents(p->shadow_gobj, &scale);
        EventActor_ClearShadowActive(p);
        if (p->kind_tail.dyna.area_light != NULL) {
            lbarealight_SetLinePos(p->kind_tail.dyna.area_light, &c, &b);
            lbarealight_SetLineRadius(p->kind_tail.dyna.area_light, 0.5f * (p->data->attr->effect_scale * (p->scale * p->hold_scale)));
        }
    }
}

void emDynaLand_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.dyna.state_frame = 0;
}

void emDynaLand_Anim(EmWork* p) {
    EmDynaParams* prm;
    s32 i;
    prm = p->data->params.dyna;
    if (p->kind_tail.dyna.state_frame == 5) {
        for (i = 0; i < 4; i++) {
            if (EnemyActor_DistToPlayer(i, (Vec3*)(&p->pos)) < prm->shock_radius) {
                EnemyActor_RumblePlayer(i, 4, 0x1E);
            }
        }
        gryakulib_BreakNearbyCityTargets((Vec3*)(&p->pos), p->data->attr->effect_scale * (p->scale * p->hold_scale));
    }
    if (EventActor_JObjCheck(p)) {
        emDynaIdle_Enter(p);
    }
}

void emDynaLand_Coll(EmWork* p) {
    p->kind_tail.dyna.frames++;
    p->kind_tail.dyna.state_frame++;
}

void emDynaIdle_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
    HurtData_EndIntangibility(p->coll);
}

void emDynaIdle_Anim(EmWork* fp) {
    EmDynaParams* info;
    s32 done;
    s32 n;

    if (EventActor_JObjCheck(fp) == 0) {
        return;
    }
    done = 0;
    info = fp->data->params.dyna;
    if ((u32)fp->kind_tail.dyna.frames >= fp->spawn_param || fp->kind_tail.dyna.var_stay_frames >= info->var_max_stay_frames) {
        done = 1;
        fp->kind_tail.dyna.exit_mode = 0;
    } else {
        n = info->count_limit;
        if (n <= 0) {
            if (damageAtThreshold(fp)) {
                fp->damage_total = 100000;
                Enemy_PlaySFX(fp, SFX_cheer_kansei_l, 0);
                fp->kind_tail.dyna.exit_mode = done = 1;
            }
        } else if (fp->kind_tail.dyna.hit_count >= n) {
            fp->damage_total = 100000;
            Enemy_PlaySFX(fp, SFX_cheer_kansei_l, 0);
            fp->kind_tail.dyna.exit_mode = done = 1;
        }
    }
    if (done) {
        emDynaLeave_Enter(fp);
        return;
    }
    if (HSD_Randi(6) == 0) {
        Enemy_ClearAccelAndVelocity(fp);
        Enemy_ActionStateChange(fp, 0x12, 0.0f, 0, 1.0f, 0.0f);
    }
}

void fn_emDynaIdleAction_Anim(EmWork* fp) {
    EmDynaParams* info;
    s32 done;
    s32 n;

    if (EventActor_JObjCheck(fp) == 0) {
        return;
    }
    done = 0;
    info = fp->data->params.dyna;
    if ((u32)fp->kind_tail.dyna.frames >= fp->spawn_param || fp->kind_tail.dyna.var_stay_frames >= info->var_max_stay_frames) {
        done = 1;
        fp->kind_tail.dyna.exit_mode = 0;
    } else {
        n = info->count_limit;
        if (n <= 0) {
            if (damageAtThreshold(fp)) {
                fp->damage_total = 100000;
                Enemy_PlaySFX(fp, SFX_cheer_kansei_l, 0);
                fp->kind_tail.dyna.exit_mode = done = 1;
            }
        } else if (fp->kind_tail.dyna.hit_count >= n) {
            fp->damage_total = 100000;
            Enemy_PlaySFX(fp, SFX_cheer_kansei_l, 0);
            fp->kind_tail.dyna.exit_mode = done = 1;
        }
    }
    if (done) {
        emDynaLeave_Enter(fp);
        return;
    }
    Enemy_ClearAccelAndVelocity(fp);
    Enemy_ActionStateChange(fp, 0x11, 0.0f, 0, 1.0f, 0.0f);
    HurtData_EndIntangibility(fp->coll);
}

void emDynaIdle_Coll(EmWork* p) {
    p->kind_tail.dyna.frames++;
    p->kind_tail.dyna.var_stay_frames++;
}

void emDynaLeave_Enter(EmWork* p) {
    EmDynaParams* prm = p->data->params.dyna;
    Enemy_ClearAccelAndVelocity(p);
    EventActor_DisableRendering(p->gobj);
    HurtData_BeginIntangibility(p->coll);
    Enemy_ActionStateChange(p, 0x13, 0.0f, 0, 1.0f, 0.0f);
    p->kind_tail.dyna.joint_pos_prev = p->pos;
    p->kind_tail.dyna.joint_pos = p->kind_tail.dyna.joint_pos_prev;
    p->kind_tail.dyna.joint_vel_prev = var_emUpVec;
    p->kind_tail.dyna.joint_vel = p->kind_tail.dyna.joint_vel_prev;
    p->kind_tail.dyna.joint_accel = var_emUpVec;
    switch (p->kind_tail.dyna.exit_mode) {
    case 0:
        Enemy_ApplyColAnim(p, 0x1F, prm->colanim_life);
        break;
    case 1:
        break;
    }
    p->up.x = 0.0f;
    p->up.y = 1.0f;
    p->up.z = 0.0f;
}

void emDynaLeave_Anim(EmWork* p) {
    f32 s;
    if (EventActor_JObjCheck(p)) {
        emDynaFlyAway_Enter(p);
    }
    p->kind_tail.dyna.joint_pos_prev = p->kind_tail.dyna.joint_pos;
    p->kind_tail.dyna.joint_vel_prev = p->kind_tail.dyna.joint_vel;
    HSD_JObjGetTranslation(p->joints[1], &p->kind_tail.dyna.joint_pos);
    s = p->scale;
    p->kind_tail.dyna.joint_pos.x = p->kind_tail.dyna.joint_pos.x * s;
    p->kind_tail.dyna.joint_pos.y = p->kind_tail.dyna.joint_pos.y * s;
    p->kind_tail.dyna.joint_pos.z = p->kind_tail.dyna.joint_pos.z * s;
    p->kind_tail.dyna.joint_vel.x = p->kind_tail.dyna.joint_pos.x - p->kind_tail.dyna.joint_pos_prev.x;
    p->kind_tail.dyna.joint_vel.y = p->kind_tail.dyna.joint_pos.y - p->kind_tail.dyna.joint_pos_prev.y;
    p->kind_tail.dyna.joint_vel.z = p->kind_tail.dyna.joint_pos.z - p->kind_tail.dyna.joint_pos_prev.z;
    p->kind_tail.dyna.joint_accel.x = p->kind_tail.dyna.joint_vel.x - p->kind_tail.dyna.joint_vel_prev.x;
    p->kind_tail.dyna.joint_accel.y = p->kind_tail.dyna.joint_vel.y - p->kind_tail.dyna.joint_vel_prev.y;
    p->kind_tail.dyna.joint_accel.z = p->kind_tail.dyna.joint_vel.z - p->kind_tail.dyna.joint_vel_prev.z;
}

void emDynaLeave_Coll(EmWork* p)
{
}

void emDynaFlyAway_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    EventActor_DisableRendering(p->gobj);
    HurtData_BeginIntangibility(p->coll);
    Enemy_ActionStateChange(p, 0x14, 0.0f, 0, 1.0f, 0.0f);
    p->pos.x = p->pos.x + p->kind_tail.dyna.joint_pos.x;
    p->pos.y = p->pos.y + p->kind_tail.dyna.joint_pos.y;
    p->pos.z = p->pos.z + p->kind_tail.dyna.joint_pos.z;
    p->vel = p->kind_tail.dyna.joint_vel;
    p->accel.y = p->attr.gravity;
    DynaBlade_ThrowItems(p, 0, 1);
}

void emDynaFlyAway_Coll(EmWork* p) {
    if (p->pos.y > p->kind_tail.dyna.home_pos.y + p->data->params.dyna->height && !p->fading_out) {
        Enemy_StartFadeOut(p, 0x14);
        Enemy_FadeOut(p);
    }
    if (Enemy_IsFadedOut(p->gobj)) {
        if (p->kind_tail.dyna.area_light != NULL) {
            lbarealight_FreeLine(p->kind_tail.dyna.area_light);
        }
        EventActor_Destroy(p->gobj);
    }
}

void emDyna_OnDamage(EmWork* fp, HitDamage* damage) {
    EmDynaParams* info = fp->data->params.dyna;
    s32 done;
    s32 n;

    Enemy_ClearAccelAndVelocity(fp);
    EventActor_DisableRendering(fp->gobj);
    HurtData_BeginIntangibility(fp->coll);
    Enemy_ActionStateChange(fp, 0x15, 0.0f, 0, 1.0f, 0.0f);
    if (damage->taken >= info->hit_items_damage) {
        DynaBlade_ThrowItems(fp, 1, 0);
    }
    fp->kind_tail.dyna.hit_count++;
    Enemy_PlaySFX(fp, SFX_cheer_kansei_s, 0);
    done = 0;
    n = fp->data->params.dyna->count_limit;
    if (n <= 0) {
        if (damageAtThreshold(fp)) {
            done = 1;
            fp->damage_total = 100000;
        }
    } else if (fp->kind_tail.dyna.hit_count >= n) {
        done = 1;
        fp->damage_total = 100000;
    }
    if (done) {
        Enemy_PlaySFX(fp, SFX_cheer_kansei_l, 0);
        fp->kind_tail.dyna.exit_mode = 1;
        Enemy_ApplyColAnim(fp, 0x20, info->colanim_life);
    } else {
        Enemy_ApplyColAnim(fp, 0x1E, info->colanim_life);
    }
}

void emDynaDamage_Anim(EmWork* k)
{
    s32 n;
    s32 done;
    EmDynaParams* sub;

    if (EventActor_JObjCheck(k) == 0) {
        return;
    }
    done = 0;
    n = k->data->params.dyna->count_limit;
    if (n <= 0) {
        if (damageAtThreshold(k)) {
            done = 1;
            k->damage_total = 100000;
        }
    } else if (k->kind_tail.dyna.hit_count >= n) {
        done = 1;
        k->damage_total = 100000;
    }
    if (done) {
        sub = k->data->params.dyna;
        Enemy_ClearAccelAndVelocity(k);
        EventActor_DisableRendering(k->gobj);
        HurtData_BeginIntangibility(k->coll);
        Enemy_ActionStateChange(k, 0x13, 0.0f, 0, 1.0f, 0.0f);
        k->kind_tail.dyna.joint_pos_prev = k->pos;
        k->kind_tail.dyna.joint_pos = k->kind_tail.dyna.joint_pos_prev;
        k->kind_tail.dyna.joint_vel_prev = var_emUpVec;
        k->kind_tail.dyna.joint_vel = k->kind_tail.dyna.joint_vel_prev;
        k->kind_tail.dyna.joint_accel = var_emUpVec;
        switch (k->kind_tail.dyna.exit_mode) {
        case 0:
            Enemy_ApplyColAnim(k, 0x1F, sub->colanim_life);
            break;
        case 1:
            break;
        }
        k->up.x = 0.0f;
        k->up.y = 1.0f;
        k->up.z = 0.0f;
    } else {
        Enemy_ClearAccelAndVelocity(k);
        Enemy_ActionStateChange(k, 0x11, 0.0f, 0, 1.0f, 0.0f);
        HurtData_EndIntangibility(k->coll);
    }
}

void emDynaDamage_Coll(EmWork* p) {
    p->kind_tail.dyna.frames++;
    p->kind_tail.dyna.var_stay_frames++;
}

void DynaBlade_ThrowItems(EmWork* fp, s32 count, s32 mode) {
    Vec3 v;
    Vec3 pos;
    s32 i;
    s32 id;
    s32 n;
    s32 done;
    s32 flag;
    f32 speed;
    EmDynaParams* info;

    flag = 0;
    info = fp->data->params.dyna;
    if (mode == 0) {
        if (count != 0) {
            switch (fp->knockback_source_kind) {
            case 0:
            case 1:
            case 5:
                switch (fp->rider_kind) {
                case 0:
                    flag = 1;
                    break;
                case 1:
                case 5:
                    break;
                }
            }
            n = count;
        } else {
            n = HSD_Randi(1 + (s32)(info->hit_items_max - info->hit_items_min) + info->hit_items_min);
        }
        if (flag) {
            Rider_GetPos((void*)fp->rider, &pos);
            Rider_GetForward((void*)fp->rider, &v);
            speed = 0.0f;
        } else {
            JObj_GetWorldPosition(fp->joints[9], 0, &pos);
            v = fp->dir;
            v.y = 0.0f;
            speed = 6.283185307179586 * HSD_Randf();
    lbvector_RotateAboutAxis(&v, &var_emUpVec, speed);
            lbvector_NormalizeWithAxisFallback(&v, &v);
            speed = 0.7853982f;
        }
        done = 0;
        if (fp->data->params.dyna->count_limit <= 0) {
            if (damageAtThreshold(fp)) {
                done = 1;
                fp->damage_total = 100000;
            }
        } else if (fp->kind_tail.dyna.hit_count >= fp->data->params.dyna->count_limit) {
            done = 1;
            fp->damage_total = 100000;
        }
        if (!done) {
            for (i = 0; i < n; i++) {
                id = CityItem_GetEventItem(0);
                if (id != -1) {
                    if (!flag) {
                        lbvector_RotateAboutAxis(&v, &fp->up, 6.283185307179586 / (f32)n);
                    }
                    itlib_SpawnThrowItemWithPickupWait(id, 5, &pos, &v, 1, speed, 0.2f);
                }
            }
        } else {
            if (!flag) {
                lbvector_RotateAboutAxis(&v, &fp->up, 6.283185307179586 / (f32)n);
            }
            itlib_SpawnThrowItemWithPickupWait(0x14, 5, &pos, &v, 1, speed, 0.2f);
        }
        return;
    }
    done = 0;
    if (info->count_limit <= 0) {
        if (damageAtThreshold(fp)) {
            done = 1;
            fp->damage_total = 100000;
        }
    } else if (fp->kind_tail.dyna.hit_count >= info->count_limit) {
        done = 1;
        fp->damage_total = 100000;
    }
    if (done == 0) {
        n = HSD_Randi(1 + (s32)(info->exit_items_max - info->exit_items_min) + info->exit_items_min);
    } else {
        n = HSD_Randi(1 + (s32)(info->defeat_items_max - info->defeat_items_min) + info->defeat_items_min);
    }
    JObj_GetWorldPosition(fp->joints[9], 0, &pos);
    v = fp->dir;
    v.y = 0.0f;
    speed = 6.283185307179586 * HSD_Randf();
    lbvector_RotateAboutAxis(&v, &var_emUpVec, speed);
    lbvector_NormalizeWithAxisFallback(&v, &v);
    for (i = 0; i < n; i++) {
        id = CityItem_GetEventItem(0);
        if (id != -1) {
            lbvector_RotateAboutAxis(&v, &fp->up, 6.283185307179586 / (f32)n);
            itlib_SpawnThrowItemWithPickupWait(id, 5, &pos, &v, 1, 0.7853982f, 0.2f);
        }
    }
}
