/* CylinderBase (game/a2d_effector.h): a capsule: hit test against a sphere, outline drawing */
#include "types.h"
#include "game/a2d_vec3.h"
#include "game/fl_jobj.h"
#include "game/a2d_effector.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "msl/trig_inline.h"

inline Vec operator-(Vec a, const Vec& b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
}

inline Vec operator*(Vec a, f32 s)
{
    PSVECScale(&a, &a, s);
    return a;
}

inline bool between(f32 x, f32 lo, f32 hi)
{
    return lo < x && x < hi;
}

/* Distance of the sphere centre from the point t along the capsule axis; also fetches the two
   capsule radii for the caller's interpolation. */
inline f32 axisDist(CylinderBase* c, SphereBase* s, const Vec& dir, f32 t, f32& r0, f32& r1)
{
    r1 = c->GetEndRadius();
    r0 = c->GetStartRadius();
    return PSVECMag(&((s->GetCenter() - c->GetStart()) - dir * t));
}

/* capsule vs sphere: true when the sphere centre projects inside the segment and is
   closer to the axis than the interpolated capsule radius plus the sphere radius. */
bool CylinderBase::Hit(SphereBase* s)
{
    f32 r1;
    f32 r0;
    Vec dir = GetEnd() - GetStart();
    PSVECNormalize(&dir, &dir);
    f32 ds = PSVECDotProduct(&s->GetCenter(), &dir);
    f32 d0 = PSVECDotProduct(&GetStart(), &dir);
    f32 d1 = PSVECDotProduct(&GetEnd(), &dir);
    return between(ds, d0, d1)
        && axisDist(this, s, dir, ds - d0, r0, r1) < FL_Lerp(r0, r1, (ds - d0) / (d1 - d0)) + s->GetRadius();
}

/* GXVert.h's inlines without const parameters: with const this file takes other registers */
static inline void vtxPosition3f32(f32 x, f32 y, f32 z)
{
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}

extern "C" {
f32 CylinderBase_cos(f32 x);
f32 CylinderBase_sin(f32 x);
}

inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd(&a, &b, &a);
    return a;
}

inline Vec cross(Vec a, const Vec& b)
{
    PSVECCrossProduct(&a, &b, &a);
    return a;
}

static inline f32 mul(f32 x, f32 y) { return x * y; }

static inline void vtx(Vec p, f32 n)
{
    vtxPosition3f32(p.x, p.y, p.z);
    GXNormal3f32(n, n, n);
}

/* Draws a capsule outline: a 16-segment ring at each end plus 4 lines joining them. */
void CylinderBase::Draw(GXColor* color)
{
    f32 len;
    u32 i;
    f32 zero = 0.0f;

    GXSetNumTexGens(0);
    GXSetTevOrder(0, 0xFF, 0x100, 0xFF);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetTevColorIn(0, 0xF, 0xF, 0xC, 2);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevColor(1, *color);
    GXSetTevAlphaIn(0, 7, 7, 7, 6);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);

    Vec side;
    Vec dir;
    Vec up;
    dir = GetEnd() - GetStart();
    len = PSVECMag(&dir);
    if (len > 0.0f) {
        PSVECScale(&dir, &dir, 1.0f / len);
        side = cross(Vec(0.0f, 0.0f, 1.0f), dir);
        if (0.0f == PSVECMag(&side)) {
            side = Vec(1.0f, 0.0f, 0.0f);
            up = Vec(0.0f, 1.0f, 0.0f);
        } else {
            PSVECNormalize(&side, &side);
            up = cross(dir, side);
        }

        GXBegin(0xB0, 0, 17);
        for (i = 0; i <= 16; i++) {
            f32 t = 6.2831855f * (f32)i;
            f32 a = mul(t, 0.0625f);
            vtx((side * CylinderBase_cos(a) + up * CylinderBase_sin(a)) * GetStartRadius() + GetStart(), zero);
        }
        GXBegin(0xB0, 0, 17);
        for (i = 0; i <= 16; i++) {
            f32 t = 6.2831855f * (f32)i;
            f32 a = mul(t, 0.0625f);
            vtx((side * CylinderBase_cos(a) + up * CylinderBase_sin(a)) * GetEndRadius() + GetEnd(), zero);
        }
        GXBegin(0xA8, 0, 8);
        for (i = 0; i < 4; i++) {
            f32 t = 6.2831855f * (f32)i;
            f32 a = mul(t, 0.25f);
            vtx((side * CylinderBase_cos(a) + up * CylinderBase_sin(a)) * GetStartRadius() + GetStart(), zero);
            vtx((side * CylinderBase_cos(a) + up * CylinderBase_sin(a)) * GetEndRadius() + GetEnd(), zero);
        }
    }
}

f32 CylinderBase_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

f32 CylinderBase_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}
