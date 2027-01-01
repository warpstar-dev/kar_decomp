#include "types.h"
#include "dolphin/gx/GXEnum.h"
#include "msl/float.h"
#include "msl/math.h"
#include "sysdolphin/baselib/util.h"
#include "sysdolphin/baselib/list.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx/GXStruct.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "dolphin/gx.h"
#include "msl/runtime.h"

#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/aobj.h"

static s32 lightmask_alpha;
static s32 lightmask_attnfunc;
static s32 lightmask_specular;
static s32 lightmask_diffuse;
static s32 nb_active_lights;
static HSD_SList* current_lights;
static HSD_LObjInfo* default_class;
static HSD_LObj* active_lights[MAX_GXLIGHT];

u32 HSD_LObjGetFlags(HSD_LObj* lobj)
{
    return lobj ? lobj->flags : 0;
}

void HSD_LObjSetFlags(HSD_LObj* lobj, u16 flags)
{
    if (lobj == NULL) {
        return;
    }
    lobj->flags |= flags;
}

void HSD_LObjClearFlags(HSD_LObj* lobj, u16 flags)
{
    if (lobj == NULL) {
        return;
    }
    lobj->flags &= ~flags;
}

s32 HSD_LObjGetLightMaskDiffuse(void)
{
    return lightmask_diffuse;
}

s32 HSD_LObjGetLightMaskAttnFunc(void)
{
    return lightmask_attnfunc;
}

s32 HSD_LObjGetLightMaskAlpha(void)
{
    return lightmask_alpha;
}

s32 HSD_LObjGetLightMaskSpecular(void)
{
    return lightmask_specular;
}

s32 HSD_LObjGetNbActive(void)
{
    return nb_active_lights;
}

HSD_LObj* HSD_LObjGetActiveByID(u32 id)
{
    s32 idx = HSD_LightID2Index(id);
    if (0 <= idx && idx < 9) {
        return active_lights[idx];
    } else {
        return NULL;
    }
}

HSD_LObj* HSD_LObjGetActiveByIndex(s32 idx)
{
    if (0 <= idx && idx < 8) {
        return active_lights[idx];
    } else {
        return NULL;
    }
}

static void LObjInfoInit(void);
/* HSD_LObjInfo for the light-object class: info_init pointer + zeroed rest. */

HSD_LObjInfo hsdLObj = { LObjInfoInit };

#define HSD_A_L_LITC_R 9
#define HSD_A_L_LITC_G 10
#define HSD_A_L_LITC_B 11
#define HSD_A_L_VIS 12
#define HSD_A_L_A0 13
#define HSD_A_L_A1 14
#define HSD_A_L_A2 15
#define HSD_A_L_K0 16
#define HSD_A_L_K1 17
#define HSD_A_L_K2 18
#define HSD_A_L_CUTOFF 19
#define HSD_A_L_REFDIST 20
#define HSD_A_L_REFBRIGHT 21
#define HSD_A_L_LITC_A 22

void LObjUpdateFunc(HSD_LObj* lobj, s32 type, HSD_ObjData* val)
{
    if (lobj == NULL) {
        return;
    }
    switch (type) {
    case HSD_A_L_VIS:
        if (val->fv >= 0.5) {
            lobj->flags &= ~LOBJ_HIDDEN;
        } else {
            lobj->flags |= LOBJ_HIDDEN;
        }
        break;
    case HSD_A_L_A0:
    case HSD_A_L_CUTOFF:
        if (lobj->flags & LOBJ_RAW_PARAM) {
            lobj->u.attn.a0 = val->fv;
        } else {
            lobj->u.spot.cutoff = val->fv;
        }
        break;
    case HSD_A_L_A1:
    case HSD_A_L_REFDIST:
        if (lobj->flags & LOBJ_RAW_PARAM) {
            lobj->u.attn.a1 = val->fv;
        } else {
            lobj->u.spot.ref_dist = val->fv;
        }
        break;
    case HSD_A_L_A2:
    case HSD_A_L_REFBRIGHT:
        if (lobj->flags & LOBJ_RAW_PARAM) {
            lobj->u.attn.a2 = val->fv;
        } else {
            lobj->u.spot.ref_br = val->fv;
        }
        break;
    case HSD_A_L_K0:
        if (lobj->flags & LOBJ_RAW_PARAM) {
            lobj->u.attn.k0 = val->fv;
        }
        break;
    case HSD_A_L_K1:
        if (lobj->flags & LOBJ_RAW_PARAM) {
            lobj->u.attn.k1 = val->fv;
        }
        break;
    case HSD_A_L_K2:
        if (lobj->flags & LOBJ_RAW_PARAM) {
            lobj->u.attn.k2 = val->fv;
        }
        break;
    case HSD_A_L_LITC_R:
        lobj->color.r = 255.0f *
            (val->fv <= 0.0f ? 0.0f :
             val->fv >= 1.0f ? 1.0f : val->fv);
        break;
    case HSD_A_L_LITC_G:
        lobj->color.g = 255.0f *
            (val->fv <= 0.0f ? 0.0f :
             val->fv >= 1.0f ? 1.0f : val->fv);
        break;
    case HSD_A_L_LITC_B:
        lobj->color.b = 255.0f *
            (val->fv <= 0.0f ? 0.0f :
             val->fv >= 1.0f ? 1.0f : val->fv);
        break;
    case HSD_A_L_LITC_A:
        lobj->color.a = 255.0f *
            (val->fv <= 0.0f ? 0.0f :
             val->fv >= 1.0f ? 1.0f : val->fv);
        break;
    }
}

