#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/kar_vec.h"
#include "game/a2d_shadow.h"
#include "dolphin/gx/GXVert.h"
#include "game/a2d_base.h"
#include "game/heap.h"

#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

/* the course, for the ground ray (SimpleShadowMgr_Shadow_Update) */
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }

inline Vec operator+(Vec a, const Vec& b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec operator-(Vec a, const Vec& b) { PSVECSubtract(&a, &b, &a); return a; }
inline Vec cross(Vec a, const Vec& b) { PSVECCrossProduct(&a, &b, &a); return a; }
static inline void vtx(const Vec& p, f32 s, f32 t) {
    GXWGFifo.f32 = p.x;
    GXWGFifo.f32 = p.y;
    GXWGFifo.f32 = p.z;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = t;
}

void SimpleShadowMgr::Texture::draw(const Vec& pos, const Vec& normal, f32 size) const {
    Vec a, b;
    if (0.0f != normal.x || 0.0f != normal.z) {
        a = cross(normal, Vec(0.0f, 1.0f, 0.0f));
        b = cross(a, normal);
        PSVECNormalize(&a, &a);
        PSVECNormalize(&b, &b);
    } else {
        a = Vec(1.0f, 0.0f, 0.0f);
        b = Vec(0.0f, 0.0f, 1.0f);
    }
    size = 0.5f * size;
    PSVECScale(&a, &a, size);
    PSVECScale(&b, &b, size);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(HSD_CObjGetCurrent()->view_mtx, 0);
    load();
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXBegin(0x80, 0, 4);
    {
        f32 zero = 0.0f, one = 1.0f;
        vtx(pos - a - b, zero, zero);
        vtx(pos + a - b, one, zero);
        vtx(pos + a + b, one, one);
        vtx(pos - a + b, zero, one);
    }
}

void SimpleShadowMgr::Update()
{
    SimpleShadowMgr::Shadow* o;
    for (o = dynamic_cast<SimpleShadowMgr::Shadow*>(ObjCollect<SimpleShadowMgr::Shadow>::head); o != NULL; o = o->nextT()) {
        SimpleShadowMgr_Shadow_Update(o);
    }
}

extern "C" void SimpleShadowMgr_Draw(SimpleShadowMgr* self)
{
    SimpleShadowMgr::Shadow* p;
    GXSetZMode(1, 1, 0);
    for (p = dynamic_cast<SimpleShadowMgr::Shadow*>(ObjCollect<SimpleShadowMgr::Shadow>::head); p != NULL; p = p->nextT()) {
        SimpleShadowMgr_Shadow_Draw(p);
    }
    HSD_StateInvalidate(-1);
}

#include "game/pobjdesc.h"
extern "C" {
void SimpleShadowMgr_Shadow_Update(SimpleShadowMgr::Shadow* self)
{
    self->normal = Vec(0.0f, 1.0f, 0.0f);
    CollKeyGround f;
    CollHit h(GetCourse()->coll.get(),
                self->pos + Vec(0.0f, 1.0f, 0.0f),
                self->pos + Vec(0.0f, -1000.0f, 0.0f),
                &f, 0.0f);
    self->onGround = h.hit != 0;
    if (h.hit) {
        f32 zero = 0.0f;
        self->pos = h.pos + Vec(0.0f, self->lift + zero, 0.0f);
        self->normal = h.nrm;
    }
    self->placed = 1;
}
}

inline SimpleShadowMgr* GetSimpleShadowMgr() { return dynamic_cast<SimpleShadowMgr*>(Singleton<SimpleShadowMgr>::instance); }

/* the shadow's quad on the ground below, while it is visible and the ground ray hit */
extern "C" {
void SimpleShadowMgr_Shadow_Draw(SimpleShadowMgr::Shadow* s)
{
    if (s->visible && s->placed && s->onGround) {
        GetSimpleShadowMgr()->texture.get()->draw(s->pos, s->normal, s->scale);
    }
}
}
