#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "game/mpcoll.h"
#include "game/lbkdtree.h"

typedef struct {
    Vec3* v[3];
} Tri;

/* the triangles lbkdtree_CalcTriMeshBounds / lbkdtree_OverlapMeshTri run over (lbKdObjCreateFunc[0]) */
typedef struct {
    u8 pad0[0x8];
    Tri* tris;
    s32 count;
} TriMesh;

typedef struct {
    u8 pad0[0x8];
    MpCollAabb** boxes;
    s32 count;
} Coll;

static HSD_ObjAllocData lbKdTree_node_alloc_data;
static HSD_ObjAllocData lbKdTree_alloc_data;
static HSD_ObjAllocData lbKdTree_obj_ref_alloc_data;

typedef struct {
    void* var_calcBoundsFunc;
    void* var_overlapObjFunc;
    s32 (*chkIncludeNodeFunc)(LbKdNode* n, void* data);
    s32 (*chkIncludeNodeFuncOne)(LbKdNode* n, void* data);
} CheckEnt;

static CheckEnt lbKdObjCreateFunc[2];
static u8 lbl_80550ECC[0xC];

void lbkdtree_CalcTriMeshBounds(TriMesh* m, Vec3* min, Vec3* max);
s32 lbkdtree_OverlapMeshTri(Vec3* box, TriMesh* m, s32 i);
void lbkdtree_OverlapTri(Vec3* box, Tri* t);
s32 lbkdtree_ContainsTri(Vec3* box, Tri* t);
void lbkdtree_CalcAabbBounds(Coll* c, Vec3* min, Vec3* max);
s32 lbkdtree_OverlapCollAabb(Vec3* bb, Coll* c, s32 i);

static void* lbKdtree_StrippedRef(void) {
    return &lbKdTree_node_alloc_data;
}

void lbKdtreeInit(void) {
    HSD_ObjAllocInit(&lbKdTree_alloc_data, 0x5C, 4);
    HSD_ObjAllocInit(&lbKdTree_node_alloc_data, 0x50, 4);
    HSD_ObjAllocInit(&lbKdTree_obj_ref_alloc_data, 8, 4);
    lbKdObjCreateFunc[0].var_calcBoundsFunc = (void*)lbkdtree_CalcTriMeshBounds;
    lbKdObjCreateFunc[0].var_overlapObjFunc = (void*)lbkdtree_OverlapMeshTri;
    lbKdObjCreateFunc[0].chkIncludeNodeFunc = (void*)lbkdtree_OverlapTri;
    lbKdObjCreateFunc[0].chkIncludeNodeFuncOne = (void*)lbkdtree_ContainsTri;
    lbKdObjCreateFunc[1].var_calcBoundsFunc = (void*)lbkdtree_CalcAabbBounds;
    lbKdObjCreateFunc[1].var_overlapObjFunc = (void*)lbkdtree_OverlapCollAabb;
    lbKdObjCreateFunc[1].chkIncludeNodeFunc = (void*)lbkdtree_OverlapAabb;
    lbKdObjCreateFunc[1].chkIncludeNodeFuncOne = (void*)lbkdtree_ContainsAabb;
}

/* scales every node's box (grLoadGroundArchive: the ground's scale) */
void lbKdtreeScale(LbKdtree* t, f32 s) {
    s32 i;
    for (i = 0; i < t->nodeNum; i++) {
        LbKdNode* n = t->node[i];
        n->box.min.x *= s;
        n->box.min.y *= s;
        n->box.min.z *= s;
        n->box.max.x *= s;
        n->box.max.y *= s;
        n->box.max.z *= s;
    }
}

static void lbKdtreeCountNodesSub(LbKdtree* t, int idx, s32* count) {
    int c;
    s32 i;
    (*count)++;
    for (i = 0; i < 2; i++) {
        c = lbKdtreeGetChild(t, idx, i);
        if (c != 0xFFFF) {
            lbKdtreeCountNodesSub(t, c, count);
        }
    }
}

