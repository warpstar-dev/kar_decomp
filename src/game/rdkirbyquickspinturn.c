#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/rdstate.h"

s32 rdKirbyQuickSpinTurn_CheckResume(RdWork* p) {
    f32 f;
    if (MachineGObj_IsInputQuickSpin(p->machine_gobj) != 0) {
        f = Rider_GetMachineQuickSpinFrame(p);
        rdKirbyQuickSpinTurn_Enter(p, MachineGObj_GetQuickSpinDir(p->machine_gobj), 0, f);
        return 1;
    }
    return 0;
}

s32 rdKirbyQuickSpinTurn_CheckEnter(RdWork* p) {
    s32 x;
    if (p->copy_kind != COPYKIND_PLASMA && Rider_CheckQuickSpinInput(p, &x) != 0) {
        rdKirbyQuickSpinTurn_Enter(p, x, 1, 0.0f);
        return 1;
    }
    return 0;
}

void rdKirbyQuickSpinTurn_Enter(RdWork* p, s32 dir, s32 flag, f32 frame) {
    Rider_ActionStateChange(p, RDKIRBY_QUICKSPINTURN, dir > 0 ? RDKIRBYMOTION_QUICKSPINTURNR : RDKIRBYMOTION_QUICKSPINTURNL, 0, frame, 1.0f, 0.0f);
    Rider_GiveInvincibility(p, p->attr.kirby->spin_invincible_frames);
    if (flag != 0) Rider_StartMachineQuickSpin(p, dir);
    p->mv.quick_spin_turn.xA38 = 0;
}

void rdKirbyQuickSpinTurn_Anim(RdWork* p) {
    if (MachineGObj_IsInputQuickSpin(p->machine_gobj) == 0) {
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyQuickSpinTurn_Input(RdWork* p) {
    rdKirbySpinTurn_Input(p);
}

void rdKirbyQuickSpinTurn_Phys(RdWork* p) {
    rdKirbySpinTurn_Phys(p);
}

void rdKirbyQuickSpinTurn_Coll(RdWork* p) {
    rdKirbySpinTurn_Coll(p);
}

void rdKirbyQuickSpinTurn_PostColl(RdWork* p) {
    rdKirbySpinTurn_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) return;
    if (rdKirbySpinTurn_CheckEnter(p) != 0) return;
}

void rdKirbyQuickSpinTurn_Cam(RdWork* p) {
    rdKirbySpinTurn_Cam(p);
}