static inline u32 HSD_LObjGetType(HSD_LObj* lobj)
{
    return lobj->flags & LOBJ_TYPE_MASK;
}

void HSD_LObjAnim(HSD_LObj* lobj)
{
    if (lobj != NULL) {
        HSD_AObjInterpretAnim(lobj->aobj, lobj, HSD_LOBJ_METHOD(lobj)->update);
        HSD_WObjInterpretAnim(HSD_LObjGetPositionWObj(lobj));
        HSD_WObjInterpretAnim(HSD_LObjGetInterestWObj(lobj));
    }
}

void HSD_LObjAnimAll(HSD_LObj* lobj)
{
    HSD_LObj* lp;

    if (lobj == NULL) {
        return;
    }

    for (lp = lobj; lp; lp = lp->next) {
        HSD_LObjAnim(lp);
    }
}

void HSD_LObjReqAnim(HSD_LObj* lobj, f32 startframe)
{
    if (lobj == NULL) {
        return;
    }

    HSD_AObjReqAnim(lobj->aobj, startframe);
    HSD_WObjReqAnim(HSD_LObjGetPositionWObj(lobj), startframe);
    HSD_WObjReqAnim(HSD_LObjGetInterestWObj(lobj), startframe);
}

void HSD_LObjReqAnimAll(HSD_LObj* lobj, f32 startframe)
{
    HSD_LObj* lp;

    if (lobj == NULL) {
        return;
    }

    for (lp = lobj; lp; lp = lp->next) {
        HSD_LObjReqAnim(lp, startframe);
    }
}

static inline void HSD_LObjClearActive(void)
{
    int i;

    for (i = 0; i < MAX_GXLIGHT; i++) {
        active_lights[i] = NULL;
    }
    nb_active_lights = 0;
}

static inline void HSD_LObjRef(HSD_LObj* lobj)
{
    if (lobj != NULL) {
        ref_INC(lobj);
    }
}

static inline void HSD_LObjUnrefThis(HSD_LObj* lobj)
{
    if (lobj != NULL && ref_DEC(lobj)) {
        hsdDelete(lobj);
    }
}

static inline void HSD_LObjSetPositionWObj(HSD_LObj* lobj, HSD_WObj* wobj)
{
    if (lobj == NULL) {
        return;
    }
    HSD_WObjUnref(lobj->position);
    lobj->position = wobj;
}

static inline void HSD_LObjSetInterestWObj(HSD_LObj* lobj, HSD_WObj* wobj)
{
    if (lobj == NULL) {
        return;
    }
    HSD_WObjUnref(lobj->interest);
    lobj->interest = wobj;
}

static inline void HSD_LObjSetSpot(HSD_LObj* lobj, f32 cutoff, s32 point_func)
{
    if (lobj != NULL) {
        lobj->u.point.cutoff = cutoff;
        lobj->u.point.point_func = point_func;
    }
}

static inline void HSD_LObjSetDistAttn(HSD_LObj* lobj, f32 ref_dist, f32 ref_br, s32 dist_func)
{
    if (lobj != NULL) {
        lobj->u.point.ref_dist = ref_dist;
        lobj->u.point.ref_br = ref_br;
        lobj->u.point.dist_func = dist_func;
    }
}

static inline void HSD_LObjSetAttnA(HSD_LObj* lobj, f32 a0, f32 a1, f32 a2)
{
    if (lobj == NULL) {
        return;
    }
    lobj->u.attn.a0 = a0;
    lobj->u.attn.a1 = a1;
    lobj->u.attn.a2 = a2;
}

static inline void HSD_LObjSetAttnK(HSD_LObj* lobj, f32 k0, f32 k1, f32 k2)
{
    if (lobj == NULL) {
        return;
    }
    lobj->u.attn.k0 = k0;
    lobj->u.attn.k1 = k1;
    lobj->u.attn.k2 = k2;
}

