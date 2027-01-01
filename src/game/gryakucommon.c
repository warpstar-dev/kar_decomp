#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbvector.h"
#include "game/grwork.h"
#include "game/gryakulib.h"
#include "game/grglobal.h"
#include "game/gryakucommon.h"
#include "game/grlib.h"
#include "game/grcoll.h"
#include "game/gryakueffect.h"
#include "game/vecinline.h"

void gryakulib_SetOrientationBasis(GroundYaku* gyp, Vec3* a, Vec3* b, f32 f) {
    Vec3 tmp;
    lbvector_NormalizeWithAxisFallback(b, &gyp->up);
    lbvector_CrossNormalize(&gyp->up, a, &tmp);
    lbvector_CrossNormalize(&tmp, &gyp->up, &gyp->forward);
}

/* yaku joint helpers */

struct HSD_JObj* gryakucommon_GetJobjByAnchorScope(GroundYaku* gyp, s32 idx, s32 kind) {
    switch (kind) {
    case 0:
        return grGlobalP->partsAll.parts[idx].jobj;
    case 1:
        return gyp->partsAll.parts[idx].jobj;
    default:
        __assert("gryakucommon.c", 0x3A, "0");
        return NULL;
    }
}

void gryakucommon_SyncJobjToEventposMatrix(HSD_GObj* gobj, s32 id, s32 flag, f32 height, f32 scale) {
    f32 m[3][4];
    Vec3 pos;
    Vec3 up;
    Vec3 fwd;
    Vec3 side;
    Vec3 hit;
    Vec3 off;
    GroundYaku* d = gobj->user_data;
    s32 idx = -1;
    grGetEventpos(id, &pos, &up, &fwd);
    if (flag != 0) {
        off.x = 0.0f;
        off.y = -height;
        off.z = 0.0f;
        off.x += pos.x;
        off.y += pos.y;
        off.z += pos.z;
        idx = EnvColl_RaycastAny(&pos, &off, &hit);
        if (grGetCollisionFaceMaterialId(idx) == 0x1D) {
            idx = -1;
        }
    }
    if (grIsFaceIdInvalid(idx) == 0) {
        pos = hit;
        grGetFaceNormal(idx, &fwd);
        side = vecCross(&fwd, &up);
        up = vecCross(&side, &fwd);
    } else {
        side = vecCross(&fwd, &up);
    }
    m[0][0] = side.x;
    m[1][0] = side.y;
    m[2][0] = side.z;
    m[0][1] = fwd.x;
    m[1][1] = fwd.y;
    m[2][1] = fwd.z;
    m[0][2] = up.x;
    m[1][2] = up.y;
    m[2][2] = up.z;
    m[0][3] = pos.x;
    m[1][3] = pos.y;
    m[2][3] = pos.z;
    if (d->var_undo_stage_scale) {
        gryakueffect_ScaleOrientationMatrix(m, 1.0f / grGetStageScale());
    }
    gryakueffect_ScaleOrientationMatrix(m, scale);
    HSD_JObjCopyMtx(gobj->hsd_obj, m);
}

s32 gryakucommon_LookupKeyTbl(GrKeyTbl* l, s32 key) {
    s32 i;
    for (i = 0; i < l->num; i++) {
        if (key == l->entries[i].key) {
            return l->entries[i].val;
        }
    }
    return 0;
}
