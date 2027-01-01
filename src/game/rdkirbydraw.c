#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/lbvector.h"
#include "game/emwork.h"
#include "game/plclearcheckerlib.h"
#include "game/mpcoll.h"
#include "game/lbairride.h"

void rdKirbyDraw_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_DRAW, -1, 0x23, 0.0f, 1.0f, 0.0f);
    p->inhaling = 1;
    p->trigger_cb = rdKirbyDraw_UpdateMotionCapsule;
    p->attack_cb = Rider_TryInhale;
    p->state_on_interrupt = rdKirbyDraw_OnInterrupt;
    p->state_on_damage = rdKirbyDraw_OnDamage;
}

static inline s32 finish(RdWork* p) {
    s32 i;
    s32 sum;
    s32 n;
    if (Rider_CountInhaled(p)) {
        return 0;
    }
    sum = -1;
    n = 0;
    for (i = 0; i < p->kv.kirby.inhaled_count; i++) {
        if (p->kv.kirby.draw.ability[i] != -1) {
            n++;
            if (sum != -1) {
                sum += p->kv.kirby.draw.ability[i];
            } else {
                sum = p->kv.kirby.draw.ability[i];
            }
        }
    }
    p->kv.kirby.var_inhaled_ability_count = n;
    rdKirbyHold_Enter(p, sum);
    p->kv.kirby.inhaled_count = 0;
    return 1;
}

s32 Rider_TickInhaled(RdWork* p) {
    s32 i;
    Vec3 dir;
    Vec3 pos;
    f32 f;

    if (Rider_CountInhaled(p)) {
        for (i = 0; i < 3; i++) {
            if (p->kv.kirby.inhaled[i] != NULL) {
                Rider_CalcInhaledOffset(p, &pos, i);
                f = lbvector_NormalizeWithAxisFallback(&pos, &dir) / (f32)p->kv.kirby.draw.timer[i];
                dir.x *= f;
                dir.y *= f;
                dir.z *= f;
                p->kv.kirby.draw.mouth_offset[i].x = pos.x - dir.x;
                p->kv.kirby.draw.mouth_offset[i].y = pos.y - dir.y;
                p->kv.kirby.draw.mouth_offset[i].z = pos.z - dir.z;
                p->kv.kirby.draw.timer[i]--;
                if (p->kv.kirby.draw.timer[i] == 0) {
                    plRecordEnemySwallow(p->player, p->kv.kirby.inhaled[i]);
                    p->kv.kirby.draw.ability[i] = Enemy_GetCopyKind(p->kv.kirby.inhaled[i]);
                    Enemy_DestroyInhaled(p->kv.kirby.inhaled[i], p->player);
                    p->kv.kirby.inhaled[i] = NULL;
                }
                if (finish(p)) {
                    return 1;
                }
            }
        }
    } else {
        p->kv.kirby.draw.timer[0]--;
        if (p->kv.kirby.draw.timer[0] == 0) {
            rdKirbyDrawEnd_Enter(p);
            p->kv.kirby.inhaled_count = 0;
            return 1;
        }
    }
    return 0;
}

static inline s32 body(RdWork* p) {
    s32 i;
    Vec3 pos;
    Vec3 dir;
    f32 f;

    if (Rider_CountInhaled(p)) {
        for (i = 0; i < 3; i++) {
            if (p->kv.kirby.inhaled[i] != NULL) {
                Rider_CalcInhaledOffset(p, &pos, i);
                f = lbvector_NormalizeWithAxisFallback(&pos, &dir) / (f32)p->kv.kirby.draw.timer[i];
                dir.x *= f;
                dir.y *= f;
                dir.z *= f;
                p->kv.kirby.draw.mouth_offset[i].x = pos.x - dir.x;
                p->kv.kirby.draw.mouth_offset[i].y = pos.y - dir.y;
                p->kv.kirby.draw.mouth_offset[i].z = pos.z - dir.z;
                p->kv.kirby.draw.timer[i]--;
                if (p->kv.kirby.draw.timer[i] == 0) {
                    plRecordEnemySwallow(p->player, p->kv.kirby.inhaled[i]);
                    p->kv.kirby.draw.ability[i] = Enemy_GetCopyKind(p->kv.kirby.inhaled[i]);
                    Enemy_DestroyInhaled(p->kv.kirby.inhaled[i], p->player);
                    p->kv.kirby.inhaled[i] = NULL;
                }
                if (finish(p)) {
                    return 1;
                }
            }
        }
    } else {
        p->kv.kirby.draw.timer[0]--;
        if (p->kv.kirby.draw.timer[0] == 0) {
            rdKirbyDrawEnd_Enter(p);
            p->kv.kirby.inhaled_count = 0;
            return 1;
        }
    }
    return 0;
}

void rdKirbyDraw_Anim(RdWork* p) {
    body(p);
}

void rdKirbyDraw_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyDraw_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyDraw_Coll(RdWork* p)
{
}

