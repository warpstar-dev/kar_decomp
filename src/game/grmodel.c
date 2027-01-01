#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/grlib.h"
#include "game/grglobal.h"
#include "game/grfog.h"
#include <sysdolphin/baselib/jobj.h>

HSD_JObj* grLoadModelJObj(HSD_GObj* gobj, GrDataCEnt* desc, f32 s) {
    HSD_JObj* jobj;
    Vec3 scale;

    if (desc != NULL) {
        jobj = HSD_JObjLoadJoint(desc->joint);
    } else {
        jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
    }
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    scale.z = s;
    scale.y = s;
    scale.x = s;
    HSD_JObjSetScale(jobj, &scale);
    JObj_ClearMOBJFlags(jobj, 0x04000000);
    if (HSD_JObjGetChild(jobj) != NULL) {
        JObj_ClearAllMOBJFlags(jobj, 0x04000000);
    }
    return jobj;
}

void grCreateStageModel(HSD_GObj* gobj) {
    GrDataC4* b;
    GrGlobal* gp = gobj->user_data;
    GrDataC* p = gp->data->root_model;
    Vec3 scale;
    f32 f;

    if (p != NULL) {
        b = p->anim_joint;
    } else {
        b = NULL;
    }
    if (p != NULL) {
        grLoadModelJObj(gobj, p->disp, grGetStageScale());
    } else {
        grLoadModelJObj(gobj, NULL, grGetStageScale());
    }
    if (b != NULL) {
        gp->anim_jobj = HSD_JObjLoadJoint(b->joint);
        f = grGetStageScale();
        scale.z = f;
        scale.y = f;
        scale.x = f;
        HSD_JObjSetScale(gp->anim_jobj, &scale);
    } else {
        gp->anim_jobj = NULL;
    }
}
