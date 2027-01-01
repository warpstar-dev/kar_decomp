#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/tev.h"
#include "game/lbairride.h"
#include "game/lblight.h"
#include "game/lbcolanim.h"

static LightCtx* lbcolanim_current;

/*
 * The ca_mobj HSD_MObj class (caMObjInfoInit, its setup caMObjSetup), the light context's light (lbcolanim_Init,
 * lbcolanim_SetupLight) and its TEV colour stages (lbcolanim_SetupLightTev, lbcolanim_SetupTev)
 */

/* state.c takes the colours by value (same ABI); passing them by value schedules the copies differently */
void caMObjInfoInit(void);
void caMObjSetup(HSD_MObj* self, u32 arg_rendermode);

/* the "ca_mobj" HSD_MObj subclass (its setup is caMObjSetup) */
HSD_MObjInfo caMObj = { caMObjInfoInit };

/* the colour stage lbcolanim_SetupLightTev / lbcolanim_SetupTev copy and fill in */
static HSD_TevDesc var_lbColAnim_tevdesc = {
    NULL, 1, GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL,
    { { GX_TEV_ADD, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV,
        GX_TEV_ADD, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV,
        GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1 } },
};

/* the TExp constant they register (HSD_TE_CNST, comp 1, register / index unassigned) */
static HSD_TECnst var_lbColAnim_cnst = { HSD_TE_CNST, NULL, NULL, 1, 0, 0xFF, 0xFF, 0, 0 };

void caMObjInfoInit(void) {
    hsdInitClassInfo(&caMObj.parent, &hsdMObj.parent, "sysdolphin_base_library", "ca_mobj", 0x54, 0x20);
    caMObj.setup = caMObjSetup;
}

/* the light lbcolanim_Init creates for a context (lbcolanim_SetupLight positions and colours it) */
static HSD_WObjDesc var_light_pos = { NULL, { 0.57f, 0.57f, 0.57f }, NULL };
static HSD_LightDesc var_light_desc = { NULL, NULL, 5, 0, { 0, 0, 0, 255 }, &var_light_pos, NULL, NULL };
static LightList var_light_list = { &var_light_desc, NULL };
static LightList* var_light_lists[] = { &var_light_list, NULL };

void lbcolanim_Init(LightCtx* m, HSD_LObj* lobjs, HSD_LObj* infinite) {
    m->lobj = LObj_CreateAll(var_light_lists);
    m->lobjs = lobjs;
    m->infinite = infinite;
}

void lbcolanim_SetupLight(LightCtx* l, void* mtx) {
    Vec3 pos;
    GXColor c;
    f32 f;

    if (l->light_on) {
        if (l->var_light_dir_local) {
            PSMTXMultVec(mtx, &l->pos, &pos);
            HSD_LObjSetPosition(l->lobj, &pos);
        } else {
            HSD_LObjSetPosition(l->lobj, &l->pos);
        }
        if (l->var_light_color_changed) {
            if (l->alpha_light) {
                c = var_light_desc.color;
                c.a = l->color.a;
                HSD_LObjSetColor(l->lobj, c);
            } else {
                f = l->colf.v[3] / 255.0f;
                c.r = l->color.r * f;
                c.g = l->color.g * f;
                c.b = l->color.b * f;
                HSD_LObjSetColor(l->lobj, c);
            }
            l->var_light_color_changed = 0;
        }
        if (l->alpha_light) {
            HSD_LObjSetFlags(l->lobj, 0x10);
        } else {
            HSD_LObjClearFlags(l->lobj, 0x10);
            f = 1.0f - l->colf.v[3] / 255.0f;
            l->infinite->color.r = l->infinite->color.r * f;
            l->infinite->color.g = l->infinite->color.g * f;
            l->infinite->color.b = l->infinite->color.b * f;
        }
        HSD_LObjSetCurrentAll(l->lobjs);
        HSD_LObjAddCurrent(l->lobj);
        HSD_LObjSetupInit(HSD_CObjGetCurrent());
    } else if (l->lobjs != NULL) {
        HSD_LObjSetCurrentAll(l->lobjs);
        HSD_LObjSetupInit(HSD_CObjGetCurrent());
    }
}

