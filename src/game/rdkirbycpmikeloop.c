#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/efdata.h"
#include "game/lbaudio.h"

void rdKirbyCpMikeLoop_Enter(RdWork* r) {
    f32 f;
    r->cmd_vars[0] = 0;
    Rider_ActionStateChange(r, 0x61, -1, 0xA, 0.0f, 1.0f, 0.0f);
    Rider_DisableHitlag(r);
    rdKirbyCopyMike_ScaleHitColl(r);
    r->ability.mic.effect_scale = r->attr.kirby->mic_effect_scale;
    r->ability.mic.effect = 0;
    f = r->ability.mic.effect_scale;
    r->ability.mic.effect = efRequest(r->gobj, EfKind_QuakeLoopAll, r->ef_group[0], 0x1FE, 0, &r->pos);
    if (r->ability.mic.effect != 0) {
        efSetQuakeScale(r->ability.mic.effect, f, f);
    }
    r->ability.mic.emitter = lbaudio_AllocPlayerEmitter(r->player);
    Rider_StartTrackSFX(r, SFX_cp_mic_atk, r->ability.mic.emitter, 1.0f);
}

void rdKirbyCpMikeLoop_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (p->ability.mic.effect != 0) {
            efDestroyByKey(p->ability.mic.effect);
            p->ability.mic.effect = 0;
        }
        rdKirbyCpMikeEnd_Enter(p);
    } else {
        rdKirbyCopyMike_ScaleHitColl(p);
    }
}

void rdKirbyCpMikeLoop_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyCpMikeLoop_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyCpMikeLoop_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyCpMikeLoop_PostColl(RdWork* p) {
    rdRun_PostColl(p);
    if (p->ability.mic.effect != 0) {
        efSetQuakePos(p->ability.mic.effect, &p->pos);
    }
    Rider_UpdateEmitterPosition(p, p->ability.mic.emitter, p->attr.kirby->mic_emitter_range);
}

void rdKirbyCpMikeLoop_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}
