#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/mpcoll.h"

void mpresponse_ExpandAabbWithPoint(Vec3* min, Vec3* max, Vec3* v) {
    if (min->x > v->x) min->x = v->x;
    else if (max->x < v->x) max->x = v->x;
    if (min->y > v->y) min->y = v->y;
    else if (max->y < v->y) max->y = v->y;
    if (min->z > v->z) min->z = v->z;
    else if (max->z < v->z) max->z = v->z;
}

void mpresponse_VecMin(Vec3* a, Vec3* b) {
    if (a->x > b->x) a->x = b->x;
    if (a->y > b->y) a->y = b->y;
    if (a->z > b->z) a->z = b->z;
}

void mpresponse_VecMax(Vec3* a, Vec3* b) {
    if (a->x < b->x) a->x = b->x;
    if (a->y < b->y) a->y = b->y;
    if (a->z < b->z) a->z = b->z;
}

void mpresponse_BuildAabbCenterExtents(MpCollAabb* box, Vec3* min, Vec3* max) {
    box->extents.x = max->x - min->x;
    box->extents.y = max->y - min->y;
    box->extents.z = max->z - min->z;
    box->extents.x *= 0.5f;
    box->extents.y *= 0.5f;
    box->extents.z *= 0.5f;
    box->center.x = min->x + box->extents.x;
    box->center.y = min->y + box->extents.y;
    box->center.z = min->z + box->extents.z;
}

void mpresponse_BuildSphereAabbCenterExtents(Vec3* c, MpCollAabb* box, f32 r) {
    Vec3 min;
    Vec3 max;
    max = min = *c;
    min.x -= r;
    min.y -= r;
    min.z -= r;
    max.x += r;
    max.y += r;
    max.z += r;
    mpresponse_BuildAabbCenterExtents(box, &min, &max);
}

void mpresponse_BuildCapsuleAabbCenterExtents(Vec3* p, Vec3* q, MpCollAabb* box, f32 r) {
    Vec3 min;
    Vec3 max;
    max = min = *p;
    if (min.x > q->x) min.x = q->x; else if (max.x < q->x) max.x = q->x;
    if (min.y > q->y) min.y = q->y; else if (max.y < q->y) max.y = q->y;
    if (min.z > q->z) min.z = q->z; else if (max.z < q->z) max.z = q->z;

    min.x -= r;
    min.y -= r;
    min.z -= r;
    max.x += r;
    max.y += r;
    max.z += r;
    mpresponse_BuildAabbCenterExtents(box, &min, &max);
}

void mpresponse_BuildSweptSphereAabbCenterExtents(Vec3* p, Vec3* q, MpCollAabb* box, f32 r1, f32 r2) {
    if (r1 > r2) {
        mpresponse_BuildCapsuleAabbCenterExtents(p, q, box, r1);
    } else {
        mpresponse_BuildCapsuleAabbCenterExtents(p, q, box, r2);
    }
}

void mpresponse_BuildSegmentAabbCenterExtents(Vec3* p, Vec3* q, MpCollAabb* box) {
    Vec3 min;
    Vec3 max;
    max = min = *p;
    if (min.x > q->x) min.x = q->x; else if (max.x < q->x) max.x = q->x;
    if (min.y > q->y) min.y = q->y; else if (max.y < q->y) max.y = q->y;
    if (min.z > q->z) min.z = q->z; else if (max.z < q->z) max.z = q->z;

    mpresponse_BuildAabbCenterExtents(box, &min, &max);
}

void mpBuildPointAabbCenterExtents(Vec3* src, MpCollAabb* dst) {
    dst->center = *src;
    dst->extents.x = 0.0f;
    dst->extents.y = 0.0f;
    dst->extents.z = 0.0f;
}