/* an HSD_MObj setup (as Melee's HSD_MObjSetup) that applies the current light context's colour script (lbcolanim) */
/* the class setup slot passes the render mode; this setup reads mobj->rendermode instead */
void caMObjSetup(HSD_MObj* self, u32 arg_rendermode) {
    LightCtx* l = lbcolanim_current;
    u32 rendermode;
    HSD_TExp te;
    HSD_MObj* const mobj = self;
    HSD_TObj* tobj;
    HSD_TECnst* r;

    HSD_StateInitTev();
    rendermode = mobj->rendermode;
    HSD_SetMaterialColor(mobj->mat->ambient, mobj->mat->diffuse, mobj->mat->specular, mobj->mat->alpha);
    if (rendermode & 8) {
        HSD_SetMaterialShininess(mobj->mat->shininess);
    }
    tobj = mobj->tobj;
    HSD_TObjSetup(tobj);
    HSD_TObjSetupTextureCoordGen(tobj);
    HSD_MOBJ_METHOD(mobj)->setup_tev(mobj, tobj, rendermode);
    if (l->alpha != 0xFF) {
        rendermode |= 0x60000000;
    }
    r = lbcolanim_SetupLightTev(l, mobj, &te.cnst, rendermode);
    lbcolanim_SetupTev(l, mobj, r);
    HSD_SetupRenderModeWithCustomPE(rendermode, mobj->pe);
    if (r == NULL) {
        if (l->light_on && l->alpha_light) {
            HSD_LObjSetFlags(l->lobj, 0x10);
            HSD_LObjSetCurrentAll(l->lobjs);
            HSD_LObjAddCurrent(l->lobj);
            HSD_LObjSetupInit(HSD_CObjGetCurrent());
        }
    }
}

HSD_TECnst* lbcolanim_SetupLightTev(LightCtx* l, HSD_MObj* mobj, HSD_TECnst* te, u32 rm) {
    s32 idx;
    HSD_TevDesc tev;

    if (l->light_on && l->alpha_light) {
        if (!(rm & 0x40000000) && (rm & 4)) {
            *te = var_lbColAnim_cnst;
            idx = MObj_FindFreeTevReg(0, mobj, NULL);
            if (idx == -1) {
                OSReport("can't find free color register!\n");
                __assert("lbcolanim.c", 0x124, "0");
            }
            te->reg = idx;
            te->val = &l->color;
            HSD_TExpSetReg((HSD_TExp*) te);
            tev = var_lbColAnim_tevdesc;
            tev.stage = HSD_StateAssignTev();
            tev.color = 2;
            tev.u.tevconf.clr_a = GX_CC_ZERO;
            tev.u.tevconf.clr_b = lbGetTevRegColorArg(idx);
            tev.u.tevconf.clr_c = GX_CC_RASA;
            tev.u.tevconf.clr_d = GX_CC_CPREV;
            if (idx < 4) {
                tev.u.tevconf.kcsel = lbGetTevRegKColorSel(idx);
            }
            HSD_SetupTevStage(&tev);
            return te;
        }
        if (l->light_on && l->alpha_light) {
            HSD_LObjClearFlags(l->lobj, 0x10);
            HSD_LObjSetCurrentAll(l->lobjs);
            HSD_LObjAddCurrent(l->lobj);
            HSD_LObjSetupInit(HSD_CObjGetCurrent());
        }
    }
    return NULL;
}

void lbcolanim_SetupTev(LightCtx* fp, void* mobj, void* texp) {
    s32 reg1;
    s32 reg2;
    HSD_TExp sp_cnst1;
    GXColor cnst_color;
    GXColor color;
    HSD_TExp sp_cnst2;
    HSD_TevDesc sp_tevdesc;
    u8 chk1 = fp->color_on;

    if (chk1 || fp->alpha != 0xFF) {
        if (chk1) {
            cnst_color = fp->color2;
        }
        if (!chk1) {
            cnst_color.r = cnst_color.g = cnst_color.b = cnst_color.a = 0;
        }
        sp_cnst1.cnst = var_lbColAnim_cnst;
        reg1 = MObj_FindFreeTevReg(0, mobj, texp);
        if (reg1 == -1) {
            OSReport("can't find free color register!\n");
            __assert("lbcolanim.c", 352, "0");
        }
        sp_cnst1.cnst.reg = (u8)reg1;
        sp_cnst1.cnst.val = &cnst_color;
        HSD_TExpSetReg(&sp_cnst1);
        sp_cnst1.cnst.next = texp;
        reg2 = MObj_FindFreeTevReg(reg1 < 4 ? 4 : 0, mobj, &sp_cnst1);
        if (reg2 == -1) {
            OSReport("can't find free color ratio register!\n");
            __assert("lbcolanim.c", 366, "0");
        }
        if (fp->alpha != 0xFF) {
            sp_cnst2.cnst = var_lbColAnim_cnst;
            sp_cnst2.cnst.reg = (u8)reg2;
            sp_cnst2.cnst.comp = 5;
            sp_cnst2.cnst.idx = 3;
            sp_cnst2.cnst.val = &fp->alpha;
            sp_cnst1.cnst.next = &sp_cnst2;
        } else {
            sp_cnst1.cnst.next = NULL;
        }
        sp_cnst1.cnst.reg = (u8)reg2;
        color.r = color.g = color.b = cnst_color.a;
        sp_cnst1.cnst.val = &color;
        HSD_TExpSetReg(&sp_cnst1);
        sp_tevdesc = var_lbColAnim_tevdesc;
        sp_tevdesc.stage = HSD_StateAssignTev();
        sp_tevdesc.u.tevconf.clr_b = lbGetTevRegColorArg(reg1);
        sp_tevdesc.u.tevconf.clr_c = lbGetTevRegColorArg(reg2);
        if (reg1 < 4) {
            sp_tevdesc.u.tevconf.kcsel = lbGetTevRegKColorSel(reg1);
        } else if (reg2 < 4) {
            sp_tevdesc.u.tevconf.kcsel = lbGetTevRegKColorSel(reg2);
        }
        if (fp->alpha != 0xFF) {
            sp_tevdesc.u.tevconf.alpha_c = lbGetTevRegAlphaArg(reg2);
            if (reg2 < 4) {
                sp_tevdesc.u.tevconf.kasel = lbGetTevRegKAlphaSel(reg2);
            }
        }
        HSD_SetupTevStage(&sp_tevdesc);
    }
}

