/* SIS text renderer (sysdolphin baselib hsd_3A76.c), ported from the Melee
   decomp. The glyph tables (320 entries in KAR) and the font atlas are in
   sislib_font.c. */
#include <sysdolphin/baselib/sislib.h>
#include "dolphin/gx/GXStruct.h"
#include <dolphin/gx/GXEnum.h>
#include "sysdolphin/baselib/cobj.h"

#include "dolphin/gx/GXVert.h"
#include "game/lbarchive.h"
#include "sysdolphin/baselib/state.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/mobj.h"
#include "dolphin/mtx.h"

static inline void GXEnd(void) {}

#define SIS_SAVED_CURSOR_SIZE 4
#define SIS_GET_U16(p) (*(u16*) (p))
#define SIS_GET_S16(p) (*(s16*) (p))
#define SIS_GET_SAVED_CURSOR(p) (*(u8**) (p))
#define SIS_GET_JUMP_TARGET(p) (*(u8**) (p))

void HSD_SisLib_PushState(HSD_Text* text, const u8* cursor, u8 flags)
{
    switch ((u8) (flags & 0x7F)) {
    case 1: {
        u8* old_buf;
        u32 count;
        int idx;
        int new_capacity;
        int old_capacity;

        old_capacity = text->state_stack_capacity;
        if (old_capacity < (s32) (text->state_stack_used + 5)) {
            new_capacity = old_capacity + 0x10;
            old_buf = text->state_stack;
            text->state_stack = HSD_SisLib_Alloc(new_capacity);
            text->state_stack_capacity = (u16) new_capacity;
            count = old_capacity;
            for (idx = 0; (u32) idx < count; idx++) {
                text->state_stack[idx] = old_buf[idx];
            }
            while (idx < (s32) text->state_stack_capacity) {
                text->state_stack[idx] = 0;
                idx += 1;
            }
            HSD_SisLib_Free(old_buf);
        }
        text->state_stack[text->state_stack_used++] =
            (u8) ((s32) (256.0F * text->spacing.x) >> 8);
        text->state_stack[text->state_stack_used++] =
            (u8) (s32) (256.0F * text->spacing.x);
        text->state_stack[text->state_stack_used++] =
            (u8) ((s32) (256.0F * text->spacing.y) >> 8);
        text->state_stack[text->state_stack_used++] =
            (u8) (s32) (256.0F * text->spacing.y);
        text->state_stack[text->state_stack_used++] = flags;
        return;
    }
    case 2: {
        int old_capacity;
        u32 count;
        int idx;
        u8* old_buf;
        int new_capacity;

        old_capacity = text->state_stack_capacity;
        if (old_capacity < (s32) (text->state_stack_used + 4)) {
            new_capacity = old_capacity + 0x10;
            old_buf = text->state_stack;
            text->state_stack = HSD_SisLib_Alloc(new_capacity);
            text->state_stack_capacity = (u16) new_capacity;
            count = old_capacity;
            for (idx = 0; (u32) idx < count; idx++) {
                text->state_stack[idx] = old_buf[idx];
            }
            while (idx < (s32) text->state_stack_capacity) {
                text->state_stack[idx] = 0;
                idx += 1;
            }
            HSD_SisLib_Free(old_buf);
        }
        text->state_stack[text->state_stack_used++] = text->active_color.r;
        text->state_stack[text->state_stack_used++] = text->active_color.g;
        text->state_stack[text->state_stack_used++] = text->active_color.b;
        text->state_stack[text->state_stack_used++] = flags;
        return;
    }
    case 3: {
        int old_capacity;
        u32 count;
        int idx;
        u8* old_buf;
        int new_capacity;

        old_capacity = text->state_stack_capacity;
        if (old_capacity < (s32) (text->state_stack_used + 5)) {
            new_capacity = old_capacity + 0x10;
            old_buf = text->state_stack;
            text->state_stack = HSD_SisLib_Alloc(new_capacity);
            text->state_stack_capacity = (u16) new_capacity;
            count = old_capacity;
            for (idx = 0; (u32) idx < count; idx++) {
                text->state_stack[idx] = old_buf[idx];
            }
            while (idx < (s32) text->state_stack_capacity) {
                text->state_stack[idx] = 0;
                idx += 1;
            }
            HSD_SisLib_Free(old_buf);
        }
        text->state_stack[text->state_stack_used++] =
            (u8) ((s32) (256.0F * text->scale.x) >> 8);
        text->state_stack[text->state_stack_used++] =
            (u8) (s32) (256.0F * text->scale.x);
        text->state_stack[text->state_stack_used++] =
            (u8) ((s32) (256.0F * text->scale.y) >> 8);
        text->state_stack[text->state_stack_used++] =
            (u8) (s32) (256.0F * text->scale.y);
        text->state_stack[text->state_stack_used++] = flags;
        return;
    }
    case 4: {
        int old_capacity;
        u32 count;
        int idx;
        u8* old_buf;
        int new_capacity;

        old_capacity = text->state_stack_capacity;
        if (old_capacity < (s32) (text->state_stack_used + 2)) {
            new_capacity = old_capacity + 0x10;
            old_buf = text->state_stack;
            text->state_stack = HSD_SisLib_Alloc(new_capacity);
            text->state_stack_capacity = (u16) new_capacity;
            count = old_capacity;
            for (idx = 0; (u32) idx < count; idx++) {
                text->state_stack[idx] = old_buf[idx];
            }
            while (idx < (s32) text->state_stack_capacity) {
                text->state_stack[idx] = 0;
                idx += 1;
            }
            HSD_SisLib_Free(old_buf);
        }
        text->state_stack[text->state_stack_used++] = text->alignment;
        text->state_stack[text->state_stack_used++] = flags;
        return;
    }
    case 5: {
        int new_capacity;
        u32 count;
        int idx;
        int old_capacity;
        u8* old_buf;

        old_capacity = text->state_stack_capacity;
        if (old_capacity <
            (s32) (text->state_stack_used + SIS_SAVED_CURSOR_SIZE + 1))
        {
            new_capacity = old_capacity + 0x10;
            old_buf = text->state_stack;
            text->state_stack = HSD_SisLib_Alloc(new_capacity);
            text->state_stack_capacity = (u16) new_capacity;
            count = old_capacity;
            for (idx = 0; (u32) idx < count; idx++) {
                text->state_stack[idx] = old_buf[idx];
            }
            while (idx < (s32) text->state_stack_capacity) {
                text->state_stack[idx] = 0;
                idx += 1;
            }
            HSD_SisLib_Free(old_buf);
        }
        if (SIS_SAVED_CURSOR_SIZE > 4) {
            int shift;

            for (shift = (SIS_SAVED_CURSOR_SIZE - 1) * 8; shift >= 32;
                 shift -= 8)
            {
                text->state_stack[text->state_stack_used++] =
                    (u8) ((u32) cursor >> shift);
            }
        }
        text->state_stack[text->state_stack_used++] =
            (u8) ((u32) cursor >> 24);
        text->state_stack[text->state_stack_used++] =
            (u8) (((u32) cursor >> 16) & 0xFF);
        text->state_stack[text->state_stack_used++] =
            (u8) (((u32) cursor >> 8) & 0xFF);
        text->state_stack[text->state_stack_used++] = (u8) (u32) cursor;
        text->state_stack[text->state_stack_used++] = flags;
    }
    }
}

