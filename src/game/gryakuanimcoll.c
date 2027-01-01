#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grwork.h"
#include "game/grglobal.h"
#include "game/grcoll.h"
#include "game/gryakuanim.h"
#include "game/grzonecover.h"
#include "game/grdispbbox.h"

void gryakuanim_InitCollisionRecords(GroundYaku* gyp) {
    GrCollDesc* coll = gyp->data->localCollData;
    if (coll != NULL) {
        grcoll_Setup(&grGlobalP->coll, &grGlobalP->total, &gyp->coll, coll, &gyp->partsAll);
    } else {
        grcoll_Clear(&gyp->coll);
    }
}

void gryakuanim_UpdateCollisionTransforms(GroundYaku* gyp) {
    GrCollDesc* coll = gyp->data->localCollData;
    if (coll != NULL) {
        grcoll_UpdateMoving(&gyp->coll, coll);
    }
}

void gryakuanim_UpdateAllCollisionTransforms(GroundYaku* gyp) {
    GrCollDesc* coll = gyp->data->localCollData;
    if (coll != NULL) {
        grcoll_UpdateAll(&gyp->coll, coll);
    }
}

void gryakuanim_SetCollEnabled(GroundYaku* gyp, s32 x) {
    if (gyp->data->localCollData != NULL) {
        grcoll_SetAllJointsColl(&gyp->coll, x);
    }
}

void gryakuanim_ApplyZoneEnabledState(GroundYaku* gyp, s32 x) {
    if (gyp->data->localCollData != NULL) {
        grzone_SetAllZonesEnabled(&gyp->coll, x);
    }
}

void gryakuanim_InitDisplayBboxRecords(GroundYaku* gyp) {
    GrDataCEnt** p = gyp->data->model_data;
    GrDispBBoxData* x;
    if (p != NULL && (x = (*p)->dispBBoxData) != NULL) {
        grdispbbox_InitRuntimeRecords(&gyp->dispBBox, x, &gyp->partsAll, 1.0f);
    } else {
        grdispbbox_Clear(&gyp->dispBBox);
    }
}

void gryakuanim_SetDisplayBboxUpdate(GroundYaku* gyp, s32 v) {
    grdispbbox_SetUpdateEnabled(&gyp->dispBBox, v);
}

void gryakuanim_FreeDisplayBboxRecords(GroundYaku* gyp) {
    grdispbbox_FreeParts(&gyp->dispBBox);
}

void gryakuanim_UpdateDisplayBboxRecords(GroundYaku* gyp) {
    grdispbbox_UpdateJobjBoundsRecordArray(&gyp->dispBBox);
}

void gryakuanim_UpdateVisibleModelParts(GroundYaku* gyp, HSD_CObj* cobj, GrDispBBoxCameraState* view) {
    grdispbbox_HideDisplayHandles(gyp->partsAll.dobjs, (*gyp->data->model_data)->dobj_num);
    grdispbbox_EnableVisibleModelParts(&gyp->dispBBox, cobj, view, gyp->partsAll.dobjs, gyp->var_force_visible);
}
