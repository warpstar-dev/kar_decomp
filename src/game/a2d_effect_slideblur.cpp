#include "types.h"
#include "game/objcollect.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "dolphin/gx/GXStruct.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/state.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/fl_jobj.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_effect.h"
#include "game/a2d_kirby.h"
#include "game/a2d_blur.h"
#include "game/a2d_effectlists.h"
#include "dolphin/mtx.h"

/* The slide blur: __ct__9SlideBlurFUcUl .. EffectSlideBlurMgr_RenderObject. The joint asserts of its setup name
 * "a2d_effect_slideblur.cpp". */

/* Speed -> blur strength (0..1). A plain static function: compiled here (its constants 0.02, 0.1, 1, 0 open the
 * .sdata2 pool), auto-inlined into EffectSlideBlurMgr_UpdateObject, the out-of-line copy dead-stripped. */
static f32 blurStrength(f32 len)
{
    f32 x = (len - 0.02f) / 0.099999994f;
    if (x > 1.0f) {
        x = 1.0f;
    } else if (x < 0.0f) {
        x = 0.0f;
    }
    return x;
}

SlideBlur::SlideBlur(u8 blend, u32 num) : head(0), count(0), target(0)
{
    this->blend = blend;
    if (blend != 0) {
        baseColor.c[0] = 0x64;
        baseColor.c[1] = 0x64;
        baseColor.c[2] = 0x64;
        baseColor.c[3] = 0xFF;
        tailColor.c[0] = 0;
        tailColor.c[1] = 0;
        tailColor.c[2] = 0;
        tailColor.c[3] = 0;
    } else {
        baseColor.c[0] = 0xA0;
        baseColor.c[1] = 0xA0;
        baseColor.c[2] = 0xA0;
        baseColor.c[3] = 0xFF;
        tailColor.c[0] = 0xFF;
        tailColor.c[1] = 0xFF;
        tailColor.c[2] = 0xFF;
        tailColor.c[3] = 0;
    }
    if (num != 0) {
        this->num = num;
    } else {
        if (blend != 0) {
            this->num = 0x26;
        }
        this->num = 0x2A;
    }
    edges.resize(this->num);
    fade = 0.0f;
    count = 0;
    head = 0;
    visible = 1;
    var_manualCur = 0;
    shift.x = 0.0f;
    cur.b.x = 0.0f;
    cur.a.x = 0.0f;
    shift.y = 0.0f;
    cur.b.y = 0.0f;
    cur.a.y = 0.0f;
    shift.z = 0.0f;
    cur.b.z = 0.0f;
    cur.a.z = 0.0f;
}

/* the position of a joint whose matrix is up to date */
static inline void worldPos(HSD_JObj* jobj, Vec3& out)
{
    out.x = jobj->mtx[0][3];
    out.y = jobj->mtx[1][3];
    out.z = jobj->mtx[2][3];
}

static inline void VecSubSelf(Vec* a, Vec* b)
{
    PSVECSubtract(a, b, a);
}

#define ASSERT2(line, cond, file, str) ((cond) ? ((void)0) : __assert(file, line, str))

/* Plain static: compiled here, so the jobj.h assert strings open the .sdata run ahead of the OBI_* names. */
static HSD_JObj* Jobj_EnsureMatrix(HSD_JObj* jobj)
{
    ASSERT2(0x47C, jobj != 0, "jobj.h", "jobj");
    if (jobj != 0) {
        u8 dirty;
        ASSERT2(0x25D, jobj != 0, "jobj.h", "jobj");
        dirty = 0;
        if (!(jobj->flags & 0x800000) && (jobj->flags & 0x40)) {
            dirty = 1;
        }
        if (dirty) {
            HSD_JObjSetupMatrixSub(jobj);
        }
    }
    return jobj;
}

