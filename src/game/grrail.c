#include "types.h"
#include "game/lbkdtree.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/memory.h"
#include "game/lbairride.h"
#include "game/grrail.h"
#include "game/lbspline.h"
#include "sysdolphin/baselib/mtx.h"
#include "game/mpcoll.h"
#include "game/grcommon.h"
#include "sysdolphin/baselib/jobj.h"

struct HSD_AnimJoint;
struct HSD_MatAnimJoint;
struct HSD_ShapeAnimJoint;

static GrRailAll* getSetA(GrGlobal* a) { return &a->rail_all; }

/* one rail's joint: loaded from the rail model and playing the stage's rail joint animation */
static void loadRailJoint(GrRailAll* set, s32 i)
{
    GrRailEntry* e = &set->entries[i];

    e->jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
    HSD_JObjAddAnim(e->jobj, (*fn_grGetRailAnimData()->rail)[fn_grGetRailItem(set, i)->anim_index], NULL, NULL);
    HSD_JObjReqAnimByFlags(e->jobj, 1, 0.0f);
    HSD_AObjSetRate(e->jobj->aobj, 1.0f);
    HSD_JObjAnimAll(e->jobj);
}

/* a rail that moves with a stage joint (joint_index != -1) gets its GrRailMtx: the joint's matrix now / last frame and the inverse */
static void initRailMtx(GrGlobal* gp, GrRailAll* set, s32 i)
{
    GrRailEntry* e = &set->entries[i];
    GrRailItem* item;
    GrRailMtx* m;
    MtxPtr mtx;

    item = fn_grGetRailItem(set, i);
    if (grRailHasPart(set, i)) {
        e->data = HSD_Alloc(0x98);
        m = e->data;
        m->jobj = gp->partsAll.parts[item->joint_index].jobj;
        mtx = HSD_JObjGetMtxPtr(m->jobj);
        PSMTXCopy(mtx, m->mtx);
        PSMTXCopy(mtx, m->prev);
        PSMTXCopy(m->mtx, m->inv);
        HSD_MtxInverse(m->inv, m->inv);
        m->moved = 0;
    } else {
        e->data = NULL;
    }
}

/* builds the stage's rail set (GrGlobal.rail_all) from the stage data: one animated joint per rail, plus the joint
   matrices of the moving rails. */
void grInitRails(GrGlobal* gp)
{
    GrRailAll* set = getSetA(gp);
    GrRailData* railData;
    s32 i;

    railData = set->data = gp->data->rail_data;
    if (railData != NULL) {
        if (railData->num >= Gr_CollRail_NumMax) {
            OSReport("railData->num = %d\n", railData->num);
            __assert("grrail.c", 0x97, "railData->num < Gr_CollRail_NumMax");
        }
        set->entries = HSD_Alloc(railData->num * 8);
        for (i = 0; i < railData->num; i++) {
            loadRailJoint(set, i);
            initRailMtx(gp, set, i);
        }
    }
}

static void* getP(void) { return grGlobalP->tree; }
void grRailInsertIntoKdtree(GrGlobal* gp)
{
    GrRailAll* set = getSetA(gp);
    s32 k;
    s32 i;
    s32 j;
    s32 n;
    s32 id;
    void* p;
    MpCollAabb c;
    Vec3 b;
    Vec3 a;

    n = 0;
    p = getP();
    id = 0;
    if (set->data != NULL) {
        for (i = 0; i < grGetRailDataNum(set); i++) {
            n += grGetRailSplineNumCV(set, i);
        }
        set->pairs = HSD_Alloc(n * 4);
        k = 0;
        for (i = 0; i < grGetRailDataNum(set); i++) {
            if (!grRailHasPart(set, i)) {
                for (j = 0; j < grGetRailSplineNumCV(set, i); j++) {
                    mpresponse_BuildCapsuleAabbCenterExtents(&a, &b, &c, grRailGetCollSegment(set, i, j, &a, &b));
                    lbkdtree_InsertObj(p, 3, id, 1, &c.center);
                    set->pairs[k].i = i;
                    set->pairs[k].j = j;
                    k++;
                    id++;
                }
            }
        }
    }
}

static void updMtx(GrRailEntry* e)
{
    GrRailMtx* m = e->data;
    if (!mpIsMtxEqual(m->mtx, HSD_JObjGetMtxPtr(m->jobj))) {
        PSMTXCopy(m->mtx, m->prev);
        PSMTXCopy(HSD_JObjGetMtxPtr(m->jobj), m->mtx);
        m->moved = 1;
    } else if (m->moved) {
        PSMTXCopy(m->mtx, m->prev);
        m->moved = 0;
    }
}

