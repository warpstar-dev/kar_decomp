#include "types.h"
#include "game/mplib.h"
#include "game/sfxid.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"
#include "game/grcoll.h"
#include "game/flagbits.h"
#include "game/enemy.h"
#include "game/lbarealight.h"
#include "game/itdata.h"
#include "game/mpcoll.h"
#include "game/efrequest.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/random.h"
#include "game/hitcoll.h"
#include "game/lbairride.h"
#include "msl/trig_inline.h"

#define SETST(n, A, B) Enemy_ActionStateChange(p, n, A, 0, B, A)

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emTac_StateTable[] = {
    { -1, { emTacSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emTacWait_Anim, NULL, emTacWait_Coll, emTacWait_PostColl } },
    { 15, { fn_emTacWaitAction_Anim, NULL, emTacWait_Coll, emTacWait_PostColl } },
    { 16, { fn_emTacWaitAction_Anim, NULL, emTacWait_Coll, emTacWait_PostColl } },
    { 17, { emTacCircle_Anim, emTacCircle_Phys, emTacCircle_Coll, emTacCircle_PostColl } },
    { 18, { emTacCircleStop_Anim, emTacCircleStop_Phys, emTacCircleStop_Coll, emTacCircleStop_PostColl } },
    { 19, { emTacNotice_Anim, NULL, emTacNotice_Coll, NULL } },
    { 20, { emTacRun_Anim, emTacRun_Phys, emTacRun_Coll, NULL } },
    { 15, { fn_emTacRunBreak_Anim, NULL, fn_emTacRunBreak_Coll, NULL } },
    { 21, { NULL, emTacEscape_Phys, emTacEscape_Coll, emTacEscape_PostColl } },
    { 22, { NULL, NULL, emTacVanish_Coll, NULL } },
    { 23, { emTacDamage_Anim, NULL, emTacDamage_Coll, NULL } },
};

EmKindDesc emTac_KindDesc = {
    emTac_StateTable, NULL, emTac_Create, emTac_CopyAttr, emTac_ReloadParam, emTac_Free, emTacSpawn_Enter, NULL, NULL, fn_emTac_Resume,
};

void emTac_Create(EmWork* p) {
    Enemy_SnapToGround(p, p->attr.ground_offset);
    EventActor_DisableRendering(p->gobj);
    p->damage_cb = p->var_default_damage_cb = emTac_OnDamage;
    Enemy_Hide(p->gobj);
}

void emTac_CopyAttr(EmWork* p) {
    *p->kind_work.tac = *p->data->params.tac;
}

void emTac_ReloadParam(EmWork* p) {
    *p->kind_work.tac = *p->data->params.tac;
}

void emTac_Free(EmWork* p)
{
}

void fn_emTac_Resume(EmWork* p) {
    emTacWait_Enter(p);
}

/* plain static, compiled here: its int-to-float magic opens the pool before emTacSpawn_Enter's 0.0f / 1.0f */
static s32 isTimeToEscape(EmWork* p) {
    s32 r = 0;
    EmTacParams* prm;
    prm = p->data->params.tac;
    if ((u32)p->kind_tail.tac.frames >= (u32)p->spawn_param) {
        r = 1;
    } else if (prm->count_limit <= 0) {
        if ((f32)p->damage_total >= (f32)p->attr.hp_threshold) {
            Enemy_PlaySFX(p, SFX_cheer_kansei_m, 0);
            r = 1;
        }
    } else if (p->kind_tail.tac.hit_count >= prm->count_limit) {
        Enemy_PlaySFX(p, SFX_cheer_kansei_m, 0);
        r = 1;
    }
    return r;
}

#define ST1(n) SETST(n, 0.0f, 1.0f)

void emTacSpawn_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    EventActor_Hide(p);
    p->ground_or_air = 0;
    EventActor_DisableRendering(p->gobj);
    p->kind_tail.tac.frames = 0;
    ST1(0xE);
}

