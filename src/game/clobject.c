/* hit objects (pools, segments, hit slots), collision and the damage log */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/hitcoll.h"
#include "game/clobject.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gmglobal.h"

/* the hit-object pools (clobject_AllocHandle / clobject_FreeHandle): the HitObject (0xA0), its 2 / 4 / 8
 * hit slots (HitCapsule 0xC8 each), 1 / 2 segment entries (HitResult 0x44) and the HitSweep (0x18); the handle pool's
 * name is kar_wj's (kar_collision_object_handle_pool, without the prefix as for mpcoll_handle_pool) */

CoDamageLogTable coDamageLog;
HSD_ObjAllocData collision_sweep_pool;
HSD_ObjAllocData var_coHitSegPool;
HSD_ObjAllocData var_coHitSegPoolSingle;
HSD_ObjAllocData var_coHitSlotPoolLarge;
HSD_ObjAllocData var_coHitSlotPoolMedium;
HSD_ObjAllocData var_coHitSlotPoolSmall;
HSD_ObjAllocData collision_object_handle_pool;

HitObject* var_coSharedHitObject; /* the shared hit object clobject_Init allocates */

void clobject_Init(void) {
    Vec3 v;
    HitObject* r;
    HSD_ObjAllocInit(&collision_object_handle_pool, 0xA0, 4);
    HSD_ObjAllocInit(&var_coHitSlotPoolSmall, 0x190, 4);
    HSD_ObjAllocInit(&var_coHitSlotPoolMedium, 0x320, 4);
    HSD_ObjAllocInit(&var_coHitSlotPoolLarge, 0x640, 4);
    HSD_ObjAllocInit(&var_coHitSegPoolSingle, 0x44, 4);
    HSD_ObjAllocInit(&var_coHitSegPool, 0x88, 4);
    HSD_ObjAllocInit(&collision_sweep_pool, 0x18, 4);
    r = clobject_AllocHandle(0, -1, 1, 0, 0);
    var_coSharedHitObject = r;
    v.x = v.y = v.z = 0.0f;
    clobject_ResetHandle(r, &v, 1.0f, 0, 0);
}

HitObject* clobject_AllocHandle(struct HSD_GObj* owner, s32 kind, s32 nslots, s32 nsegs, s32 sweep) {
    HitObject* o = HSD_ObjAlloc(&collision_object_handle_pool);
    o->owner = owner;
    o->kind = kind;
    if (nslots != 0) {
        if (nslots > 2) {
            if (nslots > 4) {
                o->slots = HSD_ObjAlloc(&var_coHitSlotPoolLarge);
            } else {
                o->slots = HSD_ObjAlloc(&var_coHitSlotPoolMedium);
            }
        } else {
            o->slots = HSD_ObjAlloc(&var_coHitSlotPoolSmall);
        }
    } else {
        o->slots = 0;
    }
    o->nSlots = nslots;
    if (nsegs != 0) {
        if (nsegs > 1) {
            o->segs = HSD_ObjAlloc(&var_coHitSegPool);
        } else {
            o->segs = HSD_ObjAlloc(&var_coHitSegPoolSingle);
        }
    } else {
        o->segs = 0;
    }
    o->nSegs = nsegs;
    o->damage_cb = NULL;
    o->clash_cb = 0;
    o->link = NULL;
    if (sweep != 0) {
        o->sweep = HSD_ObjAlloc(&collision_sweep_pool);
    } else {
        o->sweep = 0;
    }
    return o;
}

void clobject_FreeHandle(HitObject* a) {
    if (a->nSlots != 0) {
        if (a->nSlots > 4) {
            HSD_ObjFree(&var_coHitSlotPoolLarge, a->slots);
        } else if (a->nSlots > 2) {
            HSD_ObjFree(&var_coHitSlotPoolMedium, a->slots);
        } else {
            HSD_ObjFree(&var_coHitSlotPoolSmall, a->slots);
        }
    }
    if (a->nSegs != 0) {
        if (a->nSegs > 1) {
            HSD_ObjFree(&var_coHitSegPool, a->segs);
        } else {
            HSD_ObjFree(&var_coHitSegPoolSingle, a->segs);
        }
    }
    if (a->sweep != 0) {
        HSD_ObjFree(&collision_sweep_pool, a->sweep);
    }
    HSD_ObjFree(&collision_object_handle_pool, a);
}

