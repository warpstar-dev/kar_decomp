#include "types.h"
#include "game/wnlib.h"
#include "game/rider.h"
#include "game/wnwork.h"

void wnUpdateHitlag(WnWork* p) {
    p->owner_hitlag = 0;
    p->owner_hitlag_victim = 0;
    if (!p->no_hitlag && p->owner != NULL && p->uses_hitlag == 1) {
        p->owner_hitlag = p->owner_hitlag | wnIsOwnerHitlag(p);
        p->owner_hitlag_victim = p->owner_hitlag_victim | wnIsOwnerHitlagVictim(p);
    }
    if (!p->owner_hitlag && !p->hitlag) {
        if (p->in_hitlag) {
            wnExitHitlag(p);
        }
    } else if (!p->in_hitlag) {
        wnEnterHitlag(p);
    }
}

void wnUpdateHitlagTimer(WnWork* p) {
    if (p->hitlag_frames != 0) {
        p->hitlag_frames--;
        if (p->hitlag_frames == 0) {
            if (p->hitlag_victim) {
                p->hitlag_victim = 0;
            }
            p->hitlag = 0;
        }
    }
}

void wnSetHitlag(WnWork* p, s32 a, s32 flag, f32 scale) {
    if (!p->no_hitlag) {
        p->hitlag_frames = wnCalcHitlag(p, a, scale);
        if (p->hitlag_frames != 0) {
            if ((f32)p->hitlag_frames > Rider_GetHitlagMax()) {
                p->hitlag_frames = Rider_GetHitlagMax();
            }
            p->hitlag = 1;
            if (flag != 0) {
                p->hitlag_victim = 1;
            }
            if (!p->in_hitlag) {
                wnEnterHitlag(p);
            }
        }
    }
}

s32 wnCalcHitlag(WnWork* p, s32 a, f32 scale) {
    s32 r = a * Rider_GetHitlagMul() + Rider_GetHitlagBase();
    r *= scale;
    RiderGObj_StartHitlagShake(p->owner, a);
    return r;
}

void wnEnterHitlag(WnWork* p) {
    WnWorkFn cb = p->pre_hitlag_cb;
    if (cb != NULL) {
        cb(p);
    }
    p->in_hitlag = 1;
}

void wnExitHitlag(WnWork* p) {
    WnWorkFn cb = p->post_hitlag_cb;
    if (cb != NULL) {
        cb(p);
    }
    p->in_hitlag = 0;
    p->hitlag = 0;
    p->hitlag_frames = 0;
    p->hitlag_victim = 0;
    p->owner_hitlag = 0;
    p->owner_hitlag_victim = 0;
}
