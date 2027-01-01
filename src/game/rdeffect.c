#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/rdwork.h"
#include "game/efdata.h"
#include "game/rider.h"
#include "game/efrequest.h"
#include "game/lbairride.h"

void Rider_AllocEfGroups(RdWork* p) {
    p->ef_group[0] = efAllocGroup();
    p->ef_group[1] = efAllocGroup();
}

void Rider_FreeEfGroups(RdWork* p) {
    efKillGroup(p->ef_group[0]);
    efKillGroup(p->ef_group[1]);
    efFreeGroup(p->ef_group[0]);
    efFreeGroup(p->ef_group[1]);
}

void Rider_DestroyStateEfGroup(RdWork* p) {
    efDestroyGroup(p->ef_group[1]);
}

void Rider_RequestAnimlistEffect(RdWork* p, s32 id, s32 part, s32 flag, s32 which, Vec3* pos, Vec3* range, f32 f) {
    Vec3 v;
    Vec3 w;
    f32 r;
    f32 zz;
    f32 t1;
    f32 t2;
    s32 snd;
    HSD_JObj* jobj;

    if (which != 0) {
        snd = p->ef_group[1];
    } else {
        snd = p->ef_group[0];
    }
    if (id < 0x3A980) {
        jobj = p->parts[part].jobj;
        v = *pos;
        r = HSD_Randf();
        v.x += (2.0f * range->x) * (r - 0.5f);
        r = HSD_Randf();
        v.y += (2.0f * range->y) * (r - 0.5f);
        r = HSD_Randf();
        zz = v.z + (2.0f * range->z) * (r - 0.5f);
        v.z = zz;
        if (flag != 0) {
            if (v.x || v.y || zz) {
                efRequest(p->gobj, id, snd, 0xD2, jobj, &v);
            } else {
                efRequest(p->gobj, id, snd, 0xCB, jobj);
            }
        } else {
            JObj_GetWorldPosition(p->parts[part].jobj, &v, &w);
            efRequest(0, id, 0, 0x64, &w);
        }
        return;
    }
    switch (id) {
    case EfKind_Change:
    case EfKind_Swordattack1:
    case EfKind_Flash:
    case EfKind_Swordattack2:
    case EfKind_Swordattack3:
        efRequest(p->gobj, id, snd, 0xC8, p->parts[part].jobj);
        break;
    case EfKind_Ridestar:
        t1 = 1.0f;
        efRequest(p->gobj, id, snd, 0xD5, p->parts[part].jobj, &t1);
        break;
    case EfKind_DamageFire:
    case EfKind_DamageFireSmoke:
    case EfKind_DamageThunder:
        t2 = p->var_damage_ef_scale;
        efRequest(p->gobj, id, snd, 0xD5, p->parts[part].jobj, &t2);
        break;
    case EfKind_Sand:
        efRequest(p->gobj, id, snd, 0x64, &p->pos);
        break;
    case EfKind_QuakeS:
    case EfKind_QuakeM:
    case EfKind_QuakeL:
        efRequest(p->gobj, id, snd, 0x1FA, p->player, 0, &p->pos);
        break;
    case EfKind_QuakeFrame:
        efRequest(p->gobj, id, snd, 0x1FB, p->player, 0, &p->pos, (s32)f);
        break;
    case EfKind_QuakeSAll:
    case EfKind_QuakeMAll:
    case EfKind_QuakeLAll:
        efRequest(p->gobj, id, snd, 0x1FE, 0, &p->pos);
        break;
    case EfKind_QuakeFrameAll:
        efRequest(p->gobj, id, snd, 0x1FF, 0, &p->pos, 0);
        break;
    }
}

void Rider_RequestQuakeEffect(RdWork* p, s32 id) {
    if (p->player != 5) {
        efRequest(p->gobj, id + EfKind_QuakeS, p->ef_group[0], 0x1FA, p->player, 0, 0);
    }
}

void Rider_ReleaseEffectAnim(u64 h) {
    if (h != 0 && efIsEffectKeyActive(h)) {
        efReleaseAnimByKey(h);
    }
}

static inline void stop(u64 h) {
    if (h != 0 && efIsEffectKeyActive(h)) {
        efHoldAnimByKey(h);
    }
}

void Rider_StopAttackEffect(RdWork* p) {
    if (p->attack_effect_stop) {
        stop(p->attack_effect);
        p->attack_effect_stop = 0;
    }
}
