#include "types.h"
#include "game/a2d_debuggrid.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"

/* 10 / 50 / 100 pixel steps, magenta at rising opacity */
DebugGrid::DebugGrid()
{
    step[0].x = 10;
    step[0].y = 10;
    step[1].x = 50;
    step[1].y = 50;
    step[2].x = 100;
    step[2].y = 100;
    col[0].r = 0xff;
    col[0].g = 0;
    col[0].b = 0xff;
    col[0].a = 0x40;
    col[1].r = 0xff;
    col[1].g = 0;
    col[1].b = 0xff;
    col[1].a = 0x80;
    col[2].r = 0xff;
    col[2].g = 0;
    col[2].b = 0xff;
    col[2].a = 0xff;
}

#define GXFIFO (*(volatile f32*)0xCC008000)

static inline void pos2(f32 x, f32 y) {
    GXFIFO = x;
    GXFIFO = y;
}

static inline void drawGrid(DebugGridStep* s, u32* pi) {
    u32 i;
    f32 z;
    f32 h;
    GXBegin(0xA8, 0, (0x280 / s->x + 0x1E0 / s->y) * 2);
    z = 0.0f;
    h = 480.0f;
    for (*pi = 0; *pi < 0x280 / s->x; (*pi)++) {
        pos2((f32)(*pi * s->x), z);
        pos2((f32)(*pi * s->x), h);
    }
    z = 0.0f;
    h = 640.0f;
    for (*pi = 0; *pi < 0x1E0 / s->y; (*pi)++) {
        pos2(z, (f32)(*pi * s->y));
        pos2(h, (f32)(*pi * s->y));
    }
}

void DebugGrid::Draw() {
    f32 proj[4][4];
    f32 view[3][4];
    Vec3 pos;
    Vec3 up;
    Vec3 target;
    u32 xi;

    C_MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 2.0f);
    GXSetProjection(proj, 1);
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 1.0f;
    C_MTXLookAt(view, &pos, &up, &target);
    GXLoadPosMtxImm(view, 0);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    GXSetScissor(0, 0, 0x280, 0x1E0);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xFF, 0x100, 0xFF);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetTevColorIn(0, 0xF, 0xF, 0xC, 2);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 7, 7, 1);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetTevColor(1, col[0]);
    GXSetLineWidth(8, 0);
    drawGrid(&step[0], &xi);
    GXSetTevColor(1, col[1]);
    drawGrid(&step[1], &xi);
    GXSetTevColor(1, col[2]);
    drawGrid(&step[2], &xi);
}
