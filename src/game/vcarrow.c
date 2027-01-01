#include "types.h"
#include "game/vcwork.h"
#include "game/vcdata.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/machine.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnlib.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbairride.h"
#include "game/rider.h"
#include "dolphin/mtx.h"
#include "game/gmglobal.h"
#include "sysdolphin/baselib/gobj.h"

void vcCreateArrow(VcWork* p) {
    p->arrow_jobj = HSD_JObjLoadJoint(stc_vcDataCommon->arrow_joint);
    vcSetArrowColor(p);
}

void vcRemoveArrowJObjs(VcWork* p) {
    HSD_JObjRemoveAll(p->arrow_jobj);
}

static inline HSD_MObj* getObj(HSD_JObj* j) { HSD_DObj* r = HSD_JObjGetDObj(j); if (r != NULL) { return r->mobj; } return NULL; }

void vcSetArrowColor(VcWork* p) {
    GXColor v;
    if (p->rider_gobj != NULL) {
        RiderGObj_GetArrowColor(p->rider_gobj, &v);
        getObj(p->arrow_jobj->child)->mat->diffuse = v;
    }
}

void vcSetArrowParent(VcWork* p, s32 arrow_parent, s32 add) {
    Vec3 v;
    p->arrow_parent = arrow_parent;
    if (add != 0) {
        v.x = p->local_center.x + p->param.arrow_offset.x;
        v.y = p->local_center.y + p->param.arrow_offset.y;
        v.z = p->local_center.z + p->param.arrow_offset.z;
    } else {
        v = p->param.arrow_offset;
    }
    HSD_JObjSetTranslate(p->arrow_jobj->child, &v);
}

void vcUpdateArrowTilt(VcWork* p) {
    HSD_JObj* jobj = p->arrow_jobj->child;
    f32 cur = HSD_JObjGetRotationX(jobj);
    f32 d = 0.017453292f * stc_vcCommonParam->arrow_tilt_angle * vcGetRiderStickY(p) - cur;
    f32 lim;
    if (d) {
        lim = 0.017453292f * stc_vcCommonParam->arrow_tilt_step;
        if (d > lim) {
            d = lim;
        } else if (d < -lim) {
            d = -lim;
        }
        HSD_JObjSetRotationX(jobj, cur + d);
    }
}

void vcRenderArrow(VcWork* p, HSD_CObj* cobj, u32 pass) {
    if (pass == 0) {
        if (p->rider_gobj != NULL && !p->no_arrow && gmIsReplay() == 0 && gmIsTitleMode() == 0 && gmIsTimeAttackEnded() == 0
            && (RiderGObj_GetPly(p->rider_gobj), vcIsOwnCObj(p, cobj) != 0)) {
            p->arrow_visible = 1;
        } else {
            p->arrow_visible = 0;
        }
    }
    if (p->arrow_visible) {
        HSD_JObjCopyMtx(p->arrow_jobj, HSD_JObjGetMtxPtr(p->joints[p->arrow_parent].jobj));
        HSD_JObjDispAll(p->arrow_jobj, 0, HSD_GObj_GetRenderMask(pass), 0);
    }
}
