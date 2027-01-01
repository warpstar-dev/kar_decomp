#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/sfxid.h"
#include "game/rdstate.h"
#include "game/machine.h"
#include "game/rdsignal.h"

void rdKirby_RaceStart(RdWork* p) {
    switch (p->state) {
    case 0x1D:
        rdKirbyRun_Enter(p);
        break;
    case 0x1E:
        rdKirbyPushStart_Enter(p, 1, p->anim_frame);
        break;
    case 0x1F:
        rdKirbyPush_Enter(p, 1, p->anim_frame);
        break;
    case 0x20:
        rdKirbyPushEnd_Enter(p, p->anim_frame);
        break;
    }
}

s32 rdKirbyRun_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdKirbyRun_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyRun_Enter(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_RUN, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 3;
    rdRun_Enter(p);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
    p->mv.co.wave_count = p->attr.kirby->wave_loops;
}

static inline f32 myabs(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

void rdKirbyRun_Anim(RdWork* p) {
    rdRun_Anim(p);
    if (p->wing) {
        f32 f = p->turn_blend;
        RdKirbyAttr* d = p->attr.kirby;
        if (myabs(f) < d->wing_flap_turn_max) {
            if (rdTestClearFrameSignal(p)) {
                Rider_PlaySFX(p, SFX_cp_wing_wing1, 1.0f);
                if (p->machine_gobj != NULL) {
                    MachineGObj_RequestCopyWingFallEffect(p->machine_gobj);
                }
            }
        }
    }
    if (Rider_IsAnimRewinded(p) != 0) {
        p->mv.co.wave_count--;
        if (p->mv.co.wave_count == 0) {
            p->mv.co.wave_count = p->attr.kirby->wave_loops;
            if (rdKirbyRun2_CheckEnter(p) != 0) {
                return;
            }
        }
    }
}

void rdKirbyRun_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyPlasmaChargeStart_CheckEnter(p) != 0) return;
    if (rdKirbyPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdKirbyTornadoSpinStart_CheckEnterByInput(p) != 0) return;
    if (rdKirbyQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdKirbyRun_Phys(RdWork* p) {
    rdRun_Phys(p);
}

void rdKirbyRun_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyRun_PostColl(RdWork* p) {
    rdRun_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) return;
    if (rdKirbySpinTurn_CheckEnter(p) != 0) return;
    if (rdKirbyFly_CheckEnter(p) != 0) return;
    if (rdKirbyAccelF_CheckEnter(p) != 0) return;
    if (rdKirbyAccelN_CheckEnter(p) != 0) return;
}

void rdKirbyRun_Cam(RdWork* p) {
    rdRun_Cam(p);
}
