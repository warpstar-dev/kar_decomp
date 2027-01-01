#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbkdcoll.h"
#include "msl/string.h"
#include "game/mpcoll.h"

static LbKdColl* lbKdCollList;

HSD_ObjAllocData lbKdColl_alloc_data; 

void lbKdCollInit(void) {
    lbKdCollList = NULL;
    HSD_ObjAllocInit(&lbKdColl_alloc_data, 0x19C, 4);
}

LbKdColl* lbKdCollCreate(void) {
    LbKdColl* p = HSD_ObjAlloc(&lbKdColl_alloc_data);
    p->next = lbKdCollList;
    lbKdCollList = p;
    return p;
}

void lbKdCollFree(LbKdColl* obj) {
    LbKdColl* p;
    if (lbKdCollList == obj) {
        lbKdCollList = obj->next;
    } else {
        for (p = lbKdCollList; p != NULL; p = p->next) {
            if (p->next == obj) {
                p->next = obj->next;
                goto end;
            }
        }
        OSReport("not find FreeLbKdColl!! kcp = %x\n", obj);
        __assert("lbkdcoll.c", 0x5D, "0");
    }
end:
    HSD_ObjFree(&lbKdColl_alloc_data, obj);
}

LbKdColl* lbKdCollGetList(void) {
    return lbKdCollList;
}

void lbKdCollReset(LbKdColl* a, LbKdtree* b) {
    lbKdtreeClearVisited(b);
    a->objIdx = 0;
    a->nodeIdx = 0;
}

#define ASSERT(c) if (!(c)) __assert("lbkdcoll.c", 0x9a, "0")

inline s32 lbKdCollAddNode(LbKdColl* out, s32 v) {
    if (out->nodeNum < 200) {
        out->node[out->nodeNum++] = v;
        return 1;
    }
    return 0;
}

inline s32 lbKdCollOverlapBox(MpCollAabb* a, MpCollAabb* b)
{
    f32 d;
    d = a->center.x - b->center.x;
    if (d < 0.0f) {
        d = -d;
    }
    if (d <= 0.01f + (a->extents.x + b->extents.x)) {
        d = a->center.y - b->center.y;
        if (d < 0.0f) {
            d = -d;
        }
        if (d <= 0.01f + (a->extents.y + b->extents.y)) {
            d = a->center.z - b->center.z;
            if (d < 0.0f) {
                d = -d;
            }
            if (d <= 0.01f + (a->extents.z + b->extents.z)) {
                return 1;
            }
        }
    }
    return 0;
}

void lbKdCollCollectNodesSub(LbKdColl* out, LbKdtree* tree, int idx, MpCollAabb* box)
{
    s32 i;
    MpCollAabb nb;
    LbKdNode* node = tree->node[idx];
    s32 leaf = 1;

    mpresponse_BuildAabbCenterExtents(&nb, &node->box.min, &node->box.max);
    if (lbKdCollOverlapBox(box, &nb)) {
        for (i = 0; i < 2; i++) {
            if (node->child[i] != 0xFFFF) {
                lbKdCollCollectNodesSub(out, tree, node->child[i], box);
                leaf = 0;
            }
        }
        if (leaf) {
            ASSERT(lbKdCollAddNode(out, idx));
        }
    }
}

void lbKdCollCollectNodes(LbKdColl* a, LbKdtree* b, MpCollAabb* c) {
    a->nodeNum = 0;
    lbKdCollCollectNodesSub(a, b, 0, c);
}

s32 lbKdCollCollectKindNodesSub(LbKdColl* out, LbKdtree* tree, s32 c, int idx, MpCollAabb* box)
{
    MpCollAabb nb;
    s32 i;
    LbKdNode* node = tree->node[idx];
    s32 leaf = 1;
    mpresponse_BuildAabbCenterExtents(&nb, &node->box.min, &node->box.max);
    if (lbKdCollOverlapBox(box, &nb)) {
        for (i = 0; i < 2; i++) {
            if (node->child[i] != 0xFFFF) {
                if (!lbKdCollCollectKindNodesSub(out, tree, c, node->child[i], box)) {
                    return 0;
                }
                leaf = 0;
            }
        }
        if (leaf && lbKdtreeGetObjNum(tree, c, idx) && !lbKdCollAddNode(out, idx)) {
            return 0;
        }
    }
    return 1;
}