void emTacSpawn_Anim(EmWork* p) {
    Enemy_FadeIn(p);
    EventActor_SetVisibility(p);
    Enemy_SetEnvFaceEnabled(p, 1);
    p->kind_tail.tac.hit_count = 0;
    switch (HSD_Randi(2)) {
    case 0:
        emTacWait_Enter(p);
        break;
    case 1:
    default:
        p->kind_tail.tac.xB4A = HSD_Randi(2);
        emTacCircle_Enter(p);
        break;
    }
}

void emTacWait_Enter(EmWork* p) {
    ST1(0xF);
}

void emTacWait_Anim(EmWork* p) {
    EventActor_DisableRendering(p->gobj);
    if (EventActor_JObjCheck(p)) {
        if (isTimeToEscape(p)) {
            emTacEscape_Enter(p);
        } else {
            switch (HSD_Randi(0x10)) {
            case 0:
            case 1:
                ST1(0x10);
                break;
            case 2:
            case 3:
                ST1(0x11);
                break;
            }
        }
    }
}

void fn_emTacWaitAction_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p)) {
        if (isTimeToEscape(p)) {
            emTacEscape_Enter(p);
        } else {
            ST1(0xF);
        }
    }
}

void emTacWait_Coll(EmWork* p) {
    Enemy_GroundEnvCollOrFall(p, 0);
    p->kind_tail.tac.frames++;
}

void emTacWait_PostColl(EmWork* p) {
    if (EnemyActor_FindPlayerInRangeFwd(&p->pos, &p->dir, 60.0f, p->data->params.tac->detect_dist) != -1) {
        emTacNotice_Enter(p);
    }
}

void emTacCircle_Enter(EmWork* p) {
    EmTacParams* prm = p->data->params.tac;
    f32 v;
    p->kind_tail.tac.center = p->pos;
    p->kind_tail.tac.angle = 0.0f;
    v = 6.283185307179586 / ((3.141592653589793 * (prm->radius + prm->radius)) / prm->circle_speed);
    p->kind_tail.tac.angle_step = (HSD_Randi(2) == 0) ? v : -v;
    Enemy_ClearAccelAndVelocity(p);
    ST1(0x12);
    p->kind_tail.tac.state_frame = HSD_Randi(5) + 8;
}

void emTacCircle_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p)) {
        if (isTimeToEscape(p)) {
            emTacEscape_Enter(p);
        } else if (p->kind_tail.tac.state_frame <= 0) {
            emTacCircleStop_Enter(p);
        }
        p->kind_tail.tac.state_frame--;
    }
}

void emTacCircle_Phys(EmWork* p) {
    EmTacParams* prm = p->data->params.tac;
    Vec3 d;
    p->pos.x = prm->radius * emTacSin(p->kind_tail.tac.angle) + p->kind_tail.tac.center.x;
    p->pos.z = prm->radius * emTacCos(p->kind_tail.tac.angle) + p->kind_tail.tac.center.z;
    p->kind_tail.tac.angle += p->kind_tail.tac.angle_step;
    if (p->kind_tail.tac.angle > 6.283185307179586) {
        p->kind_tail.tac.angle -= 6.283185307179586;
    } else if (p->kind_tail.tac.angle < 0.0f) {
        p->kind_tail.tac.angle += 6.283185307179586;
    }
    d.x = p->pos.x - p->kind_tail.tac.center.x;
    d.y = p->pos.y - p->kind_tail.tac.center.y;
    d.z = p->pos.z - p->kind_tail.tac.center.z;
    lbvector_NormalizeWithAxisFallback(&d, &d);
    if (p->kind_tail.tac.angle_step >= 0.0f) {
        d.x = -d.x;
        d.y = -d.y;
        d.z = -d.z;
    }
    lbvector_CrossNormalize(&d, &p->up, &p->dir);
}

f32 emTacCos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

f32 emTacSin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

void emTacCircle_Coll(EmWork* p) {
    Enemy_GroundEnvCollOrFall(p, 0);
    p->kind_tail.tac.frames++;
}

