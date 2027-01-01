#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/memory.h"
#include "game/grglobal.h"
#include "game/greventgenerator.h"
#include "game/grnullpos.h"
#include "game/grlib.h"
#include "game/grglobaldead.h"

static inline s32 getDeadNum(GrGlobal* g)
{
    GrDeadData* d = g->data->dead;
    if (d != NULL) {
        return d->count;
    }
    return 0;
}

s32 grglobaldead_GetConfiguredCount(GrGlobal* g)
{
    return getDeadNum(g);
}

void grglobaldead_Init(GrGlobal* g)
{
    s32 num;
    GrDeadData* d;
    s32 i;
    Vec3 a;
    Vec3 b;
    Vec3 c;

    d = g->data->dead;
    num = d != NULL ? d->count : 0;
    if (num != 0) {
        if (num > grGetGlobalDeadPosNum()) {
            __assert("grglobaldead.c", 0x2C, "num <= grGetGlobalDeadPosNum()");
        }
        g->dead = d;
        g->deadpos = HSD_Alloc(num * sizeof(CoursePos));
        for (i = 0; i < num; i++) {
            grGetGlobalDeadPos(i, &a, &b, &c);
            grFindCoursePositionOnSpline(&a, d->ids[i], &g->deadpos[i]);
        }
    }
}

void grglobaldead_Destroy(GrGlobal* g)
{
    if (getDeadNum(g) != 0) {
        HSD_Free(g->deadpos);
    }
}

s32 grglobaldead_FindNearestIndex(GrGlobal* g, CoursePos* target)
{
    GrDeadData* d = g->data->dead;
    s32 num = d != NULL ? d->count : 0;
    f32 best = 3.4028235e38f;
    s32 bestIdx = -1;
    s32 i;
    f32 dist;
    CoursePos* p;

    if (num == 0) {
        __assert("grglobaldead.c", 0x59, "num");
    }
    for (i = 0; i < num; i++) {
        p = &g->deadpos[i];
        dist = grGetForwardCourseDistance(p->id, p->t, target->id, target->t);
        if ((-1.0f) != dist && dist < best) {
            best = dist;
            bestIdx = i;
        }
    }
    if (bestIdx == -1) {
        bestIdx = 0;
    }
    return bestIdx;
}
