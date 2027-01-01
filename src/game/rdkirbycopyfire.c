#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/lbvector.h"
#include "game/efrequest.h"
#include "game/machine.h"
#include "game/wnlib.h"

static void release(RdWork* p) {
    RdKirbyAttr* d = p->attr.kirby;
    p->ability.fire.shot_power = (f32)p->ability.fire.charge / (f32)d->fire_charge_frames * (d->fire_power_max - d->fire_power_min) + d->fire_power_min;
    p->ability.fire.shot_fuel -= p->ability.fire.shot_power * p->attr.kirby->fire_shot_cost;
    p->ability.fire.charging = 0;
    p->ability.fire.shot_ready = 1;
}

void rdKirbyCopyFire_Init(RdWork* p) {
    Rider_SetCopyTimer(p, p->attr.kirby->fire_copy_time);
    p->ability.fire.boost_fuel = p->attr.kirby->fire_boost_fuel;
    p->ability.fire.shot_fuel = p->attr.kirby->fire_shot_fuel;
    p->kv.kirby.cb_ability_tick = rdKirbyCopyFire_Tick;
    p->kv.kirby.cb_ability_input = rdKirbyCopyFire_Input;
    p->kv.kirby.cb_ability_trigger = rdKirbyCopyFire_Trigger;
    p->ability_on_interrupt = rdKirbyCopyFire_OnInterrupt;
    p->ability_on_damage = rdKirbyCopyFire_OnDamage;
    p->ability_gobj = Rider_CreateFire(p);
    p->ability.fire.shot_ready = 0;
    p->ability.fire.charging = 0;
    p->ability.fire.charge = 0;
    p->ability.fire.shot_max = p->attr.kirby->fire_shot_max;
    p->ability.fire.shot_cooldown = 0;
    p->ability.fire.trail_dist = 0.0f;
    MachineGObj_GetCenter(p->machine_gobj, &p->ability.fire.trail_pos);
}

void rdKirbyCopyFire_Tick(RdWork* p) {
    if (p->ability.fire.shot_cooldown != 0) {
        p->ability.fire.shot_cooldown--;
    }
    Rider_TickCopyTimer(p);
    if (MachineGObj_IsBoosting(p->machine_gobj) != 0) {
        p->ability.fire.boost_fuel -= p->attr.kirby->fire_boost_cost;
    }
    if (p->kv.kirby.copy_timer == 0 || p->ability.fire.boost_fuel < 0.0f || p->ability.fire.shot_fuel < 0.0f) {
        rdKirbyCopyFire_Remove(p);
        rdKirbySitDown_Enter(p);
    }
}

void rdKirbyCopyFire_Input(RdWork* p) {
    if (!p->ability.fire.charging) {
        if (p->copy_kind == COPYKIND_FIRE && (p->button & 0x100)) {
            p->ability.fire.charging = 1;
            p->ability.fire.charge = 0;
        }
    } else if (p->copy_kind == COPYKIND_FIRE) {
        if (p->button & 0x100) {
            if (p->ability.fire.charge < p->attr.kirby->fire_charge_frames) {
                p->ability.fire.charge++;
            }
        } else if (p->ability.fire.shot_cooldown == 0) {
            release(p);
        }
    }
}

static inline void vec_scale_add(Vec3* out, Vec3* base, Vec3* v, f32 t) {
    Vec3 s;
    s.x = v->x * t;
    s.y = v->y * t;
    s.z = v->z * t;
    out->x = base->x + s.x;
    out->y = base->y + s.y;
    out->z = base->z + s.z;
}

static inline f32 absDot(Vec3* a, Vec3* b)
{
    f32 d = b->x * a->x + b->y * a->y + b->z * a->z;
    d = d < 0.0f ? -d : d;
    return d;
}

