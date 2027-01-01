#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/dobj.h"
#include "game/grlib.h"
#include "game/grglobal.h"
#include "game/grdispbbox.h"
#include "game/grnullpos.h"
#include "game/cmlib.h"
#include "game/grcoursespline.h"
#include "game/plclearchecker.h"
#include "game/grcommon.h"

void grdispbbox_InitGroundState(GrGlobal* gp) {
    GrDataC* r = gp->data->root_model;
    if (r != NULL) {
        grdispbbox_InitRuntimeRecords(&gp->dispBBox, r->disp->dispBBoxData, &gp->partsAll, grGetStageScale());
        grdispbbox_InitCourseVisibilityTable(&gp->course_vis, r->course_vis);
        grdispbbox_SetPositionGroupVisibilityTable(&gp->pos_group_vis, r->pos_group_vis);
        return;
    }
    gp->dispBBox.data = NULL;
    gp->dispBBox.parts = NULL;
    gp->dispBBox.boxes = NULL;
    grdispbbox_InitCourseVisibilityTable(&gp->course_vis, NULL);
    grdispbbox_SetPositionGroupVisibilityTable(&gp->pos_group_vis, 0);
}

void grdispbbox_DestroyGroundState(GrGlobal* gp) {
    if (gp->dispBBox.data != NULL && gp->dispBBox.parts != NULL) {
        HSD_Free(gp->dispBBox.parts);
    }
    grdispbbox_DestroyCourseVisibilityTable(&gp->course_vis);
    fn_grdispbbox_DestroyPositionGroupVisibilityTable(&gp->pos_group_vis);
}

void grdispbbox_UpdateJobjBoundsRecords(GrGlobal* p) {
    grdispbbox_UpdateJobjBoundsRecordArray(&p->dispBBox);
}

void grdispbbox_UpdateVisiblePartsForCamera(GrGlobal* gp, HSD_CObj* cobj, s32 player, GrDispBBoxCameraState* view) {
    s32 i;
    s32 n = gp->data->root_model->disp->dobj_num;
    HSD_DObj** dobjs = gp->partsAll.dobjs;
    for (i = 0; i < n; i++) {
        HSD_DObjSetFlags(*dobjs, 1);
        dobjs++;
    }
    grdispbbox_EnableVisibleModelParts(&gp->dispBBox, cobj, view, gp->partsAll.dobjs, 0);
    i = FALSE;
    if (grIsMultiView() && !camCObjIsPaused(cobj) && !camCObjIsReplay(cobj)) {
        i = TRUE;
    }
    if (i) {
        grdispbbox_ApplyCourseVisibility(&gp->course_vis, player, gp->partsAll.dobjs);
        grdispbbox_ApplyPositionGroupVisibility(&gp->pos_group_vis, player, gp->partsAll.dobjs);
    }
}

void grdispbbox_InitCourseVisibilityTable(GrCourseVis* s, GrCourseVisAnimSet* src) {
    s32 n;
    s32 i;
    s->src = src;
    if (src != NULL) {
        n = grGetConnectSplineNum();
        s->tbl = HSD_Alloc(n * 4);
        for (i = 0; i < n; i++) {
            s->tbl[i] = NULL;
        }
        for (i = 0; i < src->n; i++) {
            GrCourseVisAnim* k = &src->anims[i];
            s->tbl[k->id] = k;
        }
    }
}

void grdispbbox_DestroyCourseVisibilityTable(GrCourseVis* p) {
    if (p->src != NULL) {
        HSD_Free(p->tbl);
    }
}

void grdispbbox_ApplyCourseVisibility(GrCourseVis* s, s32 a, struct HSD_DObj** dobjs) {
    CoursePos info;
    GrCourseVisAnim* an;
    GrCourseVisKey* k;
    s32 i;
    if (s->src != 0) {
        plGetCoursePos(a, &info);
        if (info.id != -1) {
            an = s->tbl[info.id];
            if (an != NULL) {
                for (i = 1; i < an->nkeys; i++) {
                    if (info.t < an->keys[i].time) {
                        break;
                    }
                }
                k = &an->keys[i - 1];
                if (k->dobjs != NULL) {
                    for (i = 0; i < k->n; i++) {
                        HSD_DObjSetFlags(dobjs[k->dobjs[i]], 1);
                    }
                }
            }
        }
    }
}

void grdispbbox_SetPositionGroupVisibilityTable(T_800E6758** p, T_800E6758* v) {
    *p = v;
}

void fn_grdispbbox_DestroyPositionGroupVisibilityTable(void* p) {
}

void grdispbbox_ApplyPositionGroupVisibility(T_800E6758** s, s32 a, struct HSD_DObj** dobjs) {
    T_800E6758* d = *s;
    GrGlobal* gp = grGlobalP;
    T_800E6758_Group* g;
    Vec3 pos;
    s32 i;
    s32 j;
    T_800E6758_List* e;
    s32 idx;
    if (d != NULL) {
        plGetPosition(a, &pos);
        idx = grGetZonePriorityAtPos(gp, &pos);
        if (idx != -1) {
            g = &d->groups[idx];
            if (g != NULL) {
                for (i = 0; i < g->n; i++) {
                    e = &g->lists[i];
                    if (e->dobjs != NULL) {
                        for (j = 0; j < e->n; j++) {
                            HSD_DObjSetFlags(dobjs[e->dobjs[j]], 1);
                        }
                    }
                }
            }
        }
    }
}