static inline void HSD_LObjSetAttn(HSD_LObj* lobj, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2)
{
    HSD_LObjSetAttnA(lobj, a0, a1, a2);
    HSD_LObjSetAttnK(lobj, k0, k1, k2);
}

void HSD_LObjGetLightVector(HSD_LObj* lobj, Vec3* dir)
{
    Vec3 position = { 0.0f, 0.0f, 0.0f };
    Vec3 interest = { 0.0f, 0.0f, 0.0f };

    if (lobj == NULL) {
        return;
    }

    HSD_LObjGetPosition(lobj, &position);
    HSD_LObjGetInterest(lobj, &interest);
    PSVECSubtract(&interest, &position, dir);
    if (vec_normalize_check(dir, dir)) {
        dir->x = 0.0f;
        dir->y = 0.0f;
        dir->z = 1.0f;
    }
}

void HSD_LObjSetup(HSD_LObj* lobj, GXColor color, f32 shininess)
{
    f32 k0 = shininess;

    if (lobj->flags & LOBJ_HIDDEN || HSD_LObjGetType(lobj) == LOBJ_AMBIENT) {
        return;
    }

    if ((lobj->flags & (LOBJ_DIFFUSE | LOBJ_ALPHA)) != 0) {
        if (lobj->hw_color.r != color.r || lobj->hw_color.g != color.g ||
            lobj->hw_color.b != color.b || lobj->hw_color.a != color.a)
        {
            GXInitLightColor(&lobj->lightobj, color);
            lobj->hw_color = color;
            lobj->flags |= LOBJ_DIFF_DIRTY;
        }

        if (lobj->flags & LOBJ_DIFF_DIRTY) {
            GXLoadLightObjImm(&lobj->lightobj, lobj->id);
            lobj->flags &= ~LOBJ_DIFF_DIRTY;
        }
    }

    if (lobj->spec_id != 0) {
        if (lobj->shininess != shininess) {
            lobj->shininess = shininess;
            k0 *= 0.5f;
            GXInitLightAttn(&lobj->spec_lightobj, 0.0f, 0.0f, 1.0f, k0, 0.0f,
                            1.0f - k0);
            lobj->flags |= LOBJ_SPEC_DIRTY;
        }

        if (lobj->flags & LOBJ_SPEC_DIRTY) {
            GXLoadLightObjImm(&lobj->spec_lightobj, lobj->spec_id);
            lobj->flags &= ~LOBJ_SPEC_DIRTY;
        }
    }
}

void HSD_LObjSetupSpecularInit(MtxPtr pmtx)
{
    s32 num;
    int i;
    Vec3 cdir;
    Vec3 jpos;

    jpos.x = pmtx[0][3];
    jpos.y = pmtx[1][3];
    jpos.z = pmtx[2][3];
    if (vec_normalize_check(&jpos, &cdir)) {
        cdir.x = 0.0f;
        cdir.y = 0.0f;
        cdir.z = -1.0f;
    }

    num = HSD_LObjGetNbActive();
    for (i = 0; i < num; i++) {
        Vec3 half, ldir;
        HSD_LObj* lobj = HSD_LObjGetActiveByIndex(i);

        if (lobj->spec_id == 0) {
            continue;
        }

        switch (HSD_LObjGetType(lobj)) {
        case LOBJ_POINT:
        case LOBJ_SPOT:
            PSVECSubtract(&jpos, &lobj->lvec, &ldir);
            if (vec_normalize_check(&ldir, &ldir) == 0) {
                PSVECAdd(&ldir, &cdir, &half);
            } else {
                half.x = 0.0f;
                half.y = 0.0f;
                half.z = 1.0f;
                goto set;
            }
            break;

        case LOBJ_INFINITE:
            PSVECAdd(&lobj->lvec, &cdir, &half);
            break;

        default:
            HSD_ASSERT(634, 0);
        }
        if (vec_normalize_check(&half, &half)) {
            half.x = 0.0f;
            half.y = 0.0f;
            half.z = 1.0f;
        }
    set:
        GXInitLightDir(&lobj->spec_lightobj, half.x, half.y, half.z);
        lobj->flags |= LOBJ_SPEC_DIRTY;
    }
}

static inline void HSD_LObjSetActive(HSD_LObj** lights, HSD_LObj* lobj)
{
    s32 idx;

    if (HSD_LObjGetType(lobj) == LOBJ_AMBIENT) {
        idx = MAX_GXLIGHT - 1;
        if (lights[idx]) {
            return;
        }
    } else {
        idx = nb_active_lights++;
    }
    active_lights[idx] = lobj;
    lobj->id = HSD_Index2LightID(idx);
}