typedef struct HSD_LObj HSD_LObj;
typedef struct HSD_CObj HSD_CObj;

Script2* lbcolanim_GetTopSlot(LightCtx* l) {
    s32 prio;
    Script2* best;

    best = NULL;
    prio = -1;

    if (l->s[0].id != 0) {
        prio = l->s[0].prio;
        best = &l->s[0];
    }
    if (l->s[1].id != 0 && l->s[1].prio > prio) {
        prio = l->s[1].prio;
        best = &l->s[1];
    }
    if (l->s[2].id != 0 && l->s[2].prio > prio) {
        best = &l->s[2];
    }
    return best;
}

void lbcolanim_ResetState(LightCtx* l) {
    lbcolanim_Reset(&l->s[1]);
}

void lbcolanim_ResetAll(LightCtx* l) {
    lbcolanim_Reset(&l->s[0]);
    lbcolanim_Reset(&l->s[1]);
    lbcolanim_Reset(&l->s[2]);
}

static inline void HSD_ObjUnref(HSD_Obj* o)
{
    if (o != NULL) {
        if (ref_DEC(o)) {
            if (o != NULL) {
                o->parent.class_info->release((HSD_Class*) o);
                o->parent.class_info->destroy((HSD_Class*) o);
            }
        }
    }
}

void lbcolanim_Free(LightCtx* l) {
    HSD_ObjUnref((HSD_Obj*)l->lobj);
}

void lbcolanim_Resolve(LightCtx* l, void* mtx, Script2* def, u32 flag) {
    Script2* best = NULL;
    s32 prio = -1;
    Script2* col;

    lbcolanim_current = l;
    if (l->s[0].id != 0) {
        prio = l->s[0].prio;
        best = &l->s[0];
    }
    if (l->s[1].id != 0 && l->s[1].prio > prio) {
        prio = l->s[1].prio;
        best = &l->s[1];
    }
    if (l->s[2].id != 0 && l->s[2].prio > prio) {
        best = &l->s[2];
    }
    col = NULL;
    if (best == NULL) {
        l->alpha = 0xFF;
    } else {
        if (best->light_on) {
            def = best;
        }
        if (best->color_on) {
            col = best;
        }
        l->alpha = best->alpha;
    }
    l->color_on = l->light_on = 0;
    if (def != NULL && (flag == 0 || !def->alpha_light)) {
        l->light_on = 1;
        l->color = def->col1;
        l->alpha_light = def->alpha_light;
        if (!l->alpha_light) {
            l->colf = *(Col4f*)def->col1f;
        }
        l->pos = def->vec;
        l->var_light_color_changed = def->var_light_color_changed;
        if (def == best) {
            l->var_light_dir_local = 1;
        } else {
            l->var_light_dir_local = 0;
        }
    }
    if (col != NULL) {
        l->color_on = 1;
        l->color2 = best->col0;
    }
    lbcolanim_SetupLight(l, mtx);
}

void lbcolanim_ClearCurrent(LightCtx* l) {
    lbcolanim_current = NULL;
}