SlideBlur::SlideBlur(KirbyHandle* target, u8 blend, u32 num) : head(0), count(0), target(target)
{
    this->blend = blend;
    HSD_JObj* j;

    if (blend != 0) {
        baseColor.c[0] = 0x64;
        baseColor.c[1] = 0x64;
        baseColor.c[2] = 0x64;
        baseColor.c[3] = 0xFF;
        tailColor.c[0] = 0;
        tailColor.c[1] = 0;
        tailColor.c[2] = 0;
        tailColor.c[3] = 0;
    } else {
        baseColor.c[0] = 0xA0;
        baseColor.c[1] = 0xA0;
        baseColor.c[2] = 0xA0;
        baseColor.c[3] = 0xFF;
        tailColor.c[0] = 0xFF;
        tailColor.c[1] = 0xFF;
        tailColor.c[2] = 0xFF;
        tailColor.c[3] = 0;
    }
    if (num != 0) {
        this->num = num;
    } else {
        if (blend != 0) {
            this->num = 0x26;
        }
        this->num = 0x2A;
    }
    edges.resize(this->num);
    fade = 0.0f;
    jobjTbl_[EffectSlideBlurPoint_Front] = FL_JObj_FindJoint(target->GetModel(), "OBI_F*");
    ASSERT2(0x64, jobjTbl_[EffectSlideBlurPoint_Front] != 0, "a2d_effect_slideblur.cpp", "jobjTbl_[EffectSlideBlurPoint_Front]");
    jobjTbl_[EffectSlideBlurPoint_Rear] = FL_JObj_FindJoint(target->GetModel(), "OBI_B*");
    ASSERT2(0x66, jobjTbl_[EffectSlideBlurPoint_Rear] != 0, "a2d_effect_slideblur.cpp", "jobjTbl_[EffectSlideBlurPoint_Rear]");
    jobjTbl_[EffectSlideBlurPoint_Left] = FL_JObj_FindJoint(target->GetModel(), "OBI_L*");
    ASSERT2(0x68, jobjTbl_[EffectSlideBlurPoint_Left] != 0, "a2d_effect_slideblur.cpp", "jobjTbl_[EffectSlideBlurPoint_Left]");
    jobjTbl_[EffectSlideBlurPoint_Right] = FL_JObj_FindJoint(target->GetModel(), "OBI_R*");
    ASSERT2(0x6A, jobjTbl_[EffectSlideBlurPoint_Right] != 0, "a2d_effect_slideblur.cpp", "jobjTbl_[EffectSlideBlurPoint_Right]");

    Vec v;
    worldPos(Jobj_EnsureMatrix(FL_JObj_FindJoint(target->GetModel(), 0)), v);

    worldPos(Jobj_EnsureMatrix(FL_JObj_FindJoint(target->GetModel(), "OBI_F*")), jointPos[EffectSlideBlurPoint_Front]);

    worldPos(Jobj_EnsureMatrix(FL_JObj_FindJoint(target->GetModel(), "OBI_B*")), jointPos[EffectSlideBlurPoint_Rear]);

    worldPos(Jobj_EnsureMatrix(FL_JObj_FindJoint(target->GetModel(), "OBI_L*")), jointPos[EffectSlideBlurPoint_Left]);

    worldPos(Jobj_EnsureMatrix(FL_JObj_FindJoint(target->GetModel(), "OBI_R*")), jointPos[EffectSlideBlurPoint_Right]);

    { Vec* p = &jointPos[EffectSlideBlurPoint_Front]; PSVECSubtract(p, &v, p); }
    VecSubSelf(&jointPos[EffectSlideBlurPoint_Rear], &v);
    VecSubSelf(&jointPos[EffectSlideBlurPoint_Left], &v);
    VecSubSelf(&jointPos[EffectSlideBlurPoint_Right], &v);

    count = 0;
    head = 0;
    visible = 1;
    var_manualCur = 0;
    shift.x = 0.0f;
    cur.b.x = 0.0f;
    cur.a.x = 0.0f;
    shift.y = 0.0f;
    cur.b.y = 0.0f;
    cur.a.y = 0.0f;
    shift.z = 0.0f;
    cur.b.z = 0.0f;
    cur.a.z = 0.0f;
}

