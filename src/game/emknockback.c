#include "types.h"
#include "game/emcommonstate.h"
#include "game/sfxid.h"
#include "game/emwork.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/random.h"
#include "game/rider.h"
#include "game/clobject.h"
#include "game/enemy.h"
#include "game/lbairride.h"
#include "game/efrequest.h"
#include "dolphin/mtx.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/hitcoll.h"
#include "game/iflib.h"

void Enemy_ApplyKnockback(EmWork* p, HitDamage* damage, s32 state)
{
    Vec3 v;
    Vec3 d;
    s32 r;
    s32 n;

    p->no_lock_on = 1;
    p->coll_response = 1;
    p->pass.var_moving = 1;
    Enemy_SetEnvFaceEnabled(p, 1);
    p->stun_pos = p->pos;
    Enemy_FlushCollMotion(p);
    p->tier = Enemy_ClassifyDamageTier(Enemy_ScaleDamage(damage->amount));
    p->stun_frames = emCommonData->stun_frames[p->tier];
    p->death_timer = 0;
    p->state_frames = 0;
    r = HSD_Randi(8);
    p->stun_shake.x = (f32)(p->tier + 1) * ((r & 1) ? 0.1f : -0.1f);
    p->stun_shake.y = (f32)(p->tier + 1) * ((r & 2) ? 0.1f : -0.1f);
    p->stun_shake.z = (f32)(p->tier + 1) * ((r & 4) ? 0.1f : -0.1f);
    n = emCommonData->hit_iframes_scale[Enemy_GetPlayerNum()] * ((f32)emCommonData->hit_iframes[p->tier] * p->data->attr->hit_iframes_mult);
    if (n <= 0) {
        n = 1;
    }
    n += emCommonData->stun_frames[p->tier];
    HurtData_UpdateIntangibility(p->coll, n);
    switch (p->knockback_source_kind) {
    case 0:
    case 1:
    case 5:
        v = damage->knockback_dir;
        if (Enemy_VecIsZero(&v)) {
            v = damage->attack_vector;
        }
        switch (p->rider_kind) {
        case 0:
            plGetPosDelta(RiderGObj_GetPly(p->rider), &d);
            if (Enemy_VecIsZero(&d)) {
                Rider_GetForward(p->rider, &d);
            }
            lbvector_NormalizeWithAxisFallback(&d, &d);
            d.x *= 1.5f;
            d.y *= 1.5f;
            d.z *= 1.5f;
            v.x += d.x;
            v.y += d.y;
            v.z += d.z;
            break;
        case 1:
        case 5:
            break;
        }
        if (Enemy_VecIsZero(&v)) {
            v = var_emUpVec;
        }
        lbvector_NormalizeWithAxisFallback(&v, &v);
        p->kb_dir = v;
        p->kb_launch = emCommonData->kb_launch[p->tier];
        p->anim_speed_scale = 4.0f;
        break;
    case 3:
        if (p->avoid_enemy != NULL) {
            EmWork* q = p->avoid_enemy->user_data;
            v.x = p->pos.x - q->pos.x;
            v.y = p->pos.y - q->pos.y;
            v.z = p->pos.z - q->pos.z;
            if (Enemy_VecIsZero(&v)) {
                p->kb_dir = var_emUpVec;
            } else {
                lbvector_NormalizeWithAxisFallback(&v, &v);
                p->kb_dir = v;
            }
        } else {
            p->kb_dir = var_emUpVec;
        }
        p->kb_launch = emCommonData->kb_launch[p->tier];
        p->anim_speed_scale = 4.0f;
        break;
    default:
        p->kb_dir = var_emUpVec;
        p->kb_launch = 0.0f;
        p->anim_speed_scale = 1.0f;
        break;
    }
    Enemy_ClearAccelAndVelocity(p);
    Enemy_DestroyEfGroup(p);
    Enemy_DestroyStateEfGroup(p);
    Game_DestroyEnemyAbility(p->gobj);
    Enemy_ActionStateChange(p, state, 0.0f, 0x10, 0.0f, 0.0f);
    EventActor_DisableRendering(p->gobj);
    p->ground_or_air = 1;
    Enemy_ReleaseLinkedEnemy(p);
}

/* the default damage hook (EmWork.damage_cb NULL): the knock-back state by the attack kind */
void EnemyKnockback_Default(EmWork* p, HitDamage* damage) {
    s32 k;
    switch (damage->kind) {
    case 0: k = 0; break;
    case 1: k = 1; break;
    case 2: k = 2; break;
    case 3: k = 3; break;
    case 4: k = 4; break;
    case 5: k = 5; break;
    case 6: k = 6; break;
    case 7: k = 7; break;
    default: k = -1; break;
    }
    if (k != -1) {
        Enemy_ApplyKnockback(p, damage, k);
    }
}