void emTacCircle_PostColl(EmWork* p) {
    if (EnemyActor_FindPlayerInRangeFwd(&p->pos, &p->dir, 60.0f, p->data->params.tac->detect_dist) != -1) {
        emTacNotice_Enter(p);
    }
}

void emTacCircleStop_Enter(EmWork* p) {
    Enemy_ClearAccelAndVelocity(p);
    ST1(0x13);
}

void emTacCircleStop_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p)) {
        if (isTimeToEscape(p)) {
            emTacEscape_Enter(p);
        } else {
            Enemy_ClearAccelAndVelocity(p);
            ST1(0x12);
            p->kind_tail.tac.state_frame = HSD_Randi(5) + 8;
        }
    }
}

void emTacCircleStop_Phys(EmWork* p) {
    EmTacParams* prm = p->data->params.tac;
    Vec3 d;
    p->pos.x = prm->radius * emTacSin(p->kind_tail.tac.angle) + p->kind_tail.tac.center.x;
    p->pos.z = prm->radius * emTacCos(p->kind_tail.tac.angle) + p->kind_tail.tac.center.z;
    d.x = p->pos.x - p->kind_tail.tac.center.x;
    d.y = p->pos.y - p->kind_tail.tac.center.y;
    d.z = p->pos.z - p->kind_tail.tac.center.z;
    lbvector_NormalizeWithAxisFallback(&d, &d);
    if (p->kind_tail.tac.angle_step >= 0.0f) {
        d.x = -d.x;
        d.y = -d.y;
        d.z = -d.z;
    }
    lbvector_CrossNormalize(&d, &p->up, &p->dir);
}

void emTacCircleStop_Coll(EmWork* p) {
    Enemy_GroundEnvCollOrFall(p, 0);
    p->kind_tail.tac.frames++;
}

void emTacCircleStop_PostColl(EmWork* p) {
    if (EnemyActor_FindPlayerInRangeFwd(&p->pos, &p->dir, 60.0f, p->data->params.tac->detect_dist) != -1) {
        emTacNotice_Enter(p);
    }
}

void emTacNotice_Enter(EmWork* p) {
    ST1(0x14);
}

void emTacNotice_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p)) {
        emTacRun_Enter(p);
    }
}

void emTacNotice_Coll(EmWork* p) {
    Enemy_GroundEnvCollOrFall(p, 0);
    p->kind_tail.tac.frames++;
}

static inline void enterRun(EmWork* p) {
    EmTacParams* prm = p->data->params.tac;
    f32 s;
    Enemy_ClearAccelAndVelocity(p);
    ST1(0x15);
    s = prm->run_speed;
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
    HurtData_EndIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_SetEnvFaceEnabled(p, 1);
    p->kind_tail.tac.state_frame = 0;
}

void emTacRun_Enter(EmWork* p) {
    enterRun(p);
}

void emTacRun_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p)) {
        if (isTimeToEscape(p)) {
            emTacEscape_Enter(p);
        } else if (p->ground_or_air == 0 && HSD_Randi(0xC) == 3) {
            fn_emTacRunBreak_Enter(p);
        }
    }
    if (p->kind_tail.tac.state_frame % 60 == 30 && HSD_Randi(5) == 0) {
        Tac_ScatterItems(p, 1);
    }
}