static inline void setup_infinite_lightobj(HSD_LObj* lobj, MtxPtr vmtx)
{
    Vec3 lpos;

    HSD_LObjGetPosition(lobj, &lpos);
    lpos.x *= 1048576.0f;
    lpos.y *= 1048576.0f;
    lpos.z *= 1048576.0f;
    PSMTXMultVec(vmtx, &lpos, &lpos);
    if (lobj->flags & LOBJ_DIFFUSE) {
        GXInitLightPos(&lobj->lightobj, lpos.x, lpos.y, lpos.z);
        GXInitLightAttn(&lobj->lightobj, 1.0f, 0.0f,
                        0.0f, 1.0f, 0.0f,
                        0.0f);
    }
    if (lobj->flags & LOBJ_SPECULAR) {
        GXInitLightPos(&lobj->spec_lightobj, lpos.x, lpos.y, lpos.z);
    }
}

static inline void setup_point_lightobj(HSD_LObj* lobj, Mtx mtx)
{
    Vec3 lpos;

    GXInitLightColor(&lobj->lightobj, lobj->color);
    lobj->hw_color = lobj->color;
    HSD_LObjGetPosition(lobj, &lpos);
    PSMTXMultVec(mtx, &lpos, &lpos);
    GXInitLightPos(&lobj->lightobj, lpos.x, lpos.y, lpos.z);
    GXInitLightPos(&lobj->spec_lightobj, lpos.x, lpos.y, lpos.z);
    if (lobj->flags & LOBJ_RAW_PARAM) {
        GXInitLightAttn(&lobj->lightobj, 1.0f, 0.0f,
                        0.0f, lobj->u.attn.k0, lobj->u.attn.k1,
                        lobj->u.attn.k2);
    } else {
        f32 ref_br;
        f32 cutoff;
        s32 dist_func;

        cutoff = lobj->u.point.ref_dist;
        ref_br = lobj->u.point.ref_br;
        dist_func = lobj->u.point.dist_func;

        if (cutoff < FLT_EPSILON) {
            cutoff = FLT_EPSILON;
        }
        if (ref_br < FLT_EPSILON) {
            ref_br = FLT_EPSILON;
        }
        GXInitLightDistAttn(&lobj->lightobj, cutoff, ref_br, dist_func);
        GXInitLightSpot(&lobj->lightobj, 0.0f, 0);
        GXInitLightDistAttn(&lobj->spec_lightobj, cutoff, ref_br, dist_func);
    }
}

static inline void setup_spot_lightobj(HSD_LObj* lobj, Mtx mtx)
{
    Vec3 lpos;
    Vec3 ldir;

    HSD_LObjGetPosition(lobj, &lpos);
    PSMTXMultVec(mtx, &lpos, &lpos);
    HSD_LObjGetLightVector(lobj, &ldir);
    PSMTXMultVecSR(mtx, &ldir, &ldir);
    PSVECNormalize(&ldir, &ldir);
    GXInitLightPos(&lobj->lightobj, lpos.x, lpos.y, lpos.z);
    GXInitLightPos(&lobj->spec_lightobj, lpos.x, lpos.y, lpos.z);
    GXInitLightDir(&lobj->lightobj, ldir.x, ldir.y, ldir.z);
    if (lobj->flags & LOBJ_RAW_PARAM) {
        GXInitLightAttn(&lobj->lightobj, lobj->u.attn.a0, lobj->u.attn.a1,
                        lobj->u.attn.a2, lobj->u.attn.k0, lobj->u.attn.k1,
                        lobj->u.attn.k2);
    } else {
        f32 ref_br;
        f32 ref_dist;
        f32 cutoff;
        s32 spot_func;
        s32 dist_func;

        ref_dist = lobj->u.spot.ref_dist;
        ref_br = lobj->u.spot.ref_br;
        cutoff = lobj->u.spot.cutoff;
        spot_func = lobj->u.spot.spot_func;
        dist_func = lobj->u.spot.dist_func;

        if (ref_dist < FLT_EPSILON) {
            ref_dist = FLT_EPSILON;
        }
        if (ref_br < FLT_EPSILON) {
            ref_br = FLT_EPSILON;
        }
        GXInitLightDistAttn(&lobj->lightobj, ref_dist, ref_br, dist_func);
        GXInitLightDistAttn(&lobj->spec_lightobj, ref_dist, ref_br, dist_func);
        GXInitLightSpot(&lobj->lightobj, cutoff, spot_func);
    }
}

