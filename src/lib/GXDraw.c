#include "types.h"

#include "dolphin/gx.h"
#include "dolphin/gx/GXEnum.h"
#include "dolphin/gx/GXStruct.h"

#include "dolphin/gx/GXVert.h"

#include "msl/math.h"

static inline float sqrtf(float x)
{
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double) x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float) (x * guess);
        return y;
    }
    return x;
}

static inline void normalize(f32 v[3])
{
    f32 d = sqrtf((v[0] * v[0]) + (v[1] * v[1]) + (v[2] * v[2]));
    v[0] /= d;
    v[1] /= d;
    v[2] /= d;
}

static inline void myvertex(f32 v[3], f32 n[3])
{
    GXPosition3f32(v[0], v[1], v[2]);
    GXNormal3f32(n[0], n[1], n[2]);
}

static inline void DumpTriangle(f32 v0[3], f32 v1[3], f32 v2[3])
{
    GXBegin(GX_TRIANGLES, GX_VTXFMT3, 3);
    myvertex(v0, v0);
    myvertex(v1, v1);
    myvertex(v2, v2);
}

static void Subdivide(u8 depth, f32 v0[3], f32 v1[3], f32 v2[3])
{
    f32 v01[3];
    f32 v12[3];
    f32 v20[3];
    u32 i;

    if (depth == 0) {
        DumpTriangle(v0, v1, v2);
        return;
    }

    for (i = 0; i < 3; i++) {
        v01[i] = v0[i] + v1[i];
        v12[i] = v1[i] + v2[i];
        v20[i] = v2[i] + v0[i];
    }
    normalize(v01);
    normalize(v12);
    normalize(v20);
    Subdivide(depth - 1, v0, v01, v20);
    Subdivide(depth - 1, v1, v12, v01);
    Subdivide(depth - 1, v2, v20, v12);
    Subdivide(depth - 1, v01, v12, v20);
}

GXVtxDescList vcd[27]; /* the SDK GXDraw.c's statics: the saved vertex descriptors and VTXFMT3 attribute formats */

GXVtxAttrFmtList vat[27];

static inline void GetVertState(void)
{
    GXGetVtxDescv(vcd);
    GXGetVtxAttrFmtv(GX_VTXFMT3, vat);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
}

static inline void RestoreVertState(void)
{
    GXSetVtxDescv(vcd);
    GXSetVtxAttrFmtv(GX_VTXFMT3, vat);
}

__declspec(weak) f32 order_1(void) { return 1.0f; }

__declspec(weak) f32 order_2(void) { return 3.1415927f; }

__declspec(weak) f32 order_3(s32 x) { return x; }

__declspec(weak) f32 order_4(u32 x) { return x; }

__declspec(weak) f32 order_5(void) { return 6.2831855f; }

void GXDrawSphere(u8 numMajor, u8 numMinor) { /* GXDrawSphere */
    int ttype;
    f32 radius = 1.0f;
    f32 majorStep = 3.1415927f / numMajor;
    f32 minorStep = 6.2831855f / numMinor;
    s32 i, j;
    f32 a, b;
    f32 r0, r1;
    f32 z0, z1;
    f32 c;
    f32 x, y;

    GXGetVtxDesc(GX_VA_TEX0, &ttype);
    GetVertState();
    if (ttype != GX_NONE) {
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX0, GX_TEX_ST, GX_RGBA6, 0);
    }

    for (i = 0; i < numMajor; i++) {
        a = i * majorStep;
        b = a + majorStep;
        r0 = radius * sinf(a);
        r1 = radius * sinf(b);
        z0 = radius * cosf(a);
        z1 = radius * cosf(b);
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT3, (numMinor + 1) * 2);
        for (j = 0; j <= numMinor; j++) {
            c = j * minorStep;
            x = cosf(c);
            y = sinf(c);
            GXPosition3f32(x * r1, y * r1, z1);
            GXNormal3f32((x * r1) / radius, (y * r1) / radius, z1 / radius);
            if (ttype != GX_NONE) {
                GXTexCoord2f32((f32)j / (f32)numMinor, (f32)(i + 1) / (f32)numMajor);
            }
            GXPosition3f32(x * r0, y * r0, z0);
            GXNormal3f32((x * r0) / radius, (y * r0) / radius, z0 / radius);
            if (ttype != GX_NONE) {
                GXTexCoord2f32((f32)j / (f32)numMinor, (f32)i / (f32)numMajor);
            }
        }
    }
    RestoreVertState();
}

