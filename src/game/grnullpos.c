#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/memory.h"
#include "msl/runtime.h"
#include "game/gmglobal.h"
#include "game/grlib.h"
#include "game/grcommon.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/grnullpos.h"

#define GrSetupNullpos_ArrayNum 100

static void grnullpos_CollectJobjTreeNodes(HSD_Joint* j, HSD_Joint** arr, s32* n)
{
    HSD_Joint* c;

    if (j != NULL) {
        arr[*n] = j;
        (*n)++;
        for (c = j->child; c != NULL; c = c->next) {
            grnullpos_CollectJobjTreeNodes(c, arr, n);
        }
    }
}

static inline s32 Item_Adjust(GrPos* it, f32 down, f32 up)
{
    Vec3 out;
    Vec3 v;

    v.x = it->b.x * down;
    v.y = it->b.y * down;
    v.z = it->b.z * down;
    v.x = v.x + it->pos.x;
    v.y = v.y + it->pos.y;
    v.z = v.z + it->pos.z;
    if (grIsFaceIdInvalid(EnvColl_Raycast(&it->pos, &v, &out)) != 0) {
        return 0;
    }
    v.x = it->b.x * up;
    v.y = it->b.y * up;
    v.z = it->b.z * up;
    it->pos.x = out.x + v.x;
    it->pos.y = out.y + v.y;
    it->pos.z = out.z + v.z;
    return 1;
}

static s32 grnullpos_BuildPositionRecordGroup(GrPos** out, GrPosHdr* d, HSD_Joint** array, s32 check, f32 scale)
{
    GrPos* items;
    GrPos* it;
    HSD_Joint* s;
    Quaternion rot;
    s32 i;

    *out = HSD_Alloc(d->count * sizeof(GrPos));
    items = *out;
    if (d->items != NULL) {
        it = items;
        for (i = 0; i < d->count; i++) {
            *it = d->items[i];
            it++;
        }
    } else {
        if (array == NULL) {
            __assert("grnullpos.c", 0x66, "array");
        }
        for (i = 0; i < d->count; i++) {
            s = array[d->idx[i]];
            items[i].pos = s->position;
            rot.x = s->rotation.x;
            rot.y = s->rotation.y;
            rot.z = s->rotation.z;
            grCalcAxesFromRotation(&rot, &items[i].a, &items[i].b);
        }
    }
    it = items;
    for (i = 0; i < d->count; i++) {
        it->pos.x *= scale;
        it->pos.y *= scale;
        it->pos.z *= scale;
        it++;
    }
    if (check) {
        for (i = 0; i < d->count; i++) {
            if (Item_Adjust(&items[i], -1000.0f, 1.0f) == 0) {
                return i;
            }
        }
    }
    return -1;
}

static inline void fillArea1(GrPos** dst, GrAreaDesc* d, HSD_Joint** array, f32 scale, s32 n) {
    HSD_Joint* j1;
    HSD_Joint* j0;
    s32 k;
    s32 i;
    GrPos* p;
    Quaternion rot;
    Vec3 sc;
    f32 one;
    f32 zero;
    GrPos* areas;
    GrPos* a;

    areas = *dst;
    if (d->pos != NULL) {
        s32 c;
        for (c = 0; c < n; c++) {
            s32 j = c << 1;
            areas[c].pos = d->pos[j].p;
            areas[c].a = d->pos[j + 1].p;
            areas[c].b = d->pos[j].r;
        }
    } else {
        if (array == NULL) {
            __assert("grnullpos.c", 0xC1, "array");
        }
        zero = 0.0f;
        one = 1.0f;
        for (i = 0, a = areas, k = 0; i < n; k++, a++, i++) {
            j1 = array[d->pairs[(k << 1) + 2]];
            j0 = array[d->pairs[k << 1]];
            a->pos = j0->position;
            a->a = j1->position;
            rot.x = j0->rotation.x;
            rot.y = j0->rotation.y;
            rot.z = j0->rotation.z;
            sc.x = zero;
            sc.y = one;
            sc.z = zero;
            grCalcAxesFromRotation(&rot, &a->b, &sc);
        }
    }
    for (i = 0, p = areas; i < n; i++, p++) {
        p->pos.x *= scale;
        p->pos.y *= scale;
        p->pos.z *= scale;
        p->a.x *= scale;
        p->a.y *= scale;
        p->a.z *= scale;
    }
}

static inline void setupArea1(GrAreaDesc* d, HSD_Joint** srcs, f32 scale, GrPos** dst) {
    s32 n = d->count / 2;
    *dst = HSD_Alloc(n * sizeof(GrPos));
    fillArea1(dst, d, srcs, scale, n);
}