static inline void setup_diffuse_lightobj(HSD_LObj* lobj)
{
    GXInitLightColor(&lobj->lightobj, lobj->color);
    lobj->hw_color = lobj->color;
    lobj->flags |= LOBJ_DIFF_DIRTY;

    switch (HSD_LObjGetType(lobj)) {
    case LOBJ_SPOT:
    case LOBJ_POINT:
        lightmask_attnfunc |= lobj->id;
        break;
    case LOBJ_INFINITE:
        break;
    default:
        HSD_ASSERT(664, 0);
    }

    if (lobj->flags & LOBJ_DIFFUSE) {
        lightmask_diffuse |= lobj->id;
    }

    if (lobj->flags & LOBJ_ALPHA) {
        lightmask_alpha |= lobj->id;
    }
}

/* A plain static (as in Melee's lobj.c), not static inline: compiled where it is defined, so its 50.0f takes its pool
 * slot ahead of setup_infinite_lightobj's 1048576.0f although both inline into HSD_LObjSetupInit in the other order;
 * the unreferenced out-of-line copy is stripped by mwld. */
static void setup_spec_lightobj(HSD_LObj* lobj, Mtx mtx, s32 spec_id)
{
    f32 x;

    lobj->spec_id = spec_id;
    if (spec_id != 0) {
        GXInitLightColor(&lobj->spec_lightobj, lobj->color);
        lobj->shininess = 50.0f;

        x = lobj->shininess;
        x *= 0.5f;
        GXInitLightAttn(&lobj->spec_lightobj, 0.0f, 0.0f,
                        1.0f, x, 0.0f, 1.0f - x);
        switch (HSD_LObjGetType(lobj)) {
        case LOBJ_POINT:
        case LOBJ_SPOT:
            HSD_LObjGetPosition(lobj, &lobj->lvec);
            PSMTXMultVec(mtx, &lobj->lvec, &lobj->lvec);
            break;
        case LOBJ_INFINITE:
            HSD_LObjGetLightVector(lobj, &lobj->lvec);
            PSMTXMultVecSR(mtx, &lobj->lvec, &lobj->lvec);
            PSVECNormalize(&lobj->lvec, &lobj->lvec);
            break;
        default:
            HSD_ASSERT(704, 0);
        }
        lobj->flags |= LOBJ_SPEC_DIRTY;
        lightmask_specular |= spec_id;
    }
}

static inline HSD_LObj* GetIdxL(HSD_LObj** l, s32 idx)
{
    if (0 <= idx && idx < MAX_GXLIGHT - 1) {
        return l[idx];
    } else {
        return NULL;
    }
}

/* no code of its own: vmtx is assigned again from the accessor's parameter for the register use of the final loop */
static inline MtxPtr swapm(MtxPtr m, MtxPtr* pv) { return (*pv = (MtxPtr)(s32)m, m); }
#pragma push
#pragma always_inline on
static inline void LObjSetupInit_inl(HSD_CObj* cobj, s32* pi, s32* pnum, s32* pidx, HSD_SList** plist, HSD_LObj** plobj, u32* pflags, u32* ptype, s32* pref_type)
{
#define i (*pi)
#define num (*pnum)
#define idx (*pidx)
#define list (*plist)
#define lobj (*plobj)

    MtxPtr vmtx;
    HSD_LObj** lights = active_lights;
    lightmask_diffuse = 0;
    list = current_lights;
    vmtx = cobj->view_mtx;

    lights[0] = NULL;
    lights[1] = NULL;
    lights[2] = NULL;
    lights[3] = NULL;
    lights[4] = NULL;
    lights[5] = NULL;
    lights[6] = NULL;
    lights[7] = NULL;
    lights[8] = NULL;
    lightmask_specular = 0;
    lightmask_attnfunc = 0;
    lightmask_alpha = 0;
    nb_active_lights = 0;
    idx = 0;

    for (; idx < MAX_GXLIGHT - 1 && list; list = list->next) {
        lobj = list->data;

        if (lobj == NULL) {
            continue;
        }

        (*pflags) = lobj->flags;

        if ((*pflags) & LOBJ_HIDDEN) {
            continue;
        }

        (*ptype) = HSD_LObjGetType(lobj);
        (*pref_type) = (*pflags) & (LOBJ_DIFFUSE | LOBJ_SPECULAR | LOBJ_ALPHA);

        if ((*pref_type) == 0) {
            continue;
        }

        HSD_LObjSetActive(lights, lobj);
        idx = HSD_LObjGetNbActive();

        lobj->spec_id = 0;

        switch ((*ptype)) {
        case LOBJ_INFINITE:
            setup_infinite_lightobj(lobj, vmtx);
            break;
        case LOBJ_POINT:
            setup_point_lightobj(lobj, vmtx);
            break;
        case LOBJ_SPOT:
            setup_spot_lightobj(lobj, vmtx);
            break;
        case LOBJ_AMBIENT:
            continue;
        }

        if ((*pref_type) & (LOBJ_DIFFUSE | LOBJ_ALPHA)) {
            setup_diffuse_lightobj(lobj);
        } else if ((*pref_type) & LOBJ_SPECULAR) {
            setup_spec_lightobj(lobj, vmtx, lobj->id);
        }
    }

    if (!HSD_LObjGetActiveByID(GX_MAX_LIGHT)) {
        for (; list; list = list->next) {
            lobj = list->data;

            if (lobj == NULL) {
                continue;
            }
            (*pflags) = lobj->flags;
            if ((*pflags) & LOBJ_HIDDEN) {
                continue;
            }
            if (HSD_LObjGetType(lobj) != LOBJ_AMBIENT) {
                continue;
            }
            if (!((*pflags) & (LOBJ_DIFFUSE | LOBJ_ALPHA))) {
                continue;
            }
            HSD_LObjSetActive(lights, lobj);
            break;
        }
    }

    num = HSD_LObjGetNbActive();
    for (i = 0; idx < MAX_GXLIGHT - 1 && i < num; i++) {
        lobj = GetIdxL(lights, i);

        if (lobj == NULL) {
            continue;
        }
        if (!(lobj->flags & LOBJ_SPECULAR)) {
            continue;
        }
        if (!(lobj->flags & (LOBJ_DIFFUSE | LOBJ_ALPHA))) {
            continue;
        }
        setup_spec_lightobj(lobj, swapm(vmtx, &vmtx), HSD_Index2LightID(idx++));
    }

    for (i = 0; i < num; i++) {
        lobj = GetIdxL(lights, i);

        if (lobj == NULL) {
            continue;
        }
        HSD_LObjSetup(lobj, lobj->color, lobj->shininess);
    }
}
#undef i
#undef num
#undef idx
#undef list
#undef lobj

