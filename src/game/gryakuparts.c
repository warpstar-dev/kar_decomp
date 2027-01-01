#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grwork.h"
#include "game/grfog.h"
#include "game/gryakueffect.h"
#include "game/grparts.h"

void grYakuLoadModel(HSD_GObj* gobj, s32 x) {
    GrDataCEnt** disp = ((GroundYaku*)gobj->user_data)->data->model_data;
    if (disp != NULL) {
        grLoadModelJObj(gobj, *disp, 1.0f);
    }
}

void grYakuAllocParts(GroundYaku* gyp) {
    GrDataCEnt** pp = gyp->data->model_data;
    if (pp != NULL) {
        GrDataCEnt* m = *pp;
        grAllocParts(&gyp->partsAll, gyp->gobj->hsd_obj, m->joint, m->joint_num, m->dobj_num, m->pobj_num);
    } else {
        grClearParts(&gyp->partsAll);
    }
}

void grYakuFreeParts(GroundYaku* gyp) {
    grFreeParts(&gyp->partsAll);
}