namespace u3 {
extern "C" void EffectSlideBlurMgr_RenderAllObjects(EffectSlideBlurMgr* self)
{
    HSD_ImageDesc* tex = GameEffect_GetSlideBlurImage();
    GXTexObj texObj;
    SlideBlur* item;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXInvalidateVtxCache();
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(HSD_CObjGetCurrent()->view_mtx, 0);
    GXInitTexObj(&texObj, tex->image_ptr, tex->width, tex->height, tex->format, 0, 0, tex->mipmap);
    GXLoadTexObj(&texObj, 0);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetNumTexGens(1);
    GXSetChanCtrl(4, 0, 1, 1, 0, 0, 2);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetTevAlphaIn(0, 7, 4, 5, 7);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetZMode(1, 1, 0);
    item = dynamic_cast<SlideBlur*>(ObjCollect<SlideBlur>::head);
    while (item != NULL) {
        EffectSlideBlurMgr_RenderObject(item);
        item = item->nextT();
    }
    HSD_StateInvalidate(-1);
}
}

namespace u2 {
extern "C" void EffectSlideBlurMgr_UpdateAllObjects(EffectSlideBlurMgr* self)
{
    SlideBlur* o;
    o = dynamic_cast<SlideBlur*>(ObjCollect<SlideBlur>::head);
    while (o != NULL) {
        EffectSlideBlurMgr_UpdateObject(o);
        o = o->nextT();
    }
}
}

#include "msl/math_ppc.h"
/* vector helpers */

