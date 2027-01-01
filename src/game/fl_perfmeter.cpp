#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/state.h"
#include "game/fl_jobj.h"

extern f32 HSD_PerfLastStat[36];

#define WGPIPE (*(f32*)0xCC008000)

static inline void setColor(u8 r, u8 g, u8 b, u8 a) {
    GXColor c;
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
    GXSetTevColor(1, c);
}

static inline void GXPosition2f32(f32 x, f32 y) {
    WGPIPE = x;
    WGPIPE = y;
}

void FL_DrawPerfMeter(void* self) {
    f32 proj[4][4];
    f32 view[3][4];
    Vec3 pos;
    Vec3 up;
    Vec3 at;
    s32 i;
    u32 x;

    C_MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 2.0f);
    GXSetProjection(proj, 1);
    at.x = 0.0f;
    at.y = 0.0f;
    at.z = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 1.0f;
    C_MTXLookAt(view, &pos, &up, &at);
    GXLoadPosMtxImm(view, 0);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    GXSetScissor(0, 0, 640, 480);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetNumChans(1);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xff, 0x100, 0xff);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetTevColorIn(0, 0xf, 0xf, 0xc, 2);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 7, 7, 1);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);

    setColor(0, 0, 0, 0x80);
    GXBegin(0x80, 0, 4);
    GXPosition2f32(64.0f, 390.0f);
    GXPosition2f32(576.0f, 390.0f);
    GXPosition2f32(576.0f, 420.0f);
    GXPosition2f32(64.0f, 420.0f);
    GXSetLineWidth(0x80, 0);

    setColor(0, 0xff, 0xff, 0x80);
    GXBegin(0xa8, 0, 2);
    GXPosition2f32(80.0f, 405.0f);
    GXPosition2f32((f32)(((s32)HSD_PerfLastStat[2] + 1) * 240 + 80), 405.0f);
    GXSetLineWidth(0x10, 0);

    setColor(0xff, 0xff, 0, 0xff);
    GXBegin(0xa8, 0, 6);
    for (i = 0; i < 1440; i += 480) {
        x = (u32)i / 2 + 80;
        GXPosition2f32((f32)x, 395.0f);
        GXPosition2f32((f32)x, 415.0f);
    }
    GXSetLineWidth(0x18, 0);

    setColor(0xff, 0, 0, 0xff);
    GXBegin(0xa8, 0, 2);
    GXPosition2f32(80.0f, 403.0f);
    GXPosition2f32((480.0f * HSD_PerfLastStat[0]) / 2.0f + 80.0f, 403.0f);
    GXSetLineWidth(0x18, 0);

    setColor(0, 0xff, 0, 0xff);
    GXBegin(0xa8, 0, 2);
    GXPosition2f32(80.0f, 408.0f);
    GXPosition2f32((480.0f * HSD_PerfLastStat[1]) / 2.0f + 80.0f, 408.0f);
    HSD_StateInvalidate(-1);
}