void clobject_ResetHandle(HitObject* o, Vec3* pos, f32 scale, s32 ground_or_air, Vec3* v) {
    if (o->sweep != NULL) {
        o->sweep->cur = *pos;
        o->sweep->prev = o->sweep->cur;
    }
    o->scale = scale;
    o->ground_or_air = ground_or_air;
    o->offense = 1.0f;
    o->defense = 0.0f;
    o->base_state = 0;
    o->timer_state = 0;
    o->intangible_held = 0;
    o->intangible_timer = 0;
    o->invincible_held = 0;
    o->invincible_timer = 0;
    o->var_slots_dirty = 1;
    o->var_segs_state_set = 1;
    if (v != NULL) {
        o->gravity_up = *v;
    } else {
        o->gravity_up.x = 0.0f;
        o->gravity_up.y = 1.0f;
        o->gravity_up.z = 0.0f;
    }
    o->mask = 0;
    clobject_DisableAllHitSlots(o);
    clobject_SetSegmentsState(o, 0);
    clobject_UpdateSegments(o);
    clobject_ClearDamage(o);
}

void clobject_Update(HitObject* o, Vec3* pos, f32 scale, s32 ground_or_air, Vec3* v) {
    if (o->sweep != NULL) {
        o->sweep->prev = o->sweep->cur;
        o->sweep->cur = *pos;
    }
    o->scale = scale;
    o->ground_or_air = ground_or_air;
    if (v != NULL) {
        o->gravity_up = *v;
    }
    clobject_UpdateSegments(o);
    clobject_UpdateActiveHitSlots(o);
    clobject_TickContactLifetimes(o);
}

void clobject_SetSegmentDesc(HitObject* o, s32 i, struct HSD_JObj* bone, HitDesc* desc) {
    collision_InitSegmentEntryFromDesc(&o->segs[i], desc, bone);
}

void clobject_SetSegmentsState(HitObject* o, s32 on) {
    s32 i;
    for (i = 0; i < o->nSegs; i++) {
        collision_SetSegmentEntryState(&o->segs[i], on);
    }
    if (on == 0) {
        o->var_segs_state_set = 0;
    } else {
        o->var_segs_state_set = 1;
    }
}

void clobject_ResetSegmentsState(HitObject* o) {
    if (o->var_segs_state_set) {
        clobject_SetSegmentsState(o, 0);
    }
}

void clobject_UpdateSegments(HitObject* o) {
    s32 i;
    for (i = 0; i < o->nSegs; i++) {
        collision_UpdateSegmentEntryRadiusAndPoints(&o->segs[i], o->scale);
    }
}

void clobject_RefreshSegmentsAndSlots(HitObject* o) {
    s32 i;
    for (i = 0; i < o->nSegs; i++) {
        collision_UpdateSegmentEntryEndpoints(&o->segs[i]);
    }
    for (i = 0; i < o->nSlots; i++) {
        if (o->slots[i].state != 0) {
            Hit_SetActive(&o->slots[i]);
        }
    }
    clobject_UpdateActiveHitSlots(o);
}

void clobject_DisableHitSlot(HitObject* o, s32 i) {
    Hit_SetInactive(&o->slots[i]);
}

void clobject_DisableAllHitSlots(HitObject* o) {
    s32 i;
    if (o->var_slots_dirty) {
        for (i = 0; i < o->nSlots; i++) {
            if (!(o->mask & (1 << i))) {
                Hit_SetInactive(&o->slots[i]);
            }
        }
        o->var_slots_dirty = 0;
    }
}