u8* HSD_SisLib_PopState(HSD_Text* text, s32 flags)
{
    u8 entry;
    s32 flag_hi;
    s32 entry_flags;
    s32 target_type;
    u8* result;
    s32 remove_size;
    s32 pos;

    flag_hi = flags & 0x80;
    target_type = flags & 0x7F;
    pos = text->state_stack_used;
    result = NULL;
    remove_size = 0;
    while (pos >= 0) {
        entry_flags = text->state_stack[pos] & 0x80;
        switch (text->state_stack[pos] & 0x7F) { /* irregular */
        case 1:
            pos -= 4;
            if ((flags & 0x7F) == 1) {
                text->spacing.x =
                    (f32) SIS_GET_S16(text->state_stack + pos) / 256.0F;
                text->spacing.y =
                    (f32) SIS_GET_S16(text->state_stack + pos + 2) / 256.0F;
                if (flag_hi == entry_flags) {
                    remove_size = 5;
                }
                goto done;
            }
            break;
        case 2:
            pos -= 3;
            if ((flags & 0x7F) == 2) {
                text->active_color.r = text->state_stack[pos];
                text->active_color.g = text->state_stack[pos + 1];
                text->active_color.b = text->state_stack[pos + 2];
                if (flag_hi == entry_flags) {
                    remove_size = 4;
                }
                goto done;
            }
            break;
        case 3:
            pos -= 4;
            if ((flags & 0x7F) == 3) {
                text->scale.x =
                    (f32) SIS_GET_U16(text->state_stack + pos) / 256.0F;
                text->scale.y =
                    (f32) SIS_GET_U16(text->state_stack + pos + 2) / 256.0F;
                if (flag_hi == entry_flags) {
                    remove_size = 5;
                }
                goto done;
            }
            break;
        case 4:
            pos -= 1;
            if ((flags & 0x7F) == 4) {
                text->alignment = text->state_stack[pos];
                if (flag_hi == entry_flags) {
                    remove_size = 2;
                }
                goto done;
            }
            break;
        case 5:
            pos -= SIS_SAVED_CURSOR_SIZE;
            if ((flags & 0x7F) == 5) {
                result = SIS_GET_SAVED_CURSOR(text->state_stack + pos);
                if (flag_hi == entry_flags) {
                    remove_size = SIS_SAVED_CURSOR_SIZE + 1;
                }
                goto done;
            }
            break;
        }
        pos -= 1;
    }
done:
    if (remove_size != 0) {
        while ((pos + remove_size) < (s32) text->state_stack_used) {
            text->state_stack[pos] = text->state_stack[pos + remove_size];
            pos += 1;
        }
        while (pos < (s32) text->state_stack_used) {
            text->state_stack[pos] = 0;
            pos += 1;
        }
        text->state_stack_used -= remove_size;
    }
    return result;
}