int lbKdtreeCountNodes(LbKdtree* t, int idx) {
    s32 n = 0;
    lbKdtreeCountNodesSub(t, idx, &n);
    return n;
}

s32 lbKdtreeIsFilledLeaf(LbKdtree* t, int idx) {
    s32 i;
    s32 j;
    for (j = 0; j < 2; j++) {
        if (lbKdtreeGetChild(t, idx, j) != 0xFFFF) {
            return 0;
        }
    }
    for (i = 0; i < t->objNum; i++) {
        if (lbKdtreeGetObjNum(t, i, idx) != 0) {
            return 1;
        }
    }
    return 0;
}

static void lbKdtreeCountFilledLeavesSub(LbKdtree* t, int idx, s32* count) {
    int c;
    s32 i;
    if (lbKdtreeIsFilledLeaf(t, idx)) {
        (*count)++;
    }
    for (i = 0; i < 2; i++) {
        c = lbKdtreeGetChild(t, idx, i);
        if (c != 0xFFFF) {
            lbKdtreeCountFilledLeavesSub(t, c, count);
        }
    }
}

s32 lbKdtreeCountFilledLeaves(LbKdtree* t, s32 idx) {
    s32 n = 0;
    lbKdtreeCountFilledLeavesSub(t, idx, &n);
    return n;
}

static void lbKdtreeCountObjsSub(LbKdtree* t, s32 e, int idx, s32* count) {
    s32 c;
    s32 i;
    *count += lbKdtreeGetObjNum(t, e, idx);
    for (i = 0; i < 2; i++) {
        c = lbKdtreeGetChild(t, idx, i);
        if (c != 0xFFFF) {
            lbKdtreeCountObjsSub(t, e, c, count);
        }
    }
}

s32 lbKdtreeCountObjs(LbKdtree* t, s32 e, s32 idx) {
    s32 n = 0;
    lbKdtreeCountObjsSub(t, e, idx, &n);
    return n;
}

static void lbKdtreeCountLeafObjsSub(LbKdtree* t, s32 e, int idx, s32* count) {
    int c;
    s32 i;
    if (lbKdtreeIsFilledLeaf(t, idx)) {
        *count += lbKdtreeGetObjNum(t, e, idx);
    }
    for (i = 0; i < 2; i++) {
        c = lbKdtreeGetChild(t, idx, i);
        if (c != 0xFFFF) {
            lbKdtreeCountLeafObjsSub(t, e, c, count);
        }
    }
}

int lbKdtreeCountLeafObjs(LbKdtree* t, s32 e, int idx) {
    s32 n = 0;
    lbKdtreeCountLeafObjsSub(t, e, idx, &n);
    return n;
}

static inline void clearE(LbKdNode* n, s32 i) {
    LbKdNodeObj* e = lbKdtreeGetListObj(n, i);
    e->list.head = NULL;
    e->list.num = 0;
}

/* Stand-in for functions dead-stripped from the final DOL: their string
 * literals still occupy this file's .data string pool (the linker strips
 * this function again, as it did the originals). */
static void lbKdtree_StrippedStrings(void) {
    OSReport("lbkdtree.c");
    OSReport("kdtree->nodeNum > 0");
    OSReport("kdtree->nodeNum < nodeBuffNum");
    OSReport("nodeIdNum < LbKd_NodeBuffMax");
    OSReport("lbkdtree.h");
    OSReport("lbKdtreeObjGetFlags(kdtree, objKind) & LbKdtree_Flags_Type_Static");
    OSReport("objKind = %d, staticHead->idNum = %d, objIdBuffNum[objKind] = %d\n");
    OSReport("staticHead->idNum < objIdBuffNum[objKind]");
    OSReport("node->depth < LbKd_DepthMax");
    OSReport("not alloc HSD_Alloc(sizeof(LbKdNode*) * nodeBuffNum)!!\n");
    OSReport("kdtree->node");
    OSReport("not alloc HSD_Alloc(sizeof(LbKdNum) * objIdBuffNum[%d])!!\n");
    OSReport("staticHead->id");
    OSReport("not alloc HSD_Alloc(sizeof(LbKdNode*) * kdtree->nodeNum)!!\n");
    OSReport("not alloc HSD_Alloc(sizeof(LbKdNum) * %d)!! objKind = %d\n");
    OSReport("not alloc HSD_Alloc(sizeof(u8) * lbGetKdCounterByte(kdtree)!!\n");
    OSReport("kdtree->counter");
}

