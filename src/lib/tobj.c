#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "dolphin/gx/GXStruct.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "sysdolphin/baselib/memory.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/tev.h"
#include "sysdolphin/baselib/initialize.h"
#include "sysdolphin/baselib/mtx.h"

static HSD_TObj* TObjCurrent;
static HSD_ClassInfo* default_class;

/* functions defined in this file */

HSD_TObjInfo hsdTObj = { TObjInfoInit };
static u32 HSD_TexCoordTable[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
static u32 HSD_TexMapTable[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };

static inline u32 HSD_Index2TexCoordT(u32 index)
{
    return HSD_TexCoordTable[index];
}

#define CLAMP01(x) ((x) <= 0.0F ? 0.0F : ((x) >= 1.0F ? 1.0F : (x)))
#define TEVC(c) (u8) (255.0F * CLAMP01(val->fv))

static inline void HSD_TObjRemoveAnim(HSD_TObj* tobj)
{
    if (tobj == NULL) {
        return;
    }

    HSD_AObjRemove(tobj->aobj);
    tobj->aobj = NULL;
}
void HSD_TObjRemoveAnimAll(HSD_TObj* tobj)
{
    HSD_TObj* tp;

    if (tobj != NULL) {
        for (tp = tobj; tp != NULL; tp = tp->next) {
            HSD_TObjRemoveAnim(tp);
        }
    }
}

static inline HSD_TexAnim* lookupTextureAnim(s32 id, HSD_TexAnim* texanim)
{
    HSD_TexAnim* ta;
    for (ta = texanim; ta; ta = ta->next) {
        if (ta->id == id) {
            return ta;
        }
    }
    return NULL;
}
static inline void HSD_TObjAddAnim1(HSD_TObj* tobj, HSD_TexAnim* texanim)
{
    s32 i;
    HSD_TexAnim* ta;

    if (tobj != NULL) {
        if ((ta = lookupTextureAnim(tobj->anim_id, texanim)) != NULL) {
            if (tobj->aobj != NULL) {
                HSD_AObjRemove(tobj->aobj);
            }
            tobj->aobj = HSD_AObjLoadDesc(ta->aobjdesc);
            tobj->imagetbl = ta->imagetbl;

            if (tobj->tluttbl != NULL) {
                for (i = 0; tobj->tluttbl[i]; i++) {
                    HSD_TlutRemove(tobj->tluttbl[i]);
                }
                HSD_Free(tobj->tluttbl);
            }

            if (ta->n_tluttbl) {
                tobj->tluttbl = HSD_Alloc((s32) sizeof(HSD_Tlut*) *
                                             (ta->n_tluttbl + 1));
                for (i = 0; i < ta->n_tluttbl; i++) {
                    tobj->tluttbl[i] = HSD_TlutLoadDesc(ta->tluttbl[i]);
                }
                tobj->tluttbl[i] = NULL;
            } else {
                tobj->tluttbl = NULL;
            }
            tobj->tlut_no = -1;
        }
    }
}
void HSD_TObjAddAnimAll(HSD_TObj* tobj, HSD_TexAnim* texanim)
{
    HSD_TObj* tp;

    if (tobj != NULL) {
        for (tp = tobj; tp; tp = tp->next) {
            HSD_TObjAddAnim1(tp, texanim);
        }
    }
}

static inline void HSD_TObjReqAnimByFlags(HSD_TObj* tobj, f32 startframe, u32 flags)
{
    if (tobj != NULL) {
        if (flags & 0x10) {
            HSD_AObjReqAnim(tobj->aobj, startframe);
        }
    }
}
void HSD_TObjReqAnimAllByFlags(HSD_TObj* tobj, f32 startframe, u32 flags)
{
    HSD_TObj* tp;

    if (tobj != NULL) {
        for (tp = tobj; tp != NULL; tp = tp->next) {
            HSD_TObjReqAnimByFlags(tp, startframe, flags);
        }
    }
}

static void TObjUpdateFunc(void* obj, int type, HSD_ObjData* val)
{
    HSD_TObj* tobj = obj;

    if (tobj == NULL) {
        return;
    }

    switch (type) {
    case 1: {
        int n;
        if (tobj->imagetbl == NULL) {
            __assert("tobj.c", 0x155, "tobj->imagetbl");
        }
        n = (int) val->fv;
        if (tobj->imagetbl[n]) {
            tobj->imagedesc = tobj->imagetbl[n];
        }
    } break;
    case 10: {
        if (tobj->tluttbl) {
            tobj->tlut_no = (u8) val->fv;
        }
    } break;
    case 9:
        tobj->blending = CLAMP01(val->fv);
        break;
    case 6:
        tobj->rotate.x = val->fv;
        goto mtxdirty;
    case 7:
        tobj->rotate.y = val->fv;
        goto mtxdirty;
    case 8:
        tobj->rotate.z = val->fv;
        goto mtxdirty;
    case 2:
        tobj->translate.x = val->fv;
        goto mtxdirty;
    case 3:
        tobj->translate.y = val->fv;
        goto mtxdirty;
    case 4:
        tobj->scale.x = val->fv;
        goto mtxdirty;
    case 5:
        tobj->scale.y = val->fv;
        goto mtxdirty;
    mtxdirty:
        tobj->flags |= 0x80000000;
        break;
    case 11:
        if (tobj->lod != NULL) {
            tobj->lod->LODBias = val->fv;
        }
        break;
    case 12:
        if (tobj->tev != NULL) {
            tobj->tev->konst.r = TEVC(0);
        }
        break;
    case 13:
        if (tobj->tev != NULL) {
            tobj->tev->konst.g = TEVC(0);
        }
        break;
    case 14:
        if (tobj->tev != NULL) {
            tobj->tev->konst.b = TEVC(0);
        }
        break;
    case 15:
        if (tobj->tev != NULL) {
            tobj->tev->konst.a = TEVC(0);
        }
        break;
    case 16:
        if (tobj->tev != NULL) {
            tobj->tev->tev0.r = TEVC(0);
        }
        break;
    case 17:
        if (tobj->tev != NULL) {
            tobj->tev->tev0.g = TEVC(0);
        }
        break;
    case 18:
        if (tobj->tev != NULL) {
            tobj->tev->tev0.b = TEVC(0);
        }
        break;
    case 19:
        if (tobj->tev != NULL) {
            tobj->tev->tev0.a = TEVC(0);
        }
        break;
    case 20:
        if (tobj->tev != NULL) {
            tobj->tev->tev1.r = TEVC(0);
        }
        break;
    case 21:
        if (tobj->tev != NULL) {
            tobj->tev->tev1.g = TEVC(0);
        }
        break;
    case 22:
        if (tobj->tev != NULL) {
            tobj->tev->tev1.b = TEVC(0);
        }
        break;
    case 23:
        if (tobj->tev != NULL) {
            tobj->tev->tev1.a = TEVC(0);
        }
        break;
    case 24:
        tobj->blending = CLAMP01(val->fv);
        break;
    }
}

void HSD_TObjAnim(HSD_TObj* tobj)
{
    if (tobj == NULL) {
        return;
    }

    HSD_AObjInterpretAnim(tobj->aobj, tobj, HSD_TOBJ_METHOD(tobj)->update);
}

void HSD_TObjAnimAll(HSD_TObj* tobj)
{
    HSD_TObj* i;

    if (tobj == NULL) {
        return;
    }

    for (i = tobj; i != NULL; i = i->next) {
        HSD_TObjAnim(i);
    }
}

static int TObjLoad(HSD_TObj* tobj, HSD_TObjDesc* td)
{
    tobj->next = HSD_TObjLoadDesc(td->next);
    tobj->anim_id = td->id;
    tobj->src = td->src;
    tobj->mtxid = 0x3C;
    tobj->rotate.x = td->rotate.x;
    tobj->rotate.y = td->rotate.y;
    tobj->rotate.z = td->rotate.z;
    tobj->scale = td->scale;
    tobj->translate = td->translate;
    tobj->wrap_s = td->wrap_s;
    tobj->wrap_t = td->wrap_t;
    tobj->repeat_s = td->repeat_s;
    tobj->repeat_t = td->repeat_t;
    tobj->flags = td->blend_flags;
    tobj->blending = td->blending;
    tobj->magFilt = td->magFilt;
    tobj->imagedesc = td->imagedesc;
    tobj->tlut = HSD_TlutLoadDesc(td->tlutdesc);
    tobj->lod = td->lod;
    tobj->aobj = NULL;
    tobj->flags |= 0x80000000;
    tobj->tlut_no = (u8) -1;
    tobj->tev = HSD_TObjTevLoadDesc(td->tev);
    _HSD_NeedCacheInvalidate(2);

    return 0;
}

HSD_TObj* HSD_TObjLoadDesc(HSD_TObjDesc* td)
{
    if (td != NULL) {
        HSD_TObj* tobj;
        HSD_ClassInfo* info;

        if (!td->class_name || !(info = hsdSearchClassInfo(td->class_name))) {
            tobj = HSD_TObjAlloc();
        } else {
            tobj = hsdNew(info);
            if (tobj == NULL) {
                __assert("tobj.c", 0x22C, "tobj");
            }
        }
        HSD_TOBJ_METHOD(tobj)->load(tobj, td);
        return tobj;
    } else {
        return NULL;
    }
}

HSD_Tlut* HSD_TlutLoadDesc(void* tlutdesc)
{
    if (tlutdesc != NULL) {
        HSD_Tlut* tlut = HSD_TlutAlloc();
        memcpy(tlut, tlutdesc, sizeof(HSD_Tlut));
        return tlut;
    }
    return NULL;
}

void* HSD_TObjTevLoadDesc(void* tevdesc)
{
    if (tevdesc != NULL) {
        HSD_TObjTev* tev = HSD_TObjTevAlloc();
        memcpy(tev, tevdesc, sizeof(HSD_TObjTev));
        return tev;
    }
    return NULL;
}

HSD_TObj* _HSD_TObjGetCurrentByType(HSD_TObj* from, u32 mapping)
{
    HSD_TObj* tp;

    if (from == NULL) {
        tp = TObjCurrent;
    } else {
        tp = from->next;
    }

    for (; tp != NULL; tp = tp->next) {
        if ((tp->flags & 0xF) == mapping) {
            return tp;
        }
    }
    return NULL;
}

static s32 HSD_TexMapID2PTTexMtx(u32 x)
{
    switch (x) {
    case 0:
        return 64;
    case 1:
        return 67;
    case 2:
        return 70;
    case 3:
        return 73;
    case 4:
        return 76;
    case 5:
        return 79;
    case 6:
        return 82;
    case 7:
        return 85;
    default:
        HSD_Panic("tobj.c", 0x297, "unexpected texmap id.\n");
        return 0;
    }
}

static void MakeTextureMtx(HSD_TObj* tobj)
{
    f32 sx, sy, sz;
    Mtx m;
    f32 tx, ty, tz;
    Quaternion rot;

    HSD_ASSERT(0x2a6, tobj->repeat_s && tobj->repeat_t);

    sx = (f32) __fabs(tobj->scale.x) < 1e-10F
             ? 0.0F
             : (f32) tobj->repeat_s / tobj->scale.x;
    sy = (f32) __fabs(tobj->scale.y) < 1e-10F
             ? 0.0F
             : (f32) tobj->repeat_t / tobj->scale.y;
    sz = tobj->scale.z;
    rot.x = tobj->rotate.x;
    rot.y = tobj->rotate.y;
    rot.z = -tobj->rotate.z;
    tx = -tobj->translate.x;
    ty = -(tobj->translate.y + (tobj->wrap_t == 2
                                    ? 1.0F / (tobj->repeat_t / tobj->scale.y)
                                    : 0.0F));
    tz = tobj->translate.z;

    PSMTXTrans(tobj->mtx, tx, ty, tz);
    HSD_MkRotationMtx(m, &rot);
    PSMTXConcat(m, tobj->mtx, tobj->mtx);
    PSMTXScale(m, sx, sy, sz);
    PSMTXConcat(m, tobj->mtx, tobj->mtx);
}

static void TObjSetupMtx(HSD_TObj* tobj)
{
    s32 i;

    if ((tobj->flags & 0xF) == 4) {
        return;
    }

    if (tobj->flags & 0x80000000) {
        HSD_TOBJ_METHOD(tobj)->make_mtx(tobj);
        tobj->flags &= ~0x80000000;
    }

    switch (tobj->flags & 0xF) {
    case 1: {
        Mtx mtx;

        for (i = 0; i < 3; i++) {
            mtx[i][0] = 0.5F * tobj->mtx[i][0];
            mtx[i][1] = -0.5F * tobj->mtx[i][1];
            mtx[i][2] = 0.0F;
            mtx[i][3] = 0.5F * tobj->mtx[i][0] +
                        0.5F * tobj->mtx[i][1] + tobj->mtx[i][2] +
                        tobj->mtx[i][3];
        }
        GXLoadTexMtxImm(mtx, tobj->mtxid, 0);
    } break;

    case 2: {
        HSD_LObj* lobj;

        if ((lobj = HSD_LObjGetCurrentByType(1)) != NULL) {
            HSD_CObj* cobj;
            Vec3 ldir, half;
            Mtx mtx;
            MtxPtr vmtx;

            cobj = HSD_CObjGetCurrent();
            HSD_ASSERT(0x301, cobj);
            vmtx = cobj->view_mtx;
            HSD_LObjGetLightVector(lobj, &ldir);
            PSMTXMultVecSR(vmtx, &ldir, &ldir);
            ldir.z += -1.0F;

            PSVECNormalize(&ldir, &half);

            half.x *= -0.5;
            half.y *= -0.5;
            half.z *= -0.5;

            mtx[0][0] = tobj->mtx[0][0] * half.x;
            mtx[0][1] = tobj->mtx[0][0] * half.y;
            mtx[0][2] = tobj->mtx[0][0] * half.z;
            mtx[0][3] = 0.5F * tobj->mtx[0][0] + tobj->mtx[0][3];
            mtx[1][0] = tobj->mtx[1][0] * half.x;
            mtx[1][1] = tobj->mtx[1][0] * half.y;
            mtx[1][2] = tobj->mtx[1][0] * half.z;
            mtx[1][3] = 0.5F * tobj->mtx[1][0] + tobj->mtx[1][3];
            mtx[2][0] = mtx[2][1] = mtx[2][2] = 0.0F;
            mtx[2][3] = 1.0F;

            GXLoadTexMtxImm(mtx, tobj->mtxid, 0);
        } else {
            {
            static Mtx zero = { 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 0.0F };
            GXLoadTexMtxImm(zero, tobj->mtxid, 0);
            }
        }
    } break;

    case 3: {
        HSD_CObj* cobj = HSD_CObjGetCurrent();
        Mtx mtx;

        PSMTXConcat(tobj->mtx, HSD_CObjGetInvViewingMtxPtrDirect(cobj), mtx);
        GXLoadTexMtxImm(mtx, tobj->mtxid, 0);
    } break;

    default:
        if (tobj->flags & 0x01000000) {
            GXLoadTexMtxImm(tobj->mtx, tobj->mtxid, 1);
        } else {
            GXLoadTexMtxImm(tobj->mtx, tobj->mtxid, 0);
        }
        break;
    }
}

/* ==== TextureCoordGen / VolatileTev ==== */
static inline void setupTextureCoordGen(HSD_TObj* tobj)
{
    switch (tobj->flags & 0xF) {
    case 3:
        GXSetTexCoordGen2(tobj->coord, 0, 0, 0, 0, tobj->mtxid);
        break;
    case 1:
    case 2:
        GXSetTexCoordGen2(tobj->coord, 0, 1, 0x1E, 1, tobj->mtxid);
        break;
    default:
        if (tobj->flags & 0x01000000) {
            GXSetTexCoordGen2(tobj->coord, 1, tobj->src, tobj->mtxid, 0, 0x7D);
        } else {
            GXSetTexCoordGen2(tobj->coord, 1, tobj->src, 0x3C, 0, tobj->mtxid);
        }
    }
}

static inline void setupTextureCoordGenBump(HSD_TObj* bump)
{
    u32 mask;
    int i;
    static u32 func[] = { 2, 3, 4, 5, 6, 7, 8, 9 };

    mask = HSD_LObjGetLightMaskDiffuse();

    for (i = 0; i < 8; i++) {
        if (mask & (1 << i)) {
            break;
        }
    }
    if (i >= 8) {
        i = 0;
    }

    GXSetTexCoordGen2(bump->coord + 1, func[i], HSD_TexCoordID2TexGenSrc(bump->coord), 0x3C, 0, 0x7D);
}

static inline void setupTextureCoordGenToon(HSD_TObj* toon)
{
    GXSetTexCoordGen2(toon->coord, 0xA, toon->src, 0x3C, 0, 0x7D);
}

void HSD_TObjSetupTextureCoordGen(HSD_TObj* tobj)
{
    for (; tobj != NULL; tobj = tobj->next) {
        if (tobj->id == 0xFF) {
            continue;
        }
        if (tobj->flags & 0x01000000) {
            setupTextureCoordGen(tobj);
            setupTextureCoordGenBump(tobj);
        } else if ((tobj->flags & 0xF) == 4) {
            setupTextureCoordGenToon(tobj);
        } else {
            setupTextureCoordGen(tobj);
        }
    }
}

static inline void TObjSetupTevModulateShadow(HSD_TObj* shadow)
{
    static HSD_TevDesc tevdesc = {
        NULL, 1, -1, 0xFF, 0xFF, 0xFF, { { 0, 15, 0, 8, 15, 0, 0, 1, 0,
        0, 7, 7, 7, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 } },
    };

    for (; shadow && (shadow->flags & 0xF) == 3; shadow = shadow->next) {
        tevdesc.stage = HSD_StateAssignTev();
        tevdesc.coord = shadow->coord;
        tevdesc.map = shadow->id;
        HSD_SetupTevStage(&tevdesc);
    }
}

static inline void SetupEmbossBumpTev(HSD_TObj* bump)
{
    static HSD_TevDesc tevdesc = {
        NULL, 1, -1, 0xFF, 0xFF, 4, { { 1, 15, 8, 10, 0, 0, 0, 1, 0,
        1, 7, 7, 7, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 } },
    };

    tevdesc.stage = HSD_StateAssignTev();
    tevdesc.coord = bump->coord;
    tevdesc.map = bump->id;
    tevdesc.u.tevconf.clr_op = GX_TEV_ADD;
    tevdesc.u.tevconf.alpha_op = 0;
    tevdesc.u.tevconf.clr_clamp = 0;
    HSD_SetupTevStage(&tevdesc);
    tevdesc.stage = HSD_StateAssignTev();
    tevdesc.coord = bump->coord + 1;
    tevdesc.u.tevconf.clr_op = GX_TEV_SUB;
    tevdesc.u.tevconf.alpha_op = 1;
    tevdesc.u.tevconf.clr_clamp = 1;
    HSD_SetupTevStage(&tevdesc);
}

void HSD_TObjSetupVolatileTev(HSD_TObj* tobj, u32 rendermode)
{
    for (; tobj; tobj = tobj->next) {
        if (tobj->id == 0xFF) {
            continue;
        }
        if (tobj->flags & 0x01000000) {
            SetupEmbossBumpTev(tobj);
        }
        if (tobj->flags & 0x100) {
            TObjSetupTevModulateShadow(tobj);
            break;
        }
    }
}

#define TOBJ_TEVREG_ACTIVE_COLOR_TEV (0x01 << 30)
#define TOBJ_TEVREG_ACTIVE_ALPHA_TEV (0x01U << 31)
#define TEX_COLORMAP_NONE (0 << 16)
#define TEX_COLORMAP_ALPHA_MASK (1 << 16)
#define TEX_COLORMAP_RGB_MASK (2 << 16)
#define TEX_COLORMAP_BLEND (3 << 16)
#define TEX_COLORMAP_MODULATE (4 << 16)
#define TEX_COLORMAP_REPLACE (5 << 16)
#define TEX_COLORMAP_PASS (6 << 16)
#define TEX_COLORMAP_ADD (7 << 16)
#define TEX_COLORMAP_SUB (8 << 16)
#define TEX_COLORMAP_MASK (0x0f << 16)
#define tobj_colormap(T) ((T)->flags & TEX_COLORMAP_MASK)
#define TEX_ALPHAMAP_NONE (0 << 20)
#define TEX_ALPHAMAP_ALPHA_MASK (1 << 20)
#define TEX_ALPHAMAP_BLEND (2 << 20)
#define TEX_ALPHAMAP_MODULATE (3 << 20)
#define TEX_ALPHAMAP_REPLACE (4 << 20)
#define TEX_ALPHAMAP_PASS (5 << 20)
#define TEX_ALPHAMAP_ADD (6 << 20)
#define TEX_ALPHAMAP_SUB (7 << 20)
#define TEX_ALPHAMAP_MASK (0x0f << 20)
#define tobj_alphamap(T) ((T)->flags & TEX_ALPHAMAP_MASK)
#define tobj_lightmap(T) ((T)->flags & 0x1F0)
#define TOBJ_TEV_CC_KONST_RGB (0x01 << 7 | 0)
#define TOBJ_TEV_CC_KONST_RRR (0x01 << 7 | 1)
#define TOBJ_TEV_CC_KONST_GGG (0x01 << 7 | 2)
#define TOBJ_TEV_CC_KONST_BBB (0x01 << 7 | 3)
#define TOBJ_TEV_CC_KONST_AAA (0x01 << 7 | 4)
#define TOBJ_TEV_CC_TEX0_RGB (0x01 << 7 | 5)
#define TOBJ_TEV_CC_TEX0_AAA (0x01 << 7 | 6)
#define TOBJ_TEV_CC_TEX1_RGB (0x01 << 7 | 7)
#define TOBJ_TEV_CC_TEX1_AAA (0x01 << 7 | 8)
#define TOBJ_TEV_CA_KONST_R (0x01 << 6 | 0)
#define TOBJ_TEV_CA_KONST_G (0x01 << 6 | 1)
#define TOBJ_TEV_CA_KONST_B (0x01 << 6 | 2)
#define TOBJ_TEV_CA_KONST_A (0x01 << 6 | 3)
#define TOBJ_TEV_CA_TEX0_A (0x01 << 6 | 4)
#define TOBJ_TEV_CA_TEX1_A (0x01 << 6 | 5)
static void MakeColorGenTExp(u32 lightmap, HSD_TObj* tobj, HSD_TExp** c,
                             HSD_TExp** a, HSD_TExp** list, int repeat)
{
    HSD_TObjTev* tev = tobj->tev;
    u8* in;
    HSD_TExp *e0, *tmp;
    int i;

    HSD_TExp* konst_rgb;
    HSD_TExp* konst_r;
    HSD_TExp* konst_g;
    HSD_TExp* konst_b;
    HSD_TExp* konst_a;
    HSD_TExp* reg0_rgb;
    HSD_TExp* reg0_a;
    HSD_TExp* reg1_rgb;
    HSD_TExp* reg1_a;

    int use_k_rgb = 0;
    int use_k_r = 0;
    int use_k_g = 0;
    int use_k_b = 0;
    int use_k_a = 0;
    int use_reg0_rgb = 0;
    int use_reg0_a = 0;
    int use_reg1_rgb = 0;
    int use_reg1_a = 0;

    in = &tev->color_a;
    for (i = 0; i < 4; i++) {
        switch (in[i]) {
        case TOBJ_TEV_CC_KONST_RGB:
            use_k_rgb = 1;
            break;
        case TOBJ_TEV_CC_KONST_RRR:
            use_k_r = 1;
            break;
        case TOBJ_TEV_CC_KONST_GGG:
            use_k_g = 1;
            break;
        case TOBJ_TEV_CC_KONST_BBB:
            use_k_b = 1;
            break;
        case TOBJ_TEV_CC_KONST_AAA:
            use_k_a = 1;
            break;
        case TOBJ_TEV_CC_TEX0_RGB:
            use_reg0_rgb = 1;
            break;
        case TOBJ_TEV_CC_TEX0_AAA:
            use_reg0_a = 1;
            break;
        case TOBJ_TEV_CC_TEX1_RGB:
            use_reg1_rgb = 1;
            break;
        case TOBJ_TEV_CC_TEX1_AAA:
            use_reg1_a = 1;
            break;
        default:
            break;
        }
    }
    in = &tev->alpha_a;
    for (i = 0; i < 4; i++) {
        switch (in[i]) {
        case TOBJ_TEV_CA_KONST_R:
            use_k_r = 1;
            break;
        case TOBJ_TEV_CA_KONST_G:
            use_k_g = 1;
            break;
        case TOBJ_TEV_CA_KONST_B:
            use_k_b = 1;
            break;
        case TOBJ_TEV_CA_KONST_A:
            use_k_a = 1;
            break;
        case TOBJ_TEV_CA_TEX0_A:
            use_reg0_a = 1;
            break;
        case TOBJ_TEV_CA_TEX1_A:
            use_reg1_a = 1;
            break;
        default:
            break;
        }
    }

    if (use_k_rgb) {
        konst_rgb =
            HSD_TExpCnst(&tobj->tev->konst, HSD_TE_RGB, HSD_TE_U8, list);
    }
    if (use_k_r) {
        konst_r = HSD_TExpCnst(&tobj->tev->konst.r, HSD_TE_X, HSD_TE_U8, list);
    }
    if (use_k_g) {
        konst_g = HSD_TExpCnst(&tobj->tev->konst.g, HSD_TE_X, HSD_TE_U8, list);
    }
    if (use_k_b) {
        konst_b = HSD_TExpCnst(&tobj->tev->konst.b, HSD_TE_X, HSD_TE_U8, list);
    }
    if (use_k_a) {
        konst_a = HSD_TExpCnst(&tobj->tev->konst.a, HSD_TE_X, HSD_TE_U8, list);
    }
    if (use_reg0_rgb) {
        reg0_rgb = HSD_TExpCnst(&tobj->tev->tev0, HSD_TE_RGB, HSD_TE_U8, list);
    }
    if (use_reg0_a) {
        reg0_a = HSD_TExpCnst(&tobj->tev->tev0.a, HSD_TE_X, HSD_TE_U8, list);
    }
    if (use_reg1_rgb) {
        reg1_rgb = HSD_TExpCnst(&tobj->tev->tev1, HSD_TE_RGB, HSD_TE_U8, list);
    }
    if (use_reg1_a) {
        reg1_a = HSD_TExpCnst(&tobj->tev->tev1.a, HSD_TE_X, HSD_TE_U8, list);
    }

    e0 = HSD_TExpTev(list);
    HSD_TExpOrder(e0, tobj, GX_COLOR_NULL);

    if (tev->active & TOBJ_TEVREG_ACTIVE_COLOR_TEV) {
        HSD_TEInput sel[4];
        HSD_TExp* exp[4];
        int i;

        in = &tev->color_a;
        for (i = 0; i < 4; i++) {
            switch (in[i]) {
            case GX_CC_ZERO:
                sel[i] = HSD_TE_0;
                exp[i] = HSD_TEXP_ZERO;
                break;
            case GX_CC_ONE:
                sel[i] = HSD_TE_1;
                exp[i] = HSD_TEXP_ZERO;
                break;
            case GX_CC_HALF:
                sel[i] = HSD_TE_4_8;
                exp[i] = HSD_TEXP_ZERO;
                break;
            case GX_CC_TEXC:
                sel[i] = HSD_TE_RGB;
                exp[i] = HSD_TEXP_TEX;
                break;
            case GX_CC_TEXA:
                sel[i] = HSD_TE_A;
                exp[i] = HSD_TEXP_TEX;
                break;
            case TOBJ_TEV_CC_KONST_RGB:
                sel[i] = HSD_TE_RGB;
                exp[i] = konst_rgb;
                break;
            case TOBJ_TEV_CC_KONST_RRR:
                sel[i] = HSD_TE_X;
                exp[i] = konst_r;
                break;
            case TOBJ_TEV_CC_KONST_GGG:
                sel[i] = HSD_TE_X;
                exp[i] = konst_g;
                break;
            case TOBJ_TEV_CC_KONST_BBB:
                sel[i] = HSD_TE_X;
                exp[i] = konst_b;
                break;
            case TOBJ_TEV_CC_KONST_AAA:
                sel[i] = HSD_TE_X;
                exp[i] = konst_a;
                break;
            case TOBJ_TEV_CC_TEX0_RGB:
                tmp = HSD_TExpTev(list);
                HSD_TExpOrder(tmp, NULL, GX_COLOR_NULL);
                HSD_TExpColorOp(tmp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_ENABLE);
                HSD_TExpColorIn(tmp, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                                HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO,
                                HSD_TE_RGB, reg0_rgb);
                sel[i] = HSD_TE_RGB;
                exp[i] = tmp;
                break;
            case TOBJ_TEV_CC_TEX0_AAA:
                tmp = HSD_TExpTev(list);
                HSD_TExpOrder(tmp, NULL, GX_COLOR_NULL);
                HSD_TExpColorOp(tmp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_ENABLE);
                HSD_TExpColorIn(tmp, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                                HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO,
                                HSD_TE_X, reg0_a);
                sel[i] = HSD_TE_RGB;
                exp[i] = tmp;
                break;
            case TOBJ_TEV_CC_TEX1_RGB:
                tmp = HSD_TExpTev(list);
                HSD_TExpOrder(tmp, NULL, GX_COLOR_NULL);
                HSD_TExpColorOp(tmp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_ENABLE);
                HSD_TExpColorIn(tmp, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                                HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO,
                                HSD_TE_RGB, reg1_rgb);
                sel[i] = HSD_TE_RGB;
                exp[i] = tmp;
                break;
            case TOBJ_TEV_CC_TEX1_AAA:
                tmp = HSD_TExpTev(list);
                HSD_TExpOrder(tmp, NULL, GX_COLOR_NULL);
                HSD_TExpColorOp(tmp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_ENABLE);
                HSD_TExpColorIn(tmp, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                                HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO,
                                HSD_TE_X, reg1_a);
                sel[i] = HSD_TE_RGB;
                exp[i] = tmp;
                break;
            default:
                HSD_ASSERT(0x500, 0);
                break;
            }
        }

        HSD_TExpColorOp(e0, (GXTevOp) tev->color_op,
                        (GXTevBias) tev->color_bias,
                        (GXTevScale) tev->color_scale, tev->color_clamp);
        HSD_TExpColorIn(e0, sel[0], exp[0], sel[1], exp[1], sel[2], exp[2],
                        sel[3], exp[3]);
        *c = e0;
    }

    if (tev->active & TOBJ_TEVREG_ACTIVE_ALPHA_TEV) {
        HSD_TEInput sel[4];
        HSD_TExp* exp[4];
        int i;

        in = &tev->alpha_a;
        for (i = 0; i < 4; i++) {
            switch (in[i]) {
            case GX_CA_ZERO:
                sel[i] = HSD_TE_0;
                exp[i] = HSD_TEXP_ZERO;
                break;
            case GX_CA_TEXA:
                sel[i] = HSD_TE_A;
                exp[i] = HSD_TEXP_TEX;
                break;
            case TOBJ_TEV_CA_KONST_R:
                sel[i] = HSD_TE_X;
                exp[i] = konst_r;
                break;
            case TOBJ_TEV_CA_KONST_G:
                sel[i] = HSD_TE_X;
                exp[i] = konst_g;
                break;
            case TOBJ_TEV_CA_KONST_B:
                sel[i] = HSD_TE_X;
                exp[i] = konst_b;
                break;
            case TOBJ_TEV_CA_KONST_A:
                sel[i] = HSD_TE_X;
                exp[i] = konst_a;
                break;
            case TOBJ_TEV_CA_TEX0_A:
                tmp = HSD_TExpTev(list);
                HSD_TExpOrder(tmp, NULL, GX_COLOR_NULL);
                HSD_TExpAlphaOp(tmp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_ENABLE);
                HSD_TExpAlphaIn(tmp, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                                HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO,
                                HSD_TE_X, reg0_a);
                sel[i] = HSD_TE_A;
                exp[i] = tmp;
                break;
            case TOBJ_TEV_CA_TEX1_A:
                tmp = HSD_TExpTev(list);
                HSD_TExpOrder(tmp, NULL, GX_COLOR_NULL);
                HSD_TExpAlphaOp(tmp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                                GX_ENABLE);
                HSD_TExpAlphaIn(tmp, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                                HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO,
                                HSD_TE_X, reg1_a);
                sel[i] = HSD_TE_A;
                exp[i] = tmp;
                break;
            default:
                HSD_ASSERT(0x549, 0);
                break;
            }
        }

        HSD_TExpAlphaOp(e0, (GXTevOp) tev->alpha_op,
                        (GXTevBias) tev->alpha_bias,
                        (GXTevScale) tev->alpha_scale, tev->alpha_clamp);
        HSD_TExpAlphaIn(e0, sel[0], exp[0], sel[1], exp[1], sel[2], exp[2],
                        sel[3], exp[3]);

        *a = e0;
    }
}

static void TObjMakeTExp(HSD_TObj* tobj, u32 lightmap, u32 lightmap_done,
                         HSD_TExp** c, HSD_TExp** a, HSD_TExp** list)
{
    HSD_TExp *e0, *e1;
    HSD_TExp *c_src, *a_src;
    HSD_TEInput c_sel, a_sel;
    int repeat = (lightmap_done & tobj_lightmap(tobj)) != 0;

    c_src = HSD_TEXP_TEX;
    c_sel = HSD_TE_RGB;

    a_src = HSD_TEXP_TEX;
    a_sel = HSD_TE_A;

    e0 = HSD_TExpTev(list);

    if (tobj->tev && (tobj->tev->active & (TOBJ_TEVREG_ACTIVE_COLOR_TEV |
                                           TOBJ_TEVREG_ACTIVE_ALPHA_TEV)))
    {
        MakeColorGenTExp(lightmap, tobj, &c_src, &a_src, list, repeat);
    }

    HSD_TExpOrder(e0, tobj, GX_COLOR_NULL);

    switch (tobj_colormap(tobj)) {
    case TEX_COLORMAP_ALPHA_MASK:
        HSD_TExpColorOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE);
        HSD_TExpColorIn(e0, HSD_TE_RGB, *c, c_sel, c_src, a_sel, a_src,
                        HSD_TE_0, HSD_TEXP_ZERO);
        break;
    case TEX_COLORMAP_RGB_MASK:
        HSD_TExpColorOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE);
        HSD_TExpColorIn(e0, HSD_TE_RGB, *c, c_sel, c_src, c_sel, c_src,
                        HSD_TE_0, HSD_TEXP_ZERO);
        break;
    case TEX_COLORMAP_BLEND:
        e1 = HSD_TExpCnst(&tobj->blending, HSD_TE_X, HSD_TE_F32, list);
        HSD_TExpColorOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE);
        HSD_TExpColorIn(e0, HSD_TE_RGB, *c, c_sel, c_src, HSD_TE_X, e1,
                        HSD_TE_0, HSD_TEXP_ZERO);
        break;
    case TEX_COLORMAP_MODULATE:
        HSD_TExpColorOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE);
        HSD_TExpColorIn(e0, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_RGB, *c, c_sel,
                        c_src, HSD_TE_0, HSD_TEXP_ZERO);
        break;
    case TEX_COLORMAP_REPLACE:
        HSD_TExpColorOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE);
        HSD_TExpColorIn(e0, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO,
                        HSD_TE_0, HSD_TEXP_ZERO, c_sel, c_src);
        break;
    case TEX_COLORMAP_NONE:
    case TEX_COLORMAP_PASS:
        HSD_TExpColorOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE);
        HSD_TExpColorIn(e0, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO,
                        HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_RGB, *c);
        break;
    case TEX_COLORMAP_ADD:
        HSD_TExpColorOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE);
        HSD_TExpColorIn(e0, c_sel, c_src, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                        HSD_TEXP_ZERO, HSD_TE_RGB, *c);
        break;
    case TEX_COLORMAP_SUB:
        HSD_TExpColorOp(e0, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_ENABLE);
        HSD_TExpColorIn(e0, c_sel, c_src, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                        HSD_TEXP_ZERO, HSD_TE_RGB, *c);
        break;
    default:
        HSD_ASSERT(0x5b5, 0);
    }
    *c = e0;

    if (!repeat) {
        switch (tobj_alphamap(tobj)) {
        case TEX_ALPHAMAP_ALPHA_MASK:
            HSD_TExpAlphaOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_ENABLE);
            HSD_TExpAlphaIn(e0, HSD_TE_A, *a, a_sel, a_src, a_sel, a_src,
                            HSD_TE_0, HSD_TEXP_ZERO);
            break;
        case TEX_ALPHAMAP_BLEND:
            e1 = HSD_TExpCnst(&tobj->blending, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpAlphaOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_ENABLE);
            HSD_TExpAlphaIn(e0, HSD_TE_A, *a, a_sel, a_src, HSD_TE_X, e1,
                            HSD_TE_0, HSD_TEXP_ZERO);
            break;
        case TEX_ALPHAMAP_MODULATE:
            HSD_TExpAlphaOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_ENABLE);
            HSD_TExpAlphaIn(e0, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_A, *a, a_sel,
                            a_src, HSD_TE_0, HSD_TEXP_ZERO);
            break;
        case TEX_ALPHAMAP_REPLACE:
            HSD_TExpAlphaOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_ENABLE);
            HSD_TExpAlphaIn(e0, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                            HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO, a_sel,
                            a_src);
            break;
        case TEX_ALPHAMAP_NONE:
        case TEX_ALPHAMAP_PASS:
            HSD_TExpAlphaOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_ENABLE);
            HSD_TExpAlphaIn(e0, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_0,
                            HSD_TEXP_ZERO, HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_A,
                            *a);
            break;
        case TEX_ALPHAMAP_ADD:
            HSD_TExpAlphaOp(e0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_ENABLE);
            HSD_TExpAlphaIn(e0, a_sel, a_src, HSD_TE_0, HSD_TEXP_ZERO,
                            HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_A, *a);
            break;
        case TEX_ALPHAMAP_SUB:
            HSD_TExpAlphaOp(e0, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1,
                            GX_ENABLE);
            HSD_TExpAlphaIn(e0, a_sel, a_src, HSD_TE_0, HSD_TEXP_ZERO,
                            HSD_TE_0, HSD_TEXP_ZERO, HSD_TE_A, *a);
            break;
        default:
            HSD_ASSERT(0x5ef, 0);
        }
        *a = e0;
    }
}

