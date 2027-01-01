#include "types.h"
#include "game/vcwork.h"
#include "game/vcdata.h"
#include "game/machine.h"
#include "game/vccommonstate.h"
#include "game/rdsignal.h"

void vcStartQuickSpin(VcWork* p, s32 dir) {
    if (!p->damaged && !p->sleeping && !p->adhered && !p->quick_spin) {
        p->spin.start = 1;
        p->spin.frames = 0.0f;
        p->spin.dir = dir;
        p->spin.tornado = 0;
        p->spin.mininado = 0;
        p->spin.from_input = 1;
        p->spin.from_panel = 0;
        p->spin.brake_frames = 0;
        vcActionQuickSpinTurn_Enter(p);
        p->spin.brake_frames = stc_vcCommonParam->spin_brake_frames;
    }
}

void vcActionQuickSpinTurn_Enter(VcWork* p) {
    s32 anim;
    p->script_signals.frame_signal = 0;
    anim = (p->spin.dir == -1) ? 0x41 : 0x42;
    vcSetAction(p, VCACTION_QUICKSPINTURN, anim, 0, 0.0f, 1.0f);
    vcRequestSpinTurnEffect(p);
    p->spin.anim_len = vcGetAnimFrames(p, anim);
    p->spin.end_effect = 0;
    p->quick_spin = 1;
    p->wall_reflect = stc_vcCommonParam->spin_wall_reflect;
    p->no_machine_bump |= 2;
}

void vcActionQuickSpinTurn_Anim(VcWork* p) {
    if (vcTestClearFrameSignal(p)) {
        vcPlayQuickSpinSFX(p);
    }
    if (!p->spin.end_effect) {
        if (p->motion2.frame >= p->spin.anim_len - stc_vcCommonParam->spin_end_effect_frames) {
            vcRequestSpinTurnEndEffect(p);
            p->spin.end_effect = 1;
        }
    }
    if (p->motion2.ended) {
        vcResetAction(p);
    }
}

void vcActionQuickSpinTurn_Input(struct VcWork* p)
{
}

void vcActionQuickSpinTurn_Phys(VcWork* p) {
    if (p->ground_or_air == 0) {
        vcApplyBrake(p, stc_vcCommonParam->spin_brake);
    }
}
