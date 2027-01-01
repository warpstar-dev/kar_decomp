#include "types.h"
#include "msl/ansi_files.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "game/heap.h"
#include "dolphin/mtxtypes.h"
#include "game/kar_vec.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include "dolphin/gx/GXVert.h"
#include "game/a2d_color.h"
#include "game/collbox.h"
#include "game/a2d_linearcurve.h"
#include "game/a2d_widgetcourse.h"
#include "game/a2d_sector.h"
#include "game/a2d_base.h"
inline WinStdBase* AsWinStdBase(Window* w) { return dynamic_cast<WinStdBase*>(w); }
extern "C" {
extern f32 WidgetCourse_minZoom;
f32 WidgetCourse_minZoom = 1.0f;
}
inline Route* GetRoute() { return getInstance<Route>(); }
static inline void coursePos(WidgetCourse* w, f32 posX, f32 posZ)
{
    w->posX = posX;
    w->posZ = posZ;
}

static inline const f32& fmax_(const f32& a, const f32& b)
{
    if (a < b) {
        return b;
    }
    return a;
}

static inline f32 fabsf_(f32 x)
{
    f64 d = __fabs(x);
    return d;
}

void WidgetCourse::Update(Window* window, s32, s32)
{
    f32 x;
    f32 py;
    WinStdBase* o;
    f32 z1;
    f32 z2;

    f32 px;
    f32 y;

    if (window->nextT() != 0) {
        return;
    }
    o = dynamic_cast<WinStdBase*>(window);
    x = o->GetStickX();
    y = o->GetStickY();
    if (fabsf_(x * x + y * y) < 0.05f) {
        x = y = 0.0f;
    }
    this->posX += (0.5f * x) / this->zoom;
    this->posZ -= (0.5f * y) / this->zoom;
    ResultRoute m(Vec(this->posX, 0.0f, this->posZ));
    x = m.offset;
    py = m.route_dist;
    px = o->GetSubStickX();
    y = o->GetSubStickY();
    if (fabsf_(px * px + y * y) < 0.05f) {
        px = y = 0.0f;
    }
    if (0.0f != px || 0.0f != y) {
        f32 s = this->zoom;
        x += (0.5f * px) / s;
        py += (0.5f * y) / s;
        ResultRoute t(x, py);
        coursePos(this, t.pos.x, t.pos.z);
    }
    z1 = o->GetAnalogL();
    z2 = o->GetAnalogR();
    if (z1 > 0.05f) {
        this->zoom /= 1.02f;
    }
    if (z2 > 0.05f) {
        this->zoom *= 1.02f;
    }
    this->zoom = fmax_(this->zoom, WidgetCourse_minZoom);
}
void WidgetCourse::Draw(WindowMgr* mgr) const
{
    char buf[0x78];
    ResultRoute info(Vec(this->posX, 0.0f, this->posZ));
    f32 x = info.offset;
    f32 y = info.route_dist;
    WinFontLayout text;
    WinFontHandle col;
    col.scale = 0.75f;
    text.setPos(0, this->h - 0x24);
    sprintf(buf, "セクタ番号=%3d\n座標=(%5.1f,%5.1f) 経路=(%4.1f,%5.1f)", info.idx, this->posX, this->posZ, x, y);
    FontLayout_Print(&text, &col, buf);
}
WidgetCourse::Map::Map(f32* a, f32* b, f32* c) : posX(a), posZ(b), zoom(c), beam("beam")
{
    u32 i;
    for (i = 0; i < GetRoute()->sectors.size; i++) {
        Vec3 v0;
        Vec3 v1;
        Sector* s;
        v0.x = v0.y = v0.z = 0.0f;
        v1.x = v1.y = v1.z = 0.0f;
        s = GetRoute()->sectors.data[i];
        v0.x = s->var_edge1.x;
        v0.y = s->var_edge1.y;
        v0.z = s->var_edge1.z;
        v1.x = s->var_edge0.x;
        v1.y = s->var_edge0.y;
        v1.z = s->var_edge0.z;
        Box_AddPoint(Box_AddPoint(&this->box, &v0), &v1);
    }
    Box_Expand(&this->box, 3.0f);
    this->xMin = this->box.min.x;
    this->xMax = this->box.max.x;
    this->yMin = this->box.min.z;
    this->yMax = this->box.max.z;
    this->w = 0x168;
    this->dirty = 1;
    this->h = 0x10e;
    this->dirty = 1;
    tex.set("graph");
}
void WidgetCourse::Map::Update(Window*, s32, s32)
{
    this->xMin = *this->posX + (this->box.min.x - *this->posX) / *this->zoom;
    this->yMin = -(*this->posZ + (this->box.max.z - *this->posZ) / *this->zoom);
    this->xMax = *this->posX + (this->box.max.x - *this->posX) / *this->zoom;
    this->yMax = -(*this->posZ + (this->box.min.z - *this->posZ) / *this->zoom);
}
/* the only function of this file that auto-inlining would take: it stays a call at all 14 places */
#pragma push
#pragma auto_inline off
extern "C" void SendVertexPos(const Vec3& v)
{
    volatile f32* w = (volatile f32*)0xCC008000;
    *w = v.x;
    *w = v.y;
    *w = v.z;
}
#pragma pop
static inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd(&a, &b, &a);
    return a;
}

static inline Vec operator*(Vec a, f32 s)
{
    PSVECScale(&a, &a, s);
    return a;
}

