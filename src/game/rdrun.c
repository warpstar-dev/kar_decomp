#include "types.h"
#include "game/rdwork.h"
#include "game/lbvector.h"
#include "game/rider.h"
#include "game/rddata.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void Rider_UpdateTurnBlend(RdWork* p, s32 a, s32 b) {
    f32 x;
    f32 r;
    f32 ad;
    f32 m;
    f32 d;
    x = p->nml_stickX;
    if (x < 0.0f) {
        x = -x;
    }
    r = lbvector_LerpFloatTableSample(stc_rdCommonParam->turn_curve, 0.1f, x);
    if (p->nml_stickX < 0.0f) {
        r = -r;
    }
    d = stc_rdCommonParam->turn_blend_rate * (r - p->turn_blend);
    if (d < 0.0f) {
        ad = -d;
    } else {
        ad = d;
    }
    m = stc_rdCommonParam->turn_blend_step;
    if (ad > m) {
        if (d < 0.0f) {
            d = -m;
        } else {
            d = m;
        }
    }
    p->turn_blend += d;
    Rider_ApplyDirectionalAnim(p, (s32*)(&p->turn_motion), a, b, p->turn_blend);
}

void rdRun_Enter(RdWork* p) {
    s32 a = rdKindDescTable[p->kind]->get_motion_id(p, 5);
    s32 b = rdKindDescTable[p->kind]->get_motion_id(p, 6);
    Rider_UpdateTurnBlend(p, a, b);
}

void rdRun_Anim(RdWork* p) {
    rdRun_Enter(p);
}

void rdRun_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 0);
}

void rdRun_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdRun_Coll(RdWork* p)
{
}

void rdRun_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdRun_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
