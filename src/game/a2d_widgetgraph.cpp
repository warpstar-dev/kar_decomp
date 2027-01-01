#include "types.h"
#include "msl/stdlib.h"
#include "msl/math.h"
#include "game/heap.h"
#include "dolphin/gxcolor.h"
#include "game/a2d_vec3.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "game/a2d_color.h"
#include "game/a2d_curveedit.h"
#include "msl/trig_inline.h"
inline Widget* toWidget(FL_Tree<Widget>* n) { return dynamic_cast<Widget*>(n); }
extern "C" {

f32 WidgetHermitCurveEdit_cos(f32); f32 WidgetHermitCurveEdit_sin(f32);
}
WidgetGraph::WidgetGraph() : xMin(-1.0f), xMax(1.0f), yMin(-1.0f), yMax(1.0f) { tex.set("graph"); }
#pragma push
#pragma auto_inline off
extern "C" void WidgetGraph_SetupVtx(void)
{
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
}
#pragma pop
static inline void setc(void)
{
    RGBA c(0, 0, 0, 0xff);
    GXSetTevColor(1, c);
}

void WidgetGraph::SetupGX() const
{
    GXSetNumTexGens(0);
    GXSetTevOrder(0, 0xff, 0x100, 0xff);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetTevColorIn(0, 0xf, 0xf, 0xc, 2);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    setc();
    GXSetTevAlphaIn(0, 7, 7, 7, 1);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    WidgetGraph_SetupVtx();
}
inline f32 log10f_(f32 x) { return log10(x); }
inline f32 ceilf_(f32 x) { return ceil(x); }
inline f32 floorf_(f32 x) { return floor(x); }
inline f32 atanf_(f32 x) { return atan(x); }
inline f32 powf_(f64 x, f32 y) { return pow(x, y); }

void WidgetGraph::DrawXGrid(const GXColor& color, s32 n) const
{
    f32 e;
    f32 step;
    f32 lo;
    f32 x;
    s32 px;
    u32 i;
    u16 nv;
    Vec3 a;
    f32 t;
    Vec3 b;

    e = ceilf_(log10f_(xMax - xMin));
    step = powf_(10.0, 2.0f - log10f_((f32)n) - e);
    lo = ceilf_(xMin * step);
    nv = ((u16)(s32)(floorf_(xMax * step) - lo) + 1) * 2;
    if (nv <= 60) {
        GXSetLineWidth(6, 0);
        GXSetTevColor(1, color);
        GXBegin(0xA8, 0, nv);
        x = lo / step;
        for (i = 0; i < nv / 2; i++) {
            t = x - xMin;
            px = (s32)(1.0f + (t * (f32)(u32)(w - 1)) / (xMax - xMin));
            a.x = (f32)px;
            a.y = 0.0f;
            a.z = 0.0f;
            SendVertexPos(a);
            b.y = (f32)h;
            b.x = (f32)px;
            b.z = 0.0f;
            SendVertexPos(b);
            x += 1.0f / step;
        }
    }
}
/* the pixel row of a value (its original inline is not known) */
static inline f32 __ir2(f32 v) { return v; }