void EnemyKnockback_UpdateAnimRate(EmWork* p) {
    HSD_JObj* j = p->gobj->hsd_obj;
    u32 mask = 0xFB7F;
    if (p->anim_row->matanim_joint != NULL) {
        mask = 0xFFFF;
    }
    switch (p->state) {
    case 4:
        JObj_SetAllAOBJRateByFlags(j, mask, 0.0f);
        return;
    }
    if (p->stun_frames > 1) {
        JObj_SetAllAOBJRateByFlags(j, mask, 0.0f);
    } else {
        p->frame_rate = p->anim_speed_scale;
        JObj_SetAllAOBJRateByFlags(j, mask, p->anim_speed_scale);
        p->anim_speed_scale *= 0.95f;
        if (p->anim_speed_scale < 0.1f) {
            p->anim_speed_scale = 0.1f;
        }
    }
}

extern Vec3 var_emZeroVec;

static inline void lerp(Vec3* out, Vec3* a, Vec3* b, f32 r, f32 s) {
    f32 ax, bx, by, az, ay, bz;
    ax = a->x * r;
    bx = b->x * s;
    ay = a->y * r;
    az = a->z * r;
    by = b->y * s;
    bz = b->z * s;
    out->x = ax + bx;
    out->y = ay + by;
    out->z = az + bz;
}
u8 var_emKnockbackSmokeIntervals[] = { 1, 2, 4, 8, 8, 8, 8, 8, 8, 8, 8, 8 };
u8 var_emKnockbackSmokeIntervalsBounded[] = { 2, 4, 8, 16, 16, 16, 16, 16, 16, 16, 16, 16 };
void EnemyKnockback_DeathThink(EmWork* p) {
    Vec3 v;
    Vec3 a;
    Vec3 t;
    Vec3 d;
    f32 len;
    f32 r;
    f32 s;
    s32 n;
    s32 m;
    EmWorkFn cb;

    if (p->coll->intangible_timer <= 0) {
        if (p->death_timer == 0) {
            Enemy_DestroyEfGroup(p);
            Enemy_DestroyStateEfGroup(p);
            Enemy_ResetAllColAnim(p);
            v = var_emZeroVec;
            if (p->state == 4) {
                Enemy_RequestEffect(p, EfKind_DamageFreezeBreak, 2, 0, &v, &v, 1.0f);
            }
            cb = (EmWorkFn)p->custom_death_callback;
            if (cb != NULL) {
                cb(p);
            } else {
                if (p->death_effect != -1) {
                    Enemy_RequestEffect(p, p->death_effect, 2, -1, &v, &v, 1.0f);
                    p->death_effect = -1;
                }
                p->death_sfx = -1;
                Enemy_ResetScript(p);
                Enemy_ResetColAnim(p);
                Enemy_Hide(p->gobj);
                HurtData_BeginIntangibility(p->coll);
                Enemy_ClearAccelAndVelocity(p);
            }
            switch (p->rider_kind) {
            case 1:
                break;
            case 5:
                break;
            case 0:
                if (p->attacker_ply != 5) {
                    plGetPosition(p->attacker_ply, &p->rider_pos);
                    if (PSVECDistance(&p->pos, &p->rider_pos) < emCommonData->death_rumble_dist) {
                        EventActor_SpawnEffect(p, 2, 128.0f);
                        EnemyActor_RumblePlayer(p->attacker_ply, 3, 0xF);
                    }
                }
                break;
            }
        }
        if (p->death_timer > 0x1E) {
            EventActor_Destroy(p->gobj);
        }
        p->death_timer = p->death_timer + 1;
        return;
    }
    if (p->stun_frames >= 0) {
        switch (p->rider_kind) {
        case 0:
            if (p->attacker_ply != 5) {
                Rider_GetPos(p->rider, &p->rider_pos);
                p->pos.x = p->rider_pos.x + p->rider_ofs.x;
                p->pos.y = p->rider_pos.y + p->rider_ofs.y;
                p->pos.z = p->rider_pos.z + p->rider_ofs.z;
            } else {
                p->pos = p->stun_pos;
            }
            break;
        case 1:
        case 5:
        default:
            p->pos = p->stun_pos;
            break;
        }
        if (p->stun_frames == 0) {
            switch (p->rider_kind) {
            case 1:
                break;
            case 5:
                break;
            case 0:
                Rider_GetVel(p->rider, &a);
                if (Enemy_VecIsZero(&a) != 0) {
                    Rider_GetForward(p->rider, &a);
                }
                p->kb_dir.x = p->kb_dir.x + a.x;
                p->kb_dir.y = p->kb_dir.y + a.y;
                p->kb_dir.z = p->kb_dir.z + a.z;
                break;
            }
            lbvector_NormalizeWithAxisFallback(&p->kb_dir, &p->kb_dir);
            if (Enemy_VecIsZero(&p->kb_dir) != 0) {
                p->kb_dir = var_emUpVec;
            }
            switch (p->rider_kind) {
            case 0:
            case 1:
            case 5:
                if (p->attacker_ply != 5) {
                    plGetPosition(p->attacker_ply, &t);
                    d.x = p->pos.x - t.x;
                    d.y = p->pos.y - t.y;
                    d.z = p->pos.z - t.z;
                    len = PSVECMag(&d);
                    if (len > emCommonData->var_kb_up_dist) {
                        p->kb_dir = var_emUpVec;
                    } else if (Enemy_VecIsZero(&d) != 0) {
                        p->kb_dir = var_emUpVec;
                    } else {
                        lbvector_NormalizeWithAxisFallback(&d, &d);
                        if (Enemy_VecIsZero(&d) != 0) {
                            p->kb_dir = var_emUpVec;
                        } else {
                            lerp(&p->kb_dir, &var_emUpVec, &d, r = len / emCommonData->var_kb_up_dist, 1.0f - r);
                            if (Enemy_VecIsZero(&p->kb_dir) != 0) {
                                p->kb_dir = var_emUpVec;
                            } else {
                                lbvector_NormalizeWithAxisFallback(&p->kb_dir, &p->kb_dir);
                                if (Enemy_VecIsZero(&p->kb_dir) != 0) {
                                    p->kb_dir = var_emUpVec;
                                }
                            }
                        }
                    }
                } else {
                    p->kb_dir = var_emUpVec;
                }
                break;
            default:
                p->kb_dir = var_emUpVec;
                break;
            }
            s = p->kb_launch;
            p->vel.x = p->kb_dir.x * s;
            p->vel.y = p->kb_dir.y * s;
            p->vel.z = p->kb_dir.z * s;
            Enemy_UpdateGravity(p);
            s = p->gravity;
            p->accel.x = p->gravity_dir.x * s;
            p->accel.y = p->gravity_dir.y * s;
            p->accel.z = p->gravity_dir.z * s;
            switch (HSD_Randi(3)) {
            case 0:
                Enemy_PlaySFX(p, SFX_emy_futtobi1, 1);
                break;
            case 1:
                Enemy_PlaySFX(p, SFX_emy_futtobi2, 1);
                break;
            case 2:
                Enemy_PlaySFX(p, SFX_emy_futtobi3, 1);
                break;
            }
        } else {
            p->pos.x = p->pos.x + p->stun_shake.x;
            p->pos.y = p->pos.y + p->stun_shake.y;
            p->pos.z = p->pos.z + p->stun_shake.z;
            p->stun_shake.x = -p->stun_shake.x;
            p->stun_shake.y = -p->stun_shake.y;
            p->stun_shake.z = -p->stun_shake.z;
        }
    } else {
        n = Enemy_GetPlayerNum();
        if (n >= 4) {
            n = 3;
        }
        if (-1.0f == p->bound_radius) {
            m = p->coll->intangible_timer % var_emKnockbackSmokeIntervals[n];
        } else {
            m = p->coll->intangible_timer % var_emKnockbackSmokeIntervalsBounded[n];
        }
        if (m == 0) {
            Enemy_GetCenter(p->gobj, &v);
            efRequest(p->gobj, EfKind_P_2_HikoukiSmoke, 0, 0x64, &v);
        }
    }
}

void EnemyKnockback_TickStun(EmWork* p) {
    Vec3 v;
    if (p->stun_frames > 0) {
        Enemy_PassThroughEnvColl(p);
    } else if (p->death_timer == 0) {
        Enemy_KnockbackEnvColl(p, 0);
    }
    p->stun_frames = p->stun_frames - 1;
    if (p->death_timer == 0 && p->state_frames % 5 == 0) {
        v = var_emZeroVec;
        Enemy_RequestEffect(p, EfKind_P_1_EnemyDamaging, 2, -1, &v, &v, 1.0f);
    }
    p->state_frames = p->state_frames + 1;
}

