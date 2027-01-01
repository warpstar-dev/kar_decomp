#include "types.h"
#include "msl/string.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/memory.h"
#include "game/grglobal.h"
#include "game/gmglobal.h"
#include "game/grzonecover.h"
#include "game/mpcoll.h"
#include "game/grcommon.h"

static inline void listRemove(GrZoneCoverList* l, s32 idx)
{
    s32 m;
    for (m = idx; m < l->count - 1; m++) {
        l->items[m] = l->items[m + 1];
    }
    l->count--;
}

static inline void listShrink(GrZoneCoverList* l)
{
    u16* old = l->items;
    if (l->count == 0) {
        if (gmGetMapDebug() == 0) {
            __assert("grzonecover.c", 0x39, "0");
        }
        l->items = NULL;
    } else {
        l->items = HSD_Alloc(l->count * 2);
        memcpy(l->items, old, l->count * 2);
    }
    HSD_Free(old);
}

void grzonecover_PruneNestedCoverLists(GrGlobal* obj, s32 nbits, GrZoneCoverList* (*cb)(GrGlobal* obj, s32 i)) {
    s32 k;
    GrColl* sub;
    s32 i;
    s32 n;
    s32 j;
    s32 b;
    GrCollZone* ent;
    u8* bits;
    GrZoneCoverIdxList* idx;
    GrZoneCoverList* dst;
    GrZoneCoverList* src;

    sub = &obj->coll;
    bits = HSD_Alloc(nbits / 8 + 1);
    for (i = 0; i < sub->zone_num; i++) {
        ent = &sub->zone[i];
        if (fn_grzonecover_IsSecondaryCoverZoneType(sub, i) == 0) {
            continue;
        }
        idx = ent->cover->nested;
        dst = cb(obj, i);
        memset(bits, 0, nbits / 8 + 1);
        for (j = 0; j < idx->count; j++) {
            src = cb(obj, idx->items[j]);
            for (b = 0; b < grzonecover_GetCoverListCount(src); b++) {
                n = grzonecover_GetCoverListItem(src, b);
                bits[n / 8] |= 1 << (n % 8);
            }
        }
        for (k = 0; k < grzonecover_GetCoverListCount(dst); k++) {
            n = grzonecover_GetCoverListItem(dst, k);
            if ((bits[n / 8] >> (n % 8)) & 1) {
                listRemove(dst, k);
                k--;
            }
        }
        listShrink(dst);
    }
    HSD_Free(bits);
}

s32 grzonecover_GetCoverListItem(GrZoneCoverList* l, s32 i) {
    return l->items[i];
}

s32 grzonecover_GetCoverListCount(GrZoneCoverList* l) {
    return l->count;
}

BOOL fn_grzonecover_IsSecondaryCoverZoneType(GrColl* g, s32 i) {
    return g->zone[i].face[0].kind == 0x0200001A;
}

void grzonecover_AllocCoverRecords(GrGlobal* o) {
    GrCollZone* b;
    s32 i;
    GrZoneCoverIdxList* old;
    for (i = 0; i < o->coll.zone_num; i++) {
        b = &o->coll.zone[i];
        if ((u32) b->face[0].kind == 0x1A || (u32) b->face[0].kind == 0x0200001A) {
            old = (GrZoneCoverIdxList*) b->fgm; /* cover zones: the nested index list */
            b->cover = HSD_Alloc(sizeof(GrZoneCover));
            b->cover->nested = old;
        }
    }
}

void grzonecover_AllocCourseSplineCoverLists(GrGlobal* obj, s32 n) {
    s32 i;
    GrCollZone* blk;
    GrZoneCoverList* l;
    u32 kind;
    for (i = 0; i < obj->coll.zone_num; i++) {
        blk = &obj->coll.zone[i];
        kind = blk->face[0].kind;
        if (kind == 0x1A || kind == 0x0200001A) {
            l = blk->cover->list;
            l->items = HSD_Alloc(n * 2);
            l->count = 0;
        }
    }
}

void grzonecover_AppendCourseSplineCoverHits(GrGlobal* obj, s32 id, struct Vec3* a, struct Vec3* b) {
    s32 i;
    Vec3* pts[6];
    Vec3* nrm[6];
    Vec3* t;
    for (i = 0; i < obj->coll.zone_num; i++) {
        u32 kind = obj->coll.zone[i].face[0].kind;
        if (kind == 0x1A || kind == 0x0200001A) {
            GrZoneCoverList* l = obj->coll.zone[i].cover->list;
            t = obj->coll.zone[i].face[0].vtx[0]; pts[0] = t;
            t = &obj->coll.zone[i].face[0].normal; nrm[0] = t;
            t = obj->coll.zone[i].face[1].vtx[0]; pts[1] = t;
            t = &obj->coll.zone[i].face[1].normal; nrm[1] = t;
            t = obj->coll.zone[i].face[2].vtx[0]; pts[2] = t;
            t = &obj->coll.zone[i].face[2].normal; nrm[2] = t;
            t = obj->coll.zone[i].face[3].vtx[0]; pts[3] = t;
            t = &obj->coll.zone[i].face[3].normal; nrm[3] = t;
            t = obj->coll.zone[i].face[4].vtx[0]; pts[4] = t;
            t = &obj->coll.zone[i].face[4].normal; nrm[4] = t;
            t = obj->coll.zone[i].face[5].vtx[0]; pts[5] = t;
            t = &obj->coll.zone[i].face[5].normal; nrm[5] = t;
            if (mpClipSegmentToPlanes(a, b, pts, nrm, 6) != (-1.0f)) {
                l->items[l->count++] = (u16)id;
            }
        }
    }
}

