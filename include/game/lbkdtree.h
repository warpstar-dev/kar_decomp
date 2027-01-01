#ifndef GAME_LBKDTREE_H
#define GAME_LBKDTREE_H

/* the k-d tree of lbkdtree.c (HAL's own header name: lbkdtree.c's assert pool holds "lbkdtree.h"). A tree (pool
 * lbKdTree_alloc_data, 0x5C) holds nodeNum nodes (pool lbKdTree_node_alloc_data, 0x50) that split the ground's bounding
 * box; each object kind (fn_lbkdtree_AddObjKind) keeps per-node lists of the object ids that reach the node
 * (lbkdtree_InsertObj). Member names are the asserts' ("kdtree->nodeNum > 0", "objKind == kdtree->objNum", "objId <
 * kdtree->counterNum - 1", "&kdtree->node[0]->box", "staticHead->idNum", "lbKdtreeObjGetFlags(kdtree, objKind) &
 * LbKdtree_Flags_Type_Static"); offset names where they say nothing. */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "msl/string.h"

typedef u16 LbKdNum; /* "sizeof(LbKdNum) * objIdBuffNum[%d]" */

/* LbKdtreeObjKind.flags (fn_lbkdtree_AddObjKind sets 2: the per-node LbKdObjRef lists). */
#define LbKdtree_Flags_Type_Static 1

/* One object id in a node's list (lbKdTree_obj_ref_alloc_data, 8 bytes). */
typedef struct LbKdObjRef {
    struct LbKdObjRef* next;
    LbKdNum id;
} LbKdObjRef;

/* A node's entry for one object kind: a static kind counts its ids in idNum, the others link LbKdObjRefs. */
typedef union LbKdNodeObj {
    struct {
        LbKdNum idStart; /* first index into the kind's id array (grrangespline_QueryNearestEnabledSegment) */
        LbKdNum idNum;
    } stat;
    struct {
        LbKdObjRef* head;
        LbKdNum num;
    } list;
} LbKdNodeObj; /* size 0x8 */

typedef struct LbKdNode {
    /* 0x00 */ struct {
        Vec3 min;
        Vec3 max;
    } box; /* the chkIncludeNode functions test objects against it */
    /* 0x18 */ u16 child[2];     /* node indices, 0xFFFF = none */
    /* 0x1C */ LbKdNodeObj obj[6];
    /* 0x4C */ u8 depth;            /* the node's depth in the tree (the kd-tree debug display: "nodeId %d: depth %d") */
    u8 pad4D[0x50 - 0x4D];
} LbKdNode; /* size 0x50 */

typedef struct LbKdStaticHead {
    /* 0x0 */ LbKdNum* id;
    /* 0x4 */ LbKdNum idNum;
} LbKdStaticHead; /* size 0x8 */

typedef struct LbKdtreeObjKind {
    /* 0x0 */ u8 flags; /* lbKdtreeObjGetFlags */
    u8 pad1[3];
    /* 0x4 */ LbKdStaticHead staticHead;
} LbKdtreeObjKind; /* size 0xC */

typedef struct LbKdtree {
    /* 0x00 */ LbKdNode** node;
    /* 0x04 */ u16 nodeNum;
    u8 pad6[2];
    /* 0x08 */ LbKdtreeObjKind objKind[6];
    /* 0x50 */ s32 objNum;
    /* 0x54 */ u8* counter; /* per-object visited bits of a query (grrangespline_QueryNearestEnabledSegment); lbkdtree.c's assert "kdtree->counter" after
                          * HSD_Alloc(sizeof(u8) * lbGetKdCounterByte(kdtree)) */
    /* 0x58 */ u16 counterNum;
    u8 pad5A[2];
} LbKdtree; /* size 0x5C */

int lbKdtreeCountNodes(LbKdtree* t, int idx);
s32 lbKdtreeIsFilledLeaf(LbKdtree* t, int idx);
s32 lbKdtreeCountFilledLeaves(LbKdtree* t, s32 idx);
s32 lbKdtreeCountObjs(LbKdtree* t, s32 e, s32 idx);
int lbKdtreeCountLeafObjs(LbKdtree* t, s32 e, int idx);

void lbKdtreeInit(void);
void fn_lbkdtree_AddObjKind(LbKdtree* kdtree, s32 objKind);
void lbkdtree_AddObjRef(LbKdNode* n, u16 i, u16 v);
void lbKdtreeFreeObjLists(LbKdtree* t);

