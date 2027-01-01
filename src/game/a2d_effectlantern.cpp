#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_topride.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXStruct.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/tobj.h" /* no extern "C" guard of its own */
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/state.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_wipeeffect.h"
#include "msl/math.h"

inline EffectLantern* FirstEffectLantern() { return dynamic_cast<EffectLantern*>(ObjCollect<EffectLantern>::head); }
inline EffectLanternContainer* GetEffectLanternContainer() { return dynamic_cast<EffectLanternContainer*>(Singleton<EffectLanternContainer>::instance); }

EffectLantern::EffectLantern(Vec3* lanternPos)
{
    EffectLanternContainer* q;
    anim = 0;
    q = GetEffectLanternContainer();
    EffectLantern_SetModel(this, q->anim);
    pos = lanternPos;
    state = 0;
    timer = 0;
    time = 0;
    var_active = 0;
}

extern "C" {
/* take the container's model once: keep its animation set, load the joint tree from its desc and bind the anims */
void EffectLantern_SetModel(EffectLantern* s, DynamicModelDesc* anim)
{
    if (s->anim == NULL && anim != NULL) {
        s->anim = anim;
        s->jobj = HSD_JObjLoadJoint(anim->joint);
        FL_JObj_AddModelSetAnim(s->jobj, anim, 0);
    }
}
}

extern "C" {
Vec3* lbVector_EulerAnglesFromPartialONB(Vec3* result_angles, Vec3* dir, Vec3* up); /* lbvector.c; not in game/lbvector.h */
}

/* how far the lantern has faded: it takes 60 frames to come and to go */
static f32 fadeRate(EffectLantern* lantern)
{
    f32 t;
    switch (lantern->state) {
    case 1:
        t = (f32)lantern->timer / 60.0f;
        break;
    case 2:
        t = 0.0f;
        break;
    case 3:
        t = 1.0f - (f32)lantern->timer / 60.0f;
        break;
    default:
        t = 1.0f;
        break;
    }
    if (t > 1.0f) {
        t = 1.0f;
    } else if (t < 0.0f) {
        t = 0.0f;
    }
    return t;
}

/* place the lantern model at its owner, facing the camera, scaled by the fade */
void EffectLantern_UpdateModel(EffectLantern* lantern, HSD_CObj* cobj)
{
    Vec3 eye;
    Vec3 up;
    Vec3 euler;
    f32 scale;

    if (HSD_CObjGetEyeVector(cobj, &eye) && HSD_CObjGetUpVector(cobj, &up)) {
        PSVECNormalize(&up, &up);
        eye.x = -eye.x;
        eye.y = -eye.y;
        eye.z = -eye.z;
        lbVector_EulerAnglesFromPartialONB(&euler, &eye, &up);
        HSD_JObjSetRotation(lantern->jobj, (Quaternion*)&euler);
    }

    HSD_JObjSetTranslate(lantern->jobj, lantern->pos);

    scale = 1.0001f - fadeRate(lantern);
    HSD_JObjSetScaleX(lantern->jobj, scale);
    HSD_JObjSetScaleY(lantern->jobj, scale);
}

