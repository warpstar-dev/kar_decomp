#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/rider.h"

void vcUpdateHitlag(VcWork* p) {
    p->rider_hitlag = 0;
    p->rider_hitlag_victim = 0;
    if (!p->no_hitlag) {
        if (p->rider_gobj != NULL) {
            p->rider_hitlag = vcIsRiderHitlag(p);
            p->rider_hitlag_victim = vcIsRiderHitlagVictim(p);
        }
    }
    if (!p->rider_hitlag && !p->hitlag && p->extra_hitlag_frames == 0) {
        if (p->in_hitlag) {
            vcExitHitlag(p);
        }
    } else if (!p->in_hitlag) {
        vcEnterHitlag(p);
    }
}

void vcUpdateHitlagTimer(VcWork* p) {
    if (p->extra_hitlag_frames != 0) {
        (p->extra_hitlag_frames)--;
    }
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

void vcSetExtraHitlag(VcWork* p, s32 extra_hitlag_frames) {
    if (extra_hitlag_frames > p->extra_hitlag_frames) {
        p->extra_hitlag_frames = extra_hitlag_frames;
    }
    if (p->extra_hitlag_frames != 0 && !p->in_hitlag) {
        vcEnterHitlag(p);
    }
}

static inline s32 calc(VcWork* p, s32 a, f32 scale) {
    s32 r = a * Rider_GetHitlagMul() + Rider_GetHitlagBase();
    r *= scale;
    vcLoadHitlagShakeJObj(&p->hitlag_shake_jobj, a);
    return r;
}

void vcSetHitlag(VcWork* p, s32 a, s32 flag, f32 scale) {
    if (p->no_hitlag) {
        return;
    }
    p->hitlag_frames = calc(p, a, scale);
    if (p->hitlag_frames == 0) {
        return;
    }
    if ((f32)p->hitlag_frames > Rider_GetHitlagMax()) {
        p->hitlag_frames = Rider_GetHitlagMax();
    }
    p->hitlag = 1;
    if (flag != 0) {
        p->hitlag_victim = 1;
    }
    if (!p->in_hitlag) {
        vcEnterHitlag(p);
    }
}

void vcEnterHitlag(VcWork* p) {
    VcWorkFn cb = p->pre_hitlag_cb;
    if (cb != NULL) {
        cb(p);
    }
    p->in_hitlag = 1;
}

void vcExitHitlag(VcWork* w) {
    VcWorkFn cb = w->post_hitlag_cb;
    if (cb != NULL) {
        cb(w);
    }
    w->in_hitlag = 0;
    w->hitlag = 0;
    w->hitlag_frames = 0;
    w->hitlag_victim = 0;
    w->rider_hitlag = 0;
    w->rider_hitlag_victim = 0;
    vcRemoveHitlagShakeJObj(&w->hitlag_shake_jobj);
    w->hitlag_shake_offset.x = w->hitlag_shake_offset.y = w->hitlag_shake_offset.z = 0.0f;
    w->hitlag_shake_jobj = 0;
}

void vcHitlagShakeThink(VcWork* p) {
    if (p->hitlag_shake_jobj != NULL) {
        vcUpdateHitlagShake(&p->hitlag_shake_jobj, &p->hitlag_shake_offset);
    }
}