void HSD_LObjSetupInit(HSD_CObj* cobj)
{
    s32 i;
    s32 num;
    s32 idx;
    HSD_SList* list;
    HSD_LObj* lobj;
    u32 flags;
    u32 type;
    s32 ref_type;

    LObjSetupInit_inl(cobj, &i, &num, &idx, &list, &lobj, &flags, &type, &ref_type);
}
#pragma pop

void HSD_LObjAddCurrent(HSD_LObj* lobj)
{
    HSD_SList* node;
    HSD_SList** p;

    if (lobj != NULL) {
        node = current_lights;
        while (node != NULL) {
            if (node->data == lobj) {
                HSD_LObjDeleteCurrent(lobj);
                break;
            }
            node = node->next;
        }
        HSD_LObjRef(lobj);
        for (p = &current_lights; *p != NULL; p = &(*p)->next) {
            if (HSD_LObjGetPriority((*p)->data) > HSD_LObjGetPriority(lobj)) {
                break;
            }
        }
        *p = HSD_SListAllocAndPrepend(*p, lobj);
    }
}

void HSD_LObjDeleteCurrent(HSD_LObj* lobj)
{
    if (lobj != NULL) {
        HSD_SList** p;
        for (p = &current_lights; *p != NULL; p = &(*p)->next) {
            if ((*p)->data == lobj) {
                int i;
                for (i = 0; i < MAX_GXLIGHT; i++) {
                    if (lobj == active_lights[i]) {
                        active_lights[i] = NULL;
                    }
                }
                *p = HSD_SListRemove(*p);
                HSD_LObjUnrefThis(lobj);
                return;
            }
        }
    }
}

void HSD_LObjDeleteCurrentAll(HSD_LObj* lobj)
{
    if (lobj != NULL) {
        while (lobj != NULL) {
            HSD_LObjDeleteCurrent(lobj);
            lobj = lobj->next;
        }
        return;
    }
    HSD_LObjClearActive();
    while (current_lights != NULL) {
        HSD_LObj* lp = current_lights->data;

        HSD_LObjUnrefThis(lp);
        current_lights = HSD_SListRemove(current_lights);
    }
}

void HSD_LObjSetCurrentAll(HSD_LObj* lobj)
{
    HSD_LObj* cur;

    HSD_LObjDeleteCurrentAll(NULL);
    for (cur = lobj; cur != NULL; cur = cur->next) {
        HSD_LObjAddCurrent(cur);
    }
}

HSD_LObj* HSD_LObjGetCurrentByType(u16 flags)
{
    u32 type = flags & LOBJ_TYPE_MASK;
    HSD_SList* cur = current_lights;
    while (cur != NULL) {
        HSD_LObj* lobj = cur->data;
        if (type == (lobj->flags & LOBJ_TYPE_MASK)) {
            return lobj;
        }
        cur = cur->next;
    }
    return NULL;
}