void clobject_UpdateHitSlot(HitObject* o, s32 i, struct HSD_JObj* jobj, HitInit* desc) {
    HitCapsule* h = &o->slots[i];
    if (h->state == 0 || h->init.group != desc->group) {
        if (!(o->mask & (1 << i))) {
            o->var_slots_dirty = 1;
        }
        collision_ActivateMotionDesc(h, 0, 0);
        clobject_InheritVictims(o, h);
    }
    collision_InitMotionDesc(h, desc, jobj);
    collision_UpdateMotionDescFromModel(h, o->scale);
}

void clobject_UpdateActiveHitSlots(HitObject* o) {
    s32 i;
    for (i = 0; i < o->nSlots; i++) {
        if (!(o->mask & (1 << i))) {
            collision_UpdateMotionDescFromModel(&o->slots[i], o->scale);
        }
    }
}

void clobject_TickContactLifetimes(HitObject* o) {
    s32 i;
    for (i = 0; i < o->nSlots; i++) {
        collision_ContactSlotsTickLifetimes(&o->slots[i]);
    }
}

void clobject_InheritVictims(HitObject* o, HitCapsule* h) {
    s32 i;
    for (i = 0; i < o->nSlots; i++) {
        HitCapsule* p = &o->slots[i];
        if (p != h && p->state != 0 && p->init.group == h->init.group) {
            collision_CopyContactSlots(p, h);
            return;
        }
    }
    collision_ClearContactSlots(h);
}

void HurtData_BeginIntangibility(HitObject* p) {
    p->intangible_held = 1;
    p->intangible_timer = 0;
    p->timer_state = 2;
}

void HurtData_EndIntangibility(HitObject* p) {
    p->intangible_held = 0;
    if (p->intangible_timer == 0) {
        p->timer_state = p->invincible_timer != 0;
    }
}

void HurtData_UpdateIntangibility(HitObject* p, s32 intangible_timer) {
    if (intangible_timer > p->intangible_timer) {
        p->intangible_timer = intangible_timer;
    }
    p->timer_state = 2;
}

s32 HurtData_TickIntangibility(HitObject* p) {
    if (p->intangible_timer != 0) {
        p->intangible_timer--;
        if (p->intangible_timer == 0 && !p->intangible_held) {
            p->timer_state = p->invincible_timer != 0;
            return 1;
        }
    }
    return 0;
}

void HurtData_BeginInvincibility(HitObject* p) {
    p->invincible_held = 1;
    p->invincible_timer = 0;
    p->timer_state = 1;
}

static inline void upd(HitObject* p) {
    s32 t = 0;
    s32 r;
    if (p->intangible_held || p->intangible_timer != 0) {
        t = 1;
    }
    r = 0;
    if (t) {
        r = 2;
    }
    p->timer_state = r;
}

void HurtData_EndInvincibility(HitObject* p) {
    p->invincible_held = 0;
    if (p->invincible_timer == 0) {
        upd(p);
    }
}

void HurtData_UpdateInvincibility(HitObject* p, s32 invincible_timer) {
    if (invincible_timer > p->invincible_timer) {
        p->invincible_timer = invincible_timer;
    }
    {
        s32 r = 1;
        if (p->intangible_timer != 0) {
            r = 2;
        }
        p->timer_state = r;
    }
}

s32 HurtData_TickInvincibility(HitObject* p) {
    if (p->invincible_timer != 0) {
        p->invincible_timer--;
        if (p->invincible_timer == 0 && !p->invincible_held) {
            s32 t = 0;
            s32 r;
            if (p->intangible_held || p->intangible_timer != 0) {
                t = 1;
            }
            r = 0;
            if (t) {
                r = 2;
            }
            p->timer_state = r;
            return 1;
        }
    }
    return 0;
}

static inline s32 tickB(HitObject* p) {
    if (p->invincible_timer != 0) {
        p->invincible_timer--;
        if (p->invincible_timer == 0 && !p->invincible_held) {
            upd(p);
            return 1;
        }
    }
    return 0;
}

void HurtData_TickTimers(HitObject* p) {
    HurtData_TickIntangibility(p);
    tickB(p);
}

