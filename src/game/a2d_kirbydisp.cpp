/* The refract class library (JObj / MObj / DObj / PObj classes and their default-class switch on / off), the KirbyDisplay
 * colour copies to the refract globals, KirbyDisplayMgr's ctor and per-frame refract pass, and the file's empty static-init
 * function. The C-named functions are extern "C". */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/debug.h"
#include "game/a2d_topride.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/tev.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "game/a2d_kirbydisp.h"
#include "game/a2d_base.h"
#include "game/a2d_refract.h"
#include "game/objcollect.h"
#include "game/a2d_blur.h"
#include "game/a2d_game_lib.h"

/* the first live GameScript: an inline of the class's own header, by its records at the head of the file */
inline GameScript* FirstGameScript() { return dynamic_cast<GameScript*>(ObjCollect<GameScript>::head); }

extern "C" {
/* the refract pobj's load (hsdPObj's load, then copies the position index over the texture index when flag 0x2000 is set) */
extern HSD_JObjInfo refractJObj;
extern HSD_MObjInfo refractMObj;
extern HSD_DObjInfo refractDObj;
extern HSD_PObjInfo refractPObj;
extern char String__refract_class_library[];
extern char String__refract_mobj[];
extern HSD_TevDesc var_refractTevDescInit;
extern HSD_TECnst var_refractTECnstInit;
extern GXTevColorArg var_refractRegColorArgs[];
extern GXTevKColorSel var_refractRegKColorSels[];
extern s32 var_refractRegSlots[];
extern char String__a2d_kirbydisp_cpp[];
extern char String__mobj_tevdesc[];
s32 var_refractMode; /* the refract mode (0 off, 1 / 4 colour anim, 2 / 3 fixed colour) */
namespace refract { extern "C" { GXColor SkipAddress_59; } } /* its colour (the header has it as the class with the member-wise copy) */

/* the refract class library: JObj / MObj / DObj / PObj classes derived from hsdJObj / hsdMObj / hsdDObj / hsdPObj
 * (refractJObjInfoInit / refractMObjInfoInit / refractDObjInfoInit / refractPObjInfoInit are their info_init functions) */
HSD_JObjInfo refractJObj = { refractJObjInfoInit };
HSD_MObjInfo refractMObj = { refractMObjInfoInit };
HSD_DObjInfo refractDObj = { refractDObjInfoInit };
HSD_PObjInfo refractPObj = { refractPObjInfoInit };
char String__refract_class_library[] = "refract_class_library";
char String__refract_mobj[] = "refract_mobj";
HSD_TevDesc var_refractTevDescInit = {
    0,
    1,
    GX_TEVSTAGE0,
    GX_TEXCOORD_NULL,
    GX_TEXMAP_NULL,
    GX_COLOR_NULL,
    { { GX_TEV_ADD, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CS_SCALE_1, GX_TB_ZERO, 1, GX_TEVPREV, /* colour */
        GX_TEV_ADD, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, GX_CS_SCALE_1, GX_TB_ZERO, 0, GX_TEVPREV, /* alpha */
        GX_TC_LINEAR, GX_TEV_SWAP0, GX_TEV_SWAP0, GX_TEV_KCSEL_1, GX_TEV_KASEL_1 } },
};
HSD_TECnst var_refractTECnstInit = { HSD_TE_CNST, 0, 0, HSD_TE_RGB, HSD_TE_U8, 0xFF, 0xFF, 0, 0 };
GXTevColorArg var_refractRegColorArgs[8] = { GX_CC_KONST, GX_CC_KONST, GX_CC_KONST, GX_CC_KONST, GX_CC_C0, GX_CC_C1, GX_CC_C2, GX_CC_CPREV };
GXTevKColorSel var_refractRegKColorSels[4] = { GX_TEV_KCSEL_K0, GX_TEV_KCSEL_K1, GX_TEV_KCSEL_K2, GX_TEV_KCSEL_K3 };
s32 var_refractRegSlots[4] = { 0x7, 0x4, 0x5, 0x6 };
char String__a2d_kirbydisp_cpp[] = "a2d_kirbydisp.cpp";
char String__mobj_tevdesc[] = "mobj->tevdesc";

/* the refract jobj class's disp: the parent's */
void refractJObjDisp(HSD_JObj* jobj, Mtx vmtx, Mtx pmtx, u32 trsp_mask, u32 rendermode)
{
    hsdJObj.disp(jobj, vmtx, pmtx, trsp_mask, rendermode);
}

void refractJObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&refractJObj), HSD_CLASS_INFO(&hsdJObj), String__refract_class_library, String__refract_mobj, sizeof(HSD_JObjInfo), sizeof(HSD_JObj));
    refractJObj.disp = refractJObjDisp;
}