static inline u32 HSD_TexMapID2PTTexMtx_(u32 id)
{
    switch (id) {
    case 0:
        return 0x40;
    case 1:
        return 0x43;
    case 2:
        return 0x46;
    case 3:
        return 0x49;
    case 4:
        return 0x4c;
    case 5:
        return 0x4f;
    case 6:
        return 0x52;
    case 7:
        return 0x55;
    default:
        HSD_Panic("tobj.c", 0x297, "unexpected texmap id.\n");
    }
    return 0;
}
#define HSD_Index2TexMap(i) (HSD_TexMapTable[i])
#define HSD_Index2TexCoord(i) (HSD_TexCoordTable[i])
s32 HSD_TObjAssignResources(HSD_TObj* tobj_top)
{
    HSD_TObj* tobj;
    u32 texmap_no = 0;
    u32 texcoord_no = 0;
    u32 limit = 8;
    HSD_TObj* bump = NULL;
    HSD_TObj* toon = NULL;

    if (tobj_top == NULL) {
        return 0;
    }

    for (tobj = tobj_top; tobj; tobj = tobj->next) {
        if ((tobj->flags & 0xF) == 4) {
            toon = tobj;
        } else if (tobj->flags & 0x01000000) {
            bump = tobj;
        }
    }

    if (toon) {
        limit -= 1;
    }
    if (bump) {
        limit -= 2;
    }

    for (tobj = tobj_top; tobj; tobj = tobj->next) {
        if ((tobj->flags & 0xF) == 4) {
            if (tobj != toon) {
                tobj->id = 0xFF;
            }
        } else if (tobj->flags & 0x01000000) {
            if (tobj != bump) {
                tobj->id = 0xFF;
            }
        } else if (texmap_no < limit) {
            tobj->id = HSD_Index2TexMap(texmap_no++);
            tobj->mtxid = HSD_TexMapID2PTTexMtx_(tobj->id);
            switch (tobj->flags & 0xF) {
            case 1:
            case 2:
            case 3:
                tobj->coord = HSD_Index2TexCoord(texcoord_no++);
                break;
            default:
                break;
            }
        } else {
            tobj->id = 0xFF;
        }
    }

    for (tobj = tobj_top; tobj; tobj = tobj->next) {
        if (tobj->id != 0xFF && !(tobj->flags & 0x01000000)) {
            switch (tobj->flags & 0xF) {
            case 0:
                tobj->coord = HSD_Index2TexCoord(texcoord_no++);
                break;
            default:
                break;
            }
        }
    }

    if (bump) {
        bump->id = HSD_Index2TexMap(texmap_no++);
        bump->mtxid = 0x39;
        bump->coord = HSD_Index2TexCoord(texcoord_no);
        texcoord_no += 2;
    }
    if (toon) {
        toon->id = HSD_Index2TexMap(texmap_no++);
        toon->coord = HSD_Index2TexCoord(texcoord_no++);
    }

    return (s32) texcoord_no;
}