/* clobject_GetLinkedEffectiveState auto-inlines itself (and the helper) recursively; the deepest level calls the
 * out-of-line clobject_GetEffectiveState. */
s32 clobject_GetEffectiveState(HitObject* p)
{
    HurtState r = HurtState_Normal;
    if (p->base_state > r) {
        r = p->base_state;
    }
    if (p->timer_state > r) {
        r = p->timer_state;
    }
    return r;
}

s32 clobject_GetLinkedEffectiveState(HitObject* p)
{
    int r = clobject_GetEffectiveState(p);
    if (p->link) {
        s32 n = clobject_GetLinkedEffectiveState(p->link);
        if (n > r) {
            r = n;
        }
    }
    return r;
}

void HitColl_Init(HitObject* owner) {
    CoDamageLogTable* p = &coDamageLog;
    p->count = 0;
    p->owner = owner;
    p->enabled = 1;
}

void HitColl_SetDamageLogEnabled(unsigned char value) {
    coDamageLog.enabled = value;
}

/* hit-object collision and the damage log */

static inline void hitGroup(HitObject* owner, HitCapsule* src, HitObject* v) {
    u32 i;
    for (i = 0; i < owner->nSlots; i++) {
        HitCapsule* el = &owner->slots[i];
        if (el->state != 0 && el->init.group == src->init.group) {
            collision_ContactSlotsTouchObject(el, 0, v);
        }
    }
}

/* The file name stays a definition: the target's .data has it ahead of coSetDamageLog's overflow text, an order its
 * literal (pooled after that text) does not give, as for a2d_wipeeffect's file string. */
char String__clobject_c[] = "clobject.c";

/* v is the victim (its segment hit), owner the attacker (its hit slot src) */
void coSetDamageLog(HitObject* v, HitResult* hit, HitObject* owner, HitCapsule* src)
{
    f32 dmg;
    f32 amount;
    u32 n;
    CoDamageLogTable* log;
    s32 hitflag;

    {
        f32 dealt = getDamageDealt(src, owner->sweep, hit, v->sweep);
        dmg = dealt * owner->offense;
    }
    hitGroup(owner, src, v);
    if (dmg > owner->dealt.max_dealt) {
        owner->dealt.max_dealt = dmg;
        owner->dealt.victim = v->owner;
    }
    amount = collision_CalcDamageAmount(src, owner->sweep, hit, v->sweep);
    amount = amount - amount * v->defense;
    if (amount > 0.0f && clobject_GetLinkedEffectiveState(v) == 0 && hit->state == 0) {
        f32 d;
        d = dmg - dmg * v->defense;
        v->damage.taken += d;
        if (d > v->damage.max_taken) {
            v->damage.max_taken = d;
        }
        dmg = d;
        log = &coDamageLog;
        n = log->count;
        if (n < 20) {
            CoDamageLog* e = &coDamageLog.entries[n];
            e->attacker = owner;
            coDamageLog.entries[n].hit = src;
            coDamageLog.entries[n].seg = hit;
            e->pos = hit->coll_pos;
            e->amount = amount;
            log->count++;
        } else {
            OSReport("in coSetDamageLog log overflow %d!!\n", 20);
            __assert(String__clobject_c, 0x29D, "0");
        }
        fn_80010FA8(v, owner);
        hitflag = 1;
    } else {
        hitflag = 0;
    }
    if (v->damage_cb != NULL) {
        v->damage_cb(v->owner, hitflag, hit, src, dmg, amount);
    }
}

/* the shared probe object this file allocates (clobject_AllocHandle(0, -1, 1, 0, 0)) */

void coApplyHitInit(HitObject* arg0, s32 idx, HitInit* init) {
    HitResult* e;
    HitCapsule* hit;

    hit = var_coSharedHitObject->slots;
    e = &arg0->segs[idx];
    collision_InitMotionDesc(hit, init, 0);
    hit->pos = e->pos;
    hit->prev_pos = e->pos;
    hit->coll_pos = e->pos;
    e->coll_pos = e->pos;
    coSetDamageLog(arg0, &arg0->segs[idx], var_coSharedHitObject, hit);
}

