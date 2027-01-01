#include "types.h"
#include "sysdolphin/baselib/forward.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/class.h"

#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/state.h"

static HSD_TObj* tobj_shadows;
static HSD_TObj* tobj_toon;
static HSD_MObj* current_mobj;
static HSD_ClassInfo* default_class;

static void MObjInfoInit(void);
HSD_MObjInfo hsdMObj = { { MObjInfoInit } };

void HSD_MObjSetCurrent(HSD_MObj* mobj)
{
    current_mobj = mobj;
}

void HSD_MObjSetFlags(HSD_MObj* mobj, u32 flags)
{
    if (mobj != NULL) {
        mobj->rendermode |= flags;
    }
}

void HSD_MObjClearFlags(HSD_MObj* mobj, u32 flags)
{
    if (mobj != NULL) {
        mobj->rendermode &= ~flags;
    }
}

void HSD_MObjRemoveAnimByFlags(HSD_MObj* mobj, u32 flags)
{
    if (mobj == NULL) {
        return;
    }

    if (flags & 4) {
        HSD_AObjRemove(mobj->aobj);
        mobj->aobj = NULL;
    }
    if (flags & 0x10) {
        HSD_TObjRemoveAnimAll(mobj->tobj);
    }
}

void HSD_MObjAddAnim(HSD_MObj* mobj, HSD_MatAnim* matanim)
{
    if (mobj == NULL) {
        return;
    }

    if (matanim != NULL) {
        if (mobj->aobj != NULL) {
            HSD_AObjRemove(mobj->aobj);
        }
        mobj->aobj = HSD_AObjLoadDesc(matanim->aobjdesc);
        HSD_TObjAddAnimAll(mobj->tobj, matanim->texanim);
    }
}

void HSD_MObjReqAnimByFlags(HSD_MObj* mobj, f32 startframe, u32 flags)
{
    if (mobj == NULL) {
        return;
    }
    if (flags & 4) {
        HSD_AObjReqAnim(mobj->aobj, startframe);
    }
    HSD_TObjReqAnimAllByFlags(mobj->tobj, startframe, flags);
}

#define CLAMP01(x) ((x) <= 0.0F ? 0.0F : (x) >= 1.0F ? 1.0F : (x))
#define TOU8(x) (u8) (255.0F * CLAMP01(x))

static void MObjUpdateFunc(void* obj, int type, HSD_ObjData* val)
{
    HSD_MObj* mobj = obj;

    if (mobj == NULL) {
        return;
    }

    switch (type) {
    case 1:
        if (mobj->mat != NULL) {
            mobj->mat->ambient.r = TOU8(val->fv);
        }
        break;
    case 2:
        if (mobj->mat != NULL) {
            mobj->mat->ambient.g = TOU8(val->fv);
        }
        break;
    case 3:
        if (mobj->mat != NULL) {
            mobj->mat->ambient.b = TOU8(val->fv);
        }
        break;
    case 4:
        if (mobj->mat != NULL) {
            mobj->mat->diffuse.r = TOU8(val->fv);
        }
        break;
    case 5:
        if (mobj->mat != NULL) {
            mobj->mat->diffuse.g = TOU8(val->fv);
        }
        break;
    case 6:
        if (mobj->mat != NULL) {
            mobj->mat->diffuse.b = TOU8(val->fv);
        }
        break;
    case 10:
        if (mobj->mat != NULL) {
            mobj->mat->alpha = CLAMP01(1.0F - val->fv);
        }
        break;
    case 7:
        if (mobj->mat != NULL) {
            mobj->mat->specular.r = TOU8(val->fv);
        }
        break;
    case 8:
        if (mobj->mat != NULL) {
            mobj->mat->specular.g = TOU8(val->fv);
        }
        break;
    case 9:
        if (mobj->mat != NULL) {
            mobj->mat->specular.b = TOU8(val->fv);
        }
        break;
    case 11:
        if (mobj->pe != NULL) {
            mobj->pe->ref0 = TOU8(val->fv);
        }
        break;
    case 12:
        if (mobj->pe != NULL) {
            mobj->pe->ref1 = TOU8(val->fv);
        }
        break;
    case 13:
        if (mobj->pe != NULL) {
            mobj->pe->dst_alpha = TOU8(val->fv);
        }
        break;
    }
}

void HSD_MObjAnim(HSD_MObj* mobj)
{
    if (mobj == NULL) {
        return;
    }
    HSD_AObjInterpretAnim(mobj->aobj, mobj, HSD_MOBJ_METHOD(mobj)->update);
    HSD_TObjAnimAll(mobj->tobj);
}