static inline BOOL DifferentTluts(HSD_Tlut* t0, HSD_Tlut* t1)
{
    return (t0->lut != t0->lut) || (t0->n_entries != t1->n_entries);
}
void HSD_TObjSetup(HSD_TObj* tobj)
{
    static HSD_TexLODDesc default_lod = { 5, 0.0F, 0, 0, 0 };
    GXTlutObj tlutobj;
    GXTexObj texobj;
    s32 num;
    HSD_Tlut* tluts[8];
    s32 nb_tluts = 0;
    u32 tlut_name = 0;
    u32 big_tlut_name = 0x10;
    s32 i;

    TObjCurrent = tobj;

    if (tobj == NULL) {
        return;
    }

    num = HSD_TObjAssignResources(tobj);
    if (num > 0) {
        HSD_StateRegisterTexGen(HSD_Index2TexCoordT(num - 1));
    }

    for (; tobj; tobj = tobj->next) {
        HSD_TexLODDesc* lod;
        HSD_ImageDesc* imagedesc = tobj->imagedesc;
        s32 min_filter;

        if (tobj->id == 0xFF) {
            continue;
        }

        TObjSetupMtx(tobj);
        HSD_ASSERT(0x683, imagedesc);
        HSD_ASSERT(0x684, imagedesc->image_ptr);

        lod = tobj->lod != NULL ? tobj->lod : &default_lod;
        min_filter = lod->minFilt;

        switch (imagedesc->format) {
        case GX_TF_C4:
        case GX_TF_C8:
        case GX_TF_C14X2: {
            HSD_Tlut* tlut;

            u8 no = tobj->tlut_no;
            if (no != (u8) -1) {
                tlut = tobj->tluttbl[no];
            } else {
                tlut = tobj->tlut;
            }

            HSD_ASSERT(0x694, tlut);

            for (i = 0; i < nb_tluts; i++) {
                if (!DifferentTluts(tluts[i], tlut)) {
                    break;
                }
            }
            if (i < nb_tluts) {
                tlut->tlut_name = tluts[i]->tlut_name;
            } else if (nb_tluts < 8) {
                if (tlut->n_entries > 0x100) {
                    tlut->tlut_name = big_tlut_name++;
                } else {
                    tlut->tlut_name = tlut_name++;
                }
                GXInitTlutObj(&tlutobj, tlut->lut, tlut->fmt, tlut->n_entries);
                GXLoadTlut(&tlutobj, tlut->tlut_name);
                tluts[nb_tluts++] = tlut;
            } else {
                tlut->tlut_name = 0;
            }

            GXInitTexObjCI(&texobj, imagedesc->image_ptr, imagedesc->width,
                              imagedesc->height, imagedesc->format, tobj->wrap_s,
                              tobj->wrap_t, imagedesc->mipmap ? 1 : 0, tlut->tlut_name);
            if (min_filter == 5) {
                min_filter = 3;
            }
        } break;

        case GX_TF_I4:
        case GX_TF_I8:
        case GX_TF_IA4:
        case GX_TF_IA8:
        case GX_TF_RGB565:
        case GX_TF_RGB5A3:
        case GX_TF_RGBA8:
        case GX_TF_CMPR:
            GXInitTexObj(&texobj, imagedesc->image_ptr, imagedesc->width,
                            imagedesc->height, imagedesc->format, tobj->wrap_s,
                            tobj->wrap_t, imagedesc->mipmap ? 1 : 0);
            break;

        default:
            __assert("tobj.c", 0x6d0, "0");
        }

        if (!imagedesc->mipmap) {
            min_filter &= 0x01;
        }
        GXInitTexObjLOD(&texobj, min_filter, tobj->magFilt, imagedesc->minLOD,
                           imagedesc->maxLOD, lod->LODBias, lod->bias_clamp,
                           lod->edgeLODEnable, lod->max_anisotropy);

        GXLoadTexObj(&texobj, tobj->id);
    }
}

