#include "types.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/lbaudio.h"
#include "game/rider.h"
#include "game/hitcoll.h"

void rdKirbyCopyMike_Remove(RdWork* p) {
    Rider_RequestDisplayGroup(p, 2, -1);
    Rider_ApplyDisplayGroup(p, 2);
    Rider_EnableHitlag(p);
    if (p->ability.mic.effect != 0) {
        efDestroyByKey(p->ability.mic.effect);
        p->ability.mic.effect = 0;
    }
    if (p->ability.mic.emitter != -1) {
        Rider_StopTrack(p, p->track);
        lbaudio_ReleaseEmitter(p->ability.mic.emitter);
        p->ability.mic.emitter = -1;
    }
    rdKirbyCopyMike_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}

void rdKirbyCopyMike_OnDamage(RdWork* p, struct HitDamage* damage) {
    Rider_RequestDisplayGroup(p, 2, -1);
    Rider_ApplyDisplayGroup(p, 2);
    Rider_EnableHitlag(p);
    if (p->ability.mic.effect != 0) {
        efDestroyByKey(p->ability.mic.effect);
        p->ability.mic.effect = 0;
    }
    if (p->ability.mic.emitter != -1) {
        Rider_StopTrack(p, p->track);
        lbaudio_ReleaseEmitter(p->ability.mic.emitter);
        p->ability.mic.emitter = -1;
    }
    rdKirbyCopyMike_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}

void rdKirbyCopyMike_OnInterrupt(RdWork* p) {
    Rider_RequestDisplayGroup(p, 2, -1);
    Rider_ApplyDisplayGroup(p, 2);
    Rider_EnableHitlag(p);
    if (p->ability.mic.effect != 0) {
        efDestroyByKey(p->ability.mic.effect);
        p->ability.mic.effect = 0;
    }
    if (p->ability.mic.emitter != -1) {
        Rider_StopTrack(p, p->track);
        lbaudio_ReleaseEmitter(p->ability.mic.emitter);
        p->ability.mic.emitter = -1;
    }
    rdKirbyCopyMike_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}

void rdKirbyCopyMike_ScaleHitColl(RdWork* p) {
    HitCapsule* e;
    s32 i;
    for (i = 0; i < p->coll->nSlots; i++) {
        if ((u32)p->cmd_vars[0] != 0) {
            e = &p->coll->slots[i];
            if (e->state != 0) {
                e->init.scale = e->init.scale * p->attr.kirby->mic_hit_scale;
            }
        }
    }
    p->cmd_vars[0] = 0;
}
