#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/lobj.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/tev.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/util.h"

static HSD_Chan chan0 = { NULL, 1, 0, { 0, 0, 0, 0 }, { 0xFF, 0xFF, 0xFF, 0xFF }, 1, 0, 0, 0, 0, 0, NULL };

static HSD_Chan chan1 = { NULL, 0, 0, { 0, 0, 0, 0 }, { 0xFF, 0xFF, 0xFF, 0xFF }, 1, 0, 0, 0, 2, 1, NULL };

static HSD_Chan chan2 = { NULL, 2, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 1, 0, 0, 0, 2, 1, NULL };

static HSD_Chan chan3 = { NULL, 2, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0, 0, 1, 0, 2, 1, NULL };

static HSD_Chan chan4 = { NULL, 0, 0, { 0, 0, 0, 0 }, { 0xFF, 0xFF, 0xFF, 0xFF }, 0, 0, 1, 0, 0, 2, NULL };

static HSD_Chan chan5 = { NULL, 2, 0, { 0, 0, 0, 0 }, { 0, 0, 0, 0xFF }, 0, 0, 1, 0, 0, 2, NULL };

static u8 state_line_width;
static s32 state_line_tex_offsets;
static u8 state_point_size;
static s32 state_point_tex_offsets;
static s32 state_cull_mode;
static s32 state_blend_type;
static s32 state_src_factor;
static s32 state_dst_factor;
static s32 state_logic_op;
static u8 state_z_enable;
static s32 state_z_func;
static u8 state_z_update;
static s32 state_alpha_comp0;
static u8 state_alpha_ref0;
static s32 state_alpha_op;
static s32 state_alpha_comp1;
static u8 state_alpha_ref1;
static u8 state_color_update;
static u8 state_alpha_update;
static u8 state_enable_dst_alpha;
static u8 state_dst_alpha;
static u8 state_before_tex;
static u8 state_dither;

static struct matstate_t {
    GXColor ambient;
    GXColor diffuse;
    GXColor specular;
    u8 alpha;
    f32 shininess;
} matstate;

static GXColor dark_matter = { 0, 0, 0, 0xFF };

void HSD_SetupChannelMode(u32 rendermode)
{
    u32 diffuse_mode;
    HSD_LObj* lobj;
    s32 n;
    u32 alpha_mode;
    s32 i;
    BOOL spec;
    BOOL alpha_sep;
    u8 a;

    spec = FALSE;
    alpha_sep = FALSE;
    diffuse_mode = rendermode & 3;
    if (diffuse_mode == 0) {
        diffuse_mode = 1;
    }
    alpha_mode = rendermode & 0x6000;
    if (alpha_mode == 0) {
        alpha_mode = diffuse_mode << 13;
    }

    if (rendermode & 8) {
        chan0.light_mask = HSD_LObjGetLightMaskSpecular();
        HSD_SetupChannel(&chan0);
        spec = TRUE;
        n = HSD_LObjGetNbActive();
        for (i = 0; i < n; i++) {
            lobj = HSD_LObjGetActiveByIndex(i);
            if (lobj != NULL) {
                HSD_LObjSetup(lobj, lobj->color, matstate.shininess);
            }
        }
    }

    if (rendermode & 4) {
        lobj = HSD_LObjGetActiveByID(0x100);
        if (lobj != NULL && (lobj->flags & 4)) {
            HSD_MulColor(&matstate.ambient, &lobj->color, &chan1.amb_color);
        } else {
            chan1.amb_color = dark_matter;
        }
        chan1.mat_src = (diffuse_mode >> 1) & 1;
        chan1.light_mask = HSD_LObjGetLightMaskDiffuse();
        HSD_SetupChannel(&chan1);
        if (alpha_mode & 0x4000) {
            chan2.chan = 3;
            alpha_sep = TRUE;
            HSD_SetupChannel(&chan3);
        } else {
            chan2.chan = 2;
        }
        chan2.light_mask = HSD_LObjGetLightMaskAlpha();
        if (lobj != NULL && (lobj->flags & 0x10)) {
            a = lobj->color.a;
        } else {
            a = 0;
        }
        if (chan2.light_mask != 0) {
            chan2.enable = 1;
            chan2.mat_color.a = 0xFF;
            chan2.amb_color.a = a;
        } else {
            chan2.enable = 0;
            chan2.mat_color.a = a;
        }
        HSD_SetupChannel(&chan2);
    } else {
        chan4.mat_src = (diffuse_mode >> 1) & 1;
        HSD_SetupChannel(&chan4);
        chan5.mat_src = (alpha_mode >> 14) & 1;
        HSD_SetupChannel(&chan5);
    }

    if (spec) {
        if (!alpha_sep) {
            HSD_DisableChannelLighting(3);
        }
        HSD_StateSetNumChans(2);
    } else if (alpha_sep) {
        HSD_DisableChannelLighting(1);
        HSD_StateSetNumChans(2);
    } else {
        HSD_DisableChannelLighting(5);
        HSD_StateSetNumChans(1);
    }
}