s32 HSD_TGTex2Index(s32 x)
{
    switch (x) {
    case 4:
        return 0;
    case 5:
        return 1;
    case 6:
        return 2;
    case 7:
        return 3;
    case 8:
        return 4;
    case 9:
        return 5;
    case 10:
        return 6;
    case 11:
        return 7;
    default:
        __assert("tobj.c", 0x6fe, "0");
        return 4;
    }
}

s32 HSD_TexCoordID2TexGenSrc(u32 x)
{
    switch (x) {
    case 0:
        return 12;
    case 1:
        return 13;
    case 2:
        return 14;
    case 3:
        return 15;
    case 4:
        return 16;
    case 5:
        return 17;
    case 6:
        return 18;
    case 7:
    default:
        __assert("tobj.c", 0x723, "0");
        return 0xc;
    }
}

s32 HSD_TexCoord2Index(u32 x)
{
    switch (x) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 7;
    default:
        __assert("tobj.c", 0x749, "0");
        return 0;
    }
}

s32 HSD_TexMtx2Index(s32 x)
{
    switch (x) {
    case 30:
        return 0;
    case 33:
        return 1;
    case 36:
        return 2;
    case 39:
        return 3;
    case 42:
        return 4;
    case 45:
        return 5;
    case 48:
        return 6;
    case 51:
        return 7;
    case 54:
        return 8;
    case 57:
        return 9;
    case 60:
        return 10;
    default:
        HSD_Panic("tobj.c", 0x790, "specified texmtx id desn't exist.\n");
        return -1;
    }
}

