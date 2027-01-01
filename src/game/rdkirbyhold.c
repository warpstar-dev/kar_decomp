#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

void rdKirbyHold_Enter(RdWork* p, s32 ability) {
    Rider_ActionStateChange(p, RDKIRBY_HOLD, -1, 2, 0.0f, 1.0f, 0.0f);
    p->kv.kirby.hold.ability = ability;
    if (p->kv.kirby.inhaled_count == 1) {
        p->kv.kirby.hold.multi = 0;
    } else {
        p->kv.kirby.hold.multi = 1;
    }
}

void rdKirbyHold_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        HSD_JObjSetRotationY(p->parts[49].jobj, 0.0f);
        if (p->kv.kirby.hold.ability != -1) {
            rdKirbySwallow_Enter(p);
        } else {
            rdKirbySpit_Enter(p, p->kv.kirby.hold.multi);
        }
    }
}

void rdKirbyHold_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyHold_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyHold_Coll(RdWork* p)
{
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

void rdKirbyHold_PostColl(RdWork* p) {
    HSD_JObj* jobj;
    f32 step;
    f32 ry;
    rdRun_PostColl(p);
    Rider_ApplyModelMatrix(p);
    jobj = p->parts[49].jobj;
    step = 0.017453292f * p->attr.kirby->hold_return_rate;
    ry = HSD_JObjGetRotationY(jobj);
    if (ABS(ry) > 0.00001f) {
        if (ABS(ry) <= step) {
            step = -ry;
        } else {
            step = -step * (f32)(ry < 0.0f ? -1 : 1);
        }
        HSD_JObjAddRotationY(jobj, step);
    } else if (0.0f != ABS(ry)) {
        HSD_JObjSetRotationY(p->parts[49].jobj, 0.0f);
    }
}

void rdKirbyHold_Cam(RdWork* p) {
    rdRun_Cam(p);
}