s32 refract_FindFreeReg(s32 start, HSD_TevDesc* tev, HSD_TExp* a, HSD_TExp* b)
{
    s32 used[8];
    s32 i;

    used[0] = 0;
    used[1] = 0;
    used[2] = 0;
    used[3] = 0;
    used[4] = 0;
    used[5] = 0;
    used[6] = 0;
    used[7] = 0;
    for (; a != NULL; a = a->cnst.next) {
        u8 reg = a->cnst.reg;
        if (reg < 8) {
            used[reg] = 1;
        }
    }
    for (; tev != NULL; tev = tev->next) {
        s32 reg = var_refractRegSlots[tev->u.tevconf.clr_out_reg];
        used[reg] = 1;
    }
    for (; b != NULL; b = b->cnst.next) {
        u8 reg = b->cnst.reg;
        if (reg < 8) {
            used[reg] = 1;
        }
    }
    for (i = start; i < 7; i++) {
        if (used[i] == 0) {
            return i;
        }
    }
    return -1;
}

static inline f32 OSu8tof32(register u8* in)
{
    register f32 r;
    asm {
        psq_l r, 0(in), 1, 2
    }
    return r;
}

/* the refract mobj's colours: brighten by 255 - luminance / ratio (3, or the Dareyanen colour ratio) */
static GXColor RefractBright(GXColor c, s32 mode)
{
    u32 d;
    u32 t;
    u8 v;
    f32 sum;

    sum = OSu8tof32(&c.r);
    sum += OSu8tof32(&c.g);
    sum += OSu8tof32(&c.b);
    d = 255 - (u32)(sum / (mode == 3 ? TopRideItem_GetDataBase()->dareyanen.colorMulRatio : 3.0f));
    t = d + c.r;
    v = 255;
    if (t <= 255) {
        v = t;
    }
    c.r = v;
    t = d + c.g;
    if (t > 255) {
        c.g = 255;
    } else {
        c.g = t;
    }
    t = d + c.b;
    if (t > 255) {
        c.b = 255;
    } else {
        c.b = t;
    }
    return c;
}

static inline GXColor ColorScale(GXColor c, f32 s)
{
    c.r = c.r * s;
    c.g = c.g * s;
    c.b = c.b * s;
    c.a = c.a * s;
    return c;
}

static inline GXColor RefractScaleBy(GXColor c, f32 s)
{
    return ColorScale(c, s);
}

/* the diffuse colour: a tenth of the refract colour, or the Dareyanen colour ratio */
static GXColor RefractScale(GXColor c)
{
    return RefractScaleBy(c, 0.1f);
}

static inline GXColor RefractScaleDareyanen(GXColor c)
{
    return RefractScaleBy(c, 1.0f / (u8)TopRideItem_GetDataBase()->dareyanen.colorAddRatio);
}

static inline void SetMat(HSD_MObj* mobj)
{
    HSD_SetMaterialColor(mobj->mat->ambient, mobj->mat->diffuse, mobj->mat->specular, mobj->mat->alpha);
}