void HSD_SisLib_DetermineHeightAndWidth(u8* cursor, HSD_Text* text, f32* out_width,
                         f32* out_height)
{
    u8** sis;
    TextGlyphMetrics* glyph_widths;
    TextGlyphMetrics* default_widths = var_sislibGlyphMetrics;
    f32 saved_scale_x;
    f32 saved_scale_y;
    f32 saved_spacing;
    u16 scale_val;
    u16 kern_enabled;
    u16 saved_stack_used;
    u16 glyph_code;
    s32 kern_width;
    s32 clear_idx;
    u8* pop_result;
    u8 opcode;
    saved_scale_x = text->scale.x;
    saved_scale_y = text->scale.y;
    saved_spacing = text->spacing.x;
    kern_enabled = text->kerning;
    sis = sis_tables[text->font_idx];
    saved_stack_used = text->state_stack_used;
    if (sis != NULL) {
        glyph_widths = (TextGlyphMetrics*) sis[1];
    }
    *out_width = 0.0F;
    *out_height = 32.0F * text->scale.y;
    for (;; cursor++) {
        opcode = *cursor;
        switch (opcode) {
        case 0:
            pop_result = HSD_SisLib_PopState(text, 0x85);
            if (pop_result != NULL) {
                cursor = pop_result + 4;
                continue;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 7:
            break;
        case 9:
            HSD_SisLib_PushState(text, cursor, 0x85U);
            /* fallthrough */
        case 8:
            cursor = SIS_GET_JUMP_TARGET(cursor + 1) - 1;
            continue;
        case 14:
            HSD_SisLib_PushState(text, cursor, 0x83U);
            text->scale.x = (f32) SIS_GET_U16(cursor + 1) / 256.0F;
            scale_val = SIS_GET_U16(cursor + 3);
            cursor += 4;
            text->scale.y = (f32) scale_val / 256.0F;
            continue;
        case 15:
            HSD_SisLib_PopState(text, 0x83);
            continue;
        case 6:
            cursor += 4;
            continue;
        case 10:
            if ((text->alloc_data == NULL) || (kern_enabled == 0)) {
                HSD_SisLib_PushState(text, cursor, 0x81U);
                text->spacing.x = (f32) SIS_GET_S16(cursor + 1) / 256.0F;
            }
            cursor += 4;
            continue;
        case 11:
            if ((text->alloc_data == NULL) || (kern_enabled == 0)) {
                HSD_SisLib_PopState(text, 0x81);
            }
            continue;
        case 12:
            cursor += 3;
            continue;
        case 5:
            cursor += 2;
            continue;
        case 22:
            kern_enabled = 1;
            continue;
        case 23:
            kern_enabled = 0;
            continue;
        case 26:
            *out_width += text->scale.x * (16.0F + text->spacing.x);
            if (*out_height < (32.0F * text->scale.y)) {
                *out_height = 32.0F * text->scale.y;
            }
            continue;
        default:
            if (opcode >= 0x20U) {
                *out_width += text->scale.x * (32.0F + text->spacing.x);
                if (kern_enabled != 0) {
                    glyph_code = SIS_GET_U16(cursor);
                    if (glyph_code < 0x4000U) {
                        TextGlyphMetrics* pair =
                            &default_widths[(u16) (glyph_code - 0x2000)];
                        kern_width = pair->left + pair->right - 2;
                        *out_width =
                            -((text->scale.x * (f32) kern_width) - *out_width);
                    } else {
                        TextGlyphMetrics* pair =
                            &glyph_widths[(u16) (glyph_code - 0x4000)];
                        kern_width = pair->left + pair->right - 2;
                        *out_width =
                            -((text->scale.x * (f32) kern_width) - *out_width);
                    }
                }
                if (*out_height < (32.0F * text->scale.y)) {
                    *out_height = 32.0F * text->scale.y;
                }
                cursor += 1;
            }
            continue;
        }
        break;
    }
    *out_width -= text->spacing.x;
    text->scale.x = saved_scale_x;
    text->scale.y = saved_scale_y;
    text->spacing.x = saved_spacing;
    text->state_stack_used = saved_stack_used;
    clear_idx = text->state_stack_used;
    while (clear_idx < (s32) text->state_stack_capacity) {
        text->state_stack[clear_idx] = 0;
        clear_idx += 1;
    }
}

/* deliberately a plain static, not inline: compiling it here pools 1.0F/0.5F before HSD_SisLib_GXLink's constants (the
   target .sdata2 order). It is inlined at both call sites and the linker dead-strips the out-of-line copy. */
static void sisFitLineToBox(HSD_Text* text, f32 measured_width)
{
    if ((text->fitting == 1) && (text->box_size_x < measured_width)) {
        text->current_width = 0.0F;
        text->fit_scale = (text->box_size_x / measured_width);
    } else {
        text->fit_scale = 1.0F;
        switch ((s32) text->alignment) {
        case 1:
            text->current_width =
                (f32) (0.5F * (text->box_size_x - measured_width));
            break;
        case 2:
            text->current_width = (text->box_size_x - measured_width);
            break;
        default:
            text->current_width = 0.0F;
            break;
        }
    }
}

void HSD_SisLib_GXLink(HSD_GObj* gobj, u32 pass)
{
    // clang-format off
    HSD_Text *text;
    f32 min_x;
    f32 neg_quad_top;
    f32 max_x;
    f32 min_y;
    f32 max_y;
    f32 neg_quad_bottom;
    u8 saved_color_r;
    TextGlyphTexture *glyph_images = NULL;
    TextGlyphMetrics *glyph_widths = NULL;

    GXTexObj tex_obj;
    u8 *sis_cursor;
    u16 tex_offset;
    u8 saved_color_g;
    Mtx m;
    f32 clip_right;
    f32 glyph_h;
    f32 scale_x;
    u8 saved_kerning;
    f32 glyph_x;
    u8 saved_color_b;
    u8 saved_fitting;
    f32 quad_right;
    f32 scale_y;
    u8 saved_alignment;
    u16 glyph_idx;
    f32 quad_top;
    u16 char_delay;
    f32 quad_bottom;
    u16 newline_delay;
    f32 uv_left;
    f32 uv_right;
    f32 line_width_out;
    f32 glyph_size;
    f32 uv_top;
    f32 uv_bottom;
    f32 line_height_out;
    u16 saved_stack_used;
    u32 skip_count;
    f32 saved_font_size_x;
    f32 saved_font_size_y;
    f32 saved_scale_x;

    f32 saved_scale_y;
    u32 line_started;

    TextGlyphTexture *default_images = HSD_SisLib_FontAtlas;
    TextGlyphMetrics *default_widths = var_sislibGlyphMetrics;

    if (gobj != NULL) {
        if (pass != 2) {
            return;
        }
        text = HSD_GObjGetUserData(gobj);
    } else {
        text = (HSD_Text*) pass;
    }
    if (text->hidden == 0 && text->sis_buffer != NULL) {
        sis_cursor = text->sis_buffer;
        if (gobj != NULL) {
            u8 **sis = sis_tables[text->font_idx];
            if (sis != NULL) {
                glyph_images = (TextGlyphTexture*) sis[0];
                glyph_widths = (TextGlyphMetrics*) sis[1];
            }
        }
        if (gobj != NULL) {
            if (text->depth_compare != 0) {
                HSD_StateSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
            } else {
                HSD_StateSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
            }
            HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), (MtxPtr)&m);
        } else {
            Mtx44 projection_m;

            GXSetZMode(0U, 0U, 0U);
            GXSetViewport(0.0F, 0.0F, 640.0F, 480.0F, 0.0F, 1.0F);
            GXSetScissor(0, 0, 0x280, 0x1E0);
            C_MTXOrtho(projection_m, 0.0F, -480.0F, 0.0F, 640.0F, 0.0F, 2.0F);
            GXSetProjection(projection_m, 0);
            m[0][0] = 1.0F;
            m[0][1] = 0.0F;
            m[0][2] = 0.0F;
            m[0][3] = 0.0F;
            m[1][0] = 0.0F;
            m[1][1] = 1.0F;
            m[1][2] = 0.0F;
            m[1][3] = 0.0F;
            m[2][0] = 0.0F;
            m[2][1] = 0.0F;
            m[2][2] = 1.0F;
            m[2][3] = -1.0F;
        }
        GXSetCurrentMtx(0);
        GXLoadPosMtxImm((MtxPtr)&m, 0);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_DISABLE, GX_PTIDENTITY);
        if (gobj != NULL) {
            HSD_StateSetNumChans(0);
        } else {
            GXSetNumChans(0U);
        }
        GXClearVtxDesc();
        GXSetCullMode(GX_CULL_NONE);
        GXSetNumTexGens(1U);
        GXSetNumTevStages(1U);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_RGBA6, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_POS_XYZ, GX_RGBA6, 0);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_OR, GX_GREATER, GX_NEVER);
        GXSetColorUpdate(GX_ENABLE);
        GXSetAlphaUpdate(GX_DISABLE);
        if (gobj != NULL) {
            if (text->render_callback != NULL) {
                text->render_callback(gobj);
            }
        }
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        // first quad is the background
        if (text->bg_color.a != 0) {
            min_x = text->pos_x;
            min_y = text->pos_y;
            max_x =
                (text->box_size_x * text->font_size.x) + text->pos_x;
            max_y =
                (text->box_size_y * text->font_size.y) + text->pos_y;
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
            GXSetTevColor(GX_TEVREG0, text->bg_color);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4U);
            // @note: could be inlined
            GXPosition3f32(min_x, -min_y, text->pos_z);
            GXTexCoord2f32(0.0F, 0.0F);
            GXPosition3f32(max_x, -min_y, text->pos_z);
            GXTexCoord2f32(1.0F, 0.0F);
            GXPosition3f32(max_x, -max_y, text->pos_z);
            GXTexCoord2f32(1.0F, 1.0F);
            GXPosition3f32(min_x, -max_y, text->pos_z);
            GXTexCoord2f32(0.0F, 1.0F);
            GXEnd();
        }
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
        if (text->use_scissor != 0) {
            min_x = (text->scissor.z * text->font_size.x) + text->pos_x;
            max_x = (text->font_size.x * (text->box_size_x - text->scissor.w)) + text->pos_x;
            min_y = (text->scissor.x * text->font_size.y) + text->pos_y;
            max_y = (text->font_size.y * (text->box_size_y - text->scissor.y)) + text->pos_y;
        }
        if (text->alloc_data != NULL) {
            text->spacing.x = text->default_spacing.x;
            text->spacing.y = text->default_spacing.y;
            // interesting pattern... is there a U8Vec3?
            text->alignment = text->default_alignment;
            text->kerning = text->default_kerning;
            text->fitting = text->default_fitting;
        }
        {

        restart:
            text->current_height = 0.0F;
            line_started = 0U;
            saved_color_r = text->active_color.r;
            saved_color_g = text->active_color.g;
            saved_color_b = text->active_color.b;
            saved_font_size_x = text->scale.x;
            saved_font_size_y = text->scale.y;
            saved_scale_x = text->spacing.x;
            saved_scale_y = text->spacing.y;
            saved_alignment = text->alignment;
            saved_kerning = text->kerning;
            saved_fitting = text->fitting;
            char_delay = text->char_delay;
            newline_delay = text->newline_delay;
            skip_count = text->shown_count;
            saved_stack_used = text->state_stack_used;
            for (;;) {
                if ((sis_cursor == text->wait_cursor) && (text->var_wait_input != 0)) {
                    break;
                }
                if ((sis_cursor == text->wait_cursor) && text->wait_timer) {
                    text->wait_timer--;
                    break;
                } else {
                    u8* pop_result;
                    s32 clear_idx;
                    f32 x_origin;
                    s16 y_offset;
                    u8 opcode = *sis_cursor;
                    switch (*sis_cursor) {
                        case 0:
                            pop_result = HSD_SisLib_PopState(text, 5);
                            if (pop_result != NULL) {
                                sis_cursor = pop_result + 4;
                                break;
                            }
                            goto render_done;
                        case 1:
                            text->wait_cursor = NULL;
                            clear_idx = 0;
                            text->active_color = text->text_color;
                            text->scale.x = text->default_scale.x;
                            text->scale.y = text->default_scale.y;
                            text->spacing.x = text->default_spacing.x;
                            text->spacing.y = text->default_spacing.y;
                            text->char_delay = text->default_char_delay;
                            text->newline_delay = text->default_newline_delay;
                            text->alignment = text->default_alignment;
                            text->kerning = text->default_kerning;
                            text->fitting = text->default_fitting;
                            text->wait_timer = 0U;
                            text->var_wait_input = 0U;
                            while (clear_idx < (s32) text->state_stack_capacity) {
                                text->state_stack[clear_idx] = 0;
                                clear_idx += 1;
                            }
                            text->state_stack_used = 0;
                            /* fallthrough */
                        case 2:
                            text->shown_count = 0;
                            sis_cursor += 1;
                            text->sis_buffer = sis_cursor;
                            goto restart;
                        case 3:
                            if (line_started == 0U) {
                                line_height_out = 32.0F * text->scale.y;
                            }
                            line_started = 0U;
                            text->current_height = ((text->font_size.y * ((text->scale.y * text->spacing.y) + line_height_out)) + text->current_height);
                            if (skip_count != 0U) {
                                skip_count -= 1;
                            } else {
                                text->shown_count += 1;
                                text->wait_timer = newline_delay;
                                text->wait_cursor = sis_cursor + 1;
                            }
                            break;
                        case 4:
                            if (skip_count != 0U) {
                                skip_count -= 1;
                            } else {
                                text->shown_count += 1;
                                text->var_wait_input = 1U;
                                text->wait_cursor = sis_cursor + 1;
                            }
                            break;
                        case 5:
                            if (skip_count != 0U) {
                                skip_count -= 1;
                            } else {
                                text->shown_count += 1;
                                text->wait_timer = SIS_GET_U16(sis_cursor + 1);
                                text->wait_cursor = sis_cursor + 3;
                            }
                            sis_cursor += 2;
                            break;
                        case 6:
                            char_delay = SIS_GET_U16(sis_cursor + 1);
                            newline_delay = SIS_GET_U16(sis_cursor + 3);
                            sis_cursor += 4;
                            break;
                        case 7:
                            line_started = 1U;
                            HSD_SisLib_DetermineHeightAndWidth(sis_cursor + 5, text, &line_width_out, &line_height_out);
                            x_origin = (f32) SIS_GET_S16(sis_cursor + 1);
                            if (( text->fitting == 1) && (text->box_size_x < line_width_out)) {
                                text->fit_scale = (text->box_size_x / line_width_out);
                            } else {
                                text->fit_scale = 1.0F;
                            }
                            switch ((s32) text->alignment) {
                            case 1:
                                text->current_width = (f32) -((0.5F * (line_width_out * text->fit_scale)) - x_origin);
                                break;
                            case 2:
                                text->current_width = (-((line_width_out * text->fit_scale) - x_origin));
                                break;
                            default:
                                text->current_width = x_origin;
                                break;
                            }
                            y_offset = SIS_GET_S16(sis_cursor + 3);
                            sis_cursor += 4;
                            text->current_height = ((f32) y_offset * text->font_size.y);
                            break;
                        case 9:
                            HSD_SisLib_PushState(text, sis_cursor, 5U);
                            /* fallthrough */
                        case 8:
                            sis_cursor = SIS_GET_JUMP_TARGET(sis_cursor + 1) - 1;
                            break;
                        case 10:
                            if ((text->alloc_data == NULL) || (saved_kerning == 0)) {
                                HSD_SisLib_PushState(text, sis_cursor, 1U);
                                text->spacing.x = (f32) SIS_GET_S16(sis_cursor + 1) / 256.0F;
                                text->spacing.y = (f32) SIS_GET_S16(sis_cursor + 3) / 256.0F;
                            }
                            sis_cursor += 4;
                            break;
                        case 11:
                            if ((text->alloc_data == NULL) || (saved_kerning == 0)) {
                                HSD_SisLib_PopState(text, 1);
                            }
                            break;
                        case 12:
                            HSD_SisLib_PushState(text, sis_cursor, 2U);
                            text->active_color.r = sis_cursor[1];
                            text->active_color.g = sis_cursor[2];
                            text->active_color.b = sis_cursor[3];
                            sis_cursor += 3;
                            break;
                        case 13:
                            HSD_SisLib_PopState(text, 2);
                            break;
                        case 14:
                            HSD_SisLib_PushState(text, sis_cursor, 3U);
                            text->scale.x = (f32) SIS_GET_U16(sis_cursor + 1) / 256.0F;
                            text->scale.y = (f32) SIS_GET_U16(sis_cursor + 3) / 256.0F;
                            sis_cursor += 4;
                            break;
                        case 15:
                            HSD_SisLib_PopState(text, 3);
                            break;
                        case 16:
                            HSD_SisLib_PushState(text, sis_cursor, 4U);
                            text->alignment = 1U;
                            break;
                        case 18:
                            HSD_SisLib_PushState(text, sis_cursor, 4U);
                            text->alignment = 0U;
                            break;
                        case 20:
                            HSD_SisLib_PushState(text, sis_cursor, 4U);
                            text->alignment = 2U;
                            break;
                        case 17:
                        case 19:
                        case 21:
                            HSD_SisLib_PopState(text, 4);
                            break;
                        case 22:
                            text->kerning = 1U;
                            break;
                        case 23:
                            text->kerning = 0U;
                            break;
                        case 24:
                            text->fitting = 1U;
                            break;
                        case 25:
                            text->fitting = 0U;
                            break;
                        case 26:
                            if (line_started == 0U) {
                                f32 measured_width;

                                line_started += 1;
                                HSD_SisLib_DetermineHeightAndWidth(sis_cursor, text, &line_width_out, &line_height_out);
                                measured_width = line_width_out;
                                sisFitLineToBox(text, measured_width);
                            }
                            text->current_width = (f32) (((f64) text->fit_scale * ((f64) text->scale.x *
                                            (16.0 + (f64) text->spacing.x))) + (f64) text->current_width);
                            if (skip_count != 0U) {
                                skip_count -= 1;
                            } else {
                                text->shown_count += 1;
                                text->wait_timer = char_delay;
                                text->wait_cursor = sis_cursor + 1;
                            }
                            break;
                        default:
                            if (opcode >= 0x20U) {
                                if (line_started == 0U) {
                                    f32 measured_width;

                                    line_started += 1;
                                    HSD_SisLib_DetermineHeightAndWidth(sis_cursor, text, &line_width_out, &line_height_out);
                                    measured_width = line_width_out;
                                    sisFitLineToBox(text, measured_width);
                                }
                                glyph_idx = SIS_GET_U16(sis_cursor);
                                if (glyph_idx < 0x4000U) {
                                    tex_offset = glyph_idx - 0x2000;
                                } else {
                                    tex_offset = glyph_idx - 0x4000;
                                }
                                glyph_x = (text->current_width * text->font_size.x) + text->pos_x;
                                scale_x = text->font_size.x;
                                if ( text->kerning != 0) {
                                    if (glyph_idx < 0x4000U) {
                                        glyph_x = -((scale_x * (text->scale.x * (f32) (default_widths[tex_offset].left - 1))) - glyph_x);
                                    } else {
                                        glyph_x = -((scale_x * (text->scale.x * (f32) (glyph_widths[tex_offset].left - 1))) - glyph_x);
                                    }
                                }
                                {
                                    uv_top = 0.0F;
                                    uv_bottom = 1.0F;

                                    quad_right = (text->fit_scale * (32.0F * text->scale.x * scale_x)) + glyph_x;
                                    uv_left = 0.0F;
                                    scale_y = text->font_size.y;
                                    glyph_size = 32.0F * text->scale.y;
                                    uv_right = 1.0F;
                                    quad_top = (scale_y * (line_height_out - glyph_size)) + (text->pos_y + text->current_height);
                                    glyph_h = glyph_size * scale_y;
                                    quad_bottom = quad_top + glyph_h;
                                    if ( text->use_scissor != 0) {
                                        if ((min_x > quad_right) || (max_x < glyph_x) || (min_y > quad_bottom) || (max_y < quad_top)) {
                                            goto glyph_draw_done;
                                        }
                                        if (min_x > glyph_x) {
                                            f32 clip_left = min_x - glyph_x;
                                            uv_left = clip_left / (32.0F * text->scale.x * scale_x);
                                            glyph_x += clip_left;
                                        }
                                        if (max_x < quad_right) {
                                            clip_right = quad_right - max_x;
                                            uv_right = 1.0F - (clip_right / (32.0F * text->scale.x * scale_x));
                                            quad_right -= clip_right;
                                        }
                                        if (min_y > quad_top) {
                                            f32 clip_top = min_y - quad_top;
                                            uv_top = clip_top / glyph_h;
                                            quad_top += clip_top;
                                        }
                                        if (max_y < quad_bottom) {
                                            f32 clip_bottom = quad_bottom - max_y;
                                            uv_bottom = 1.0F - (clip_bottom / glyph_h);
                                            quad_bottom -= clip_bottom;
                                        }
                                    }
                                    {
                                        if (glyph_idx < 0x4000U) {
                                            GXInitTexObj(&tex_obj, default_images[tex_offset].data, 0x20U, 0x20U, GX_TF_I4, GX_CLAMP, GX_CLAMP, 0U);
                                        } else {
                                            GXInitTexObj(&tex_obj, glyph_images[tex_offset].data, 0x20U, 0x20U, GX_TF_I4, GX_CLAMP, GX_CLAMP, 0U);
                                        }
                                        GXLoadTexObj(&tex_obj, GX_TEXMAP0);
                                        GXSetTevColor(GX_TEVREG0, text->active_color);
                                        GXBegin(GX_QUADS, GX_VTXFMT0, 4U);
                                        {
                                            neg_quad_top = -quad_top;
                                            neg_quad_bottom = -quad_bottom;
                                            GXPosition3f32(glyph_x, neg_quad_top, text->pos_z);
                                            GXTexCoord2f32(uv_left, uv_top);
                                            GXPosition3f32(quad_right, neg_quad_top, text->pos_z);
                                            GXTexCoord2f32(uv_right, uv_top);
                                            GXPosition3f32(quad_right, neg_quad_bottom, text->pos_z);
                                            GXTexCoord2f32(uv_right, uv_bottom);
                                            GXPosition3f32(glyph_x, neg_quad_bottom, text->pos_z);
                                            GXTexCoord2f32(uv_left, uv_bottom);
                                        }
                                        GXEnd();
                                    }
                                glyph_draw_done:
                                    text->current_width = (f32) ((text->fit_scale * (text->scale.x * (32.0F + text->spacing.x))) + text->current_width);
                                    if ( text->kerning != 0) {
                                        if (glyph_idx < 0x4000U) {
                                            TextGlyphMetrics *kern_pair = &default_widths[tex_offset];
                                            text->current_width = (-((text->fit_scale * (text->scale.x * (f32) (kern_pair->left + kern_pair->right - 2))) - text->current_width));
                                        } else {
                                            TextGlyphMetrics *kern_pair = &glyph_widths[tex_offset];
                                            text->current_width = (-((text->fit_scale * (text->scale.x * (f32) (kern_pair->left + kern_pair->right - 2))) - text->current_width));
                                        }
                                    }
                                    if (skip_count != 0U) {
                                        skip_count -= 1;
                                    } else {
                                        text->shown_count += 1;
                                        text->wait_timer = char_delay;
                                        text->wait_cursor = sis_cursor + 2;
                                    }
                                    sis_cursor += 1;
                            }
                        }
                    }
                }
                sis_cursor++;
            }
        render_done:
            HSD_StateInvalidate(-1);
            text->active_color.r = saved_color_r;
            text->active_color.g = saved_color_g;
            text->active_color.b = saved_color_b;
            text->scale.x = saved_font_size_x;
            text->scale.y = saved_font_size_y;
            text->spacing.x = saved_scale_x;
            text->spacing.y = saved_scale_y;
            text->alignment = saved_alignment;
            text->kerning = saved_kerning;
            text->fitting = saved_fitting;
            text->state_stack_used = saved_stack_used;
            {
                s32 clear_i = text->state_stack_used;
                while ( clear_i < (s32) text->state_stack_capacity) {
                    *(text->state_stack + clear_i) = 0;
                    clear_i += 1;
                }
            }
        }
    }
    // clang-format on
}

HSD_Archive* HSD_SisLib_LoadArchive(char* path)
{
    return lbArchive_LoadArchive(path);
}

void HSD_SisLib_FreeArchive(HSD_Archive* archive)
{
    lbArchive_FreeArchive(archive);
}