s32 HSD_Index2TexMtx(u32 x)
{
    switch (x) {
    case 0:
        return 30;
    case 1:
        return 33;
    case 2:
        return 36;
    case 3:
        return 39;
    case 4:
        return 42;
    case 5:
        return 45;
    case 6:
        return 48;
    case 7:
        return 51;
    case 8:
        return 54;
    case 9:
        return 57;
    case 10:
        return 60;
    default:
        OSReport("texmtx index exceed hardware limit (%d).\n", x);
        HSD_Panic("tobj.c", 0x7b0, "");
        return 0x3c;
    }
}

#undef HSD_Index2TexMap
s32 HSD_Index2TexMap(u32 x)
{
    switch (x) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 7;
    default:
        __assert("tobj.c", 0x7f0, "0");
        return 0;
    }
}

void HSD_TObjRemoveAll(HSD_TObj* tobj)
{
    while (tobj) {
        HSD_TObj* next = tobj->next;
        hsdDelete(tobj);
        tobj = next;
    }
}

HSD_TObj* HSD_TObjGetNext(HSD_TObj* tobj)
{
    if (tobj == NULL) {
        return NULL;
    }
    return tobj->next;
}

void HSD_TObjInsertNext(HSD_TObj* tobj, HSD_TObj* n)
{
    if (tobj == NULL || n == NULL) {
        return;
    }
    n->next = tobj->next;
    tobj->next = n;
}