static inline u32 hurtCount(HitObject* o) {
    u32 n = o->nSegs;
    if (o->link != NULL) {
        n = o->nSegs + o->link->nSegs;
    }
    return n;
}
static inline HitResult* getHurt(HitObject* o, s32 i) {
    if (i >= o->nSegs) {
        return &o->link->segs[i - o->nSegs];
    }
    return &o->segs[i];
}
static inline void clearGroupSlotHits(HitObject * a, HitObject * b, HitCapsule * h2) {
    u32 m;
    HitCapsule* hh;

                    for (m = 0; m < a->nSlots; m++) {
                        hh = &a->slots[m];
                        if (hh->state != 0 && hh->init.group == h2->init.group && collision_ContactSlotsTouchObject(hh, 1, b)) {
                            coDamageLog.slot_hit[m] = 0;
                        }
                    }
}
static inline s32 __ir15(s32 v) { return v; }
static inline void touchGroup(HitObject* a, HitObject* b, HitCapsule* h)
{
    u32 m;
    HitCapsule* hh;

    for (m = 0; m < b->nSlots; m++) {
        hh = &b->slots[m];
        if (hh->state != 0 && hh->init.group == h->init.group) {
            collision_ContactSlotsTouchObject(hh, 1, a);
        }
    }
}
void HitColl_CheckCollision(HitObject* a, HitObject* b) {
    s32 n;
    s32 i;
    u32 mask;
    s32 nflag;
    u32 mask2;
    u32 k;
    s32 found;
    CoDamageLogTable* fl;
    HitCapsule* h;
    HitCapsule* h_2;
    HitCapsule* h2;
    s32 grazed;
    HitResult* hu;
    u32 mode;
    f32 dmg;

    n = b->nSlots;
    if (n == 0) {
        return;
    }
    mask = 1 << a->kind;
    for (i = 0; i < n; i++) {
        h = &b->slots[i];
        if (h->state != 0 && (h->init.target_kinds & mask)) {
            break;
        }
    }
    if (i == n) {
        return;
    }
    fl = &coDamageLog;
    if (fl->enabled) {
        mask2 = 1 << b->kind;
        nflag = 0;
        for (i = 0; i < a->nSlots; i++) {
            h = &a->slots[i];
            if (h->state != 0 && !h->init.always_hit && h->init.attack_kind != 8 && (h->init.target_kinds & mask2) &&
                ((mode = b->ground_or_air) == 2 || (h->init.hits_air && mode == 1) || (h->init.hits_ground && mode == 0)) &&
                !collision_HasContactSlotObject(b->owner, h)) {
                nflag++;
                coDamageLog.slot_hit[i] = 1;
            } else {
                coDamageLog.slot_hit[i] = 0;
            }
        }
    }
    for (i = 0; i < b->nSlots; i++) {
        h_2 = &b->slots[i];
        if (h_2->state == 0 || !(h_2->init.target_kinds & mask)) continue;
        mode = a->ground_or_air;
        if (!(mode == 2 || (h_2->init.hits_air && mode == 1) || (h_2->init.hits_ground && mode == 0))) continue;
        if (collision_HasContactSlotObject(a, h_2)) continue;
        grazed = __ir15(h_2->init.always_hit != 0);
        if (fl->enabled && !grazed && nflag) {
            found = 0;
            for (k = 0; k < a->nSlots; k++) {
                if (coDamageLog.slot_hit[k] == 0) continue;
                h2 = &a->slots[k];
                if (h_2->init.attack_kind == 9 || h2->init.attack_kind == 9) {
                    if (h_2->init.attack_kind != h2->init.attack_kind && collision_ResolveTwoObjectSegments(h_2, h2, b->scale, a->scale)) {
                        found = 1;
                        b->detect_owner = a->owner;
                        break;
                    }
                } else if (h_2->init.var_can_clash == 1 && h2->init.var_can_clash == 1 && collision_ResolveTwoObjectSegments(h_2, h2, b->scale, a->scale)) {
                    dmg = collision_CalcClashDamage(h2, a->sweep, h_2, b->sweep);
                    clearGroupSlotHits(a, b, h2);
                    if (dmg > a->dealt.max_clash) {
                        a->dealt.max_clash = dmg;
                    }
                    if (a->clash_cb != NULL) {
                        a->clash_cb(a->owner, h2, dmg);
                    }
                    dmg = collision_CalcClashDamage(h_2, b->sweep, h2, a->sweep);
                    touchGroup(a, b, h_2);
                    if (dmg > b->dealt.max_clash) {
                        b->dealt.max_clash = dmg;
                    }
                    if (b->clash_cb != NULL) {
                        b->clash_cb(b->owner, h2, dmg);
                    }
                    found = 1;
                    break;
                }
            }
            if (found) continue;
        }
        if (h_2->init.attack_kind == 9) {
            for (k = 0; k < hurtCount(a); k++) {
                if (collision_ResolveObjectVsSegmentEntry(h_2, getHurt(a, k))) {
                    b->detect_owner = a->owner;
                    break;
                }
            }
        } else if (clobject_GetLinkedEffectiveState(a) != 2 && (h_2->init.target_kinds & mask)) {
            for (k = 0; k < hurtCount(a); k++) {
                hu = getHurt(a, k);
                if (collision_ResolveObjectVsEntry(h_2, hu, grazed)) {
                    coSetDamageLog(a, hu, b, h_2);
                    break;
                }
            }
        }
    }
}

