#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/machine.h"
#include "game/mpcoll.h"

s32 rdMetaKnightReadyPushEnd_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdMetaKnightReadyPushEnd_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightReadyPushEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_READYPUSHEND, -1, 0x0, 0.0f, 1.0f, 0.0f);
    rdMetaKnightReadyPushEnd_ClearMachineInput(p);
}

void rdMetaKnightReadyPushEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnightReady_Enter(p);
    }
}

void rdMetaKnightReadyPushEnd_ClearMachineInput(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 0);
}

void rdMetaKnightReadyPushEnd_Input(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 0);
    if (rdMetaKnightReadyPushStart_CheckEnter(p) != 0) return;
}

void rdMetaKnightReadyPushEnd_Phys(struct RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdMetaKnightReadyPushEnd_Coll(struct RdWork* p) {
    rdMetaKnightReadyPush_Coll(p);
}

void rdMetaKnightReadyPushEnd_PostColl(struct RdWork* p) {
    rdMetaKnightReadyPush_PostColl(p);
}

void rdMetaKnightReadyPushEnd_Cam(struct RdWork* p) {
    rdMetaKnightReadyPush_Cam(p);
}

void rdMetaKnight_RaceStart(RdWork* p) {
    rdMetaKnight_EnableSwing(p);
    switch (p->state) {
    case 0x1D:
        rdMetaKnightRun_Enter(p);
        break;
    case 0x1E:
        rdMetaKnightPushStart_Enter(p, p->anim_frame);
        break;
    case 0x1F:
        rdMetaKnightPush_Enter(p, p->anim_frame);
        break;
    case 0x20:
        rdMetaKnightPushEnd_Enter(p, p->anim_frame);
        break;
    }
}