static inline void fillArea2(GrPos* areas, GrAreaDesc* d, HSD_Joint** srcs, f32 scale, s32 n) {
    GrPos* a;
    HSD_Joint* j1;
    HSD_Joint* j0;
    s32 k;
    s32 i;
    Quaternion rot;
    Vec3 sc;
    f32 one;
    f32 zero;

    if (d->pos != NULL) {
        s32 c;
        for (c = 0; c < n; c++) {
            s32 j = c << 1;
            areas[c].pos = d->pos[j].p;
            areas[c].a = d->pos[j + 1].p;
            areas[c].b = d->pos[j].r;
        }
    } else {
        if (srcs == NULL) {
            __assert("grnullpos.c", 0xC1, "array");
        }
        zero = 0.0f;
        one = 1.0f;
        for (i = 0, a = areas, k = 0; i < n; k++, a++, i++) {
            j1 = srcs[d->pairs[(k << 1) + 2]];
            j0 = srcs[d->pairs[k << 1]];
            a->pos = j0->position;
            a->a = j1->position;
            rot.x = j0->rotation.x;
            rot.y = j0->rotation.y;
            rot.z = j0->rotation.z;
            sc.x = zero;
            sc.y = one;
            sc.z = zero;
            grCalcAxesFromRotation(&rot, &a->b, &sc);
        }
    }
    for (i = 0; i < n; i++, areas++) {
        areas->pos.x *= scale;
        areas->pos.y *= scale;
        areas->pos.z *= scale;
        areas->a.x *= scale;
        areas->a.y *= scale;
        areas->a.z *= scale;
    }
}

static inline void setupArea2(GrAreaDesc* d, HSD_Joint** srcs, f32 scale, GrPos** dst) {
    s32 n = d->count / 2;
    *dst = HSD_Alloc(n * sizeof(GrPos));
    fillArea2(*dst, d, srcs, scale, n);
}

#define REPORT(call, msg, line)                     \
    r = call;                                       \
    if (r != -1) {                                  \
        OSReport(msg, r);                           \
        if (gmGetMapDebug() == 0) {                   \
            __assert("grnullpos.c", line, "0");  \
        }                                           \
    }

void grSetupNullpos(GrGlobal* g) {
    HSD_Joint* arr[GrSetupNullpos_ArrayNum];
    s32 n;
    GrPosTable* postbl = g->data->postbl;
    HSD_Joint** srcs = NULL;
    f32 scale = grGetStageScale();
    s32 r;

    if (postbl->root != NULL) {
        n = 0;
        grnullpos_CollectJobjTreeNodes(postbl->root, arr, &n);
        srcs = arr;
        if (n > GrSetupNullpos_ArrayNum) {
            __assert("grnullpos.c", 0xF2, "i <= GrSetupNullpos_ArrayNum");
        }
    }
    if (grGetCurrentEnemypos(g) != NULL) {
        REPORT(grnullpos_BuildPositionRecordGroup(&g->enemypos, grGetCurrentEnemypos(g), srcs, 0, scale), "enemypos error! %d\n", 0xFD)
    }
    if (postbl->gravity != NULL) {
        REPORT(grnullpos_BuildPositionRecordGroup(&g->gravitypos, postbl->gravity, srcs, 0, scale), "gravitypos error! %d\n", 0x107)
    }
    if (postbl->airflow != NULL) {
        REPORT(grnullpos_BuildPositionRecordGroup(&g->airflowpos, postbl->airflow, srcs, 0, scale), "airflowpos error! %d\n", 0x111)
    }
    if (postbl->conveyer != NULL) {
        REPORT(grnullpos_BuildPositionRecordGroup(&g->conveyerpos, postbl->conveyer, srcs, 0, scale), "conveyerpos error! %d\n", 0x11B)
    }
    if (grGetCurrentItempos(g) != NULL) {
        REPORT(grnullpos_BuildPositionRecordGroup(&g->itempos, grGetCurrentItempos(g), srcs, 0, scale), "itempos error! %d\n", 0x125)
    }
    if (postbl->event != NULL) {
        REPORT(grnullpos_BuildPositionRecordGroup(&g->eventpos, postbl->event, srcs, 0, scale), "eventpos error! %d\n", 0x12F)
    }
    if (postbl->globaldead != NULL) {
        REPORT(grnullpos_BuildPositionRecordGroup(&g->globaldeadpos, postbl->globaldead, srcs, 0, scale), "globaldeadpos error! %d\n", 0x139)
    }
    if (postbl->localdead != NULL) {
        REPORT(grnullpos_BuildPositionRecordGroup(&g->localdeadpos, postbl->localdead, srcs, 0, scale), "localdeadpos error! %d\n", 0x143)
    }
    if (postbl->yakumono != NULL) {
        REPORT(grnullpos_BuildPositionRecordGroup(&g->yakumonopos, postbl->yakumono, srcs, 0, scale), "yakumonopos error! %d\n", 0x14D)
    }
    if (grGetCurrentItemAreapos(g) != NULL) {
        setupArea1(grGetCurrentItemAreapos(g), srcs, scale, &g->itemareapos);
    }
    if (grGetCurrentVehicleAreapos(g) != NULL) {
        setupArea2(grGetCurrentVehicleAreapos(g), srcs, scale, &g->vehicleareapos);
    }
}