void fn_lbkdtree_AddObjKind(LbKdtree* kdtree, s32 objKind) {
    s32 j;
    if (objKind != kdtree->objNum) {
        __assert("lbkdtree.c", 0x3A8, "objKind == kdtree->objNum");
    }
    kdtree->objKind[objKind].flags = 0;
    kdtree->objKind[objKind].flags |= 2;
    kdtree->objNum++;
    for (j = 0; j < kdtree->nodeNum; j++) {
        clearE(kdtree->node[j], objKind);
    }
}

void lbkdtree_AddObjRef(LbKdNode* n, u16 i, u16 v) {
    LbKdNodeObj* e = lbKdtreeGetListObj(n, i);
    LbKdObjRef* p = e->list.head;
    if (p != NULL) {
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = HSD_ObjAlloc(&lbKdTree_obj_ref_alloc_data);
        p = p->next;
    } else {
        p = HSD_ObjAlloc(&lbKdTree_obj_ref_alloc_data);
        e->list.head = p;
    }
    p->id = v;
    p->next = NULL;
    e->list.num++;
}

static void lbkdtree_InsertObjRecursive(LbKdtree* t, s32 idx, s32 i, u16 v, s32 type, void* data, s32* count) {
    LbKdNode* n = t->node[idx];
    s32 j;
    s32 leaf = 1;
    if (lbKdObjCreateFunc[type].chkIncludeNodeFunc(n, data)) {
        for (j = 0; j < 2; j++) {
            u16 c = n->child[j];
            if (c != 0xFFFF) {
                lbkdtree_InsertObjRecursive(t, c, i, v, type, data, count);
                leaf = 0;
            }
        }
        if (leaf) {
            lbkdtree_AddObjRef(n, i, v);
            (*count)++;
        }
    }
}

void lbkdtree_InsertObj(LbKdtree* kdtree, s32 i, u16 objId, s32 type, void* data) {
    s32 num;
    if (objId >= kdtree->counterNum - 1) {
        OSReport("objId = %d, counterNum = %d\n", objId, kdtree->counterNum);
        __assert("lbkdtree.c", 0x409, "objId < kdtree->counterNum - 1");
    }
    if (!lbKdObjCreateFunc[type].chkIncludeNodeFuncOne(kdtree->node[0], data)) {
        __assert("lbkdtree.c", 0x40C, "lbKdObjCreateFunc[type].chkIncludeNodeFuncOne(&kdtree->node[0]->box, data)");
    }
    num = 0;
    lbkdtree_InsertObjRecursive(kdtree, 0, i, objId, type, data, &num);
    if (num == 0) {
        __assert("lbkdtree.c", 0x414, "num");
    }
}

static inline void freeList(LbKdObjRef* p) {
    LbKdObjRef* q;
    while (p != NULL) {
        q = p;
        p = p->next;
        HSD_ObjFree(&lbKdTree_obj_ref_alloc_data, q);
    }
}

void lbKdtreeFreeObjLists(LbKdtree* t) {
    s32 i;
    s32 j;
    for (i = 0; i < t->nodeNum; i++) {
        LbKdNode* n = t->node[i];
        for (j = 0; j < t->objNum; j++) {
            if (t->objKind[j].flags & 2) {
                freeList(n->obj[j].list.head);
            }
        }
    }
}

