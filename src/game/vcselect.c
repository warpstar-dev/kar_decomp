#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"
#include "game/vccommonstate.h"

s32 vcSelect_MotionTable[] = { 85, 86, 87, 88 };

void vcSelect_Enter(VcWork* p, s32 idx, s32 kind) {
    s32 flag = 0;
    switch (kind) {
    case 0:
        Machine_ActionStateChange(p, 5, -1, 0, 0.0f, 1.0f);
        break;
    case 1:
        Machine_ActionStateChange(p, 5, vcSelect_MotionTable[idx], 0, 0.0f, 1.0f);
        break;
    case 2:
        Machine_ActionStateChange(p, 5, VCSTARMOTION_TITLE, 0, 0.0f, 1.0f);
        break;
    case 3:
        Machine_ActionStateChange(p, 5, VCMOTION_RADARCHART, 0, 0.0f, 1.0f);
        flag = 1;
        break;
    }
    vcDisableColl(p);
    p->no_trail |= 1;
    vcSetAirborne(p);
    vcClearAllVel(p);
    if (flag) {
        if (p->kind == 0) {
            vcStarEngineOff(p);
        } else if (p->kind == 1) {
            vcWheelEngineOff(p);
        }
    }
}

void vcSelect_Anim(VcWork* p) {
    if (p->motion.ended) {
        if (p->kind == 0) {
            vcStarEngineOff(p);
        } else if (p->kind == 1) {
            vcWheelEngineOff(p);
        }
    }
}

void vcSelect_Input(struct VcWork* p)
{
}

void vcSelect_Phys(struct VcWork* p)
{
}

void vcSelect_Coll(struct VcWork* p)
{
}