void emTacRun_Phys(EmWork* p) {
    EmTacParams* prm;
    s32 idx;
    f32 ang;
    Vec3 n;
    Vec3 pos;
    Vec3 d;
    f32 s;
    if (p->ground_or_air == 0) {
        prm = p->data->params.tac;
        if (p->kind_tail.tac.state_frame % 30 == 0) {
            idx = EnemyActor_FindPlayerInRangeFwd(&p->pos, &p->dir, 180.0f, 30.0f);
            if (idx != -1) {
                ang = 1.0471976f * HSD_Randf() - 0.5235988f;
                fn_EnemyActor_GetPlayerPos(idx, &pos);
                d.x = pos.x - p->pos.x;
                d.y = pos.y - p->pos.y;
                d.z = pos.z - p->pos.z;
                d.y = 0.0f;
                if (Enemy_VecIsZero(&d)) {
                    lbvector_RotateAboutAxis(&p->dir, &p->up, ang);
                } else {
                    lbvector_CrossNormalize(&p->up, &p->dir, &n);
                    n.x = -n.x;
                    n.y = -n.y;
                    n.z = -n.z;
                    lbvector_RotateAboutAxis(&p->dir, &p->up, (d.x * n.x + d.y * n.y + d.z * n.z < 0.0f) ? -ang : ang);
                }
            } else {
                lbvector_RotateAboutAxis(&p->dir, &p->up, 1.0471976f * HSD_Randf() - 0.5235988f);
            }
        }
        s = prm->run_speed;
        p->vel.x = p->dir.x * s;
        p->vel.y = p->dir.y * s;
        p->vel.z = p->dir.z * s;
    } else {
        *&p->up = var_emUpVec;
        lbvector_CrossNormalize(&p->up, &p->dir, &n);
        lbvector_CrossNormalize(&n, &p->up, &p->dir);
        s = -p->attr.gravity;
        p->accel.x = p->up.x * s;
        p->accel.y = p->up.y * s;
        p->accel.z = p->up.z * s;
    }
}

void emTacRun_Coll(EmWork* p) {
    EmTacParams* prm;
    MpCollReport* m;
    MpCollFace* e;
    f32 ang;
    f32 s;
    Vec3 pos;
    Vec3 t;
    prm = p->data->params.tac;
    if (p->ground_or_air == 0) {
        Enemy_GroundEnvCollOrFall(p, fn_emTac_OnLandOrFall);
    } else {
        Enemy_AirEnvCollOrLand(p, fn_emTac_OnLandOrFall);
    }
    m = p->env_sphere->contacts.report;
    if (m->bykind[MpCollKind_Under].n > 0) {
        e = m->bykind[MpCollKind_Under].face[0];
        grGetFaceNormal(mpCollFaceGetUnderId(e, 0), &pos);
        if (Enemy_VecIsZero(&pos) == 0) {
            p->up = pos;
            lbvector_CrossNormalize(&p->up, &p->dir, &t);
            lbvector_CrossNormalize(&t, &p->up, &p->dir);
        }
        m = p->env_sphere->contacts.report;
        if (m->bykind[MpCollKind_Wall].n > 0) {
            e = m->bykind[MpCollKind_Wall].face[0];
            grGetFaceNormal(mpCollFaceGetWallId(e, 0), &pos);
            if (Enemy_VecIsZero(&pos) == 0) {
                PSVECReflect(&p->dir, &pos, &p->dir);
                if (lbvector_AngleBetween(&pos, &p->dir) < 0.34906584f) {
                    lbvector_CrossNormalize(&p->up, &pos, &t);
                    ang = HSD_Randf(); ang = 0.2617994f * ang + 0.2617994f;
                    if (lbvector_AngleBetween(&t, &p->dir) >= 1.5707964f) {
                        ang = -ang;
                    }
                    lbvector_RotateAboutAxis(&p->dir, &p->up, ang);
                }
            } else {
                p->dir.x = -p->dir.x;
                p->dir.y = -p->dir.y;
                p->dir.z = -p->dir.z;
            }
            lbvector_CrossNormalize(&p->up, &p->dir, &t);
            lbvector_CrossNormalize(&t, &p->up, &p->dir);
        }
        s = prm->run_speed;
        p->vel.x = p->dir.x * s;
        p->vel.y = p->dir.y * s;
        p->vel.z = p->dir.z * s;
    }
    p->kind_tail.tac.frames++;
    p->kind_tail.tac.state_frame++;
}

void fn_emTacRunBreak_Enter(EmWork* p) {
    p->ground_or_air = 0;
    Enemy_ClearAccelAndVelocity(p);
    ST1(0x16);
}