void rdKirbyDraw_TurnToInhaled(RdWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 sum;
    Vec3 tmp;
    s32 i;
    u8* q;
    f32 inv;
    f32 dot;
    f32 ny;
    f32 step;
    f32 ang;

    Rider_ApplyModelMatrix(p);
    JObj_GetOrientation(p->parts[49].jobj, &a, &b, &c);
    p->kv.kirby.draw.basis[0] = a;
    p->kv.kirby.draw.basis[1] = b;
    p->kv.kirby.draw.basis[2] = c;
    sum.x = sum.y = sum.z = 0.0f;
    for (i = 0, q = (u8*)p; i < p->kv.kirby.inhaled_count; q += 4, i++) {
        if (*(void**)(q + 0x8F0) != NULL) {
            Enemy_GetCenter(*(void**)(q + 0x8F0), &tmp);
            {
                f32 dx = tmp.x - p->pos.x;
                f32 dy = tmp.y - p->pos.y;
                f32 dz = tmp.z - p->pos.z;
                sum.x += dx;
                sum.y += dy;
                sum.z += dz;
            }
            lbvector_NormalizeWithAxisFallback(&sum, &sum);
        }
    }
    if (p->kv.kirby.inhaled_count != 0) {
        lbvector_ProjectOntoPlane(&p->kv.kirby.draw.basis[1], &sum, &sum);
        inv = 1.0f / PSVECMag(&sum);
        sum.x *= inv;
        sum.y = ny = sum.y * inv;
        sum.z *= inv;
        if (ny < 0.0f) {
            ny = -ny;
        }
        if (ny < 0.9f) {
            step = 0.017453292f * p->attr.kirby->inhale_turn_rate;
            ang = lbvector_AngleBetween(&p->kv.kirby.draw.basis[0], &sum);
            dot = p->kv.kirby.draw.basis[2].x * sum.x + p->kv.kirby.draw.basis[2].y * sum.y + p->kv.kirby.draw.basis[2].z * sum.z;
            if (ang <= step) {
                step = ang;
            }
            step *= dot;
            HSD_JObjAddRotationY(p->parts[49].jobj, step);
        }
    }
}

void rdKirbyDraw_PostColl(RdWork* p) {
    rdRun_PostColl(p);
    rdKirbyDraw_TurnToInhaled(p);
}

void rdKirbyDraw_UpdateMotionCapsule(RdWork* p) {
    if (p->kv.kirby.inhaled_count == 0) {
        Rider_UpdateMotionCapsule(p);
    }
}

void Rider_TryInhale(RdWork* p) {
    if (p->kv.kirby.inhaled_count == 0) {
        Rider_InhaleCaptureScan(p);
    }
}

void rdKirbyDraw_Cam(RdWork* p) {
    rdRun_Cam(p);
}

/* obj (the inhaled object, Rider_InhaleCaptureScan's) goes straight on to Rider_AddInhaled */
s32 rdKirbyDraw_AddInhaled(RdWork* p, HSD_GObj* obj) {
    s32 r = p->kv.kirby.inhaled_count;
    Rider_AddInhaled(p, obj);
    p->state_on_interrupt = rdKirbyDraw_OnInterrupt;
    p->state_on_damage = rdKirbyDraw_OnDamage;
    return r;
}

void rdKirbyDraw_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyDraw_OnInterrupt(p);
}

void rdKirbyDraw_OnInterrupt(RdWork* p) {
    s32 i;
    if (Rider_CountInhaled(p)) {
        for (i = 0; i < 3; i++) {
            if (p->kv.kirby.inhaled[i] != NULL) {
                Enemy_DestroyInhaled(p->kv.kirby.inhaled[i], 5);
            }
        }
        Rider_ClearInhaled(p);
    }
    HSD_JObjSetRotationY(p->parts[49].jobj, 0.0f);
}

void Rider_AddInhaled(RdWork* p, HSD_GObj* gobj) {
    s32 i = p->kv.kirby.inhaled_count;
    p->kv.kirby.draw.timer[i] = ((RdKirbyAttr*)p->data->attr)->inhale_pull_frames;
    p->kv.kirby.inhaled[i] = gobj;
    Rider_CalcInhaledOffset(p, &p->kv.kirby.draw.mouth_offset[i], i);
    p->kv.kirby.inhaled_count++;
}

void Rider_ClearInhaled(RdWork* p) {
    s32 i;
    RdKirbyAttr* d = p->data->attr;
    for (i = 0; i < 3; i++) {
        p->kv.kirby.inhaled[i] = 0;
        p->kv.kirby.draw.timer[i] = d->inhale_frames;
        p->kv.kirby.draw.ability[i] = -1;
    }
    p->kv.kirby.inhaled_count = 0;
    p->kv.kirby.draw.basis[0] = p->forward;
    p->kv.kirby.draw.basis[1] = p->up;
    p->kv.kirby.draw.basis[2] = p->side;
}

s32 Rider_IsInhaleFull(RdWork* p) {
    return p->kv.kirby.inhaled_count >= 3;
}

s32 Rider_CountInhaled(RdWork* p) {
    s32 n = 0;
    if (p->kv.kirby.inhaled[0] != 0) {
        n = 1;
    }
    if (p->kv.kirby.inhaled[1] != 0) {
        n++;
    }
    if (p->kv.kirby.inhaled[2] != 0) {
        n++;
    }
    return n;
}
