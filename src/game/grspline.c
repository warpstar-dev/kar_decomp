#include "types.h"
#include "game/grglobal.h"
#include "game/lbspline.h"
#include "game/grcoursespline.h"
#include "game/grrangespline.h"

static inline void scaleList(GrSplineData* l, f32 scale) {
    s32 i;
    for (i = 0; i < l->num; i++) {
        splScale(l->data[i], scale);
    }
}

/* scales every spline of the stage's spline data (GrData.spline_data; grLoadGroundArchive) */
void grScaleSplines(GrData1C* s, f32 scale) {
    GrRangeData* range;
    s32 i;
    GrSplineData* l;
    GrRangePair* p;

    if (s->connect_spl != NULL) {
        scaleList(s->connect_spl->spline, scale);
    }
    range = s->range_data;
    if (range != NULL) {
        for (i = 0; i < range->pairNum; i++) {
            p = &range->pair[i];
            splScale(p->spl0, scale);
            splScale(p->spl1, scale);
        }
    }
    if (s->gravity != NULL) {
        scaleList(s->gravity->list, scale);
    }
    if (s->airflow != NULL) {
        scaleList(s->airflow->list, scale);
    }
    if (s->conveyer != NULL) {
        scaleList(s->conveyer->list, scale);
    }
    l = s->rail;
    if (l != NULL) {
        for (i = 0; i < l->num; i++) {
            splScale(l->data[i], scale);
        }
    }
    l = s->x18;
    if (l != NULL) {
        for (i = 0; i < l->num; i++) {
            splScale(l->data[i], scale);
        }
    }
}

void grInitSplines(GrGlobal* p) {
    grcoursespline_Init(p);
    grrangespline_Init(p);
}

void grDestroySplines(GrGlobal* p) {
    grcoursespline_Destroy(p);
    grrangespline_Destroy(p);
}