void WidgetGraph::DrawYGrid(const GXColor& color, s32 n) const
{
    f32 e;
    f32 step;
    f32 lo;
    f32 y;
    s32 py;
    u32 i;
    u16 nv;
    f32 yy;
    f32 dy;
    f32 one;
    f32 fy;
    f32 zero = 0.0f;

    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    e = ceilf_(log10f_(yMax - yMin));
    step = powf_(10.0, 2.0f - log10f_((f32)n) - e);
    lo = ceilf_(yMin * step);
    nv = ((u16)(s32)(floorf_(yMax * step) - lo) + 1) * 2;
    if (nv <= 60) {
        GXSetLineWidth(6, 0);
        GXSetTevColor(1, color);
        GXBegin(0xA8, 0, nv);
        y = lo / step;
        one = 1.0f;
        for (i = 0; i < nv / 2; i++) {
            dy = y - yMin;
            fy = one + (dy * (f32)(u32)(h - 1)) / (yMax - yMin);
            py = (s32)__ir2(fy);
            yy = (f32)(u32)(h - py + 1);
            GXPosition3f32(zero, yy, zero);
            yy = (f32)(u32)(h - py + 1);
            GXPosition3f32((f32)(u32)w, yy, zero);
            y += one / step;
        }
    }
}
void WidgetGraph::Plot(const GXColor& color, s32 width) const
{
    u32 i;

    GXSetLineWidth(width, 0);
    GXSetTevColor(1, color);
    GXBegin(0xB0, 0, 101);
    for (i = 0; i < 101; i++) {
        f32 sx = ((f32)i * getW()) / 100.0f;
        f32 x = xMin;
        x += ((f32)i * (xMax - xMin)) / 100.0f;
        f32 t = Eval(x) - yMin;
        t *= getH();
        t /= yMax - yMin;
        SendVertexPos(Vec(sx, getH() - t, 0.0f));
    }
}
void WidgetGraph::Draw(WindowMgr* mgr) const
{

    SetupGX();
    DrawXGrid(RGBA(0, 0, 0, 0x10), 1);
    DrawYGrid(RGBA(0, 0, 0, 0x10), 1);
    DrawXGrid(RGBA(0, 0, 0, 0x40), 5);
    DrawYGrid(RGBA(0, 0, 0, 0x40), 5);
    DrawXGrid(RGBA(0, 0, 0, 0x80), 0xa);
    DrawYGrid(RGBA(0, 0, 0, 0x80), 0xa);
    Plot(RGBA(0, 0, 0, 0xff), 0xc);
}
WidgetConstantCurveEdit::WidgetConstantCurveEdit(char* text, LinearCurveCP* keys, s32 n, f32 f0, f32 f1, f32 f2, f32 f3)
    : graph(keys, n, f0, f1, f2, f3), title(text)
{
    tex.set("carve");
    title.font.scale = 0.75f;
    title.SetParent(this);
    graph.SetParent(this);
    xMinNum.tex.set("carve_white");
    xMinNum.font.set(0.5f);
    xMinNum.value = f0;
    xMinNum.SetParent(this);
    xMaxNum.tex.set("carve_white");
    xMaxNum.font.set(0.5f);
    xMaxNum.value = f1;
    xMaxNum.SetParent(this);
    yMinNum.tex.set("carve_white");
    yMinNum.font.set(0.5f);
    yMinNum.value = f2;
    yMinNum.SetParent(this);
    yMaxNum.tex.set("carve_white");
    yMaxNum.font.set(0.5f);
    yMaxNum.value = f3;
    yMaxNum.SetParent(this);
}
static inline u32* umax(u32* a, u32* b) { return (*a < *b) ? b : a; }
void WidgetConstantCurveEdit::CalcSize()
{
    u32 wb;
    u32 wa;

    yMaxNum.y = title.y + title.outerH();
    graph.x = yMaxNum.x + yMaxNum.outerW();
    graph.y = title.y + title.outerH();
    yMinNum.x = graph.x - yMinNum.outerW();
    yMinNum.y = graph.y + (graph.outerH() - yMinNum.outerH());
    xMinNum.x = graph.x;
    xMinNum.y = graph.y + graph.outerH();
    xMaxNum.x = graph.x + (graph.outerW() - xMaxNum.outerW());
    xMaxNum.y = graph.y + graph.outerH();
    wa = yMinNum.outerW() + graph.outerW();
    wb = title.outerW();
    w = *umax(&wb, &wa);
    dirty = 1;
    h = xMinNum.outerH() + (title.outerH() + graph.outerH());
    dirty = 1;
}
WidgetConstantCurveEdit::Graph::Graph(LinearCurveCP* key, s32 n, f32 xMin, f32 xMax, f32 yMin, f32 yMax)
    : keys(key, n), sel(0)
{
    this->xMin = xMin;
    this->xMax = xMax;
    this->yMin = yMin;
    this->yMax = yMax;
    var_keyX.SetParent(this);
    var_keyY.SetParent(this);
    setSize(0x100, 0x80);
}
inline const f32& smaller(const f32& a, const f32& b) { return (b < a) ? b : a; }
inline const f32& larger(const f32& a, const f32& b) { return (a < b) ? b : a; }