void fn_emTacRunBreak_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p)) {
        if (isTimeToEscape(p)) {
            emTacEscape_Enter(p);
        } else {
            enterRun(p);
        }
    }
}

void fn_emTacRunBreak_Coll(EmWork* p) {
    Enemy_GroundEnvCollOrFall(p, 0);
    p->kind_tail.tac.frames++;
    p->kind_tail.tac.state_frame++;
}

static inline void enterEscape(EmWork* p) {
    EmTacParams* prm = p->data->params.tac;
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    Enemy_ClearAccelAndVelocity(p);
    p->ground_or_air = 1;
    ST1(0x17);
    Enemy_SetOrientation(p, &p->dir, &var_emUpVec);
    p->accel.y = prm->accel_y;
    p->kind_tail.tac.state_frame = 0;
    Enemy_PlaySFX(p, SFX_cheer_doyo_l, 0);
}

void emTacEscape_Enter(EmWork* p) {
    enterEscape(p);
}

void emTacEscape_Phys(EmWork* p) {
    if (p->pos.y > p->data->params.tac->fade_height && !p->fading_out) {
        Enemy_StartFadeOut(p, 0x14);
        Enemy_FadeOut(p);
    }
}

void emTacEscape_Coll(EmWork* p) {
    if (Enemy_IsFadedOut(p->gobj)) {
        EventActor_Destroy(p->gobj);
    }
}

void emTacEscape_PostColl(EmWork* p) {
    EmTacParams* prm = p->data->params.tac;
    Vec3 v;
    if (p->kind_tail.tac.state_frame % prm->effect_interval == 1) {
        Enemy_GetCenter(p->gobj, &v);
        efRequest(p->gobj, EfKind_P_2_HikoukiSmoke, 0, 0x64, &v);
    }
    if (p->kind_tail.tac.state_frame < prm->drop_frames) {
        if (p->kind_tail.tac.state_frame % prm->drop_interval == 1 && HSD_Randi(prm->drop_chance) == 0) {
            Tac_ScatterItems(p, 1);
        }
    } else {
        p->accel.y = 10.0f * prm->accel_y;
    }
    p->kind_tail.tac.state_frame++;
}

void emTacVanish_Coll(EmWork* p) {
    Enemy_GroundEnvCollOrFall(p, 0);
    if (Enemy_IsFadedOut(p->gobj)) {
        EventActor_Destroy(p->gobj);
    }
}

void emTac_OnDamage(EmWork* p, HitDamage* damage) {
    EmTacParams* prm = p->data->params.tac;
    ST1(0x19);
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    Tac_ScatterItems(p, prm->hit_drop_count);
    p->kind_tail.tac.hit_count++;
}

void emTacDamage_Anim(EmWork* p) {
    if (EventActor_JObjCheck(p)) {
        if (isTimeToEscape(p)) {
            enterEscape(p);
        } else {
            enterRun(p);
        }
    }
}

void emTacDamage_Coll(EmWork* p) {
    if (p->ground_or_air == 0) {
        Enemy_GroundEnvCollOrFall(p, fn_emTac_OnLandOrFall);
    } else {
        Enemy_AirEnvCollOrLand(p, fn_emTac_OnLandOrFall);
    }
}

void Tac_ScatterItems(EmWork* p, s32 n) {
    Vec3 pos;
    Vec3 wp;
    s32 i;
    s32 id;
    pos = p->dir;
    JObj_GetWorldPosition(p->joints[2], 0, &wp);
    for (i = 0; i < n; i++) {
        id = CityItem_GetEventItem(1);
        if (id != -1) {
            lbvector_RotateAboutAxis(&pos, &var_emUpVec, 6.283185307179586 / (f32)n);
            itlib_SpawnThrowItemWithPickupWait(id, 4, &p->pos, &pos, 1, 0.7853982f, 0.5f);
        }
    }
}