void HSD_SetupPEMode(u32 flags, HSD_PEDesc* pe)
{
    if (pe != NULL) {
        HSD_StateSetColorUpdate(pe->flags & 1);
        HSD_StateSetAlphaUpdate(pe->flags & 2);
        HSD_StateSetDstAlpha(pe->flags & 4, pe->dst_alpha);
        HSD_StateSetBlendMode(pe->type, pe->src_factor, pe->dst_factor, pe->logic_op);
        HSD_StateSetZMode(pe->flags & 0x10, pe->z_comp, pe->flags & 0x20);
        HSD_StateSetZCompLoc(pe->flags & 8);
        HSD_StateSetAlphaCompare(pe->alpha_comp0, pe->ref0, pe->alpha_op, pe->alpha_comp1, pe->ref1);
        HSD_StateSetDither(pe->flags & 0x40);
        return;
    }
    HSD_StateSetColorUpdate(1);
    HSD_StateSetAlphaUpdate(0);
    HSD_StateSetDstAlpha(0, 0);
    HSD_StateSetBlendMode((flags & 0x40000000) ? 1 : 0, 4, 5, 0xF);
    HSD_StateSetZMode(1, (flags & 0x08000000) ? 7 : 3, (u8)((flags & 0x20000000) ? 0 : 1));
    if (!(flags & 0x20000000) && (flags & 0x40000000)) {
        HSD_StateSetZCompLoc(0);
        HSD_StateSetAlphaCompare(4, 0, 0, 4, 0);
    } else {
        HSD_StateSetZCompLoc(1);
        HSD_StateSetAlphaCompare(7, 0, 0, 7, 0);
    }
    HSD_StateSetDither(0);
}

static inline void setupTevMode_last(void)
{
    if (!HSD_StateGetNumTevStages()) {
        HSD_TevDesc tevdesc;
        tevdesc.flags = 0;
        tevdesc.stage = HSD_StateAssignTev();
        tevdesc.coord = 0xFF;
        tevdesc.map = 0xFF;
        tevdesc.color = 4;
        tevdesc.u.tevop.tevmode = 4;
        HSD_SetupTevStage(&tevdesc);
    }
}

void HSD_SetupRenderModeWithCustomPE(u32 rendermode, HSD_PEDesc* pe)
{
    setupTevMode_last();
    HSD_SetupPEMode(rendermode, pe);
    HSD_SetTevRegAll();
    HSD_StateSetNumTevStages();
    HSD_StateSetNumTexGens();
    HSD_SetupChannelMode(rendermode);
}

void HSD_SetupRenderMode(u32 rendermode)
{
    HSD_SetupRenderModeWithCustomPE(rendermode, NULL);
}

extern const f32 TevFloatZero;

extern const f32 TevFloatOne;

extern const f32 STRUCT_FLOAT_COUNT_1805E5A00;

void HSD_SetMaterialColor(GXColor ambient, GXColor diffuse, GXColor specular, f32 alpha)
{
    matstate.ambient = ambient;
    matstate.diffuse = diffuse;
    matstate.specular = specular;
    matstate.alpha = STRUCT_FLOAT_COUNT_1805E5A00 *
        (alpha <= TevFloatZero ? TevFloatZero
         : alpha >= TevFloatOne ? TevFloatOne : alpha);
}

void HSD_SetMaterialShininess(f32 shininess)
{
    matstate.shininess = shininess;
}

void HSD_StateSetLineWidth(u8 width, s32 texOffsets)
{
    if (state_line_width != width || state_line_tex_offsets != texOffsets) {
        GXSetLineWidth(width, texOffsets);
        state_line_width = width;
        state_line_tex_offsets = texOffsets;
    }
}

void HSD_StateSetCullMode(s32 mode)
{
    if (state_cull_mode != mode) {
        GXSetCullMode(mode);
        state_cull_mode = mode;
    }
}

void HSD_StateSetBlendMode(s32 type, s32 src_factor, s32 dst_factor, s32 op)
{
    if (state_blend_type != type || state_src_factor != src_factor ||
        state_dst_factor != dst_factor || state_logic_op != op)
    {
        GXSetBlendMode(type, src_factor, dst_factor, op);
        state_blend_type = type;
        state_src_factor = src_factor;
        state_dst_factor = dst_factor;
        state_logic_op = op;
    }
}

void HSD_StateSetZMode(s32 arg0, s32 func, s32 arg2)
{
    u32 enable = arg0 ? 1 : 0;
    u32 update = arg2 ? 1 : 0;

    if (state_z_enable != enable || state_z_func != func || state_z_update != update) {
        GXSetZMode(enable, func, update);
        state_z_enable = enable;
        state_z_func = func;
        state_z_update = update;
    }
}