void WidgetConstantCurveEdit::Graph::Update(Window* window, s32, s32)
{
    LinearCurveCP* p;
    f32 dx, dy;
    WinStdBase* o = dynamic_cast<WinStdBase*>(window);
    if (o->IsButtonRepeated(0xd)) {
        if (sel != 0) sel--;
    }
    if (o->IsButtonRepeated(0xe)) {
        if (sel < keys.CountKeys() - 1) sel++;
    }
    dx = (xMax - xMin) / 100.0f;
    dy = (yMax - yMin) / 100.0f;
    p = &keys.curve[sel];
    if (o->IsButtonRepeated(0xf)) {
        p->y = smaller(p->y + dy, f32(yMax));
    }
    if (o->IsButtonRepeated(0x10)) {
        p->y = larger(p->y - dy, f32(yMin));
    }
    if (o->IsButtonRepeated(0x11)) {
        if (sel == 0 || keys[sel - 1].x < p->x - dx) {
            p->x = larger(p->x - dx, f32(xMin));
        }
    }
    if (o->IsButtonRepeated(0x12)) {
        if (sel == keys.CountKeys() - 1 || p->x + dx < keys[sel + 1].x) {
            p->x = smaller(p->x + dx, f32(xMax));
        }
    }
    if (o->IsButtonTriggered(0xa) && sel < keys.CountKeys() - 1) {
        LinearCurveCP k;
        k.x = 0.5f * (p[0].x + p[1].x);
        k.y = keys.Eval(k.x);
        if (keys.InsertKey(k)) sel++;
    } else if (o->IsButtonTriggered(9) && sel != 0) {
        LinearCurveCP k;
        k.x = 0.5f * (p[0].x + p[-1].x);
        k.y = keys.Eval(k.x);
        keys.InsertKey(k);
    } else if (o->IsButtonTriggered(8)) {
        if (sel != 0 && sel < keys.CountKeys() - 1) keys.DeleteKey(sel);
    } else if (o->IsButtonTriggered(7)) {
        keys.SortKey();
    }
}
void WidgetConstantCurveEdit::Graph::Draw(WindowMgr* mgr) const
{
    u32 i;

    WidgetGraph::Draw(0);
    GXSetTevColor(1, RGBA(0xFF, 0, 0, 0xFF));
    GXSetPointSize(0x18, 0);
    GXBegin(0xB8, 0, keys.CountKeys());
    for (i = 0; i < keys.CountKeys(); i++) {
        SendVertexPos(Vec(screenX(keys[i].x), screenY(keys[i].y), 0.0f));
    }
    GXSetTevColor(1, RGBA(0xFF, 0xFF, 0, 0xFF));
    GXSetPointSize(0x20, 0);
    GXBegin(0xB8, 0, 1);
    const LinearCurveCP& p = keys.curve[sel];
    SendVertexPos(Vec(screenX(p.x), screenY(p.y), 0.0f));
}
WidgetHermitCurveEdit::WidgetHermitCurveEdit(char* text, HermitCurveCP* keys, s32 n, f32 f0, f32 f1, f32 f2, f32 f3)
    : graph(keys, n, f0, f1, f2, f3), title(text)
{
    tex.set("carve");
    title.font.scale = 0.75f;
    title.SetParent(this);
    graph.SetParent(this);
    xMinNum.tex.set("carve_white");
    xMinNum.font.set(0.5f);
    xMinNum.value = f0;
    xMinNum.SetParent(this);
    xMaxNum.tex.set("carve_white");
    xMaxNum.font.set(0.5f);
    xMaxNum.value = f1;
    xMaxNum.SetParent(this);
    yMinNum.tex.set("carve_white");
    yMinNum.font.set(0.5f);
    yMinNum.value = f2;
    yMinNum.SetParent(this);
    yMaxNum.tex.set("carve_white");
    yMaxNum.font.set(0.5f);
    yMaxNum.value = f3;
    yMaxNum.SetParent(this);
    keyX.font.set(0.75f);
    keyX.SetParent(this);
    keyY.font.set(0.75f);
    keyY.SetParent(this);
}
void WidgetHermitCurveEdit::CalcSize()
{
    u32 wb;
    u32 wa;
    s32 mid;

    yMaxNum.y = title.y + title.outerH();
    graph.x = yMaxNum.x + yMaxNum.outerW();
    graph.y = title.y + title.outerH();
    yMinNum.x = graph.x - yMinNum.outerW();
    yMinNum.y = graph.y + (graph.outerH() - yMinNum.outerH());
    xMinNum.x = graph.x;
    xMinNum.y = graph.y + graph.outerH();
    xMaxNum.x = graph.x + (graph.outerW() - xMaxNum.outerW());
    xMaxNum.y = graph.y + graph.outerH();
    wa = yMinNum.outerW() + graph.outerW();
    wb = title.outerW();
    w = *umax(&wb, &wa);
    dirty = 1;
    h = xMinNum.outerH() + (title.outerH() + graph.outerH());
    dirty = 1;
    keyX.y = graph.y + graph.outerH();
    keyY.y = graph.y + graph.outerH();
    mid = (xMinNum.x + xMaxNum.x) / 2;
    keyX.x = mid - keyX.outerW() - 8;
    keyY.x = mid + 8;
}
void WidgetHermitCurveEdit::Update(Window*, s32, s32)
{
    keyX.value = graph.keys.key[graph.keys.sel].x;
    keyY.value = graph.keys.Eval(graph.keys.key[graph.keys.sel].x);
}
WidgetHermitCurveEdit::Graph::Graph(HermitCurveCP* key, s32 n, f32 f1, f32 f2, f32 f3, f32 f4) {
    keys.key = key;
    keys.n = n;
    keys.sel = 0;
    xMin = f1;
    xMax = f2;
    yMin = f3;
    yMax = f4;
    setSize(0x100, 0x80);
}
f32 WidgetHermitCurveEdit_SlopeAngleMin = -1.48352981f;
f32 WidgetHermitCurveEdit_SlopeAngleMax = 1.48352981f;
inline const f32* minOf(const f32* a, const f32* b) { return (*b < *a) ? b : a; }
inline const f32* maxOf(const f32* a, const f32* b) { return (*a < *b) ? b : a; }

