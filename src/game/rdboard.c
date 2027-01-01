#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rdcommonstate.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/lbairride.h"
#include "game/lbvector.h"
#include "game/machine.h"
#include "game/rdsignal.h"
#include "game/plclearchecker.h"

void rdBoard_Enter(RdWork* p, HSD_GObj* machine) {
    f32 f;
    s32 r;
    void (*cb)(RdWork*, s32);

    f = plGetStartFrame(p->player);
    r = plGetStartAnim(p->player);
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDSTATE_BOARD, -1, 0, f, 1.0f, 0.0f);
    p->no_hit_coll = 1;
    p->mv.geton.machine = machine;
    p->mv.geton.seat_check = 0;
    MachineGObj_EnterBoard(machine, plGetStartAnim(p->player), f);
    cb = rdKindDescTable[p->kind]->board_enter;
    if (cb != NULL) {
        cb(p, r);
    }
}

void rdBoard_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdBoardEnd_Enter(p);
    } else if (rdTestClearFrameSignal(p)) {
        p->mv.geton.seat_check = 1;
    }
}

void rdBoard_Input(RdWork* p)
{
}

void rdBoard_Phys(RdWork* p)
{
}

void rdBoard_Coll(RdWork* p)
{
}

void rdBoard_PostColl(RdWork* p) {
    Vec3 pos;
    Vec3 a;
    Vec3 out;
    Vec3 b;
    if (p->mv.geton.seat_check != 0) {
        JObj_GetWorldPosition(p->parts[1].jobj, NULL, &pos);
        MachineGObj_GetRiderSitPos(p->mv.geton.machine, &a);
        MachineGObj_GetSitUp(p->mv.geton.machine, &b);
        if (lbvector_ProjectOntoPlaneAtPoint(&a, &b, &pos, &out) <= 0.0f) {
            rdBoardEnd_Enter(p);
        }
    }
}

void rdBoard_Cam(RdWork* p)
{
}