void HSD_TObjSetDefaultClass(HSD_ClassInfo* info)
{
    if (info) {
        __assert("tobj.c", 0, "hsdIsDescendantOf(info, &hsdTObj)");
    }
    default_class = info;
}

static inline HSD_ClassInfo* HSD_TObjGetDefaultClass(void)
{
    return default_class ? default_class : HSD_CLASS_INFO(&hsdTObj);
}
HSD_TObj* HSD_TObjAlloc(void)
{
    HSD_TObj* new = hsdNew(HSD_TObjGetDefaultClass());
    HSD_ASSERT(0x855, new);
    return new;
}

void HSD_TObjFree(HSD_TObj* tobj)
{
    if (tobj) {
        HSD_CLASS_METHOD(tobj)->destroy((HSD_Class*) tobj);
    }
}

void* HSD_TlutAlloc(void)
{
    void* tlut = hsdAllocMemPiece(0x10);
    if (!tlut) {
        __assert("tobj.c", 0x872, "tlut");
    }
    memset(tlut, 0, 0x10);
    return tlut;
}

void HSD_TlutRemove(HSD_Tlut* tlut)
{
    if (tlut) {
        hsdFreeMemPiece(tlut, 0x10);
    }
}

void* HSD_TObjTevAlloc(void)
{
    void* tev = hsdAllocMemPiece(0x20);
    if (!tev) {
        __assert("tobj.c", 0x89d, "tev");
    }
    memset(tev, 0, 0x20);
    return tev;
}