void WidgetHermitCurveEdit::Graph::Update(Window* window, s32, s32)
{
    HermitCurveCP* p;
    f32 ang;
    WinStdBase* o;
    f32 up;
    f32 top;
    f32 down;
    f32 bottom;
    f32 left;
    f32 xmin;
    f32 right;
    f32 xmax;
    f32 angDown;
    f32 angUp;
    u16 w;
    f32 y0;
    f32 y1;
    u16 h;
    f32 sn;
    f32 sx;
    f32 cs;
    f32 dx, dy;
    o = dynamic_cast<WinStdBase*>(window);
    if (o->IsButtonRepeated(0xd)) {
        if (keys.sel != 0) keys.sel--;
    }
    if (o->IsButtonRepeated(0xe)) {
        if (keys.sel < keys.GetKeyCount() - 1) keys.sel++;
    }
    dx = (xMax - xMin) / 100.0f;
    dy = (yMax - yMin) / 100.0f;
    p = &keys.key[keys.sel];
    if (o->IsButtonRepeated(0xf)) {
        top = f32(yMax); up = p->y + dy; p->y = *minOf(&up, &top);
    }
    if (o->IsButtonRepeated(0x10)) {
        bottom = f32(yMin); down = p->y - dy; p->y = *maxOf(&down, &bottom);
    }
    if (o->IsButtonRepeated(0x11)) {
        if (keys.sel == 0 || keys[keys.sel - 1].x < p->x - dx) {
            xmin = f32(xMin); left = p->x - dx; p->x = *maxOf(&left, &xmin);
        }
    }
    if (o->IsButtonRepeated(0x12)) {
        if (keys.sel == keys.GetKeyCount() - 1 || p->x + dx < keys[keys.sel + 1].x) {
            xmax = f32(xMax); right = p->x + dx; p->x = *minOf(&right, &xmax);
        }
    }
    ang = atan2(p->z * (f32)this->h / (yMax - yMin), (f32)this->w / (xMax - xMin));
    if (o->IsButtonRepeated(3)) {
        angDown = ang - 0.01f; ang = *maxOf(&angDown, &WidgetHermitCurveEdit_SlopeAngleMin);
    }
    if (o->IsButtonRepeated(2)) {
        angUp = 0.01f + ang; ang = *minOf(&angUp, &WidgetHermitCurveEdit_SlopeAngleMax);
    }
    w = this->w;
    y0 = yMin;
    y1 = yMax;
    h = this->h;
    sn = WidgetHermitCurveEdit_cos(ang);
    sx = sn * (xMax - xMin) / (f32)w;
    cs = WidgetHermitCurveEdit_sin(ang);
    p->z = cs * (y1 - y0) / (f32)h / sx;
    if (o->IsButtonTriggered(0xa) && keys.sel < keys.GetKeyCount() - 1) {
        HermitCurveCP k;
        k.x = 0.5f * (p[0].x + p[1].x);
        k.y = keys.Eval(k.x);
        k.z = keys.EvalSlope(k.x);
        if (keys.InsertKey(k)) keys.sel++;
    } else if (o->IsButtonTriggered(9) && keys.sel != 0) {
        HermitCurveCP k;
        k.x = 0.5f * (p[0].x + p[-1].x);
        k.y = keys.Eval(k.x);
        k.z = keys.EvalSlope(k.x);
        keys.InsertKey(k);
    } else if (o->IsButtonTriggered(8)) {
        if (keys.sel != 0 && keys.sel < keys.GetKeyCount() - 1) keys.DeleteKey(keys.sel);
    } else if (o->IsButtonTriggered(7)) {
        keys.SortKey();
    }
}