u32 HSD_LightID2Index(s32 id)
{
    u32 index;
    switch (id) {
    case 1:
        index = 0;
        break;
    case 2:
        index = 1;
        break;
    case 4:
        index = 2;
        break;
    case 8:
        index = 3;
        break;
    case 16:
        index = 4;
        break;
    case 32:
        index = 5;
        break;
    case 64:
        index = 6;
        break;
    case 128:
        index = 7;
        break;
    case 256:
        index = 8;
        break;
    default:
        HSD_ASSERT(1192, 0);
        break;
    }
    return index;
}

s32 HSD_Index2LightID(u32 index)
{
    switch (index) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 4;
    case 3:
        return 8;
    case 4:
        return 16;
    case 5:
        return 32;
    case 6:
        return 64;
    case 7:
        return 128;
    case 8:
        return 256;
    default:
        return 0;
    }
}

void HSD_LObjRemoveAll(HSD_LObj* lobj)
{
    HSD_LObj* next;
    HSD_LObj* cur;

    cur = lobj;
    while (cur != NULL) {
        next = cur->next;
        HSD_LObjDeleteCurrent(cur);
        HSD_LObjUnrefThis(cur);
        cur = next;
    }
}

void HSD_LObjSetColor(HSD_LObj* lobj, GXColor color)
{
    lobj->color = color;
}

void HSD_LObjGetColor(HSD_LObj* lobj, GXColor* color)
{
    *color = lobj->color;
}

void HSD_LObjSetPosition(HSD_LObj* lobj, Vec3* position)
{
    HSD_ASSERT(1391, lobj);
    if (lobj->position == NULL) {
        lobj->position = HSD_WObjAlloc();
        HSD_ASSERT(1394, lobj->position);
    }
    HSD_WObjSetPosition(lobj->position, position);
}

BOOL HSD_LObjGetPosition(HSD_LObj* lobj, Vec3* position)
{
    if (lobj != NULL && lobj->position != NULL) {
        HSD_WObjGetPosition(lobj->position, position);
        return TRUE;
    }
    return FALSE;
}

void HSD_LObjSetInterest(HSD_LObj* lobj, Vec3* interest)
{
    HSD_ASSERT(1427, lobj);
    if (lobj->interest == NULL) {
        lobj->interest = HSD_WObjAlloc();
        HSD_ASSERT(1430, lobj->interest);
    }
    HSD_WObjSetPosition(lobj->interest, interest);
}

BOOL HSD_LObjGetInterest(HSD_LObj* lobj, Vec3* interest)
{
    if (lobj != NULL && lobj->interest != NULL) {
        HSD_WObjGetPosition(lobj->interest, interest);
        return TRUE;
    }
    return FALSE;
}

/* Not in the DOL (dead-stripped: KAR keeps only the copy HSD_LObjLoadDesc inlines, below), but compiled here
 * like in Melee's lobj.c, which is why "new" comes before LObjLoad's "" in lobj.c's .sdata. */
void HSD_LObjSetDefaultClass(HSD_LObjInfo* info)
{
    if (info != NULL) {
        HSD_ASSERT(1485, hsdIsDescendantOf(info, &hsdLObj));
    }
    default_class = info;
}

HSD_LObj* HSD_LObjAlloc(void)
{
    HSD_LObj* new = hsdNew(HSD_CLASS_INFO(default_class ? default_class : &hsdLObj));
    HSD_ASSERT(1500, new);
    return new;
}

HSD_WObj* HSD_LObjGetPositionWObj(HSD_LObj* lobj)
{
    if (lobj != NULL) {
        return lobj->position;
    }
    return NULL;
}

HSD_WObj* HSD_LObjGetInterestWObj(HSD_LObj* lobj)
{
    if (lobj != NULL) {
        return lobj->interest;
    }
    return NULL;
}

