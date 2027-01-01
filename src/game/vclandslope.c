#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/math.h"
#include "msl/math_inline.h"
#include "game/lbvector.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vecinline.h"

void vcSetLandSlopeDir(VcWork* p) {
    Vec3 v;
    f32 a, b;
    s32 r;
    vcGetUnderContactOfs(p, &v);
    lbvector_NormalizeWithAxisFallback(&v, &v);
    a = vlInner((Vec3*)(&p->forward), &v);
    b = vlInner(&p->side, &v);
    if (fabs(a) > fabs(b)) {
        if (a > 0.0f) {
            r = 2;
        } else {
            r = 3;
        }
    } else {
        if (b > 0.0f) {
            r = 0;
        } else {
            r = 1;
        }
    }
    p->land_slope_dir = r;
}

void vcUpdateLandSteep(VcWork* p) {
    f32 x = p->param.land_slope_scale;
    p->land_steep = vcIsLandableSlope(p, 0.5f * (1.0f - x) + x) == 0;
}