extern "C" {

void EffectLantern_Update(EffectLantern* p, HSD_CObj* cobj) {
    if (p->var_active != 0) {
        HSD_JObjAnimAll(p->jobj);
    } else {
        return;
    }
        switch (p->state) {
        case 0:
            break;
        case 1:
            if (p->timer != 0) {
                p->timer = p->timer - 1;
            } else {
                p->state = 2;
            }
            break;
        case 2:
            if (p->time >= 0 && p->time <= 0x3c) {
                p->state = 3;
                p->timer = 0x3c;
            }
            break;
        case 3:
            if (p->timer != 0) {
                p->timer = p->timer - 1;
            } else {
                p->state = 0;
            }
            break;
        }
    if (p->time > 0) {
        p->time = p->time - 1;
        if (p->time == 0) {
            p->state = 0;
            p->timer = 0;
            p->time = 0;
            p->var_active = 0;
            return;
        }
        EffectLantern_UpdateModel(p, cobj);
        return;
    }
    EffectLantern_UpdateModel(p, cobj);
}

#include "dolphin/gx/GXVert.h"

static inline void vtxColor4u8(u8 r, u8 g, u8 b, u8 a)
{
    GXWGFifo.u8 = r;
    GXWGFifo.u8 = g;
    GXWGFifo.u8 = b;
    GXWGFifo.u8 = a;
}

extern Mtx HSD_IdentityMtx;
/* the texture data (all bytes 0xFF, 32-byte aligned) the textured screen quad below hands to GXInitTexObj */
u8 var_effectLanternWhiteTex[0x80] __attribute__((aligned(32))) = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

static inline void GXTexCoord2u8(u8 s, u8 t)
{
    GXWGFifo.u8 = s;
    GXWGFifo.u8 = t;
}

/* a screen quad (x0..x1, y0..y1 at depth z) in colour c, optionally textured with var_effectLanternWhiteTex */
/* (the vertex colour is read as bytes through a u8 pointer: c.r .. c.a gives the FIFO stores other registers) */
void EffectLanternContainer_DrawQuad(GXColor c, s32 doColor, s32 doAlpha, s32 useTex, f32 y0, f32 y1, f32 x0, f32 x1, f32 z)
{
    GXTexObj texobj;

    if (doColor == 0 && doAlpha == 0 && useTex == 0) {
        return;
    }
    if (useTex != 0) {
        GXInitTexObj(&texobj, var_effectLanternWhiteTex, 4, 4, GX_TF_Z8, GX_REPEAT, GX_REPEAT, 0);
        GXLoadTexObj(&texobj, 0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
        GXSetNumTevStages(1);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetTevOp(0, 4);
        GXSetZTexture(2, 0x11, 0);
    } else {
        GXSetNumTexGens(0);
        GXSetNumTevStages(1);
        GXSetTevOrder(0, 0xFF, 0xFF, 4);
        GXSetTevOp(0, 4);
    }
    GXSetCullMode(0);
    GXSetAlphaCompare(7, 0, 1, 7, 0);
    GXSetZCompLoc(1);
    GXSetZMode(1, 7, useTex != 0);
    GXSetBlendMode(2, 1, 0, 3);
    GXSetColorUpdate(doColor != 0);
    GXSetAlphaUpdate(doAlpha != 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 1, 0, 0, 2);
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);
    GXLoadPosMtxImm(HSD_IdentityMtx, 0);
    GXSetCurrentMtx(0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXBegin(0x80, 0, 4);
    GXPosition3f32(x0, y0, z);
    vtxColor4u8(((const u8*)&c)[0], ((const u8*)&c)[1], ((const u8*)&c)[2], ((const u8*)&c)[3]);
    GXTexCoord2u8(0, 0);
    GXPosition3f32(x1, y0, z);
    vtxColor4u8(((const u8*)&c)[0], ((const u8*)&c)[1], ((const u8*)&c)[2], ((const u8*)&c)[3]);
    GXTexCoord2u8(1, 0);
    GXPosition3f32(x1, y1, z);
    vtxColor4u8(((const u8*)&c)[0], ((const u8*)&c)[1], ((const u8*)&c)[2], ((const u8*)&c)[3]);
    GXTexCoord2u8(1, 1);
    GXPosition3f32(x0, y1, z);
    vtxColor4u8(((const u8*)&c)[0], ((const u8*)&c)[1], ((const u8*)&c)[2], ((const u8*)&c)[3]);
    GXTexCoord2u8(0, 1);
    GXSetZTexture(0, 0x11, 0);
    HSD_StateInvalidate(-1);
}

}

/* dead-stripped seed: pool order 0.5, pi/180, 255 */
extern "C" f32 seed_8037F840(f32 v) { return v * 0.017453292f * 0.5f; }

/* darken the screen behind the lanterns (by the deepest fade), draw the active lantern models and copy the EFB into
 * the container's image */
void EffectLanternContainer::RenderImage()
{
    EffectLantern* item;
    f32 ph, py, px, pw, minBlend;
    f32 t;

    darkening = 0;
    minBlend = (1.0f);
    item = FirstEffectLantern();
    while (item != NULL) {
        if (item->time != 0) {
            darkening = 1;
            switch (item->state) {
            case 1:
                t = (f32)item->timer / (60.0f);
                break;
            case 2:
                t = (0.0f);
                break;
            case 3:
                t = (1.0f) - (f32)item->timer / (60.0f);
                break;
            default:
                t = (1.0f);
                break;
            }
            if (t > (1.0f)) {
                t = (1.0f);
            } else if (t < (0.0f)) {
                t = (0.0f);
            }
            if (minBlend > t) {
                minBlend = t;
            }
        }
        item = item->nextT();
    }

    if (darkening != 0) {
        if (HSD_CObjSetCurrent(this->cobj)) {
            f32 base = TopRideItem_GetDataBase()->lantern.brightness;
            f32 inv = (255.0f) - TopRideItem_GetDataBase()->lantern.brightness;
            HSD_CObj* cobj = this->cobj;
            GXColor color;
            u8 c;
            color.a = 0;
            c = (u8)(minBlend * inv + base);
            color.r = c;
            color.b = c;
            color.g = c;
            if (cobj != NULL) {
                f32 half;
half = (0.5f) * (HSD_CObjGetNear(cobj) + HSD_CObjGetFar(cobj));
                switch (HSD_CObjGetProjectionType(cobj)) {
                case 1:
                    py = half * (f32)tan((0.5f) * ((0.017453292f) * cobj->projection_param.perspective.fov));
                    px = py * cobj->projection_param.perspective.aspect;
                    ph = -py;
                    pw = -px;
                    break;
                case 2: {
                    f32 s = half / HSD_CObjGetNear(cobj);
                    px = s * cobj->projection_param.frustum.right;
                    pw = s * cobj->projection_param.frustum.left;
                    py = s * cobj->projection_param.frustum.top;
                    ph = s * cobj->projection_param.frustum.bottom;
                    break;
                }
                case 3:
                    px = cobj->projection_param.ortho.right;
                    pw = cobj->projection_param.ortho.left;
                    py = cobj->projection_param.ortho.top;
                    ph = cobj->projection_param.ortho.bottom;
                    break;
                }
                EffectLanternContainer_DrawQuad(color, 1, 0, 0, py, ph, pw, px, -half);
            }
            {
                EffectLantern* jo = FirstEffectLantern();
                while (jo != NULL) {
                    if (jo->var_active != 0) {
                        HSD_JObjDispAll(jo->jobj, 0, 1, 0);
                        HSD_JObjDispAll(jo->jobj, 0, 4, 0);
                        HSD_JObjDispAll(jo->jobj, 0, 2, 0);
                    }
                    jo = jo->nextT();
                }
            }
            HSD_CObjEndCurrent();
        }
        HSD_ImageDescCopyFromEFB(&image, 0, 0, 1, 1);
    }
}

/* draw the container's image over the screen through its own camera while a lantern is darkening it */
void EffectLanternContainer::Draw()
{
    if (darkening != 0 && HSD_CObjSetCurrent(orthoCObj)) {
        GXTexObj tex;
        u16 w;
        f32 rows;
        FL_SetupScreenDraw(orthoCObj);
        GXInitTexObj(&tex, image.image_ptr, image.width, image.height, image.format, 0, 0, (u8)image.mipmap);
        GXLoadTexObj(&tex, 0);
        GXClearVtxDesc();
        GXSetCullMode(2);
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        GXSetZMode(0, 7, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetTevOrder(0, 0, 0, 0xff);
        GXSetTevColorIn(0, 15, 15, 12, 8);
        GXSetTevColorOp(0, 0, 0, 0, 1, 0);
        GXSetTevAlphaIn(0, 6, 7, 7, 7);
        GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
        GXSetBlendMode(1, 2, 0, 0);
        w = image.width;
        rows = image.height / GXGetTexObjHeight(&tex);
        FL_DrawScreenQuad(0.0f, 0.0f, (f32)w, (f32)image.height, (f32)(w / GXGetTexObjWidth(&tex)), rows, 1.0f, 1.0f);
        HSD_CObjEndCurrent();
    }
}
