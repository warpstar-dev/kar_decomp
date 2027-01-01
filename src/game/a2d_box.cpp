#include "types.h"
#include "game/collbox.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"

extern "C" Box* Box_AddPoint(Box* a, const Vec3* b) {
    const f32* p;

    if (a->valid != 0) {
        p = (b->x < a->min.x) ? &b->x : &a->min.x;
        a->min.x = *p;
        p = (b->y < a->min.y) ? &b->y : &a->min.y;
        a->min.y = *p;
        p = (b->z < a->min.z) ? &b->z : &a->min.z;
        a->min.z = *p;
        p = (a->max.x < b->x) ? &b->x : &a->max.x;
        a->max.x = *p;
        p = (a->max.y < b->y) ? &b->y : &a->max.y;
        a->max.y = *p;
        p = (a->max.z < b->z) ? &b->z : &a->max.z;
        a->max.z = *p;
    } else {
        a->max.x = b->x;
        a->max.y = b->y;
        a->max.z = b->z;
        a->min.x = a->max.x;
        a->min.y = a->max.y;
        a->min.z = a->max.z;
        a->valid = 1;
    }
    return a;
}

extern "C" void Box_Merge(Box *dst, Box *src) {
    f32 *p;
    if (dst->valid != 0) {
        if (src->valid == 0) return;
        if (src->min.x < dst->min.x) p = &src->min.x; else p = &dst->min.x;
        dst->min.x = *p;
        if (src->min.y < dst->min.y) p = &src->min.y; else p = &dst->min.y;
        dst->min.y = *p;
        if (src->min.z < dst->min.z) p = &src->min.z; else p = &dst->min.z;
        dst->min.z = *p;
        if (dst->max.x < src->max.x) p = &src->max.x; else p = &dst->max.x;
        dst->max.x = *p;
        if (dst->max.y < src->max.y) p = &src->max.y; else p = &dst->max.y;
        dst->max.y = *p;
        if (dst->max.z < src->max.z) p = &src->max.z; else p = &dst->max.z;
        dst->max.z = *p;
        return;
    }
    dst->valid = src->valid;
    dst->min.x = src->min.x;
    dst->min.y = src->min.y;
    dst->min.z = src->min.z;
    dst->max.x = src->max.x;
    dst->max.y = src->max.y;
    dst->max.z = src->max.z;
}

extern "C" Box* Box_Expand(Box* s, f32 f)
{
    Vec3 v;
    v.x = f;
    v.y = f;
    v.z = f;
    PSVECSubtract(&s->min, &v, &s->min);
    PSVECAdd(&s->max, &v, &s->max);
    return s;
}

extern "C" u8 Box_Overlaps(const Box* a, const Box* b)
{
    u8 r = 0;
    if (a->max.x > b->min.x && b->max.x > a->min.x &&
        a->max.z > b->min.z && b->max.z > a->min.z &&
        a->max.y > b->min.y && b->max.y > a->min.y) {
        r = 1;
    }
    return r;
}