void HSD_StateSetPointSize(u8 pointSize, s32 texOffsets)
{
    if (state_point_size != pointSize || state_point_tex_offsets != texOffsets) {
        GXSetPointSize(pointSize, texOffsets);
        state_point_size = pointSize;
        state_point_tex_offsets = texOffsets;
    }
}

void HSD_StateSetAlphaCompare(s32 comp0, u8 ref0, s32 op, s32 comp1, u8 ref1)
{
    if (state_alpha_comp0 != comp0 || state_alpha_ref0 != ref0 ||
        state_alpha_op != op || state_alpha_comp1 != comp1 ||
        state_alpha_ref1 != ref1)
    {
        GXSetAlphaCompare(comp0, ref0, op, comp1, ref1);
        state_alpha_comp0 = comp0;
        state_alpha_ref0 = ref0;
        state_alpha_op = op;
        state_alpha_comp1 = comp1;
        state_alpha_ref1 = ref1;
    }
}

void HSD_StateSetColorUpdate(u32 update_enable)
{
    update_enable = update_enable ? 1 : 0;
    if (state_color_update != update_enable) {
        GXSetColorUpdate(update_enable);
        state_color_update = update_enable;
    }
}

void HSD_StateSetAlphaUpdate(u32 update_enable)
{
    update_enable = update_enable ? 1 : 0;
    if (state_alpha_update != update_enable) {
        GXSetAlphaUpdate(update_enable);
        state_alpha_update = update_enable;
    }
}

void HSD_StateSetDstAlpha(s32 arg0, u8 alpha)
{
    u32 enable = arg0 ? 1 : 0;
    if (state_enable_dst_alpha != enable || state_dst_alpha != alpha) {
        GXSetDstAlpha(enable, alpha);
        state_enable_dst_alpha = enable;
        state_dst_alpha = alpha;
    }
}

void HSD_StateSetZCompLoc(u32 before_tex)
{
    before_tex = before_tex ? 1 : 0;
    if (state_before_tex != before_tex) {
        GXSetZCompLoc(before_tex);
        state_before_tex = before_tex;
    }
}

void HSD_StateSetDither(u32 dither)
{
    dither = dither ? 1 : 0;
    if (state_dither != dither) {
        GXSetDither(dither);
        state_dither = dither;
    }
}

void _HSD_StateInvalidatePrimitive(void)
{
    state_point_size = 0;
    state_cull_mode = -1;
    state_line_width = -1;
}

void _HSD_StateInvalidateVtxAttr(void)
{
    HSD_ClearVtxDesc();
}

void _HSD_StateInvalidateRenderMode(void)
{
    state_blend_type = -1;
    state_src_factor = -1;
    state_dst_factor = -1;
    state_logic_op = -1;
    state_z_enable = -1;
    state_z_func = -1;
    state_z_update = -1;
    state_alpha_comp0 = -1;
    state_alpha_ref0 = 0;
    state_alpha_op = -1;
    state_alpha_comp1 = -1;
    state_alpha_ref1 = 0;
    state_color_update = -1;
    state_alpha_update = -1;
    state_enable_dst_alpha = -1;
    state_dst_alpha = 0;
    state_before_tex = -1;
    state_dither = -1;
}

static struct invalidate_funcs_t {
    s32 mask;
    void (*func)(void);
} invalidate_funcs[] = {
    { 1, _HSD_StateInvalidatePrimitive },
    { 2, _HSD_StateInvalidateVtxAttr },
    { 4, _HSD_StateInvalidateColorChannel },
    { 8, _HSD_StateInvalidateTevStage },
    { 16, _HSD_StateInvalidateTevRegister },
    { 32, _HSD_StateInvalidateTexCoordGen },
    { 64, _HSD_StateInvalidateRenderMode },
    { 0, NULL },
};

void HSD_StateInvalidate(s32 mask)
{
    s32 i;
    s32 m;
    for (i = 0; (m = invalidate_funcs[i].mask) != 0; i++) {
        if (mask & m) {
            invalidate_funcs[i].func();
        }
    }
}

/* POOL: this file owns these .sdata2 slots (sole reader HSD_SetMaterialColor); written as literals the object differs
 * (the pool comes out 255.0f, 0.0f, 1.0f and 8 instruction words of the clamp differ), so the reads stay externs
 * and the slots are defined after the last user. 255.0f is always hoisted ahead of the clamp. */
__declspec(section ".sdata2") const f32 TevFloatZero = 0.0f;
__declspec(section ".sdata2") const f32 TevFloatOne = 1.0f;
__declspec(section ".sdata2") const f32 STRUCT_FLOAT_COUNT_1805E5A00 = 255.0f;
/* END POOL */