void clobject_ClearDamage(HitObject* o) {
    o->damage.amount = 0.0f;
    o->damage.taken = 0.0f;
    o->damage.max_taken = 0.0f;
    o->dealt.max_dealt = 0.0f;
    o->dealt.victim = 0;
    o->dealt.max_clash = 0.0f;
    o->detect_owner = 0;
}

/* o's hit this frame = the damage log's strongest entry */
void HitColl_ActOnCollision(HitObject* o) {
    Vec3 v;
    f32 best;
    u32 i;
    s32 idx;
    CoDamageLog* e;

    if (coDamageLog.count != 0) {
        best = (-1.0f);
        for (i = 0; i < coDamageLog.count; i++) {
            if (coDamageLog.entries[i].amount > best) {
                best = coDamageLog.entries[i].amount;
                idx = i;
            }
        }
        if (best > 0.0f) {
            o->damage.log_index = idx;
            e = &coDamageLog.entries[idx];
            if (collision_ComputeSweptContactNormal(e->hit, e->attacker->sweep, e->seg, o->sweep, &v) == 0) {
                v = o->gravity_up;
            }
            o->damage.attack_vector = v;
            collision_BlendContactNormalsByWeight(e->hit, &v, &o->gravity_up, &o->damage.knockback_dir);
            o->damage.attacker_kind = e->attacker->kind;
            o->damage.amount = best;
            o->damage.log_pos = e->pos;
            o->damage.kind = e->hit->init.attack_kind;
        }
    }
}

s32 clobject_FindCameraHitAtPoint(HitObject* obj, Vec3* p, s32* out) {
    s32 i;
    HitCapsule* e;

    for (i = 0; i < obj->nSlots; i++) {
        e = &obj->slots[i];
        if (e->state != 0 && e->init.var_hits_camera_eye && collision_TestPointVsSweptSphere(e, p, obj->scale) != 0) {
            *out = e->init.attack_kind;
            return 1;
        }
    }
    return 0;
}

s32 clobject_SlotOverlapsObject(HitCapsule* hit, HitObject* o) {
    s32 i;

    if (hit->state != 0 && clobject_GetLinkedEffectiveState(o) != 2) {
        for (i = 0; i < o->nSegs; i++) {
            if (collision_ResolveObjectVsEntry(hit, &o->segs[i], 0) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

CoDamageLog* coGetDamageLog(HitObject* o, s32 i) {
    if (o != coDamageLog.owner) {
        OSReport("in coGetDamageLog error!");
        __assert(String__clobject_c, 0x3FD, "0");
    }
    return &coDamageLog.entries[i];
}