static int MObjLoad(HSD_MObj* mobj, HSD_MObjDesc* desc)
{
    mobj->rendermode = desc->rendermode;
    mobj->tobj = HSD_TObjLoadDesc(desc->texdesc);
    mobj->mat = HSD_MaterialAlloc();
    memcpy(mobj->mat, desc->mat, sizeof(HSD_Material));
    mobj->rendermode |= 0x1000;
    if (desc->pedesc != NULL) {
        mobj->pe = hsdAllocMemPiece(sizeof(HSD_PEDesc));
        memcpy(mobj->pe, desc->pedesc, sizeof(HSD_PEDesc));
    }
    mobj->aobj = NULL;
    return 0;
}

void HSD_MObjSetDefaultClass(HSD_ClassInfo* info)
{
    if (info != NULL) {
        if (!hsdIsDescendantOf(info, &hsdMObj.parent)) {
            __assert("mobj.c", 0x14e, "hsdIsDescendantOf(info, &hsdMObj)");
        }
    }
    default_class = info;
}

HSD_ClassInfo* HSD_MObjGetDefaultClass(void)
{
    return default_class ? default_class : &hsdMObj.parent;
}

HSD_MObj* HSD_MObjLoadDesc(HSD_MObjDesc* mobjdesc)
{
    if (mobjdesc) {
        HSD_MObj* mobj;
        HSD_ClassInfo* info;

        if (!mobjdesc->class_name ||
            !(info = hsdSearchClassInfo(mobjdesc->class_name)))
        {
            mobj = HSD_MObjAlloc();
        } else {
            mobj = hsdNew(info);
            if (mobj == NULL) {
                __assert("mobj.c", 0x175, "mobj");
            }
        }

        HSD_MOBJ_METHOD(mobj)->load(mobj, mobjdesc);
        HSD_MObjCompileTev(mobj);

        return mobj;
    } else {
        return NULL;
    }
}

#define TEXP_ZERO ((HSD_TExp*) 0)
#define TEXP_TEX ((HSD_TExp*) -1)
#define TEXP_RAS ((HSD_TExp*) -2)