void lbkdtree_CalcTriMeshBounds(TriMesh* m, Vec3* min, Vec3* max) {
    Vec3** pv = m->tris->v;
    s32 first = 1;
    s32 i;
    for (i = 0; i < m->count * 3; i++) {
        Vec3* v = *pv;
        if (v != NULL) {
            if (first) {
                first = 0;
                *max = *v;
                *min = *max;
            } else {
                mpresponse_ExpandAabbWithPoint(min, max, v);
            }
        }
        pv++;
    }
    min->x -= 0.01f;
    min->y -= 0.01f;
    min->z -= 0.01f;
    max->x += 0.01f;
    max->y += 0.01f;
    max->z += 0.01f;
}

void lbkdtree_OverlapTri(Vec3* box, Tri* t) {
    lbkdtree_OverlapTriCube(t->v[0], t->v[1], t->v[2], box);
}

s32 lbkdtree_OverlapMeshTri(Vec3* box, TriMesh* m, s32 i) {
    Tri* t = &m->tris[i];
    if (t->v[0] == NULL) {
        return 0;
    }
    return lbkdtree_OverlapTriCube(t->v[0], t->v[1], t->v[2], box);
}

s32 lbkdtree_ContainsTri(Vec3* box, Tri* t) {
    Vec3 min;
    Vec3 max;
    min = *t->v[0];
    max = min;
    mpresponse_ExpandAabbWithPoint(&min, &max, t->v[1]);
    mpresponse_ExpandAabbWithPoint(&min, &max, t->v[2]);
    if (box[0].x <= min.x && box[0].y <= min.y && box[0].z <= min.z &&
        box[1].x >= max.x && box[1].y >= max.y && box[1].z >= max.z) {
        return 1;
    }
    return 0;
}

void lbkdtree_CalcAabbBounds(Coll* c, Vec3* min, Vec3* max) {
    MpCollAabb** pb = c->boxes;
    s32 first = 1;
    s32 i;
    for (i = 0; i < c->count; i++) {
        MpCollAabb* b = *pb;
        if (b != NULL) {
            if (first) {
                first = 0;
                min->x = b->center.x - b->extents.x;
                min->y = b->center.y - b->extents.y;
                min->z = b->center.z - b->extents.z;
                max->x = b->center.x + b->extents.x;
                max->y = b->center.y + b->extents.y;
                max->z = b->center.z + b->extents.z;
            } else {
                Vec3 lo;
                Vec3 hi;
                lo.x = b->center.x - b->extents.x;
                lo.y = b->center.y - b->extents.y;
                lo.z = b->center.z - b->extents.z;
                hi.x = b->center.x + b->extents.x;
                hi.y = b->center.y + b->extents.y;
                hi.z = b->center.z + b->extents.z;
                mpresponse_VecMin(min, &lo);
                mpresponse_VecMax(max, &hi);
            }
        }
        pb++;
    }
    min->x -= 0.01f;
    min->y -= 0.01f;
    min->z -= 0.01f;
    max->x += 0.01f;
    max->y += 0.01f;
    max->z += 0.01f;
}