static int LObjLoad(HSD_LObj* lobj, HSD_LightDesc* ldesc)
{
    HSD_LObjSetColor(lobj, ldesc->color);
    HSD_LObjSetFlags(lobj, ldesc->flags);
    switch (ldesc->flags & LOBJ_TYPE_MASK) {
    case LOBJ_AMBIENT:
        break;
    case LOBJ_INFINITE:
        HSD_LObjSetPositionWObj(lobj, HSD_WObjLoadDesc(ldesc->position));
        break;
    case LOBJ_POINT:
        HSD_LObjSetPositionWObj(lobj, HSD_WObjLoadDesc(ldesc->position));
        if (ldesc->attnflags & 1) {
            HSD_LObjSetFlags(lobj, LOBJ_RAW_PARAM);
            HSD_LObjSetAttnK(lobj, ldesc->u.attn->k0, ldesc->u.attn->k1, ldesc->u.attn->k2);
        } else {
            HSD_LObjSetDistAttn(lobj, ldesc->u.point->ref_dist, ldesc->u.point->ref_br,
                                ldesc->u.point->dist_func);
        }
        break;
    case LOBJ_SPOT:
        HSD_LObjSetPositionWObj(lobj, HSD_WObjLoadDesc(ldesc->position));
        HSD_LObjSetInterestWObj(lobj, HSD_WObjLoadDesc(ldesc->interest));
        if (ldesc->attnflags & 1) {
            HSD_LObjSetFlags(lobj, LOBJ_RAW_PARAM);
            HSD_LObjSetAttn(lobj, ldesc->u.attn->a0, ldesc->u.attn->a1, ldesc->u.attn->a2,
                            ldesc->u.attn->k0, ldesc->u.attn->k1, ldesc->u.attn->k2);
        } else {
            HSD_LObjSetDistAttn(lobj, ldesc->u.spot->ref_dist, ldesc->u.spot->ref_br,
                                ldesc->u.spot->dist_func);
            HSD_LObjSetSpot(lobj, ldesc->u.spot->cutoff, ldesc->u.spot->spot_func);
        }
        break;
    default:
        OSReport("unexpected lightdesc flags (%x)\n", ldesc->flags);
        HSD_PANIC(1632, "");
        break;
    }
    return 0;
}

HSD_LObj* HSD_LObjLoadDesc(HSD_LightDesc* ldesc)
{
    HSD_LObj *top, **p = &top;

    for (; ldesc; ldesc = ldesc->next) {
        HSD_ClassInfo* info;

        if (!ldesc->class_name ||
            !(info = hsdSearchClassInfo(ldesc->class_name)))
        {
            *p = HSD_LObjAlloc();
        } else {
            *p = hsdNew(info);
            HSD_ASSERT(1666, *p);
        }
        HSD_LOBJ_METHOD(*p)->load(*p, ldesc);
        p = &(*p)->next;
    }
    *p = NULL;

    return top;
}

void HSD_LObjAddAnim(HSD_LObj* lobj, HSD_LightAnim* lanim)
{
    if (lobj == NULL) {
        return;
    }

    if (lanim != NULL) {
        if (lobj->aobj) {
            HSD_AObjRemove(lobj->aobj);
        }
        lobj->aobj = HSD_AObjLoadDesc(lanim->aobjdesc);
        HSD_WObjAddAnim(HSD_LObjGetPositionWObj(lobj), lanim->position_anim);
        HSD_WObjAddAnim(HSD_LObjGetInterestWObj(lobj), lanim->interest_anim);
    }
}

#define next_p(p) ((p) != NULL ? (p)->next : NULL)

void HSD_LObjAddAnimAll(HSD_LObj* lobj, HSD_LightAnim* lanim)
{
    HSD_LObj* lp;
    HSD_LightAnim* la;

    if (lobj == NULL) {
        return;
    }

    for (lp = lobj, la = lanim; lp; lp = next_p(lp), la = next_p(la)) {
        HSD_LObjAddAnim(lp, la);
    }
}

static void LObjRelease(HSD_LObj* lobj)
{
    HSD_AObjRemove(lobj->aobj);
    HSD_WObjUnref(HSD_LObjGetPositionWObj(lobj));
    HSD_WObjUnref(HSD_LObjGetInterestWObj(lobj));

    HSD_OBJECT_PARENT_INFO(&hsdLObj)->release((HSD_Class*) lobj);
}

static void LObjAmnesia(HSD_ClassInfo* info)
{
    if (info == (HSD_ClassInfo*) default_class) {
        default_class = NULL;
    }
    if (info == HSD_CLASS_INFO(&hsdLObj)) {
        current_lights = NULL;
    }
    HSD_OBJECT_PARENT_INFO(&hsdLObj)->amnesia(info);
}

static void LObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&hsdLObj), HSD_CLASS_INFO(&hsdObj), "sysdolphin_base_library", "hsd_lobj", 0x44, 0xD4);
    HSD_CLASS_INFO(&hsdLObj)->release = (void (*)(HSD_Class*)) LObjRelease;
    HSD_CLASS_INFO(&hsdLObj)->amnesia = LObjAmnesia;
    HSD_LOBJ_INFO(&hsdLObj)->load = LObjLoad;
    HSD_LOBJ_INFO(&hsdLObj)->update = (HSD_ObjUpdateFunc) LObjUpdateFunc;
}
