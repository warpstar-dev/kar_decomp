#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/tev.h"
#include "game/cpdata.h"
#include "game/simpleshadow.h"

/* the "shadow mobj" class (SimpleShadow_CreateJoint makes it the default mobj class) */
HSD_MObjInfo SimpleShadow_MObjInfo = { SimpleShadow_MObjInfoInit };

/* pixel-engine state of the shadow material: the first while SimpleShadow_IsPrimaryPass() == 1, else the second */
static HSD_PEDesc var_simpleShadowPrimaryPE = { 0x1A, 0, 0, 0, 1, 6, 0, 5, 3, 7, 0, 7 };

static HSD_PEDesc var_simpleShadowSecondaryPE = { 0x1A, 0, 0, 0, 1, 6, 1, 5, 3, 7, 0, 7 };

/* material colours + render mode (kept in the shininess slot) for the same two cases */
typedef struct ShadowMat {
    GXColor ambient;
    GXColor diffuse;
    GXColor specular;
    f32 alpha;
    u32 rendermode;
} ShadowMat;

static ShadowMat var_simpleShadowMats[2] = {
    { { 0x80, 0x80, 0xFF, 0xFF }, { 0xB3, 0xB3, 0xFF, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF }, 0.5f, 0x60002001 },
    { { 0xFF, 0x80, 0x80, 0xFF }, { 0xFF, 0xB3, 0xB3, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF }, 1.0f, 0x00002001 },
};

static ShadowMat* var_simpleShadowMat;
static s32 var_simpleShadowColorUpdate;

void SimpleShadow_SetColorUpdate(s32 on)
{
    var_simpleShadowColorUpdate = on;
}

static inline void setMaterialColor(HSD_MObj* mobj)
{
    HSD_SetMaterialColor(mobj->mat->ambient, mobj->mat->diffuse, mobj->mat->specular, mobj->mat->alpha);
}

static void SimpleShadow_MObjSetup(HSD_MObj* mobj, u32 rendermode)
{
    HSD_TObj* tobj;
    HSD_PEDesc* pe;

    HSD_StateInitTev();
    if (SimpleShadow_IsPrimaryPass() == 1) {
        var_simpleShadowMat = &var_simpleShadowMats[0];
    } else {
        var_simpleShadowMat = &var_simpleShadowMats[1];
    }
    mobj->mat->ambient = var_simpleShadowMat->ambient;
    mobj->mat->diffuse = var_simpleShadowMat->diffuse;
    mobj->mat->specular = var_simpleShadowMat->specular;
    mobj->mat->alpha = var_simpleShadowMat->alpha;
    mobj->rendermode = var_simpleShadowMat->rendermode;
    setMaterialColor(mobj);
    tobj = mobj->tobj;
    HSD_TObjSetup(tobj);
    HSD_TObjSetupTextureCoordGen(tobj);
    HSD_MOBJ_METHOD(mobj)->setup_tev(mobj, tobj, mobj->rendermode);
    if (HSD_StateGetNumTevStages() == 0) {
        HSD_TevDesc td;
        td.flags = 0;
        td.stage = HSD_StateAssignTev();
        td.coord = 0xFF;
        td.map = 0xFF;
        td.color = 4;
        td.u.tevop.tevmode = 4;
        HSD_SetupTevStage(&td);
    }
    pe = (SimpleShadow_IsPrimaryPass() == 1) ? &var_simpleShadowPrimaryPE : &var_simpleShadowSecondaryPE;
    if (pe != NULL) {
        if (var_simpleShadowColorUpdate != 0) {
            HSD_StateSetColorUpdate(1);
        } else {
            HSD_StateSetColorUpdate(pe->flags & 1);
        }
        HSD_StateSetAlphaUpdate(pe->flags & 2);
        HSD_StateSetDstAlpha(pe->flags & 4, pe->dst_alpha);
        HSD_StateSetBlendMode(pe->type, pe->src_factor, pe->dst_factor, pe->logic_op);
        HSD_StateSetZMode(pe->flags & 0x10, pe->z_comp, pe->flags & 0x20);
        HSD_StateSetZCompLoc(pe->flags & 8);
        HSD_StateSetAlphaCompare(pe->alpha_comp0, pe->ref0, pe->alpha_op, pe->alpha_comp1, pe->ref1);
        HSD_StateSetDither(pe->flags & 0x40);
    }
    HSD_SetTevRegAll();
    HSD_StateSetNumTevStages();
    HSD_StateSetNumTexGens();
    HSD_SetupChannelMode(rendermode);
}

void SimpleShadow_MObjInfoInit(void) {
    hsdInitClassInfo(HSD_CLASS_INFO(&SimpleShadow_MObjInfo), HSD_CLASS_INFO(&hsdMObj), "shadow mobj library", "shadow mobj", sizeof(HSD_MObjInfo), sizeof(HSD_MObj));
    SimpleShadow_MObjInfo.setup = SimpleShadow_MObjSetup;
}