static inline f32 my_fabs(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

s32 lbkdtree_OverlapAabb(Vec3* bb, MpCollAabb* b) {
    MpCollAabb o;
    mpresponse_BuildAabbCenterExtents(&o, &bb[0], &bb[1]);
    if (my_fabs(o.center.x - b->center.x) <= 0.01f + (o.extents.x + b->extents.x) &&
        my_fabs(o.center.y - b->center.y) <= 0.01f + (o.extents.y + b->extents.y) &&
        my_fabs(o.center.z - b->center.z) <= 0.01f + (o.extents.z + b->extents.z)) {
        return 1;
    }
    return 0;
}

s32 lbkdtree_OverlapCollAabb(Vec3* bb, Coll* c, s32 i) {
    MpCollAabb o;
    MpCollAabb* b = c->boxes[i];
    if (b == NULL) {
        return 0;
    }
    mpresponse_BuildAabbCenterExtents(&o, &bb[0], &bb[1]);
    if (my_fabs(o.center.x - b->center.x) <= 0.01f + (o.extents.x + b->extents.x) &&
        my_fabs(o.center.y - b->center.y) <= 0.01f + (o.extents.y + b->extents.y) &&
        my_fabs(o.center.z - b->center.z) <= 0.01f + (o.extents.z + b->extents.z)) {
        return 1;
    }
    return 0;
}

s32 lbkdtree_ContainsAabb(Vec3* bb, MpCollAabb* b) {
    Vec3 min;
    Vec3 max;
    min.x = b->center.x - b->extents.x;
    min.y = b->center.y - b->extents.y;
    min.z = b->center.z - b->extents.z;
    max.x = b->center.x + b->extents.x;
    max.y = b->center.y + b->extents.y;
    max.z = b->center.z + b->extents.z;
    if (bb[0].x <= min.x && bb[0].y <= min.y && bb[0].z <= min.z &&
        bb[1].x >= max.x && bb[1].y >= max.y && bb[1].z >= max.z) {
        return 1;
    }
    return 0;
}

static inline s32 outcode(f32 x, f32 y, f32 z) {
    s32 c = 0;
    if (x > 0.5f) {
        c |= 1;
    }
    if (x < -0.5f) {
        c |= 2;
    }
    if (y > 0.5f) {
        c |= 4;
    }
    if (y < -0.5f) {
        c |= 8;
    }
    if (z > 0.5f) {
        c |= 0x10;
    }
    if (z < -0.5f) {
        c |= 0x20;
    }
    return c;
}

static s32 check_line(Vec3* a, Vec3* b, s32 mask) {
    if (mask & 1) {
        f32 t;
        Vec3 p;
        t = (0.0f == (b->x - a->x)) ? 0.0f : (0.5f - a->x) / (b->x - a->x);
        p.x = t * (b->x - a->x) + a->x;
        p.y = t * (b->y - a->y) + a->y;
        p.z = t * (b->z - a->z) + a->z;
        if (!(outcode(p.x, p.y, p.z) & 0x3E)) {
            return 1;
        }
    }
    if (mask & 2) {
        f32 t;
        Vec3 p;
        t = (0.0f == (b->x - a->x)) ? 0.0f : (-0.5f - a->x) / (b->x - a->x);
        p.x = t * (b->x - a->x) + a->x;
        p.y = t * (b->y - a->y) + a->y;
        p.z = t * (b->z - a->z) + a->z;
        if (!(outcode(p.x, p.y, p.z) & 0x3D)) {
            return 1;
        }
    }
    if (mask & 4) {
        f32 t;
        Vec3 p;
        t = (0.0f == (b->y - a->y)) ? 0.0f : (0.5f - a->y) / (b->y - a->y);
        p.y = t * (b->y - a->y) + a->y;
        p.x = t * (b->x - a->x) + a->x;
        p.z = t * (b->z - a->z) + a->z;
        if (!(outcode(p.x, p.y, p.z) & 0x3B)) {
            return 1;
        }
    }
    if (mask & 8) {
        f32 t;
        Vec3 p;
        t = (0.0f == (b->y - a->y)) ? 0.0f : (-0.5f - a->y) / (b->y - a->y);
        p.y = t * (b->y - a->y) + a->y;
        p.x = t * (b->x - a->x) + a->x;
        p.z = t * (b->z - a->z) + a->z;
        if (!(outcode(p.x, p.y, p.z) & 0x37)) {
            return 1;
        }
    }
    if (mask & 0x10) {
        f32 t;
        Vec3 p;
        t = (0.0f == (b->z - a->z)) ? 0.0f : (0.5f - a->z) / (b->z - a->z);
        p.z = t * (b->z - a->z) + a->z;
        p.x = t * (b->x - a->x) + a->x;
        p.y = t * (b->y - a->y) + a->y;
        if (!(outcode(p.x, p.y, p.z) & 0x2F)) {
            return 1;
        }
    }
    if (mask & 0x20) {
        f32 t;
        Vec3 p;
        t = (0.0f == (b->z - a->z)) ? 0.0f : (-0.5f - a->z) / (b->z - a->z);
        p.z = t * (b->z - a->z) + a->z;
        p.x = t * (b->x - a->x) + a->x;
        p.y = t * (b->y - a->y) + a->y;
        if (!(outcode(p.x, p.y, p.z) & 0x1F)) {
            return 1;
        }
    }
    return 0;
}

static inline u32 face_plane(Vec3* p) {
    u32 c = 0;
    if (p->x > 0.5f) {
        c |= 0x01;
    }
    if (p->x < -0.5f) {
        c |= 0x02;
    }
    if (p->y > 0.5f) {
        c |= 0x04;
    }
    if (p->y < -0.5f) {
        c |= 0x08;
    }
    if (p->z > 0.5f) {
        c |= 0x10;
    }
    if (p->z < -0.5f) {
        c |= 0x20;
    }
    return c;
}

static inline u32 bevel_2d(Vec3* p) {
    u32 c = 0;
    if (p->x + p->y > 1.0f) {
        c |= 0x001;
    }
    if (p->x - p->y > 1.0f) {
        c |= 0x002;
    }
    if (-p->x + p->y > 1.0f) {
        c |= 0x004;
    }
    if (-p->x - p->y > 1.0f) {
        c |= 0x008;
    }
    if (p->x + p->z > 1.0f) {
        c |= 0x010;
    }
    if (p->x - p->z > 1.0f) {
        c |= 0x020;
    }
    if (-p->x + p->z > 1.0f) {
        c |= 0x040;
    }
    if (-p->x - p->z > 1.0f) {
        c |= 0x080;
    }
    if (p->y + p->z > 1.0f) {
        c |= 0x100;
    }
    if (p->y - p->z > 1.0f) {
        c |= 0x200;
    }
    if (-p->y + p->z > 1.0f) {
        c |= 0x400;
    }
    if (-p->y - p->z > 1.0f) {
        c |= 0x800;
    }
    return c;
}

static inline u32 bevel_3d(Vec3* p) {
    u32 c = 0;
    if (p->x + p->y + p->z > 1.5f) {
        c |= 0x01;
    }
    if (p->x + p->y - p->z > 1.5f) {
        c |= 0x02;
    }
    if (p->x - p->y + p->z > 1.5f) {
        c |= 0x04;
    }
    if (p->x - p->y - p->z > 1.5f) {
        c |= 0x08;
    }
    if (-p->x + p->y + p->z > 1.5f) {
        c |= 0x10;
    }
    if (-p->x + p->y - p->z > 1.5f) {
        c |= 0x20;
    }
    if (-p->x - p->y + p->z > 1.5f) {
        c |= 0x40;
    }
    if (-p->x - p->y - p->z > 1.5f) {
        c |= 0x80;
    }
    return c;
}

static s32 t_c_intersection(Vec3* t) {
    u32 v1_test;
    u32 v2_test;
    u32 v3_test;
    f32 d;
    f32 denom;
    Vec3 hit;
    Vec3 norm;

    if ((v1_test = face_plane(&t[0])) == 0 || (v2_test = face_plane(&t[1])) == 0 ||
        (v3_test = face_plane(&t[2])) == 0) {
        return 1;
    }
    if ((v1_test & v2_test & v3_test) != 0) {
        return 0;
    }
    v1_test |= bevel_2d(&t[0]) << 8;
    v2_test |= bevel_2d(&t[1]) << 8;
    v3_test |= bevel_2d(&t[2]) << 8;
    if ((v1_test & v2_test & v3_test) != 0) {
        return 0;
    }
    v1_test |= bevel_3d(&t[0]) << 20;
    v2_test |= bevel_3d(&t[1]) << 20;
    v3_test |= bevel_3d(&t[2]) << 20;
    if ((v1_test & v2_test & v3_test) != 0) {
        return 0;
    }
    if ((v1_test & v2_test) == 0) {
        if (check_line(&t[0], &t[1], v1_test | v2_test)) {
            return 1;
        }
    }
    if ((v1_test & v3_test) == 0) {
        if (check_line(&t[0], &t[2], v1_test | v3_test)) {
            return 1;
        }
    }
    if ((v2_test & v3_test) == 0) {
        if (check_line(&t[1], &t[2], v2_test | v3_test)) {
            return 1;
        }
    }
    mpCalcTriangleNormal(&t[0], &t[1], &t[2], &norm);
    d = norm.x * t[0].x + norm.y * t[0].y + norm.z * t[0].z;

    denom = norm.x + norm.y + norm.z;
    if (0.0f != denom) {
        hit.x = hit.y = hit.z = d / denom;
        if ((hit.x < 0.0f ? -hit.x : hit.x) <= 0.5f) {
            if (mpIsPointInTriangle(t, &norm, &hit)) {
                return 1;
            }
        }
    }
    denom = norm.x + norm.y - norm.z;
    if (0.0f != denom) {
        hit.z = -(hit.x = hit.y = d / denom);
        if ((hit.x < 0.0f ? -hit.x : hit.x) <= 0.5f) {
            if (mpIsPointInTriangle(t, &norm, &hit)) {
                return 1;
            }
        }
    }
    denom = norm.x - norm.y + norm.z;
    if (0.0f != denom) {
        hit.y = -(hit.x = hit.z = d / denom);
        if ((hit.x < 0.0f ? -hit.x : hit.x) <= 0.5f) {
            if (mpIsPointInTriangle(t, &norm, &hit)) {
                return 1;
            }
        }
    }
    denom = norm.x - norm.y - norm.z;
    if (0.0f != denom) {
        hit.y = hit.z = -(hit.x = d / denom);
        if ((hit.x < 0.0f ? -hit.x : hit.x) <= 0.5f) {
            if (mpIsPointInTriangle(t, &norm, &hit)) {
                return 1;
            }
        }
    }
    return 0;
}

s32 lbkdtree_OverlapTriCube(Vec3* a, Vec3* b, Vec3* c, Vec3* box) {
    Vec3 v[3];
    Vec3 lo;
    Vec3 hi;
    Vec3 mid;
    Vec3 half;
    Vec3 s;

    lo.x = box[0].x - 0.01f;
    lo.y = box[0].y - 0.01f;
    lo.z = box[0].z - 0.01f;
    hi.x = 0.01f + box[1].x;
    hi.y = 0.01f + box[1].y;
    hi.z = 0.01f + box[1].z;
    mid.x = (lo.x + hi.x) / 2.0f;
    mid.y = (lo.y + hi.y) / 2.0f;
    mid.z = (lo.z + hi.z) / 2.0f;
    half.x = hi.x - mid.x;
    half.y = hi.y - mid.y;
    half.z = hi.z - mid.z;
    if (0.0f != half.x) {
        s.x = 0.5f / half.x;
    }
    if (0.0f != half.y) {
        s.y = 0.5f / half.y;
    }
    if (0.0f != half.z) {
        s.z = 0.5f / half.z;
    }
    v[0].x = s.x * (a->x - mid.x);
    v[0].y = s.y * (a->y - mid.y);
    v[0].z = s.z * (a->z - mid.z);
    v[1].x = s.x * (b->x - mid.x);
    v[1].y = s.y * (b->y - mid.y);
    v[1].z = s.z * (b->z - mid.z);
    v[2].x = s.x * (c->x - mid.x);
    v[2].y = s.y * (c->y - mid.y);
    v[2].z = s.z * (c->z - mid.z);
    return t_c_intersection(v);
}
