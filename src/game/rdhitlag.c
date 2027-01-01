#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

void Rider_UpdateHitlag(RdWork* p) {
    p->linked_hitlag = 0;
    p->linked_hitlag_victim = 0;
    if (!p->no_hitlag) {
        if (p->machine_gobj != NULL) {
            p->linked_hitlag = p->linked_hitlag | Rider_IsMachineHitlag(p);
            p->linked_hitlag_victim = p->linked_hitlag_victim | Rider_IsMachineHitlagVictim(p);
        }
        if (p->ability_gobj != NULL) {
            p->linked_hitlag = p->linked_hitlag | Rider_IsAbilityHitlag(p);
            p->linked_hitlag_victim = p->linked_hitlag_victim | Rider_IsAbilityHitlagVictim(p);
        }
    }
    if (!p->linked_hitlag && !p->hitlag) {
        if (p->in_hitlag) {
            Rider_ExitHitlag(p);
        }
    } else if (!p->in_hitlag) {
        Rider_EnterHitlag(p);
    }
}

void Rider_UpdateHitlagTimer(RdWork* p) {
    if (p->hitlag_frames != 0) {
        (p->hitlag_frames)--;
        if (p->hitlag_frames == 0) {
            if (p->hitlag_victim) {
                p->hitlag_victim = 0;
            }
            p->hitlag = 0;
        }
    }
}

void Rider_SetHitlag(RdWork* p, s32 n, s32 b, f32 scale)
{
    if (p->no_hitlag) {
        return;
    }
    p->hitlag_frames = Rider_CalcHitlag(p, n, scale);
    if (p->hitlag_frames == 0) {
        return;
    }
    if ((f32)p->hitlag_frames > Rider_GetHitlagMax()) {
        p->hitlag_frames = Rider_GetHitlagMax();
    }
    p->hitlag = 1;
    if (b) {
        p->hitlag_victim = 1;
    }
    if (!p->in_hitlag) {
        Rider_EnterHitlag(p);
    }
}

s32 Rider_CalcHitlag(RdWork* p, s32 n, f32 scale) {
    s32 r;
    f32 base;

    base = Rider_GetHitlagBase();
    r = n * Rider_GetHitlagMul() + base;
    r *= scale;
    Rider_StartHitlagShake(p, n);
    return r;
}

void Rider_EnterHitlag(RdWork* p) {
    RdWorkFn cb = p->pre_hitlag_cb;
    if (cb != NULL) {
        cb(p);
    }
    p->in_hitlag = 1;
}

void Rider_ExitHitlag(RdWork* p) {
    RdWorkFn cb = p->post_hitlag_cb;
    if (cb != NULL) {
        cb(p);
    }
    p->in_hitlag = 0;
    p->hitlag = 0;
    p->hitlag_frames = 0;
    p->hitlag_victim = 0;
    p->linked_hitlag = 0;
    p->linked_hitlag_victim = 0;
    rdRemoveHitlagShakeJObj(&p->hitlag_shake_jobj);
    p->hitlag_shake_offset.x = p->hitlag_shake_offset.y = p->hitlag_shake_offset.z = 0.0f;
    p->hitlag_shake_jobj = NULL;
}

void Rider_UpdateHitlagShake(RdWork* p) {
    if (p->hitlag_shake_jobj != NULL) {
        rdUpdateHitlagShake(&p->hitlag_shake_jobj, &p->hitlag_shake_offset);
    }
}

s32 Rider_IsHitlagVictim(RdWork* p) {
    if (p->hitlag_victim || p->linked_hitlag_victim) {
        return 1;
    }
    return 0;
}
