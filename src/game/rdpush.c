#include "types.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdPush_Anim(RdWork* o, s32 a, s32 b, f32 scale) {
    f32 v = PSVECMag((Vec3*)&o->pos_delta);
    if (v > 0.0405f) {
        v = v * scale;
        if (v > 1.0f) {
            v = 1.0f;
        }
    } else {
        HSD_JObjReqAnimAllByFlags(o->parts[0].jobj, 1, 0.0f);
        v = 0.0f;
    }
    Rider_SetAnimRate(o, v);
    Rider_UpdateTurnBlend(o, a, b);
}

void rdPush_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 1);
}

void rdPush_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdPush_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdPush_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdPush_Cam(RdWork* p) {
    rdRun_Cam(p);
}