f32 WidgetHermitCurveEdit_cos(f32 x)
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
f32 WidgetHermitCurveEdit_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

void WidgetHermitCurveEdit::Graph::Draw(WindowMgr* mgr) const
{
    u32 i;

    WidgetGraph::Draw(0);
    GXSetTevColor(1, RGBA(0xFF, 0, 0, 0xFF));
    GXSetPointSize(0x18, 0);
    GXBegin(0xB8, 0, keys.GetKeyCount());
    for (i = 0; i < keys.GetKeyCount(); i++) {
        SendVertexPos(Vec(screenX(keys[i].x), screenY(keys[i].y), 0.0f));
    }
    GXSetTevColor(1, RGBA(0xFF, 0, 0, 0xFF));
    GXSetLineWidth(8, 0);
    GXBegin(0xA8, 0, 2);
    HermitCurveCP* k = &keys.key[keys.sel];
    f32 z = k->z;
    f32 ang = atanf_(z * h / w * (xMax - xMin) / (yMax - yMin));
    f32 cs = WidgetHermitCurveEdit_sin(ang);
    f32 sn = WidgetHermitCurveEdit_cos(ang);
    f32 ddx = 24.0f * sn;
    f32 ddy = 24.0f * cs;
    const HermitCurveCP& p = keys.key[keys.sel];
    f32 sx = screenX(p.x);
    f32 sy = screenY(p.y);
    SendVertexPos(Vec(sx - ddx, sy + ddy, 0.0f));
    SendVertexPos(Vec(sx + ddx, sy - ddy, 0.0f));
    GXSetTevColor(1, RGBA(0xFF, 0xFF, 0, 0xFF));
    GXSetPointSize(0x20, 0);
    GXBegin(0xB8, 0, 1);
    const HermitCurveCP& q = keys.key[keys.sel];
    SendVertexPos(Vec(screenX(q.x), screenY(q.y), 0.0f));
}
f32 WidgetHermitCurveEdit::Graph::Eval(f32 t) const { return keys.Eval(t); }
f32 WidgetConstantCurveEdit::Graph::Eval(f32 t) const { return keys.Eval(t); }
