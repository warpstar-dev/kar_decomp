#include "types.h"
#include "game/machine.h"

/* the landing motion of both machine families: [VcWork.land_slope_dir][VcWork.land_steep]; no code */
s32 vcLanding_MotionTable[4][2] = {
    { 6, 7 },
    { 8, 9 },
    { 0xA, 0xB },
    { 0xC, 0xD },
};
