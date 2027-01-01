#include "types.h"
#include "game/vcwork.h"
#include "game/lbcamera.h"
#include "game/machine.h"
#include "game/cmlib.h"
#include "game/rider.h"

s32 vcIsInView(VcWork* d, struct HSD_CObj* x) {
    if (vcIsOwnCObj(d, x) || lbcamera_IsSphereVisible(x, &d->center, d->param.cam_sphere_radius, 5.0f)) {
        return 1;
    }
    return 0;
}

s32 vcIsOwnCObj(VcWork* d, struct HSD_CObj* x) {
    s32 r;
    if (d->rider_gobj != NULL) {
        r = RiderGObj_GetPly(d->rider_gobj);
        if (r != 5 && r == camGetCObjPlayer(x)) {
            return 1;
        }
    }
    return 0;
}

void vcApplyCamFlash(VcWork* d, s32 x, s32 y, s32 a, s32 b) {
    if (a == 1) {
        camApplyFlashAll(x, y);
    } else if (b != 5) {
        camApplyFlash(camGetRiderCam(b), x, y);
    }
}

void vcResetCamFlash(VcWork* d, s32 a, s32 b) {
    if (a == 1) {
        camResetFlashAll();
    } else if (b != 5) {
        camResetFlash(camGetRiderCam(b));
    }
}

s32 vcIsFullDetail(VcWork* d, struct HSD_CObj* x) {
    if (d->is_demo || d->full_detail || (camCObjGetSplitCount(x) == 1 && vcIsOwnCObj(d, x))) {
        return 1;
    }
    return 0;
}