static inline void RefractTev(HSD_MObj* mobj, GXColor col)
{
    u32 rm;
    HSD_TObj* tobj;
    s32 i, j;
    HSD_StateInitTev();
    rm = mobj->rendermode;
    SetMat(mobj);
    tobj = mobj->tobj;
    HSD_TObjSetup(tobj);
    HSD_TObjSetupTextureCoordGen(tobj);
    if (mobj->tevdesc == NULL) {
        __assert(String__a2d_kirbydisp_cpp, 0xE9, String__mobj_tevdesc);
    }
    HSD_TExpSetupTev(mobj->tevdesc, mobj->texp);
    rm &= ~8;
    HSD_TObjSetupVolatileTev(tobj, rm);
    GXColor c2 = col;
    i = refract_FindFreeReg(0, &mobj->tevdesc->desc, mobj->texp, 0);
    HSD_TExp in;
    in.cnst = var_refractTECnstInit;
    in.cnst.reg = i;
    in.cnst.val = &c2;
    in.cnst.next = 0;
    FL_SetTevConstants(&in.cnst);
    j = refract_FindFreeReg(i < 4 ? 4 : 0, &mobj->tevdesc->desc, mobj->texp, &in);
    if (j == -1) {
        OSReport("can't find free color ratio register!\n");
        __assert(String__a2d_kirbydisp_cpp, 0x105, "0");
    }
    in.cnst.next = 0;
    in.cnst.reg = j;
    in.cnst.val = &c2;
    FL_SetTevConstants(&in.cnst);
    HSD_TevDesc td = var_refractTevDescInit;
    td.stage = (GXTevStageID)HSD_StateAssignTev();
    td.u.tevconf.clr_b = var_refractRegColorArgs[i];
    td.u.tevconf.clr_c = var_refractRegColorArgs[j];
    if (i < 4) {
        td.u.tevconf.kcsel = var_refractRegKColorSels[i];
    } else if (j < 4) {
        td.u.tevconf.kcsel = var_refractRegKColorSels[j];
    }
    HSD_SetupTevStage(&td);
    HSD_SetupRenderModeWithCustomPE(rm, mobj->pe);
}

void refractMObjSetup(HSD_MObj* mobj, u32 rendermode)
{
    GXColor amb, dif;

    switch (var_refractMode) {
    case 2:
        amb = RefractBright(SkipAddress_59.c, 2);
        dif = RefractScale(SkipAddress_59.c);
        RefractMObj_Setup(mobj, rendermode, amb, dif);
        break;
    case 3:
        amb = RefractBright(SkipAddress_59.c, 3);
        dif = RefractScaleDareyanen(SkipAddress_59.c);
        RefractMObj_Setup(mobj, rendermode, amb, dif);
        break;
    case 1:
    case 4:
        RefractTev(mobj, SkipAddress_59.c);
        break;
    default:
        HSD_MObjSetup(mobj, rendermode);
        break;
    }
}

void refractMObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&refractMObj), HSD_CLASS_INFO(&hsdMObj), String__refract_class_library, String__refract_mobj, sizeof(HSD_MObjInfo), sizeof(HSD_MObj));
    refractMObj.setup = refractMObjSetup;
}

void refractDObjDisp(HSD_DObj* dobj, Mtx vmtx, Mtx pmtx, u32 rendermode)
{
    switch (var_refractMode) {
    case 2:
    case 3:
        RefractDObj_Disp(dobj, vmtx, pmtx, rendermode);
        break;
    default:
        HSD_DObjDisp(dobj, vmtx, pmtx, rendermode);
        break;
    }
}

void refractDObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&refractDObj), HSD_CLASS_INFO(&hsdDObj), String__refract_class_library, "refract_dobj", sizeof(HSD_DObjInfo), sizeof(HSD_DObj));
    refractDObj.disp = refractDObjDisp;
}

void refractPObjInfoInit(void)
{
    hsdInitClassInfo(HSD_CLASS_INFO(&refractPObj), HSD_CLASS_INFO(&hsdPObj), String__refract_class_library, "refract_pobj", sizeof(HSD_PObjInfo), sizeof(HSD_PObj));
    refractPObj.load = refractPObjLoad;
}