struct HSD_ImageDesc* HSD_ImageDescAlloc(void)
{
    void* idesc = hsdAllocMemPiece(0x18);
    if (!idesc) {
        __assert("tobj.c", 0x8c8, "idesc");
    }
    memset(idesc, 0, 0x18);
    return idesc;
}

void HSD_ImageDescFree(HSD_ImageDesc* idesc)
{
    hsdFreeMemPiece(idesc, 0x18);
}

void HSD_ImageDescCopyFromEFB(HSD_ImageDesc* idesc, u16 origx, u16 origy, u8 clear, s32 sync)
{
    if (!idesc) {
        return;
    }

    GXSetTexCopySrc(origx, origy, idesc->width, idesc->height);
    GXSetTexCopyDst(idesc->width, idesc->height, idesc->format, idesc->mipmap ? 1 : 0);
    if (clear) {
        HSD_StateSetZMode(1, 3, 1);
    }
    GXCopyTex(idesc->image_ptr, clear);
    if (sync) {
        GXPixModeSync();
        GXInvalidateTexAll();
    }
}

static int TObjInit(HSD_Class* o)
{
    s32 ret = HSD_PARENT_INFO(&hsdTObj)->init(o);
    if (ret >= 0) {
        ((HSD_TObj*) o)->anim_id = 0xFFFF;
        ret = 0;
    }
    return ret;
}