HSD_TExp* MObjMakeTExp(HSD_MObj* mobj, HSD_TObj* tobj_top, HSD_TExp** list)
{
    static u8 var_texpAlphaOne = 0xFF;
    HSD_TExp *diff, *spec, *ext, *alpha;
    HSD_TExp *exp, *cnst;
    HSD_TObj *tobj, *toon = NULL;
    u32 done = 0;
    u32 diffuse_mode, alpha_mode;

    if (list == NULL) {
        __assert("mobj.c", 0x18b, "list");
    }
    *list = NULL;
    for (tobj = (HSD_TObj*) tobj_top; tobj != NULL; tobj = tobj->next) {
        if ((tobj->flags & 0xF) == 4) {
            toon = tobj;
        }
    }

    diffuse_mode = mobj->rendermode & 3;
    if (diffuse_mode == 0) {
        diffuse_mode = 1;
    }
    alpha_mode = mobj->rendermode & 0x6000;
    if (alpha_mode == 0) {
        alpha_mode = diffuse_mode << 13;
    }

    exp = HSD_TExpTev(list);
    if (mobj->rendermode & 4) {
        switch (diffuse_mode) {
        case 2:
            HSD_TExpColorOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpColorIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_1, TEXP_ZERO);
            break;
        default:
            cnst = HSD_TExpCnst(&mobj->mat->diffuse, HSD_TE_RGB, HSD_TE_U8, list);
            HSD_TExpColorOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpColorIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, cnst);
            break;
        }
        switch (alpha_mode) {
        case 0x4000:
            cnst = HSD_TExpCnst(&var_texpAlphaOne, HSD_TE_X, HSD_TE_U8, list);
            HSD_TExpAlphaOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpAlphaIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_X, cnst);
            break;
        default:
            cnst = HSD_TExpCnst(&mobj->mat->alpha, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpAlphaOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpAlphaIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_X, cnst);
            break;
        }
    } else {
        switch (diffuse_mode) {
        case 1:
            cnst = HSD_TExpCnst(&mobj->mat->diffuse, HSD_TE_RGB, HSD_TE_U8, list);
            HSD_TExpColorOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpColorIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, cnst);
            break;
        case 2:
            HSD_TExpOrder(exp, toon, GX_COLOR0A0);
            HSD_TExpColorOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpColorIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, toon ? TEXP_TEX : TEXP_RAS);
            break;
        default:
            cnst = HSD_TExpCnst(&mobj->mat->diffuse, HSD_TE_RGB, HSD_TE_U8, list);
            HSD_TExpOrder(exp, toon, GX_COLOR0A0);
            HSD_TExpColorOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpColorIn(exp, HSD_TE_RGB, toon ? TEXP_TEX : TEXP_RAS, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, cnst);
            break;
        }
        switch (alpha_mode) {
        case 0x2000:
            cnst = HSD_TExpCnst(&mobj->mat->alpha, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpAlphaOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpAlphaIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_X, cnst);
            break;
        case 0x4000:
            HSD_TExpOrder(exp, toon, GX_COLOR0A0);
            HSD_TExpAlphaOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpAlphaIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_A, TEXP_RAS);
            break;
        default:
            cnst = HSD_TExpCnst(&mobj->mat->alpha, HSD_TE_X, HSD_TE_F32, list);
            HSD_TExpOrder(exp, toon, GX_COLOR0A0);
            HSD_TExpAlphaOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpAlphaIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_A, TEXP_RAS, HSD_TE_X, cnst, HSD_TE_0, TEXP_ZERO);
            break;
        }
    }
    diff = exp;
    alpha = exp;

    for (tobj = (HSD_TObj*) tobj_top; tobj != NULL; tobj = tobj->next) {
        if ((tobj->flags & 0x50) && tobj->id != 0xFF) {
            HSD_TOBJ_METHOD(tobj)->make_texp(tobj, 0x50, done, &diff, &alpha, list);
        }
    }
    done |= 0x50;

    if (mobj->rendermode & 4) {
        HSD_TExp* exp2;
        if (alpha_mode & 0x4000) {
            exp2 = HSD_TExpTev(list);
            HSD_TExpOrder(exp2, NULL, GX_COLOR1A1);
            HSD_TExpColorOp(exp2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpColorIn(exp2, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, diff);
            HSD_TExpAlphaOp(exp2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpAlphaIn(exp2, HSD_TE_A, alpha, HSD_TE_0, TEXP_ZERO, HSD_TE_A, TEXP_RAS, HSD_TE_0, TEXP_ZERO);
            diff = exp2;
            alpha = exp2;
        }
        exp2 = HSD_TExpTev(list);
        if (toon != NULL) {
            HSD_TExpOrder(exp2, toon, GX_COLOR0A0);
            HSD_TExpColorOp(exp2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpColorIn(exp2, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, diff, HSD_TE_RGB, TEXP_TEX, HSD_TE_0, TEXP_ZERO);
        } else {
            HSD_TExpOrder(exp2, NULL, GX_COLOR0A0);
            HSD_TExpColorOp(exp2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpColorIn(exp2, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, diff, HSD_TE_RGB, TEXP_RAS, HSD_TE_0, TEXP_ZERO);
        }
        diff = exp2;
        if (alpha_mode & 0x4000) {
            HSD_TExpAlphaOp(exp2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpAlphaIn(exp2, HSD_TE_0, TEXP_ZERO, HSD_TE_A, alpha, HSD_TE_A, TEXP_RAS, HSD_TE_0, TEXP_ZERO);
        } else {
            HSD_TExpAlphaOp(exp2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
            HSD_TExpAlphaIn(exp2, HSD_TE_A, alpha, HSD_TE_0, TEXP_ZERO, HSD_TE_A, TEXP_RAS, HSD_TE_0, TEXP_ZERO);
        }
        alpha = exp2;
    }

    if (mobj->rendermode & 8) {
        cnst = HSD_TExpCnst(&mobj->mat->specular, HSD_TE_RGB, HSD_TE_U8, list);
        exp = HSD_TExpTev(list);
        HSD_TExpColorOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
        HSD_TExpColorIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, cnst);
        spec = exp;

        for (tobj = (HSD_TObj*) tobj_top; tobj != NULL; tobj = tobj->next) {
            if ((tobj->flags & 0x20) && tobj->id != 0xFF) {
                HSD_TOBJ_METHOD(tobj)->make_texp(tobj, 0x20, done, &spec, &alpha, list);
            }
        }
        done |= 0x20;

        exp = HSD_TExpTev(list);
        HSD_TExpOrder(exp, NULL, GX_COLOR1A1);
        HSD_TExpColorOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
        HSD_TExpColorIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, spec, HSD_TE_RGB, TEXP_RAS, HSD_TE_0, TEXP_ZERO);
        spec = exp;

        exp = HSD_TExpTev(list);
        HSD_TExpColorOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
        HSD_TExpColorIn(exp, HSD_TE_RGB, spec, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, diff);
        diff = exp;
    }

    ext = diff;

    for (tobj = (HSD_TObj*) tobj_top; tobj != NULL; tobj = tobj->next) {
        if ((tobj->flags & 0x80) && tobj->id != 0xFF) {
            HSD_TOBJ_METHOD(tobj)->make_texp(tobj, 0x80, done, &ext, &alpha, list);
        }
    }

    if (ext != alpha || HSD_TExpGetType(ext) != HSD_TE_TEV || HSD_TExpGetType(alpha) != HSD_TE_TEV) {
        exp = HSD_TExpTev(list);
        HSD_TExpColorOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
        HSD_TExpColorIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_RGB, ext);
        HSD_TExpAlphaOp(exp, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1);
        HSD_TExpAlphaIn(exp, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_0, TEXP_ZERO, HSD_TE_A, alpha);
        return exp;
    }

    return ext;
}

void HSD_MObjCompileTev(HSD_MObj* mobj)
{
    HSD_TObj *tobj, **tail;
    HSD_TExp* texp;

    tail = NULL;
    if (mobj != NULL) {
        if (mobj->tevdesc != NULL) {
            HSD_TExpFreeTevDesc(mobj->tevdesc);
            mobj->tevdesc = NULL;
        }
        if (mobj->texp != NULL) {
            HSD_TExpFreeList(mobj->texp, HSD_TE_ALL, 1);
            mobj->texp = NULL;
        }
        tobj = mobj->tobj;
        if (mobj->rendermode & 0x04000000) {
            if (tobj_shadows != NULL) {
                tail = &tobj;
                while (*tail != NULL) {
                    tail = &(*tail)->next;
                }
                *tail = tobj_shadows;
            }
        }
        if (mobj->rendermode & 0x1000) {
            if (tobj_toon != NULL && tobj_toon->imagedesc != NULL) {
                tobj_toon->next = tobj;
                tobj = tobj_toon;
            }
        }
        HSD_TObjAssignResources(tobj);
        texp = HSD_MOBJ_METHOD(mobj)->make_texp(mobj, tobj, &mobj->texp);
        HSD_TExpCompile(texp, &mobj->tevdesc, &mobj->texp);
        if (tail != NULL) {
            *tail = NULL;
        }
    }
}

void MObjSetupTev(HSD_MObj* mobj, HSD_TObj* tobj, u32 rendermode)
{
    if (mobj->tevdesc == NULL) {
        __assert("mobj.c", 0x31e, "mobj->tevdesc");
    }
    HSD_TExpSetupTev(mobj->tevdesc, mobj->texp);
    HSD_TObjSetupVolatileTev(tobj, rendermode);
}

void HSD_MObjSetup(HSD_MObj* mobj, u32 rendermode)
{
    HSD_TObj *tobj, **tail;

    HSD_StateInitTev();
    rendermode = mobj->rendermode;
    HSD_SetMaterialColor(mobj->mat->ambient, mobj->mat->diffuse,
                         mobj->mat->specular, mobj->mat->alpha);
    if (rendermode & 8) {
        HSD_SetMaterialShininess(mobj->mat->shininess);
    }

    tobj = mobj->tobj;
    tail = NULL;

    if ((rendermode & 0x04000000) && tobj_shadows != NULL) {
        tail = &tobj;
        while (*tail != NULL) {
            tail = &(*tail)->next;
        }
        *tail = tobj_shadows;
    }
    if ((rendermode & 0x1000) && tobj_toon != NULL &&
        tobj_toon->imagedesc != NULL)
    {
        tobj_toon->next = tobj;
        tobj = tobj_toon;
    }
    HSD_TObjSetup(tobj);
    HSD_TObjSetupTextureCoordGen(tobj);
    HSD_MOBJ_METHOD(mobj)->setup_tev(mobj, tobj, rendermode);
    HSD_SetupRenderModeWithCustomPE(rendermode, mobj->pe);
    if (tail != NULL) {
        *tail = NULL;
    }
}

void HSD_MObjUnset(HSD_MObj* mobj, u32 rendermode)
{
    HSD_TObjSetup(NULL);
}

static HSD_TObjDesc tobj_toon_desc = {
    NULL, NULL, 7, 0x13, { 0.0F, 0.0F, 0.0F }, { 0.0F, 0.0F, 0.0F }, { 0.0F, 0.0F, 0.0F }, 0, 0, 0, 0, 4, 1.0F, 1, NULL, NULL, NULL, NULL,
};

void HSD_MObjSetAlpha(HSD_MObj* mobj, f32 alpha)
{
HSD_Material* mat; if (mobj == NULL || (mat = mobj->mat) == NULL) return; mat->alpha = alpha;
}

HSD_TObj* HSD_MObjGetTObj(HSD_MObj* mobj)
{
    if (mobj == NULL) {
        return NULL;
    }
    return mobj->tobj;
}

void HSD_MObjRemove(HSD_MObj* mobj)
{
    if (mobj != NULL) {
        HSD_MOBJ_METHOD(mobj)->parent.release((HSD_Class*) mobj);
        HSD_MOBJ_METHOD(mobj)->parent.destroy((HSD_Class*) mobj);
    }
}

HSD_MObj* HSD_MObjAlloc(void)
{
    HSD_MObj* mobj =
        hsdNew(default_class != NULL ? default_class : &hsdMObj.parent);
    if (mobj == NULL) {
        __assert("mobj.c", 0x44a, "mobj");
    }
    return mobj;
}

HSD_Material* HSD_MaterialAlloc(void)
{
    HSD_Material* mat = hsdAllocMemPiece(sizeof(HSD_Material));
    if (mat == NULL) {
        __assert("mobj.c", 0x466, "mat");
    }
    memset(mat, 0, sizeof(HSD_Material));
    mat->alpha = 1.0F;
    return mat;
}

void HSD_MObjAddShadowTexture(HSD_TObj* tobj)
{
    HSD_TObj* cur;
    HSD_TObj* shadows;
    if (tobj == NULL) {
        __assert("mobj.c", 0x495, "tobj");
    }
    shadows = tobj_shadows;
    for (cur = shadows; cur != NULL; cur = cur->next) {
        if (cur == tobj) {
            return;
        }
    }
    tobj->next = shadows;
    tobj_shadows = tobj;
}

void HSD_MObjDeleteShadowTexture(HSD_TObj* tobj)
{
    if (tobj != NULL) {
        HSD_TObj** cur = &tobj_shadows;
        while (*cur != NULL) {
            if (*cur == tobj) {
                *cur = tobj->next;
                tobj->next = NULL;
                return;
            }
            cur = &(*cur)->next;
        }
    } else {
        HSD_TObj* next;
        for (next = NULL; tobj_shadows != NULL; tobj_shadows = next) {
            next = tobj_shadows->next;
            tobj_shadows->next = NULL;
        }
    }
}

static void MObjStrippedToon(void)
{
    if (tobj_toon == NULL) {
        tobj_toon = HSD_TObjLoadDesc(&tobj_toon_desc);
        if (tobj_toon == NULL) {
            OSReport("cannot allocate tobj for toon.");
            __assert("mobj.c", 0x2F8, "tobj_toon");
        }
    }
}

static void MObjRelease(HSD_Class* o)
{
    HSD_MObj* mobj = (HSD_MObj*) o;

    HSD_AObjRemove(mobj->aobj);
    hsdFreeMemPiece(mobj->mat, sizeof(HSD_Material));
    HSD_TObjRemoveAll(mobj->tobj);

    if (mobj->tevdesc != NULL) {
        HSD_TExpFreeTevDesc(mobj->tevdesc);
    }
    if (mobj->texp != NULL) {
        HSD_TExpFreeList(mobj->texp, HSD_TE_ALL, 1);
    }
    if (mobj->pe != NULL) {
        hsdFreeMemPiece(mobj->pe, sizeof(HSD_PEDesc));
    }
    HSD_PARENT_INFO(&hsdMObj)->release(o);
}

static void MObjAmnesia(HSD_ClassInfo* info)
{
    if (info == default_class) {
        default_class = NULL;
    }
    if (info == &hsdMObj.parent) {
        tobj_toon = NULL;
        tobj_shadows = NULL;
    }
    HSD_PARENT_INFO(&hsdMObj)->amnesia(info);
}

static void MObjInfoInit(void)
{
    hsdInitClassInfo(&hsdMObj.parent, &hsdClass,
                        "sysdolphin_base_library", "hsd_mobj",
                        sizeof(HSD_MObjInfo), sizeof(HSD_MObj));

    hsdMObj.parent.release = MObjRelease;
    hsdMObj.parent.amnesia = MObjAmnesia;
    hsdMObj.setup = HSD_MObjSetup;
    hsdMObj.unset = HSD_MObjUnset;
    hsdMObj.load = MObjLoad;
    hsdMObj.make_texp = MObjMakeTExp;
    hsdMObj.setup_tev = MObjSetupTev;
    hsdMObj.update = MObjUpdateFunc;
}
