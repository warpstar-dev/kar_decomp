#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/spline.h"
#include "game/ifwork.h"
#include "game/plclearchecker.h"
#include "game/iflib.h"
#include "game/gmglobal.h"
#include "game/grglobal.h"
#include "game/grlib.h"

void ifShowCourseLineMap(void) {
    IfWork* w = ifGetWork();
    if (w->course_line_map != NULL) {
        ifSetVisible(w->course_line_map);
    }
}

void ifHideCourseLineMap(void) {
    IfWork* w = ifGetWork();
    if (w->course_line_map != NULL) {
        ifSetHidden(w->course_line_map);
    }
}

/* The course line map's GX drawing (ifCourseLineMapDrawPlane, ifCourseLineMapGX). The grey GXColor both read is a file-scope
 * const defined first (the compiler does not pool identical aggregate initialisers). */
typedef f32 Mtx[3][4];
/* the pointer-macro form, not GXVert.h's absolute declaration: this file needs the macro */
#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

#define ZERO 0.0f
#define ONE 1.0f
#define SIZE 22.0f

static inline void setMapChanColor(void) {

    GXColor c = {0x80, 0x80, 0x80, 0x80};
    if (gmGetPlyViewNum() == 3) {
        c.r = 0xC0;
        c.g = 0xC0;
        c.b = 0xC0;
        c.a = 0xC0;
    }
    GXSetChanMatColor(4, c);
    GXSetChanAmbColor(4, c);
}

void ifCourseLineMapDrawPlane(HSD_GObj* gobj, s32 mode, GXColor* col) {
    Mtx m;
    f32 y;
    u8 z_update;

    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxDesc(10, 1);
    GXSetVtxAttrFmt(0, 10, 0, 4, 0);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXLoadPosMtxImm(m, 0);
    PSMTXInvXpose(m, m);
    GXLoadNrmMtxImm(m, 0);
    GXSetCurrentMtx(0);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetBlendMode(mode == 2, 4, 5, 5);
    GXSetAlphaCompare(4, 0, 0, 4, 0);
    if (mode != 2) {
        z_update = 1;
    } else {
        z_update = 0;
    }
    GXSetZMode(0, 3, z_update);
    GXSetZCompLoc(0);
    GXSetNumTexGens(0);
    GXSetTevClampMode(0, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xff, 0xff, 4);
    GXSetTevOp(0, 4);
    setMapChanColor();
    GXSetChanCtrl(4, 1, 0, 0, HSD_LObjGetLightMaskDiffuse(), 2, 2);
    GXSetNumChans(1);
    GXSetCullMode(2);
    GXSetChanMatColor(4, *col);
    {
    f32 zero = ZERO;
    f32 size = SIZE;
    f32 one = ONE;
    f32 n;
    y = -zero;
    GXBegin(0x80, 0, 4);
    n = -size; n -= zero;
    GXPosition3f32(n, y, n);
    GXNormal3f32(zero, one, zero);
    GXPosition3f32(size, y, n);
    GXNormal3f32(zero, one, zero);
    GXPosition3f32(size, y, size);
    GXNormal3f32(zero, one, zero);
    GXPosition3f32(n, y, size);
    GXNormal3f32(zero, one, zero);
    }
}

/* local forms: the colour setters are called with a pointer to a named copy (dolphin/gx.h passes GXColor by value,
 * which allocates the copies in a different stack order) */

static inline void drawStrip(Vec3* v, s32 n)
{
    int j;
    GXBegin(0xB0, 0, n);
    for (j = 0; j < n; j++) {
        GXPosition3f32(v[j].x, v[j].y, v[j].z);
    }
}
static inline void drawLines(IfData* data, GrGlobal* g, GXColor* line)
{
    GrSplineData* set;
    s32 i;
    Vec3* v;
    s32 n;

    set = g->data->spline_data->connect_spl->spline;
    GXSetChanMatColor(4, *line);
    GXSetPointSize(0x30, 0);
    GXSetLineWidth(0xC, 0);
    if (gmGetPlyViewNum() <= 2) { n = 0x80; } else { n = 0x40; }
    for (i = 0; i < set->num; i++) {
        v = data->u.courseline.lines[i];
        drawStrip(v, n);
    }
}
/* The course line map (ifCreateCourseLineMap's GX callback): one line strip per course spline
 * (skipped in stadium groups 4, 5, 7), then ifCourseLineMapDrawPlane. */
void ifCourseLineMapGX(HSD_GObj* gobj, u32 pass)
{
    Mtx view;

    IfData* data;
    s32 ok;
    GrGlobal* g;
    s8 m;

    g = grGlobalP;
    data = gobj->user_data;
    ok = 1;
    if (gmIsInStadium() == 1) {
        m = gmGetCurrentStadiumGroup();
        switch (m) {
        case 4:
        case 5:
        case 7:
            ok = 0;
            break;
        }
    }
    if (data->shown && ok) {
        GXColor line = {0x00, 0x00, 0xEB, 0xEB};
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), view);
        GXLoadPosMtxImm(view, 0);
        GXSetCurrentMtx(0);
        GXSetColorUpdate(1);
        GXSetAlphaUpdate(0);
        GXSetBlendMode(0, 4, 5, 5);
        GXSetAlphaCompare(4, 0, 0, 4, 0);
        GXSetZMode(0, 3, 1);
        GXSetZCompLoc(0);
        GXSetNumTexGens(0);
        GXSetTevClampMode(0, 0);
        GXSetNumTevStages(1);
        GXSetTevOrder(0, 0xFF, 0xFF, 4);
        GXSetTevOp(0, 4);
        setMapChanColor();
        GXSetChanCtrl(4, 1, 0, 0, HSD_LObjGetLightMaskDiffuse(), 2, 2);
        GXSetNumChans(1);
        GXSetCullMode(2);
        drawLines(data, g, &line);
    }
    if (data->shown) {
        GXColor out = {0xC8, 0xC8, 0xC8, 0x80};
        ifCourseLineMapDrawPlane(gobj, 2, &out);
    }
    HSD_StateInvalidate(-1);
    HSD_StateInitTev();
    HSD_ClearVtxDesc();
}

void fn_ifCourseLineMapNoopProc(HSD_GObj* gobj) {
    ifGetWork();
}

/* Builds the course line map's point strips (ifCreateCourseLineMap): every course spline sampled at
 * 0x80 points (0x40 with three or more players), scaled to the minimap and moved by the player adjust. */
void ifCourseLineMapBuildLines(IfData* d) {
    s32 n;
    Vec3* v;
    GrSplineData* paths;
    s32 i;
    f32 scale;
    s32 j;
    Vec3 adj;

    paths = grGlobalP->data->spline_data->connect_spl->spline;

    scale = d->u.courseline.scale * grGetStageMinimapScale();
    if (gmGetPlyViewNum() <= 2) {
        n = 0x80;
    } else {
        n = 0x40;
    }
    for (i = 0; i < paths->num; i++) {
        v = HSD_ObjAlloc(&ifCourseLineMap_alloc_data);
        d->u.courseline.lines[i] = v;
        for (j = 0; j < n; j++) {
            splArcLengthPoint(&v[j], paths->data[i], (f32)j / (f32)(n - 1));
            v[j].x *= scale;
            v[j].y *= scale;
            v[j].z *= scale;
            grGetStageMinimapOffset(&adj);
            v[j].x += adj.x;
            v[j].y += adj.y;
            v[j].z += adj.z;
        }
    }
    for (; i < 50; i++) {
        d->u.courseline.lines[i] = NULL;
    }
}