inline Vec& operator+=(Vec& a, const Vec& b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec& operator-=(Vec& a, const Vec& b) { PSVECSubtract(&a, &b, &a); return a; }

inline Vec operator+(Vec a, const Vec& b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec operator-(Vec a, const Vec& b) { PSVECSubtract(&a, &b, &a); return a; }
namespace u4 {

static inline Vec operator*(Vec v, f32 s) { PSVECScale(&v, &v, s); return v; }

static inline HSD_JObj *Jobj_FetchWorld(FL_JObj* o, const char *name) {
    return Jobj_EnsureMatrix((HSD_JObj *) FL_JObj_FindJoint(o, name));
}

extern "C" f32 EffectSlideBlurMgr_CalculateTransform(SlideBlur *self, Vec *left, Vec *right, Vec *dir) {
    Vec center;
    worldPos(Jobj_FetchWorld(self->target->GetModel(), 0), center);

    Vec fwd = self->target->GetDir();
    Vec side(0.0f, 1.0f, 0.0f);
    PSVECCrossProduct(&side, &fwd, &side);

    dir->y = 0.0f;
    f32 invMag = 1.0f / sqrtf(dir->x * dir->x + dir->z * dir->z);
    dir->x *= invMag;
    dir->z = dir->z * invMag;
    f32 dotF = PSVECDotProduct(&fwd, dir);
    f32 dotS = PSVECDotProduct(&side, dir);

    worldPos(Jobj_EnsureMatrix(self->jobjTbl_[EffectSlideBlurPoint_Front]), self->jointPos[EffectSlideBlurPoint_Front]);
    worldPos(Jobj_EnsureMatrix(self->jobjTbl_[EffectSlideBlurPoint_Rear]), self->jointPos[EffectSlideBlurPoint_Rear]);
    worldPos(Jobj_EnsureMatrix(self->jobjTbl_[EffectSlideBlurPoint_Left]), self->jointPos[EffectSlideBlurPoint_Left]);
    worldPos(Jobj_EnsureMatrix(self->jobjTbl_[EffectSlideBlurPoint_Right]), self->jointPos[EffectSlideBlurPoint_Right]);

    PSVECMag(&(self->jointPos[EffectSlideBlurPoint_Front] - self->jointPos[EffectSlideBlurPoint_Rear]));
    PSVECMag(&(self->jointPos[EffectSlideBlurPoint_Left] - self->jointPos[EffectSlideBlurPoint_Right]));
    f32 absDotF = (dotF < 0.0f) ? -dotF : dotF;
    f32 result = 1.0f - absDotF;

    PSVECSubtract(&self->jointPos[EffectSlideBlurPoint_Front], &center, &self->jointPos[EffectSlideBlurPoint_Front]);
    PSVECSubtract(&self->jointPos[EffectSlideBlurPoint_Rear], &center, &self->jointPos[EffectSlideBlurPoint_Rear]);
    PSVECSubtract(&self->jointPos[EffectSlideBlurPoint_Left], &center, &self->jointPos[EffectSlideBlurPoint_Left]);
    PSVECSubtract(&self->jointPos[EffectSlideBlurPoint_Right], &center, &self->jointPos[EffectSlideBlurPoint_Right]);

    if (dotF > 0.0f) {
        if (dotS > 0.0f) {
            *left = self->jointPos[EffectSlideBlurPoint_Left] * dotF + self->jointPos[EffectSlideBlurPoint_Rear] * dotS;
            *right = self->jointPos[EffectSlideBlurPoint_Right] * dotF + self->jointPos[EffectSlideBlurPoint_Front] * dotS;
        } else {
            *left = self->jointPos[EffectSlideBlurPoint_Left] * dotF - self->jointPos[EffectSlideBlurPoint_Front] * dotS;
            *right = self->jointPos[EffectSlideBlurPoint_Right] * dotF - self->jointPos[EffectSlideBlurPoint_Rear] * dotS;
        }
    } else if (dotS > 0.0f) {
        *left = -(self->jointPos[EffectSlideBlurPoint_Right] * dotF) + self->jointPos[EffectSlideBlurPoint_Rear] * dotS;
        *right = -(self->jointPos[EffectSlideBlurPoint_Left] * dotF) + self->jointPos[EffectSlideBlurPoint_Front] * dotS;
    } else {
        *left = -(self->jointPos[EffectSlideBlurPoint_Right] * dotF) - self->jointPos[EffectSlideBlurPoint_Front] * dotS;
        *right = -(self->jointPos[EffectSlideBlurPoint_Left] * dotF) - self->jointPos[EffectSlideBlurPoint_Rear] * dotS;
    }

    PSVECAdd(left, &self->target->GetPos(), left);
    PSVECAdd(right, &self->target->GetPos(), right);
    return result;
}
}
#undef ASSERT2

#include "dolphin/gx/GXVert.h"
namespace u5 {

extern "C" void EffectSlideBlurMgr_UpdateObject(SlideBlur *self)
{
    KirbyHandle *target;
    f32 t;
    f32 k;

    target = self->target;
    if (target != NULL) {
        Vec v = target->GetVel();
        t = 0.0f;
        if (v.x > 0.00001f || v.z > 0.00001f) {
            f32 p1x = self->cur.a.x, p1y = self->cur.a.y, p1z = self->cur.a.z;
            f32 p2x = self->cur.b.x, p2y = self->cur.b.y, p2z = self->cur.b.z;
            f32 m1;
            Vec3 c2;
            Vec3 d2;
            Vec3 c1;
            Vec3 d1;
            t = EffectSlideBlurMgr_CalculateTransform(self, &self->cur.a, &self->cur.b, &v);
            {
                d1 = Vec(p2x, p2y, p2z);
                d1 -= self->cur.b;
                c1 = d1;
                m1 = PSVECMag(&c1);
            }
            {
                d2 = Vec(p1x, p1y, p1z);
                d2 -= self->cur.a;
                c2 = d2;
                f32 m2 = PSVECMag(&c2);
                if (0.5f * (m2 + m1) > 4.0f) {
                    self->count = 0;
                }
            }
        }
        if (self->target->IsPushing()) {
            self->fade = 0.1f * t + self->fade;
            if (self->fade > 1.0f) {
                self->fade = 1.0f;
            }
        } else {
            if (self->blend != 0) {
                self->fade = self->fade - (0.06f * (1.0f - t) + 0.02f);
            } else {
                self->fade = self->fade - (0.03f * (1.0f - t) + 0.01f);
            }
            if (self->fade < 0.0f) {
                self->fade = 0.0f;
            }
        }
        k = blurStrength(PSVECMag(&self->target->GetVel()));
    } else {
        if (self->var_manualCur == 0) {
            return;
        }
        k = 1.0f;
    }

    if (self->blend != 0) {
        self->color.c[3] = 255.0f * (self->fade * k);
        self->color.c[0] = self->baseColor.c[0];
        self->color.c[1] = self->baseColor.c[1];
        self->color.c[2] = self->baseColor.c[2];
    } else {
        f32 s = self->fade * k;
        self->color.c[0] = 255.0f - s * (255.0f - self->baseColor.c[0]);
        self->color.c[1] = 255.0f - s * (255.0f - self->baseColor.c[1]);
        self->color.c[2] = 255.0f - s * (255.0f - self->baseColor.c[2]);
    }

    {
        self->edges.data[self->head].a = self->cur.a;
    }
    {
        self->edges.data[self->head].b = self->cur.b;
    }
    {
        u16 idx = self->head + 1;
        self->head = idx;
        if (idx >= self->edges.size) {
            self->head = 0;
        }
    }
    {
        u16 cnt = self->count + 1;
        self->count = cnt;
        if (cnt >= self->edges.size) {
            self->count = self->edges.size;
        }
    }
    {
        u32 i;
        for (i = 0; i < self->count; i++) {
            self->edges.data[i].a += self->shift;
            self->edges.data[i].b += self->shift;
        }
    }
}
}

namespace u5 {

#define GXFIFO (*(volatile PPCWGPipe *)0xCC008000)
static inline void GXPos3f(f32 x, f32 y, f32 z)
{
    GXFIFO.f32 = x;
    GXFIFO.f32 = y;
    GXFIFO.f32 = z;
}
static inline void GXClr4u8(u8 r, u8 g, u8 b, u8 a)
{
    GXFIFO.u8 = r;
    GXFIFO.u8 = g;
    GXFIFO.u8 = b;
    GXFIFO.u8 = a;
}
static inline void GXTex2f(f32 s, f32 t)
{
    GXFIFO.f32 = s;
    GXFIFO.f32 = t;
}

extern "C" void EffectSlideBlurMgr_RenderObject(SlideBlur *self)
{
    u32 i;
    if (self->visible != 0 && (self->target != NULL || self->var_manualCur != 0) && self->count > 1) {
        if (self->blend != 0) {
            GXSetTevColorIn(0, 10, 15, 15, 8);
            GXSetTevColorOp(0, 0, 0, 0, 1, 0);
            GXSetBlendMode(1, 4, 5, 0);
        } else {
            GXSetTevColorIn(0, 10, 15, 15, 8);
            GXSetTevColorOp(0, 1, 0, 0, 1, 0);
            GXSetBlendMode(3, 4, 5, 0);
        }
        GXBegin(0x98, 0, self->count * 2);
        for (i = 0; i < self->count; i++) {
            u32 cap = self->edges.size;
            u32 ring = (self->head + cap - i - 1) % cap;
            u32 count = self->count;
            u32 thresh;
            f32 t;
            if (self->blend != 0) {
                thresh = 0.1f * count;
            } else {
                thresh = 0.3f * count;
            }
            if (i > thresh) {
                t = (f32)(i - thresh) / (f32)(count - 1 - thresh);
            } else {
                t = 0.0f;
            }
            Color c = Color_Blend(self->color, self->tailColor, t);
            {
                Vec3 *p = &self->edges.data[ring].a;
                GXPos3f(p->x, p->y, p->z);
                GXClr4u8(c.c[0], c.c[1], c.c[2], c.c[3]);
                GXTex2f(0.0f, t);
            }
            {
                BlurEdge *p = &self->edges.data[ring];
                GXPos3f(p->b.x, p->b.y, p->b.z);
                GXClr4u8(c.c[0], c.c[1], c.c[2], c.c[3]);
                GXTex2f(1.0f, t);
            }
        }
    }
}
}