void grnullpos_InitStartVehiclePositions(GrGlobal* g)
{
    s32 r;
    GrPosTable* postbl = g->data->postbl;
    HSD_Joint* arr[GrSetupNullpos_ArrayNum];
    HSD_Joint** srcs = NULL;
    f32 scale = grGetStageScale();
    s32 n;

    if (postbl->root != NULL) {
        n = 0;
        grnullpos_CollectJobjTreeNodes(postbl->root, arr, &n);
        srcs = arr;
        if (n > GrSetupNullpos_ArrayNum) {
            __assert("grnullpos.c", 0x17B, "i <= GrSetupNullpos_ArrayNum");
        }
    }
    if (grGetCurrentStartpos(g) != NULL) {
        r = grnullpos_BuildPositionRecordGroup(&g->startpos, grGetCurrentStartpos(g), srcs, 1, scale);
        if (r != -1) {
            OSReport("startpos error! %d\n", r);
            if (gmGetMapDebug() == 0) {
                __assert("grnullpos.c", 0x186, "0");
            }
        }
    }
    if (grGetCurrentVehiclepos(g) != NULL) {
        r = grnullpos_BuildPositionRecordGroup(&g->vehiclepos, grGetCurrentVehiclepos(g), srcs, 1, scale);
        if (r != -1) {
            OSReport("vehiclepos error! %d\n", r);
            if (gmGetMapDebug() == 0) {
                __assert("grnullpos.c", 0x190, "0");
            }
        }
    }
}

void grnullpos_Destroy(GrGlobal* g)
{
    GrPosTable* d = g->data->postbl;
    if (d->start != NULL) {
        HSD_Free(g->startpos);
    }
    if (d->enemy != NULL) {
        HSD_Free(g->enemypos);
    }
    if (d->gravity != NULL) {
        HSD_Free(g->gravitypos);
    }
    if (d->airflow != NULL) {
        HSD_Free(g->airflowpos);
    }
    if (d->conveyer != NULL) {
        HSD_Free(g->conveyerpos);
    }
    if (d->item != NULL) {
        HSD_Free(g->itempos);
    }
    if (d->event != NULL) {
        HSD_Free(g->eventpos);
    }
    if (d->vehicle != NULL) {
        HSD_Free(g->vehiclepos);
    }
    if (d->globaldead != NULL) {
        HSD_Free(g->globaldeadpos);
    }
    if (d->localdead != NULL) {
        HSD_Free(g->localdeadpos);
    }
    if (d->yakumono != NULL) {
        HSD_Free(g->yakumonopos);
    }
    if (d->itemarea != NULL) {
        HSD_Free(g->itemareapos);
    }
    if (d->vehiclearea != NULL) {
        HSD_Free(g->vehicleareapos);
    }
}

s32 grGetGlobalDeadPosNum(void) {
    if (grGlobalP->data->postbl->globaldead != NULL) {
        return grGlobalP->data->postbl->globaldead->count;
    }
    return 0;
}

void grGetGlobalDeadPos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGlobalP;
    GrPos* p;
    s32 ok;
    ok = num >= 0 && num < grGetGlobalDeadPosNum();
    if (!ok) {
        __assert("grnullpos.c", 0x1FB, "0 <= num && num < grGetGlobalDeadPosNum()");
    }
    p = &gp->globaldeadpos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetLocalDeadPosNum(void) {
    if (grGlobalP->data->postbl->localdead != NULL) {
        return grGlobalP->data->postbl->localdead->count;
    }
    return 0;
}

void grGetLocalDeadPos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGlobalP;
    GrPos* p;
    s32 ok;
    ok = num >= 0 && num < grGetLocalDeadPosNum();
    if (!ok) {
        __assert("grnullpos.c", 0x220, "0 <= num && num < grGetLocalDeadPosNum()");
    }
    p = &gp->localdeadpos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}
