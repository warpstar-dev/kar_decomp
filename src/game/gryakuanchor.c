#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grlib.h"
#include "game/grwork.h"
#include "game/lbvector.h"
#include "game/grparts.h"
#include "game/vecinline.h"
#include "game/gryakueffect.h"

void gryakueffect_ScaleOrientationMatrix(f32 m[3][4], f32 s) {
    m[0][0] *= s;
    m[1][0] *= s;
    m[2][0] *= s;
    m[0][1] *= s;
    m[1][1] *= s;
    m[2][1] *= s;
    m[0][2] *= s;
    m[1][2] *= s;
    m[2][2] *= s;
}

void grSyncRootAnchorJobjMatrix(GroundYaku* d) {
    f32 m[3][4];
    HSD_JObj* jobj;
    if (d->data->model_data != NULL) {
        jobj = d->stage_jobj;
        if (jobj != NULL) {
            PSMTXCopy(HSD_JObjGetMtxPtr(jobj), m);
            if (d->var_undo_stage_scale) {
                gryakueffect_ScaleOrientationMatrix(m, 1.0f / grGetStageScale());
            }
            HSD_JObjCopyMtx(d->gobj->hsd_obj, m);
        }
    }
}

void grSyncIndexedAnchorJobjMatrix(GroundYaku* obj, s32 idx)
{
    HSD_JObj* jobj;
    s32 i;
    HSD_JObj* dst;
    Vec3 v;
    f32 mtx[3][4];

    if (obj->data->model_data == NULL) {
        return;
    }
    jobj = obj->stage_jobj;
    if (jobj == NULL) {
        return;
    }
    dst = obj->partsAll.parts[idx].jobj;
    PSMTXCopy(HSD_JObjGetMtxPtr(jobj), mtx);
    for (i = 0; i < 3; i++) {
        v.x = mtx[0][i];
        v.y = mtx[1][i];
        v.z = mtx[2][i];
        if (!lbEqZeroVec(v)) {
            lbvector_NormalizeWithAxisFallback(&v, &v);
        }
        mtx[0][i] = v.x;
        mtx[1][i] = v.y;
        mtx[2][i] = v.z;
    }
    HSD_JObjCopyMtx(dst, mtx);
}

__declspec(section ".sdata2") static u8 pad_800F75B4[4] = { 0 };
