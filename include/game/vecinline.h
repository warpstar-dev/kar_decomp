#ifndef _GAME_VECINLINE_H_
#define _GAME_VECINLINE_H_

/*
 * the small vector helpers that the C units inline: the same bodies stood in up to 27 units under their own names
 * (dot, vecDot, dot3 ..), so the original had them in one shared header. vlInner is HAL's own name and argument order
 * (dbmapgravity.c asserts "lbEqZero(vlInner(&dir, &arrowS))"; camera.c's "vlAbs(&param->up)>Epsilon" names the length of the
 * same family); the other names are descriptive.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

static inline f32 vlInner(Vec3* a, Vec3* b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* the product as a value .. */
static inline Vec3 vecCross(Vec3* a, Vec3* b)
{
    Vec3 r;
    r.x = a->y * b->z - a->z * b->y;
    r.y = a->z * b->x - a->x * b->z;
    r.z = a->x * b->y - a->y * b->x;
    return r;
}

/* .. and through a pointer (out may be one of the operands) */
static inline void vecCrossTo(Vec3* a, Vec3* b, Vec3* out)
{
    Vec3 t;
    t.x = a->y * b->z - a->z * b->y;
    t.y = a->z * b->x - a->x * b->z;
    t.z = a->x * b->y - a->y * b->x;
    *out = t;
}

static inline void vecScale(Vec3* out, Vec3* v, f32 k)
{
    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
}

static inline void vecScaleBy(Vec3* v, f32 k)
{
    v->x *= k;
    v->y *= k;
    v->z *= k;
}

static inline void vecSet(Vec3* v, f32 x, f32 y, f32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void vecAdd(Vec3* out, Vec3* a, Vec3* b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

static inline void vecSub(Vec3* out, Vec3* a, Vec3* b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

static inline void vecSubTo(Vec3* a, Vec3* b, Vec3* out)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

static inline void vecAddScaled(Vec3* out, Vec3* v, f32 k)
{
    out->x = v->x * k + out->x;
    out->y = v->y * k + out->y;
    out->z = v->z * k + out->z;
}

static inline void vecScaleAdd(Vec3* out, Vec3* v, f32 k, Vec3* base)
{
    out->x = v->x * k + base->x;
    out->y = v->y * k + base->y;
    out->z = v->z * k + base->z;
}

/* HAL's names (dbmapgravity.c, gryakueffect.c, gryakubreakrock.c .. assert "!lbEqZeroVec(d0)"): is it zero within 1e-5 */
static inline BOOL lbEqZero(f32 x)
{
    if (x < 1e-05f && x > -1e-05f) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL lbEqZeroVec(Vec3 v)
{
    if (v.x >= 1e-05f || v.x <= -1e-05f ||
        v.y >= 1e-05f || v.y <= -1e-05f ||
        v.z >= 1e-05f || v.z <= -1e-05f)
    {
        return FALSE;
    }
    return TRUE;
}

static inline f32 floatLerp(f32 a, f32 b, f32 t)
{
    return t * (b - a) + a;
}

#endif