static inline void HSD_TObjTevRemove(void* tev)
{
    if (tev) {
        hsdFreeMemPiece(tev, 0x20);
    }
}
static void TObjRelease(HSD_Class* o)
{
    HSD_TObj* tobj = (HSD_TObj*) o;

    HSD_AObjRemove(tobj->aobj);
    HSD_TlutRemove(tobj->tlut);
    HSD_TObjTevRemove(tobj->tev);
    if (tobj->tluttbl) {
        s32 i;
        for (i = 0; tobj->tluttbl[i]; i++) {
            HSD_TlutRemove(tobj->tluttbl[i]);
        }
        HSD_Free(tobj->tluttbl);
    }

    HSD_PARENT_INFO(&hsdTObj)->release(o);
}

static void TObjAmnesia(HSD_ClassInfo* info)
{
    if (info == default_class) {
        default_class = NULL;
    }
    if (info == HSD_CLASS_INFO(&hsdTObj)) {
        TObjCurrent = NULL;
    }
    HSD_PARENT_INFO(&hsdTObj)->amnesia(info);
}

void TObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&hsdTObj), HSD_CLASS_INFO(&hsdObj),
                        "sysdolphin_base_library", "hsd_tobj", 0x4C, 0xAC);
    hsdTObj.parent.init = TObjInit;
    hsdTObj.parent.release = TObjRelease;
    hsdTObj.parent.amnesia = TObjAmnesia;
    hsdTObj.load = TObjLoad;
    hsdTObj.make_texp = (void*) TObjMakeTExp;
    hsdTObj.make_mtx = MakeTextureMtx;
    hsdTObj.update = TObjUpdateFunc;
}