void rdKirbyCopyFire_UpdateTrail(RdWork* p) {
    Vec3 cur;
    Vec3 delta;
    Vec3 dir;
    Vec3 pos;
    Vec3 c;
    Vec3 b;
    Vec3 a;
    f32 eps;
    f32 dist;
    f32 total;
    f32 one;
    f32 t;
    f32 len;
    f32 inv;
    f32 d;
    s32 r;
    s32 flag;

    MachineGObj_GetCenter(p->machine_gobj, &cur);
    if (MachineGObj_IsInSuperJump(p->machine_gobj) != 0) {
        dist = 0.0f;
    } else {
        delta.x = p->ability.fire.trail_pos.x - cur.x;
        delta.y = p->ability.fire.trail_pos.y - cur.y;
        delta.z = p->ability.fire.trail_pos.z - cur.z;
        dist = PSVECMag(&delta);
    }
    total = dist + p->ability.fire.trail_dist;
    if (total > p->attr.kirby->fire_trail_spacing) {
        MachineGObj_GetVel(p->machine_gobj, &dir);
        eps = 0.00001f;
        while (total > p->attr.kirby->fire_trail_spacing) {
            total -= p->attr.kirby->fire_trail_spacing;
            t = total / dist;
            vec_scale_add(&pos, &cur, &delta, t);
            r = MachineGObj_IsBoosting(p->machine_gobj);
            flag = 0;
            a.x = -p->gravity_dir.x;
            a.y = -p->gravity_dir.y;
            a.z = -p->gravity_dir.z;
            b = dir;
            len = PSVECMag(&b);
            if (len < eps) {
                flag = 1;
            } else {
                one = 1.0f;
                inv = one / len;
                b.x *= inv;
                b.y *= inv;
                b.z *= inv;
                if (one - absDot(&a, &b) < 0.00001f) {
                    flag = 1;
                }
            }
            if (flag != 0) {
                lbvector_GetNonParallel(&a, &b);
            }
            lbvector_CrossNormalize(&a, &b, &c);
            lbvector_CrossNormalize(&c, &a, &b);
            if (r != 0) {
                efRequest(p->gobj, EfKind_Copyfire3Run2, p->ef_group[0], 0x69, &pos, &b, &a);
            } else {
                efRequest(p->gobj, EfKind_Copyfire3Run1, p->ef_group[0], 0x69, &pos, &b, &a);
            }
        }
    }
    p->ability.fire.trail_dist = total;
    p->ability.fire.trail_pos = cur;
}

void rdKirbyCopyFire_Trigger(RdWork* p) {
    rdKirbyCopyFire_UpdateTrail(p);
    if (p->ability.fire.shot_ready) {
        if (wnCountByOwner(2, p->gobj) >= p->ability.fire.shot_max) {
            wnDespawnGObj(wnGetOldestByOwner(2, p->gobj));
        }
        Rider_CreateFireBullet(p, &p->pos, &p->up, &p->forward);
        p->ability.fire.shot_ready = 0;
        p->ability.fire.shot_cooldown = p->attr.kirby->fire_shot_cooldown;
    }
}

void rdKirbyCopyFire_Remove(RdWork* p) {
    if (p->ability_gobj != NULL) {
        if (p->free_ability_gobj) {
            HSD_GObjFree(p->ability_gobj);
            p->ability_gobj = NULL;
        } else {
            wnDespawnGObj(p->ability_gobj);
            p->ability_gobj = NULL;
        }
    }
    rdKirbyCopyFire_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}

void rdKirbyCopyFire_OnDamage(RdWork* p, struct HitDamage* damage) {
    p->ability_on_recover = rdKirbyCopyFire_OnRecover;
    Rider_AbilityWeaponOnDamage(p, 0);
}

void rdKirbyCopyFire_OnRecover(RdWork* p) {
    Rider_AbilityWeaponOnRecover(p, 0);
    MachineGObj_GetCenter(p->machine_gobj, &p->ability.fire.trail_pos);
}

void rdKirbyCopyFire_OnInterrupt(RdWork* p) {
    if (p->ability_gobj != NULL) {
        if (p->free_ability_gobj) {
            HSD_GObjFree(p->ability_gobj);
            p->ability_gobj = NULL;
        } else {
            wnDespawnGObj(p->ability_gobj);
            p->ability_gobj = NULL;
        }
    }
    rdKirbyCopyFire_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}