struct MpCollAabb;
s32 lbkdtree_OverlapAabb(Vec3* bb, struct MpCollAabb* b);
s32 lbkdtree_ContainsAabb(Vec3* bb, struct MpCollAabb* b);

f32 lbQuake_sin(f32 x);
f32 lbQuake_cos(f32 x);
s32 lbkdtree_OverlapTriCube(Vec3* a, Vec3* b, Vec3* c, Vec3* box);
void lbKdtreeScale(LbKdtree* t, f32 s);
void lbkdtree_InsertObj(LbKdtree* kdtree, s32 i, u16 objId, s32 type, void* data);

/* The accessors. They are plain `inline`: lbkdtree.c holds the out-of-line copies of the first five, the k-d tree viewer
 * (dbkdtree.c) those of lbKdtreeGetObjId, lbKdtreeIsVisited and lbKdtreeSetVisited. */
inline int lbKdtreeGetChild(LbKdtree* kdtree, int nodeId, s32 i) { return kdtree->node[nodeId]->child[i]; }

inline u8 lbKdtreeObjGetFlags(LbKdtree* kdtree, s32 objKind)
{
    u8 flags = kdtree->objKind[objKind].flags;
    return flags;
}

inline LbKdNodeObj* lbKdtreeGetStaticObj(LbKdNode* node, s32 objKind) { return &node->obj[objKind]; }
inline LbKdNodeObj* lbKdtreeGetListObj(LbKdNode* node, s32 objKind) { return &node->obj[objKind]; }

/* the number of objects of a kind in a node */
inline s32 lbKdtreeGetObjNum(LbKdtree* kdtree, s32 objKind, int nodeId)
{
    LbKdNode* node = kdtree->node[nodeId];
    if (lbKdtreeObjGetFlags(kdtree, objKind) & LbKdtree_Flags_Type_Static) {
        return lbKdtreeGetStaticObj(node, objKind)->stat.idNum;
    }
    return lbKdtreeGetListObj(node, objKind)->list.num;
}

inline LbKdStaticHead* lbKdtreeObjGetStaticHead(LbKdtree* kdtree, s32 objKind) { return &kdtree->objKind[objKind].staticHead; }

/* the id of a node's i-th object of a kind */
inline s32 lbKdtreeGetStaticObjId(LbKdtree* kdtree, s32 objKind, int nodeId, s32 i)
{
    LbKdStaticHead* staticHead;
    s32 start;
    if (!(lbKdtreeObjGetFlags(kdtree, objKind) & LbKdtree_Flags_Type_Static)) {
        __assert("lbkdtree.h", 0xF9, "lbKdtreeObjGetFlags(kdtree, objKind) & LbKdtree_Flags_Type_Static");
    }
    staticHead = lbKdtreeObjGetStaticHead(kdtree, objKind);
    start = lbKdtreeGetStaticObj(kdtree->node[nodeId], objKind)->stat.idStart;
    return staticHead->id[start + i];
}

inline s32 lbKdtreeGetObjId(LbKdtree* kdtree, s32 objKind, int nodeId, s32 i)
{
    LbKdNode* node = kdtree->node[nodeId];
    if (lbKdtreeObjGetFlags(kdtree, objKind) & LbKdtree_Flags_Type_Static) {
        return lbKdtreeGetStaticObjId(kdtree, objKind, nodeId, i);
    } else {
        LbKdNodeObj* obj = lbKdtreeGetListObj(node, objKind);
        LbKdObjRef* ref = obj->list.head;
        s32 j;
        for (j = 0; j < i; j++) {
            ref = ref->next;
        }
        return ref->id;
    }
}

/* the size of the visited set, one bit per object; clearing it starts a new walk */
inline u32 lbGetKdCounterByte(LbKdtree* kdtree) { return kdtree->counterNum / 8U + 1; }
inline void lbKdtreeClearVisited(LbKdtree* kdtree) { memset(kdtree->counter, 0, lbGetKdCounterByte(kdtree)); }

/* object objId's bit in the visited set */
inline s32 lbKdtreeIsVisited(LbKdtree* kdtree, s32 objId)
{
    u8* counter = kdtree->counter;
    s32 byte = objId / 8;
    s32 bit = objId % 8;
    return (counter[byte] >> bit) & 1;
}

inline void lbKdtreeSetVisited(LbKdtree* kdtree, s32 objId)
{
    u8* counter = kdtree->counter;
    s32 byte = objId / 8;
    s32 bit = objId % 8;
    counter[byte] |= 1 << bit;
}

#endif
