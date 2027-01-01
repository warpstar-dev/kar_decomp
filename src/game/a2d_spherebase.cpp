#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "game/a2d_effector.h"
#include "msl/trig_inline.h"
#include "game/vecinline.h"

extern "C" {

f32 SphereBase_cos(f32);
f32 SphereBase_sin(f32);
}

/* pointer-macro form over GXVert.h's PPCWGPipe (the absolute-address GXWGFifo compiles differently) */
#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

static inline void vtxPosition3f32(f32 x, f32 y, f32 z)
{
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}

static inline void vtxNormal3f32(f32 x, f32 y, f32 z)
{
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}

static inline f32 mul(f32 x, f32 y) { return x * y; }
static inline f32 rad2(SphereBase* s) { f32 r = s->GetRadius(); return r; }
static inline const Vec3* cen2(SphereBase* s) { const Vec3* c = &s->GetCenter(); return c; }

/* slot 3: draws the sphere as three 16-segment circles in col */
void SphereBase::Draw(GXColor* col)
{
    f32 zero = 0.0f;
    GXSetNumTexGens(0);
    GXSetTevOrder(0, 0xFF, 0x100, 0xFF);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetTevColorIn(0, 0xF, 0xF, 0xC, 2);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevColor(1, *col);
    GXSetTevAlphaIn(0, 7, 7, 7, 6);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);

    GXBegin(0xB0, 0, 0x11);
    for (u32 i = 0; i <= 16; i++) {
        Vec3 p;
        Vec3 v;
        f32 a;
        const Vec3* ctr;
        f32 r;

        a = mul(6.2831855f * (f32)i, 0.0625f);
        ctr = cen2(this);
        r = rad2(this);

        vecSet(&v, SphereBase_cos(a), SphereBase_sin(a), 0.0f);
        PSVECScale(&v, &v, r);
        p.x = v.x;
        p.y = v.y;
        p.z = v.z;
        PSVECAdd(&p, ctr, &p);
        {
            f32 x = p.x, y = p.y, z = p.z;
            vtxPosition3f32(x, y, z);
        }
        vtxNormal3f32(zero, zero, zero);
    }

    GXBegin(0xB0, 0, 0x11);
    for (u32 i = 0; i <= 16; i++) {
        Vec3 p;
        Vec3 v;
        f32 a;
        const Vec3* ctr;
        f32 r;

        a = mul(6.2831855f * (f32)i, 0.0625f);
        ctr = cen2(this);
        r = rad2(this);

        vecSet(&v, 0.0f, SphereBase_cos(a), SphereBase_sin(a));
        PSVECScale(&v, &v, r);
        p.x = v.x;
        p.y = v.y;
        p.z = v.z;
        PSVECAdd(&p, ctr, &p);
        {
            f32 x = p.x, y = p.y, z = p.z;
            vtxPosition3f32(x, y, z);
        }
        vtxNormal3f32(zero, zero, zero);
    }

    GXBegin(0xB0, 0, 0x11);
    for (u32 i = 0; i <= 16; i++) {
        Vec3 p;
        Vec3 v;
        f32 a;
        const Vec3* ctr;
        f32 r;

        a = mul(6.2831855f * (f32)i, 0.0625f);
        ctr = cen2(this);
        r = rad2(this);

        vecSet(&v, SphereBase_sin(a), 0.0f, SphereBase_cos(a));
        PSVECScale(&v, &v, r);
        p.x = v.x;
        p.y = v.y;
        p.z = v.z;
        PSVECAdd(&p, ctr, &p);
        {
            f32 x = p.x, y = p.y, z = p.z;
            vtxPosition3f32(x, y, z);
        }
        vtxNormal3f32(zero, zero, zero);
    }
}

f32 SphereBase_cos(f32 x)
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

f32 SphereBase_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}