static void step(GrRailAll* set, s32 i, GrRailEntry* e)
{
    if (grRailHasPart(set, i)) {
        updMtx(e);
    }
}

static GrRailAll* getSet(GrGlobal* a)
{
    return &a->rail_all;
}

void grUpdateRails(GrGlobal* gp)
{
    GrRailAll* set = getSet(gp);
    s32 i;

    for (i = 0; i < grGetRailDataNum(set); i++) {
        step(set, i, &set->entries[i]);
    }
}

void grFreeRails(GrGlobal* gp)
{
    GrRailData* desc = gp->rail_all.data;
    s32 i;

    if (desc != NULL) {
        for (i = 0; i < desc->num; i++) {
            if (gp->rail_all.entries[i].data != NULL) {
                HSD_Free(gp->rail_all.entries[i].data);
            }
        }
        HSD_Free(gp->rail_all.entries);
        HSD_Free(gp->rail_all.pairs);
    }
}

void grRailSetAnimRatio(GrRailAll* set, s32 i, f32 t)
{
    HSD_JObj* jobj;
    HSD_AObj* aobj;

    fn_grGetRailItem(set, i);
    jobj = set->entries[i].jobj;
    aobj = jobj->aobj;
    HSD_JObjReqAnimByFlags(jobj, 1, t * HSD_AObjGetEndFrame(aobj));
    HSD_JObjAnimAll(jobj);
}

s32 grGetRailSplineNumCV(GrRailAll* rail_all, s32 i)
{
    return fn_grGetRailCollSplineData()->rail->data[fn_grGetRailItem(rail_all, i)->coll_spline]->numcv;
}

BOOL grChkRailSplineStartDrawSegId(s32 seg_id)
{
    return seg_id == 0;
}

f32 grRailGetCollSegment(GrRailAll* set, s32 i, s32 j, Vec3* a, Vec3* b)
{
    HSD_Spline* fr = fn_grGetRailCollSplineData()->rail->data[fn_grGetRailItem(set, i)->coll_spline];
    f32 t;
    GrRailMtx* m;

    if (j == 0) {
        splGetCtPoint(fr, j, a);
        *b = *a;
        t = grDataCommon->var_railEndRadius;
    } else {
        splGetCtPoint(fr, j - 1, a);
        splGetCtPoint(fr, j, b);
        t = grGetRailRadius(set, i);
    }
    if (grRailHasPart(set, i)) {
        GrRailEntry* e = &set->entries[i];
        m = e->data;
        mpApplyTwoTransforms(m->inv, m->mtx, a, a);
        mpApplyTwoTransforms(m->inv, m->mtx, b, b);
    }
    return t;
}

f32 grRailGetCollSplineLength(GrRailAll* rail_all, s32 i, s32 j, f32 t)
{
    HSD_Spline* fr = fn_grGetRailCollSplineData()->rail->data[fn_grGetRailItem(rail_all, i)->coll_spline];

    if (j == 0) {
        return 0.0f;
    }
    return t * (fr->segLength[j] - fr->segLength[j - 1]) + fr->segLength[j - 1];
}

f32 grGetRailRadius(GrRailAll* rail_all, s32 i)
{
    return fn_grGetRailItem(rail_all, i)->desc->radius;
}

BOOL grIsReverseRail(GrRailAll* rail_all, s32 i)
{
    GrRailItem* item = fn_grGetRailItem(rail_all, i);
    BOOL ret = FALSE;

    if (item->reverse_rail != -1 && i > item->reverse_rail) {
        ret = TRUE;
    }
    return ret;
}

f32 grrail_ReverseParam(f32 x)
{
    return 1.0f - x;
}

s32 grGetRailReverseSegId(GrRailAll* rail_all, s32 i, s32 seg_id)
{
    if (grChkRailSplineStartDrawSegId(seg_id)) {
        __assert("grrail.c", 0x19C, "!grChkRailSplineStartDrawSegId(seg_id)");
    }
    return fn_grGetRailCollSplineData()->rail->data[fn_grGetRailItem(rail_all, i)->coll_spline]->numcv - seg_id;
}

BOOL grRailHasPart(GrRailAll* rail_all, s32 i)
{
    return fn_grGetRailItem(rail_all, i)->joint_index != -1;
}

