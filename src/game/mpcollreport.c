#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/mpcoll.h"
#include "game/grglobal.h"
#include "dolphin/mtxtypes.h"

HSD_ObjAllocData mpcoll_report_pool;
HSD_ObjAllocData mpcoll_report_detail_pool;

void mpcoll_InitReportPool(void)
{
    HSD_ObjAllocInit(&mpcoll_report_pool, 0x1E0, 4);
    mpcoll_InitReportSubpools();
}

MpCollReport* mpcoll_AllocReport(void)
{
    MpCollReport* p = HSD_ObjAlloc(&mpcoll_report_pool);
    mpcollreport_AllocContactLists(p, 1);
    return p;
}

void mpcoll_FreeReport(MpCollReport* p)
{
    mpcollreport_FreeContactLists(p);
    HSD_ObjFree(&mpcoll_report_pool, p);
}

void mpcoll_InitReportSubpools(void)
{
    HSD_ObjAllocInit(&mpcoll_report_subentry_pool, 0x2C, 4);
    HSD_ObjAllocInit(&mpcoll_report_detail_pool, 0x370, 4);
}

HSD_ObjAllocData mpcoll_report_subentry_pool;

static inline void allocOne(void** dst, s32 type)
{
    if (type == 1) {
        *dst = HSD_ObjAlloc(&mpcoll_report_subentry_pool);
    } else if (type == 20) {
        *dst = HSD_ObjAlloc(&mpcoll_report_detail_pool);
    } else {
        __assert("mpcollreport.c", 0x26, "0");
    }
}

void mpcollreport_AllocContactLists(MpCollReport* p, s32 type)
{
    s32 i;
    for (i = 0; i < 10; i++) {
        allocOne((void**)&p->faces[i].list[0].hits, type);
        allocOne((void**)&p->faces[i].list[1].hits, type);
        allocOne((void**)&p->faces[i].list[2].hits, type);
    }
    p->cap = type;
}

static inline void initObj(MpCollReport* p)
{
    int i;
    p->nFaces = 0;
    p->bykind[0].n = 0;
    p->bykind[1].n = 0;
    p->bykind[2].n = 0;
    for (i = 0; i < 10; i++) {
        MpCollFace* e = &p->faces[i];
        e->kind = 0;
        e->coll_info = 0;
        e->list[0].num = 0;
        e->list[1].num = 0;
        e->list[2].num = 0;
        p->bykind[0].face[i] = NULL;
        p->bykind[1].face[i] = NULL;
        p->bykind[2].face[i] = NULL;
    }
}

void mpcollreport_ClearAllContacts(MpCollReport* p)
{
    p->best.kind = 0;
    p->best.coll_info = 0;
    p->best.list[0].num = 0;
    p->best.list[1].num = 0;
    p->best.list[2].num = 0;
    initObj(p);
}

static inline void sel(MpCollReport* p, s32 n) {
    if (n == 0 || ((u8*)p)[n * 0x1C + 1] != 0) { /* faces[n].coll_info, indexed from the report base */
        p->best = p->faces[n];
    } else {
        p->best = p->faces[n - 1];
    }
}

void mpcollreport_ResetContactsPreserveBest(MpCollReport* p)
{
    sel(p, p->nFaces);
    initObj(p);
}

void mpcollreport_ClearContactLists(MpCollReport* p)
{
    initObj(p);
}

void mpcollreport_ClearFace(MpCollReport* p, s32 idx)
{
    MpCollFace* e = &p->faces[idx];
    if (e->coll_info & GrCFK_Under) {
        e->list[MpCollKind_Under].num = 0;
        p->bykind[MpCollKind_Under].face[p->bykind[MpCollKind_Under].n - 1] = 0;
        p->bykind[MpCollKind_Under].n--;
    }
    if (e->coll_info & GrCFK_Wall) {
        e->list[MpCollKind_Wall].num = 0;
        p->bykind[MpCollKind_Wall].face[p->bykind[MpCollKind_Wall].n - 1] = 0;
        p->bykind[MpCollKind_Wall].n--;
    }
    if (e->coll_info & GrCFK_Top) {
        e->list[MpCollKind_Top].num = 0;
        p->bykind[MpCollKind_Top].face[p->bykind[MpCollKind_Top].n - 1] = 0;
        p->bykind[MpCollKind_Top].n--;
    }
    e->kind = 0;
    e->coll_info = 0;
}

static inline f32 headTime(MpCollFace* e)
{
    if (e->kind == GrCFK_Under) {
        return e->list[0].hits->time;
    } else if (e->kind == GrCFK_Wall) {
        return e->list[1].hits->time;
    } else {
        return e->list[2].hits->time;
    }
}

/* list k of entry e: insert the hit at its place by time (dropping the last one when full) */
static inline void insertItem(MpCollReport* m, MpCollFace* e, s32 k, u8 bit, s32 id, Vec3* a, Vec3* b, s32 on_edge, s32 ev, f32 time, f32 plane_dist)
{
    s32 max;
    s32 pos;
    s32 i;
    MpCollFaceHit* it;

    e->coll_info |= bit;
    max = m->cap;
    pos = e->list[k].num;
    for (i = 0; i < e->list[k].num; i++) {
        if (time < e->list[k].hits[i].time) {
            pos = i;
            break;
        }
    }
    if (pos < max) {
        if (e->list[k].num >= max) {
            e->list[k].num = max - 1;
        }
        for (i = e->list[k].num; i > pos; i--) {
            e->list[k].hits[i] = e->list[k].hits[i - 1];
        }
        it = &e->list[k].hits[pos];
        it->id = id;
        it->time = time;
        it->pos = *a;
        it->contact_ofs = *b;
        it->on_edge = on_edge;
        it->plane_dist = plane_dist;
        it->depth = ev;
        e->list[k].num++;
    }
    if (m->bykind[k].n == 0 || m->bykind[k].face[m->bykind[k].n - 1] != e) {
        m->bykind[k].face[m->bykind[k].n++] = e;
    }
    if (e->kind == 0 || time < headTime(e)) {
        e->kind = bit;
    }
}

