#ifndef GAME_GRSPLINE_H
#define GAME_GRSPLINE_H

/* grspline.h: the file grGetConnectedRanges's assert of line 0x1C names; only this inline of it is known. */

#include "types.h"
#include "sysdolphin/baselib/debug.h"

/* the end of a spline that local_param stands for: 0 = its start, 1 = its end */
static inline s32 grSplineGetEnd(f32 local_param)
{
    BOOL ok = local_param == 0.0F || local_param == 1.0F;
    if (!ok) {
        __assert("grspline.h", 0x1C, "local_param == 0.0F || local_param == 1.0F");
    }
    return local_param;
}

#endif