void RefractDisplay_SetDefaultClass(void)
{
    HSD_JObjSetDefaultClass(HSD_CLASS_INFO(&refractJObj));
    HSD_DObjSetDefaultClass(HSD_CLASS_INFO(&refractDObj));
    HSD_MObjSetDefaultClass(HSD_CLASS_INFO(&refractMObj));
    HSD_PObjSetDefaultClass(&refractPObj);
}

/* the default classes back to the HSD ones (RefractDisplay_SetDefaultClass's undo) */
void RefractDisplay_RestoreDefaultClass(void)
{
    HSD_JObjSetDefaultClass(0);
    HSD_DObjSetDefaultClass(0);
    HSD_MObjSetDefaultClass(0);
    HSD_PObjSetDefaultClass(0);
}

}

/* copy a KirbyDisplay's mode and colour to the refract globals (KirbyDisplay_SetupDraw without its mode 1/3 -> 0 mapping) */
extern "C" void KirbyDisplay_SetupDrawAnimModel(KirbyDisplay* s)
{
    var_refractMode = s->mode;
    switch (s->mode) {
    case 2:
    case 3:
        SkipAddress_59 = s->color;
        break;
    case 1:
    case 4:
        SkipAddress_59 = KirbyColorAnim_GetColor(&s->colorAnim);
        break;
    }
}

extern "C" void KirbyDisplay_SetupDraw(KirbyDisplay* s)
{
    if (s->mode == 1 || s->mode == 3) {
        var_refractMode = 0;
    } else {
        var_refractMode = s->mode;
    }
    switch (s->mode) {
    case 2:
    case 3:
        SkipAddress_59 = s->color;
        break;
    case 1:
    case 4:
        SkipAddress_59 = KirbyColorAnim_GetColor(&s->colorAnim);
        break;
    }
}

/* KirbyDisplay_SetupDrawAnimModel with KirbyDisplay mode other than 3 stored as 0 */
extern "C" void KirbyDisplay_SetupDrawArrow(KirbyDisplay* s)
{
    s32 v = s->mode;
    if (v != 3) {
        v = 0;
    }
    var_refractMode = v;
    switch (s->mode) {
    case 2:
    case 3:
        SkipAddress_59 = s->color;
        break;
    case 1:
    case 4:
        SkipAddress_59 = KirbyColorAnim_GetColor(&s->colorAnim);
        break;
    }
}

/* the dtors: out of line in the game-mode file; here they bring the classes' tables, which the linker drops as duplicates */

/* KirbyDisplayMgr::KirbyDisplayMgr: the RefractDisplay member, then the refract mode and colour cleared */
KirbyDisplayMgr::KirbyDisplayMgr()
{
    var_refractMode = 0;
    SkipAddress_59.c.r = 0;
    SkipAddress_59.c.g = 0;
    SkipAddress_59.c.b = 0;
}

/* KirbyDisplayMgr: while some KirbyDisplay is in a refract mode (mode 2 / 3), its RefractDisplay copies the screen
 * through the game camera's cobj (RefractDisplay::CaptureScreen) */
void KirbyDisplayMgr::CaptureScreen()
{
    u8 found = 0;
    KirbyDisplay* p;
    for (p = dynamic_cast<KirbyDisplay*>(ObjCollect<KirbyDisplay>::head); p != NULL;
         p = p->nextT()) {
        if (p->mode == 2 || p->mode == 3) {
            found = 1;
            break;
        }
    }
    if (found) {
        GameCamera* q = dynamic_cast<GameCamera*>(Singleton<GameCamera>::instance);
        refract.CaptureScreen(q->cobj);
    }
}

/* KirbyMgr::display_mgr's per-frame reset (the body ignores mgr): refract mode and colour cleared */
extern "C" void KirbyDisplayMgr_ResetRefract(void* mgr)
{
    var_refractMode = 0;
    SkipAddress_59.c.r = 0;
    SkipAddress_59.c.g = 0;
    SkipAddress_59.c.b = 0;
}

/* the file's static-init function: nothing to construct; its .ctors entry ends the file */
extern "C" void fn_80383978(void)
{
}

__declspec(section ".ctors") static void* const ctor_entry = (void*)fn_80383978;