/* call-through view of WidgetCourse::Map */
typedef WidgetCourse::Map RouteMap;
static inline Vec screenPoint(const RouteMap* m, f32 x, f32 z) { return Vec(m->screenX(x), m->screenY(-z), 0.0f); }

/* xx stays a variable (the v.z store sits between its def and use): it is coloured after the y temp. */
static inline void sendSectorPoint(f32 x, f32 z, f32 minx, f32 minz, const RouteMap* m) { Vec3 v; f32 xx; v.y = m->h - (-z - minz) * m->getH() / (m->yMax - minz); xx = (x - minx) * m->getW() / (m->xMax - minx); v.z = 0.0f; v.x = xx; SendVertexPos(v); }
static inline void sendPoint(const RouteMap* s, f32 x, f32 z) { SendVertexPos(screenPoint(s, x, z)); }
static inline void sendTip(const RouteMap* s, const Vec& dir) { Vec d(dir); PSVECScale(&d, &d, 5.0f); Vec r = d; Vec a(*s->posX, 0.0f, *s->posZ); PSVECAdd(&a, &r, &a); sendPoint(s, a.x, a.z); }

static inline Sector* sectorAt(u32 i) { return GetRoute()->sectors.data[i]; }
static inline Sector* lastSector() { u32 n = GetRoute()->sectors.size; return GetRoute()->sectors.data[--n]; }

void WidgetCourse::Map::Draw(WindowMgr* mgr) const
{
    u32 i;
    SetupGX();
    DrawXGrid(RGBA(0, 0, 0, 0x10), 1);
    DrawYGrid(RGBA(0, 0, 0, 0x10), 1);
    DrawXGrid(RGBA(0, 0, 0, 0x40), 5);
    DrawYGrid(RGBA(0, 0, 0, 0x40), 5);
    DrawXGrid(RGBA(0, 0, 0, 0x80), 10);
    DrawYGrid(RGBA(0, 0, 0, 0x80), 10);
    ResultRoute rr(Vec(*posX, 0.0f, *posZ));
    {
        f32 az, ax, bz, bx, cz, cx, dz, dx;
        Sector* p = sectorAt(rr.idx);
        ax = p->var_edge1.x; az = p->var_edge1.z; bx = p->var_edge0.x; bz = p->var_edge0.z;
        Sector* q = sectorAt((rr.idx + 1) % GetRoute()->sectors.size);
        cx = q->var_edge1.x; cz = q->var_edge1.z; dx = q->var_edge0.x; dz = q->var_edge0.z;
        GXSetTevColor(1, RGBA(0, 0, 0xFF, 0x40));
        GXBegin(0x80, 0, 4);
        SendVertexPos(screenPoint(this, ax, az));
        SendVertexPos(screenPoint(this, bx, bz));
        SendVertexPos(screenPoint(this, dx, dz));
        SendVertexPos(screenPoint(this, cx, cz));
    }
    GXSetTevColor(1, RGBA(0, 0xFF, 0, 0x40));
    {
        Sector* p = lastSector();
        f32 az, ax, bz, bx, cz, cx, dz, dx, minz, minx;
        ax = p->var_edge1.x; az = p->var_edge1.z; bx = p->var_edge0.x; bz = p->var_edge0.z;
        minz = yMin; minx = xMin;
        for (i = 0; i < GetRoute()->sectors.size; i++) {
            Sector* q = GetRoute()->sectors.data[i];
            cx = q->var_edge1.x; cz = q->var_edge1.z; dx = q->var_edge0.x; dz = q->var_edge0.z;
            GXBegin(0x80, 0, 4);
            sendSectorPoint(ax, az, minx, minz, this);
            sendSectorPoint(bx, bz, minx, minz, this);
            sendSectorPoint(dx, dz, minx, minz, this);
            sendSectorPoint(cx, cz, minx, minz, this);
            ax = cx; az = cz; bx = dx; bz = dz;
        }
    }
    GXSetTevColor(1, RGBA(0, 0, 0, 0xFF));
    GXSetLineWidth(0xC, 0);
    {
        Sector* p = lastSector();
        f32 az, ax, minz, minx, cz, cx, dz, dx, bz, bx;
        ax = p->var_edge1.x; az = p->var_edge1.z; bx = p->var_edge0.x; bz = p->var_edge0.z;
        minz = yMin; minx = xMin;
        for (i = 0; i < GetRoute()->sectors.size; i++) {
            Sector* q = GetRoute()->sectors.data[i];
            cx = q->var_edge1.x; cz = q->var_edge1.z; dx = q->var_edge0.x; dz = q->var_edge0.z;
            GXBegin(0xB0, 0, 4);
            sendSectorPoint(ax, az, minx, minz, this);
            sendSectorPoint(cx, cz, minx, minz, this);
            sendSectorPoint(dx, dz, minx, minz, this);
            sendSectorPoint(bx, bz, minx, minz, this);
            ax = cx; az = cz; bx = dx; bz = dz;
        }
    }
    GXSetTevColor(1, RGBA(0xFF, 0, 0, 0xFF));
    GXSetLineWidth(0x10, 0);
    GXBegin(0xA8, 0, 2);
    sendPoint(this, *posX, *posZ);
    {
        sendTip(this, rr.dir);
    }
    {
        f32 y = screenY(-*posZ);
        f32 x = screenX(*posX);
        beam.Draw((s32)x - 2, (s32)y - 2, (int)x + 2, (int)y + 2);
    }
}
