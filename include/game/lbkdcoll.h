#ifndef GAME_LBKDCOLL_H
#define GAME_LBKDCOLL_H

/* lbkdcoll.c, the k-d tree collision queries ("not find FreeLbKdColl!! kcp = %x\n", pool lbKdColl_alloc_data, linked at
 * lbKdCollList). A query (lbKdCollCollectNodesSub / lbKdCollCollectKindNodesSub) collects the leaf nodes of an
 * LbKdtree that a box reaches; lbKdCollGetNextObjId then walks their objects. Offset names where no string says more. */

#include "types.h"
#include "game/lbkdtree.h"
#include "game/mpcolltypes.h"
#include "game/lbcolanim.h"
typedef struct HSD_GObj HSD_GObj;

typedef struct LbKdColl {
    /* 0x000 */ struct LbKdColl* next;
    /* 0x004 */ u16 node[200];   /* the leaf node indices found (lbKdCollAddNode appends one) */
    /* 0x194 */ u16 nodeNum;
    /* 0x196 */ u16 nodeIdx;     /* walk position: node[nodeIdx] (grrangespline_QueryNearestEnabledSegment, grkdtree_NextQueryObjectIdForKind) */
    /* 0x198 */ u16 objIdx;      /* walk position in that node's object list */
    u8 pad19A[0x19C - 0x19A];
} LbKdColl; /* size 0x19C (HSD_ObjAllocInit in lbKdCollInit) */

/* more functions of this file */
s32 lbKdCollAddNode(LbKdColl* out, s32 v);

void lbStopRumbleAll(void);

s32 lbKdCollOverlapBox(MpCollAabb* a, MpCollAabb* b);

void lbStopRumble(u8 no);

struct LbKdtree;
LbKdColl* lbKdCollGetList(void);
LbKdColl* lbKdCollCreate(void); /* allocates one and links it at the list head; returns it */
void lbKdCollReset(LbKdColl* a, struct LbKdtree* b);

void lbKdCollCollectNodesSub(LbKdColl* out, LbKdtree* tree, int idx, MpCollAabb* box);
void lbKdCollCollectNodes(LbKdColl* a, LbKdtree* b, MpCollAabb* c);
s32 lbKdCollCollectKindNodesSub(LbKdColl* out, LbKdtree* tree, s32 c, int idx, MpCollAabb* box);
s32 lbKdCollCollectKindNodes(LbKdColl* a, LbKdtree* tree, s32 c, MpCollAabb* box);
void lbKdCollFree(LbKdColl* obj);

struct Vec3;
struct Vec3* lbBoxGetFaceNormal(s32 face);
void lbBoxGetFaceCorner(struct Vec3* a, struct Vec3* b, s32 face, s32 corner, struct Vec3* out);
void lbKdCollInit(void);

/* the live k-d collision objects (lbKdCollCreate links them, lbKdCollInit clears the list) and their pool */
extern struct HSD_ObjAllocData lbKdColl_alloc_data;

/* the next object of kind objKind in the nodes the query found that it has not returned yet, -1 at the end */
static inline s32 lbKdCollGetNextObjId(LbKdColl* kcp, LbKdtree* kdtree, s32 objKind)
{
    s32 objId;
    s32 i;
    s32 num;

    if (kcp->nodeNum == 0) {
        return -1;
    }
    while (1) {
        do {
            num = lbKdtreeGetObjNum(kdtree, objKind, kcp->node[kcp->nodeIdx]);
            if (num == 0) {
                kcp->nodeIdx++;
            } else {
                if (kcp->objIdx < num) {
                    goto found;
                }
                kcp->nodeIdx++;
                kcp->objIdx = 0;
            }
        } while (kcp->nodeIdx < kcp->nodeNum);
        return -1;
    found:
        i = kcp->objIdx++;
        objId = lbKdtreeGetObjId(kdtree, objKind, kcp->node[kcp->nodeIdx], i);
        if (!lbKdtreeIsVisited(kdtree, objId)) {
            lbKdtreeSetVisited(kdtree, objId);
            return objId;
        }
    }
}

#endif
