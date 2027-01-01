#include "game/kar_vec.h"
#include "game/a2d_stardust.h"
#include "types.h"
#include "game/sfxid.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_kurakko.h"
#include "game/a2d_base.h"
#include "sysdolphin/baselib/cobj.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"
#include "dolphin/gx/GXVert.h"
#include "game/fl_cobj.h"
#include "game/fl_texture.h"
#include "game/heap.h"
#include "msl/trig_inline.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/objcollect.h"
#include "game/a2d_mgrobjlist.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/os/OSError.h"
/* The inline sine clones are in a2d_gamecamera.cpp's one-expression spelling, which pools pi/4 after the polynomial terms. */

#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

extern "C" {
extern FL_CObj* FL_CObj_current; /* the current camera (FL_CObj slot +0x0C sets it) */
}

static inline Vec operator-(Vec a, const Vec& b)
{
    PSVECSubtract((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

static inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

static inline Vec operator*(Vec a, f32 s)
{
    PSVECScale((Vec3*)&a, (Vec3*)&a, s);
    return a;
}

static inline Vec Cross(Vec a, const Vec& b)
{
    PSVECCrossProduct((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

static inline Vec GetEye(FL_CObj* c)
{
    Vec v;
    HSD_CObjGetEyePosition(c->cobj, (Vec3*)&v);
    return v;
}

static inline Vec GetInterest(FL_CObj* c)
{
    Vec v;
    HSD_CObjGetInterest(c->cobj, (Vec3*)&v);
    return v;
}

static inline Vec GetUp(FL_CObj* c)
{
    Vec v;
    HSD_CObjGetUpVector(c->cobj, (Vec3*)&v);
    return v;
}

static inline void Vtx(const Vec& v, f32 s, f32 t)
{
    GXWGFifo.f32 = v.x;
    GXWGFifo.f32 = v.y;
    GXWGFifo.f32 = v.z;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = t;
}

void Stardust::Texture::draw(const Vec& pos, f32 a, f32 b) const
{
    FL_CObj* cam = FL_CObj_current;
    Vec dir = GetInterest(cam) - GetEye(cam);
    Vec right = Cross(dir, GetUp(cam));
    PSVECNormalize((Vec3*)&right, (Vec3*)&right);
    Vec up2 = Cross(dir, right);
    PSVECNormalize((Vec3*)&up2, (Vec3*)&up2);
    Vec p1 = (right * Stardust_cos(a) - up2 * Stardust_sin(a)) * 0.8f * b;
    Vec p2 = (right * Stardust_sin(a) + up2 * Stardust_cos(a)) * 0.8f * b;

    load();

    GXSetZMode(1, 7, 0);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXBegin(0x80, 0, 4);
    f32 zero = 0.0f;
    f32 one = 1.0f;
    Vtx((pos - p1) - p2, zero, zero);
    Vtx((pos + p1) - p2, one, zero);
    Vtx((pos + p1) + p2, one, one);
    Vtx((pos - p1) + p2, zero, one);
}

f32 Stardust_cos(f32 x)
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

f32 Stardust_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

inline void operator+=(Vec& a, const Vec& b) { PSVECAdd(&a, &b, &a); }
inline void scale(Vec& a, f32 s) { PSVECScale(&a, &a, s); }

typedef Stardust::F4 F4;
#define mkF(x) F4(x)
inline bool ltF(const F4& a, F4 b) { return a.v < b.v; }
inline F4 subF(F4 a, F4 b) { return F4(a.v - b.v); }
inline void subEq(F4& a, F4 b) { a.v -= b.v; }

static inline f32 __irf(f32 v) { return v; }
static inline f32 R1() { f32 a = UnitPow<0>(1.0f); f32 b = UnitPow<1>(1.0f); a = b * a; f32 one = 1.0f; return one * (UnitPow<0>(1.0f) * __irf(a)); }
static inline f32 R2() { f32 a = UnitPow<0>(1.0f); f32 b = UnitPow<0>(1.0f); a = b * a; f32 one = 1.0f; return one * (UnitPow<1>(0.016666668f) * __irf(a)); }
static inline f32 R3() { f32 a = UnitPow<0>(1.0f); f32 b = UnitPow<1>(1.0f); a = b * a; f32 one = 1.0f; return one * (UnitPow<-1>(0.016666668f) * __irf(a)); }

inline bool operator<(f32 a, F4 b) { return a < b.v; }
inline f32 mulR(const F4& a, F4 b) { return a.v * b.v; }
inline f32 divF(f32 a, F4 b) { return a / b.v; }
inline f32 mulF(f32 a, F4 b) { return a * b.v; }
inline Vec scl(Vec a, f32 p, f32 q) { PSVECScale(&a, &a, p / q); return a; }

inline Vec vsB(f32 s, Vec a) { PSVECScale(&a, &a, s / R3()); return a; }
/* the absorbed state: an inline taking the age by value (a by-value F4 temporary in the frame) */
inline void absorb(Stardust::Absorber* p, F4 d) { p->timer = p->activeTime; p->starAge = d.v; }
extern "C" void update__Q28Stardust8ParticleFv(Stardust::Particle* self) {
    Stardust::Absorber* p;
    if (self->dead()) {
        return;
    }
    for (p = dynamic_cast<Stardust::Absorber*>(ObjCollect<Stardust::Absorber>::head); p != 0; p = p->nextT()) {
        if (p->owner != self->owner) {
            Vec d = (p->pos + Vec(0.0f, 1.0f, 0.0f)) - self->pos;
            F4 dist;
            f32 m = PSVECMag(&d);
            dist.v = m * R1();
            if (ltF(dist, mkF(p->radius / R1()))) {
                absorb(p, subF(self->life_max, self->life));
                f32 zero = 0.0f;
                self->life.v = zero * R2();
                return;
            }
            scale(d, 1.0f / (dist.v / R1()));
            f32 one = 1.0f;
            self->vel += vsB(mulF(divF(divF(p->suction, dist), dist), mkF(one * R2())), d);
        }
    }
    {
        F4 spd;
        f32 m = PSVECMag(&self->vel);
        spd.v = m * unitMPerFrame();
        scale(self->vel, 1.0f / (spd.v / unitMPerFrame()));
        f32 one = 1.0f;
        subEq(spd, mkF(mulF(mulF(mulR(spd, spd), self->drag), mkF(one * unitFrame()))));
        scale(self->vel, spd.v / unitMPerFrame());
        self->pos += self->vel;
        if ((self->life -= F4(one * unitFrame())) < F4(0.0f)) {
            f32 zero = 0.0f;
            self->life.v = zero * unitFrame();
        }
    }
}

static inline int flLe(f32 a, F4 b)
{
    return a <= b.v;
}

extern "C" void draw__Q28Stardust8ParticleFv(Stardust::Particle* arg)
{
    F4 z;
    z.v = 0.0f;
    if (!flLe(arg->life.v, z)) {
        f32 spanA;
        f32 spanB;
        f32 t;

        GXSetCurrentMtx(0);
        GXLoadPosMtxImm(HSD_CObjGetCurrent()->view_mtx, 0);
        spanA = arg->life_max.v / unitFrame();
        t = (arg->life.v / unitFrame()) / spanA;
        spanB = arg->life.v / unitFrame();
        {
            Stardust* h = dynamic_cast<Stardust*>(Singleton<Stardust>::instance);
            h->texture->draw(arg->pos, 0.1f * spanB, t);
        }
    }
}

inline Vec cross(Vec a, const Vec& b) { PSVECCrossProduct(&a, &b, &a); return a; }
inline void normalize(Vec& a) { PSVECNormalize(&a, &a); }

static inline f32 randRange(F4 s) { return s.v * (HSD_Randf() - 0.5f); }
static inline Stardust* game() {
    return dynamic_cast<Stardust*>(Singleton<Stardust>::instance);
}

extern "C" {
void KirbyStarSlip_Emit(KirbyStarSlip* self, const Vec* pos, const Vec* dir, const Vec* vel, s32 id) {
    if (game()->enabled) {
        f32 one = 1.0f;
        u32 period = 60 / (u32)(self->starRate / (one * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f) * UnitPow<-1>(1.0f))));
        if (++self->frame % period == 0) {
            Vec side = cross(Vec(0.0f, 1.0f, 0.0f), *dir);
            normalize(side);
            f32 r = randRange(self->spread);
            Vec off = *dir * Stardust_cos(r / unitScalar()) + side * Stardust_sin(r / unitScalar());
            if (0x80 - game()->particles.size()) {
                f32 sp = self->shootSpeed;
                Stardust::Particle e(self->owner, id, *pos + Vec(0.0f, 1.0f, 0.0f),
                        scl(-off, sp, unitMPerFrame()) + *vel,
                        self->life, self->airDrag);
                game()->particles.push_back(e);
                SoundPlayer_PlayOnChannel(soundPlayer, SFX_a2d_runstar, id, 0, 1);
            } else {
                OSReport("パーティクルがオーバーしました.\n");
            }
        }
    }
}
}
