#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbkdtree.h"
#include "game/grkdtree.h"
#include "game/lbkdcoll.h"
#include "game/grglobal.h"
#include "game/grcoursespline.h"
#include "game/grrangespline.h"
#include "game/grrail.h"
#include "game/mpcolltypes.h"
#include "game/mpcoll.h"

void grkdtree_Init(void) {
    lbKdtreeInit();
}

/* the stage has a static collision tree */
static inline BOOL grChkStaticCollKdtree(GrGlobal* gp)
{
    if (gp->data->kdtree != NULL && *gp->data->kdtree != NULL) {
        return TRUE;
    }
    return FALSE;
}

void grkdtree_InitStaticCollisionTree(GrGlobal* gp) {
    LbKdtree* t;
    if (!grChkStaticCollKdtree(gp)) {
        __assert("grkdtree.c", 0xC4, "grChkStaticCollKdtree(gp)");
    }
    gp->tree = *gp->data->kdtree;
    t = gp->tree;
    t->objNum = 3;
    fn_lbkdtree_AddObjKind(t, 3);
    fn_lbkdtree_AddObjKind(t, 4);
    fn_lbkdtree_AddObjKind(t, 5);
    gp->kdcoll = lbKdCollCreate();
}

void grkdtree_DestroyStaticCollisionTree(GrGlobal* gp) {
    if (!grChkStaticCollKdtree(gp)) {
        __assert("grkdtree.c", 0xE5, "grChkStaticCollKdtree(gp)");
    }
    lbKdCollFree(gp->kdcoll);
    lbKdtreeFreeObjLists(gp->tree);
}

void grkdtree_InsertRailsAndSplines(GrGlobal* p) {
    grRailInsertIntoKdtree(p);
    grcoursespline_InsertSegmentsIntoKdtree(p);
    grrangespline_InsertSegmentsIntoKdtree(p);
}

LbKdColl* fn_grkdtree_AllocQueryObject(void) {
    return lbKdCollCreate();
}

void grkdtree_QuerySegmentAabb(LbKdColl* p, Vec3* a, Vec3* b, f32 r) {
    MpCollAabb box;
    mpresponse_BuildCapsuleAabbCenterExtents(a, b, &box, r);
    lbKdCollCollectNodes(p, grGlobalP->tree, &box);
}

void grkdtree_ResetQueryIterator(LbKdColl* p) {
    lbKdCollReset(p, grGlobalP->tree);
}

s32 grkdtree_NextQueryObjectIdForKind(LbKdColl* kd_query, s32 obj_kind)
{
    return lbKdCollGetNextObjId(kd_query, grGlobalP->tree, obj_kind);
}