void grzonecover_FinalizeCourseSplineCoverLists(GrGlobal* obj, s32 n) {
    s32 i;
    GrCollZone* blk;
    GrZoneCoverList* l;
    for (i = 0; i < obj->coll.zone_num; i++) {
        blk = &obj->coll.zone[i];
        if ((u32) blk->face[0].kind == 0x1A) {
            l = blk->cover->list;
            listShrink(l);
        }
    }
    grzonecover_PruneNestedCoverLists(obj, n, grzonecover_GetCourseSplineCoverList);
}

GrZoneCoverList* grzonecover_GetCourseSplineCoverList(GrGlobal* obj, s32 i) {
    GrCollZone* b = &obj->coll.zone[i];
    return b->cover->list;
}

void grzonecover_AllocRangeSplineCoverLists(GrGlobal* obj, s32 n) {
    s32 i;
    GrCollZone* blk;
    u32 kind;
    GrZoneCoverList* l;
    for (i = 0; i < obj->coll.zone_num; i++) {
        blk = &obj->coll.zone[i];
        kind = blk->face[0].kind;
        if (kind == 0x1A || kind == 0x0200001A) {
            l = blk->cover->list;
            l[1].items = HSD_Alloc(n * 2);
            l[1].count = 0;
        }
    }
}

void grzonecover_AppendRangeSplineCoverHits(GrGlobal* obj, s32 id, struct Vec3* a, struct Vec3* b) {
    s32 i;
    Vec3* pts[6];
    Vec3* nrm[6];
    Vec3* t;
    for (i = 0; i < obj->coll.zone_num; i++) {
        u32 kind = obj->coll.zone[i].face[0].kind;
        if (kind == 0x1A || kind == 0x0200001A) {
            GrZoneCoverList* l = obj->coll.zone[i].cover->list;
            t = obj->coll.zone[i].face[0].vtx[0]; pts[0] = t;
            t = &obj->coll.zone[i].face[0].normal; nrm[0] = t;
            t = obj->coll.zone[i].face[1].vtx[0]; pts[1] = t;
            t = &obj->coll.zone[i].face[1].normal; nrm[1] = t;
            t = obj->coll.zone[i].face[2].vtx[0]; pts[2] = t;
            t = &obj->coll.zone[i].face[2].normal; nrm[2] = t;
            t = obj->coll.zone[i].face[3].vtx[0]; pts[3] = t;
            t = &obj->coll.zone[i].face[3].normal; nrm[3] = t;
            t = obj->coll.zone[i].face[4].vtx[0]; pts[4] = t;
            t = &obj->coll.zone[i].face[4].normal; nrm[4] = t;
            t = obj->coll.zone[i].face[5].vtx[0]; pts[5] = t;
            t = &obj->coll.zone[i].face[5].normal; nrm[5] = t;
            if (mpClipSegmentToPlanes(a, b, pts, nrm, 6) != (-1.0f)) {
                l[1].items[l[1].count++] = (u16)id;
            }
        }
    }
}

void grzonecover_FinalizeRangeSplineCoverLists(GrGlobal* obj, s32 n) {
    s32 i;
    GrCollZone* blk;
    GrZoneCoverList* l;
    for (i = 0; i < obj->coll.zone_num; i++) {
        blk = &obj->coll.zone[i];
        if ((u32) blk->face[0].kind == 0x1A) {
            l = blk->cover->list;
            listShrink(&l[1]);
        }
    }
    grzonecover_PruneNestedCoverLists(obj, n, grzonecover_GetRangeSplineCoverList);
}

GrZoneCoverList* grzonecover_GetRangeSplineCoverList(GrGlobal* obj, s32 i) {
    GrCollZone* b = &obj->coll.zone[i];
    return &b->cover->list[1];
}

s32 grzonecover_FindZoneAtPos(GrGlobal* obj, Vec3* pos) {
    return grFindZoneAtPosByKind(pos, &obj->coll, 0x1A);
}

void grzonecover_DestroyCoverRecords(GrGlobal* obj) {
    GrCollZone* blk;
    s32 i;
    GrZoneCoverList* l;
    for (i = 0; i < obj->coll.zone_num; i++) {
        blk = &obj->coll.zone[i];
        if ((u32) blk->face[0].kind == 0x1A || (u32) blk->face[0].kind == 0x0200001A) {
            l = blk->cover->list;
            HSD_Free(l[0].items);
            HSD_Free(l[1].items);
            HSD_Free(blk->cover);
            blk->cover = NULL;
        }
    }
}