/* the SDK GXDraw.c's static tables: polygons, verts (GXDrawDodeca), odata / ondex (GXDrawOctahedron), idata / index
 * (GXDrawIcosahedron, GXDrawSphere1) */
static u32 polygons[12][5] = {
        { 0, 12, 10, 11, 16 },
        { 1, 17, 8, 9, 13 },
        { 2, 14, 9, 8, 18 },
        { 3, 19, 11, 10, 15 },
        { 4, 14, 2, 3, 15 },
        { 5, 12, 0, 1, 13 },
        { 6, 17, 1, 0, 16 },
        { 7, 19, 3, 2, 18 },
        { 8, 17, 6, 7, 18 },
        { 9, 14, 4, 5, 13 },
        { 10, 12, 5, 4, 15 },
        { 11, 19, 7, 6, 16 }
    };
static f32 verts[20][3] = {
        { -0.809015f, 0.0f, 0.309015f },
        { -0.809015f, 0.0f, -0.309015f },
        { 0.809015f, 0.0f, -0.309015f },
        { 0.809015f, 0.0f, 0.309015f },
        { 0.309015f, -0.809015f, 0.0f },
        { -0.309015f, -0.809015f, 0.0f },
        { -0.309015f, 0.809015f, 0.0f },
        { 0.309015f, 0.809015f, 0.0f },
        { 0.0f, 0.309015f, -0.809015f },
        { 0.0f, -0.309015f, -0.809015f },
        { 0.0f, -0.309015f, 0.809015f },
        { 0.0f, 0.309015f, 0.809015f },
        { -0.5f, -0.5f, 0.5f },
        { -0.5f, -0.5f, -0.5f },
        { 0.5f, -0.5f, -0.5f },
        { 0.5f, -0.5f, 0.5f },
        { -0.5f, 0.5f, 0.5f },
        { -0.5f, 0.5f, -0.5f },
        { 0.5f, 0.5f, -0.5f },
        { 0.5f, 0.5f, 0.5f }
    };
static f32 odata[6][3] = {
        { 1.0f, 0.0f, 0.0f },
        { -1.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, -1.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, -1.0f }
    };
static u8 ondex[8][3] = {
        { 0, 4, 2 },
        { 1, 2, 4 },
        { 0, 3, 4 },
        { 1, 4, 3 },
        { 0, 2, 5 },
        { 1, 5, 2 },
        { 0, 5, 3 },
        { 1, 3, 5 }
    };
static f32 idata[12][3] = {
        { -0.5257311f, 0.0f, 0.8506508f },
        { 0.5257311f, 0.0f, 0.8506508f },
        { -0.5257311f, 0.0f, -0.8506508f },
        { 0.5257311f, 0.0f, -0.8506508f },
        { 0.0f, 0.8506508f, 0.5257311f },
        { 0.0f, 0.8506508f, -0.5257311f },
        { 0.0f, -0.8506508f, 0.5257311f },
        { 0.0f, -0.8506508f, -0.5257311f },
        { 0.8506508f, 0.5257311f, 0.0f },
        { -0.8506508f, 0.5257311f, 0.0f },
        { 0.8506508f, -0.5257311f, 0.0f },
        { -0.8506508f, -0.5257311f, 0.0f }
    };
static u8 index[20][3] = {
        { 0, 4, 1 },
        { 0, 9, 4 },
        { 9, 5, 4 },
        { 4, 5, 8 },
        { 4, 8, 1 },
        { 8, 10, 1 },
        { 8, 3, 10 },
        { 5, 3, 8 },
        { 5, 2, 3 },
        { 2, 7, 3 },
        { 7, 10, 3 },
        { 7, 6, 10 },
        { 7, 11, 6 },
        { 11, 0, 6 },
        { 0, 1, 6 },
        { 6, 1, 10 },
        { 9, 0, 11 },
        { 9, 11, 2 },
        { 9, 2, 5 },
        { 7, 2, 11 }
    };

static inline void SubDivTriangle(u8 depth, u8 i, f32 (*data)[3], u8 (*ndx)[3])
{
    f32* x0 = data[ndx[i][0]];
    f32* x1 = data[ndx[i][1]];
    f32* x2 = data[ndx[i][2]];

    Subdivide(depth, x0, x1, x2);
}

void GXDrawSphere1(u8 depth)
{
    s32 i;

    GetVertState();
    for (i = 19; i >= 0; i--) {
        SubDivTriangle(depth, i, idata, index);
    }
    RestoreVertState();
}