void mpcollreport_InsertSortedFaceContact(MpCollReport* m, s32 idx, GrColl* gc, s32 id, Vec3* a, Vec3* b, s32 c, s32 ev, f32 t, f32 d)
{
    MpCollFace* e;
    u32 kind;

    e = &m->faces[idx];
    kind = gc->face[id].kind;
    if (kind & GrCFK_Under) {
        insertItem(m, e, MpCollKind_Under, GrCFK_Under, id, a, b, c, ev, t, d);
    } else if (kind & GrCFK_Wall) {
        insertItem(m, e, MpCollKind_Wall, GrCFK_Wall, id, a, b, c, ev, t, d);
    } else if (kind & GrCFK_Top) {
        insertItem(m, e, MpCollKind_Top, GrCFK_Top, id, a, b, c, ev, t, d);
    }
}

static inline void removeItem(MpCollFace* e, MpCollFaceHitList* cgf_list, MpCollFaceList* p, s32 idx, u8 bit) {
    s32 index;
    s32 j;
    if (cgf_list->num == 0) {
        __assert("mpcollreport.c", 0x103, "cgf_list->num");
    }
    for (index = idx; index < cgf_list->num - 1; index++) {
        cgf_list->hits[index] = cgf_list->hits[index + 1];
    }
    cgf_list->num = cgf_list->num - 1;
    if (cgf_list->num == 0) {
        for (index = 0; index < p->n; index++) {
            if (p->face[index] == e) {
                break;
            }
        }
        if (index == p->n) {
            __assert("mpcollreport.c", 0x116, "index != *num");
        }
        for (j = index; j < p->n - 1; j++) {
            p->face[index] = p->face[index + 1];
        }
        p->face[p->n - 1] = NULL;
        p->n = p->n - 1;
        e->coll_info &= ~bit;
    }
}

void mpcollreport_RemoveFaceHit(MpCollReport* m, s32 entry, u8 kind, s32 idx) {
    MpCollFace* e = &m->faces[entry];
    f32 min;

    if (kind == GrCFK_Under) {
        removeItem(e, &e->list[MpCollKind_Under], &m->bykind[MpCollKind_Under], idx, GrCFK_Under);
    } else if (kind == GrCFK_Wall) {
        removeItem(e, &e->list[MpCollKind_Wall], &m->bykind[MpCollKind_Wall], idx, GrCFK_Wall);
    } else {
        removeItem(e, &e->list[MpCollKind_Top], &m->bykind[MpCollKind_Top], idx, GrCFK_Top);
    }
    min = 3.4028235e38f;
    e->kind = 0;
    if (e->coll_info & GrCFK_Under) {
        if (e->list[0].hits->time < min) {
            min = e->list[0].hits->time;
            e->kind = GrCFK_Under;
        }
    }
    if (e->coll_info & GrCFK_Wall) {
        if (e->list[1].hits->time < min) {
            min = e->list[1].hits->time;
            e->kind = GrCFK_Wall;
        }
    }
    if (e->coll_info & GrCFK_Top) {
        if (min < e->list[2].hits->time) {
            e->kind = GrCFK_Top;
        }
    }
}

static inline void freeOne(s32 type, void** o)
{
    if (type == 1) {
        HSD_ObjFree(&mpcoll_report_subentry_pool, *o);
    } else if (type == 20) {
        HSD_ObjFree(&mpcoll_report_detail_pool, *o);
    } else {
        __assert("mpcollreport.c", 0x166, "0");
    }
}

void mpcollreport_FreeContactLists(MpCollReport* p)
{
    s32 i;
    for (i = 0; i < 10; i++) {
        s32 t = p->cap;
        freeOne(t, (void**)&p->faces[i].list[0].hits);
        freeOne(t, (void**)&p->faces[i].list[1].hits);
        freeOne(t, (void**)&p->faces[i].list[2].hits);
    }
}

void mpcollreport_ClearFaceHistory(MpCollFaceHistory* p)
{
    p->prev.id = -1;
    p->cur.id = -1;
}

void mpcollreport_RollCurrentFaceToPrevious(MpCollFaceHistory* p)
{
    p->prev = p->cur;
    p->cur.id = -1;
}

void mpcollreport_ClearCurrentFace(MpCollFaceRecord* p)
{
    p->id = -1;
}

void mpcollreport_SetCurrentFace(MpCollFaceRecord* p, s32 id, Vec3* v)
{
    p->id = id;
    p->v = *v;
}

f32 mpcollreport_SignedPlaneDistance(Vec3* a, Vec3* b, Vec3* n)
{
    Vec3 d;
    d.x = a->x - b->x;
    d.y = a->y - b->y;
    d.z = a->z - b->z;
    return d.x * n->x + d.y * n->y + d.z * n->z;
}
