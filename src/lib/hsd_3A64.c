/* SIS text helpers (sysdolphin baselib hsd_3A64.c), ported from the Melee
   decomp. KAR keeps 803A6754, 803A67EC, 803A6B98, 803A70A0 and 803A7548;
   sisFindSubtext is inlined. */
#include <sysdolphin/baselib/sislib.h>
#include "msl/runtime.h"
#include "msl/stdarg.h"
#include "msl/stdio.h"


/* defined in lib/hsd_3A76.c */


static inline s32 sisBufferLength(SisBuffer* buffer)
{
    return buffer->end - buffer->data;
}

HSD_Text* HSD_SisLib_Create(int font_idx, int context_id)
{
    SisBuffer* alloc;
    HSD_Text* text;
    u8* buffer;

    text = HSD_SisLib_CreateGObj(font_idx, context_id, 0.0F, 0.0F, 0.0F, 640.0F,
                               480.0F);
    alloc = HSD_SisLib_Alloc(sizeof(SisBuffer));
    text->alloc_data = alloc;
    buffer = HSD_SisLib_Alloc(0x80);
    alloc->data = buffer;
    alloc->end = buffer;
    alloc->size = 0x80;
    *alloc->end = 0;
    alloc->count = 0;
    HSD_SisLib_SetSisText(text, 0);
    text->sis_buffer = alloc->data;
    return text;
}

static inline void sisBeginLine(u8* data, s32* out_idx, s32* has_kerning)
{
    s32 state = *has_kerning;
    s32 idx = *out_idx;

    if (state == 0) {
        data[idx++] = 0xA;
        data[idx++] = 0xF4;
        data[idx++] = 0x0;
        state += 1;
        data[idx++] = 0x0;
        data[idx++] = 0x0;
    }
    *has_kerning = state;
    *out_idx = idx;
}

static inline void sisEndKerning(u8* data, s32* out_idx, s32* has_kerning)
{
    s32 idx = *out_idx;

    data[idx++] = 0xB;
    *has_kerning = 0;
    *out_idx = idx;
}

/// @brief Converts ASCII to "SIS" format
/// @details - Maps ASCII characters to SIS characters by using byte pair
/// lookup tables
/// @param data output buffer for the converted string
/// @param string ASCII string to be converted
/// @return length of encoded string
/* The (u8) casts on string[] are not redundant for the codegen: they make each
   comparison chain re-extend the byte (clrlwi) and route the two-byte default
   copy through temps, as in the target (GC/1.3.2). */
s32 HSD_SisLib_ConvertASCIIToShiftJIS(u8* data, u8* string)
{
    s32 lut_idx;
    s32 in_idx;
    s32 out_idx;
    s32 has_kerning[1];
    u8 sjis_hi;
    u8 sjis_lo;

    has_kerning[0] = 0;
    out_idx = 0;
    for (in_idx = 0; in_idx < 0x80; in_idx++) {
        if ((u8)string[in_idx] == '\0') {
            if (has_kerning[0] != 0) {
                data[out_idx++] = 0xB;
            }
            break;
        }
        if ((u8)string[in_idx] == ' ') {
            sisBeginLine(data, &out_idx, has_kerning);
            sjis_hi = 0x81;
            sjis_lo = 0x40;
        } else if ((u8)string[in_idx] == '"') {
            sisEndKerning(data, &out_idx, has_kerning);
            sjis_hi = 0x81;
            sjis_lo = 0x68;
        } else if ((u8)string[in_idx] == '\'') {
            sisEndKerning(data, &out_idx, has_kerning);
            sjis_hi = 0x81;
            sjis_lo = 0x66;
        } else if ((u8)string[in_idx] == ',') {
            sisEndKerning(data, &out_idx, has_kerning);
            sjis_hi = 0x81;
            sjis_lo = 0x43;
        } else if ((u8)string[in_idx] == '-') {
            sisEndKerning(data, &out_idx, has_kerning);
            sjis_hi = 0x81;
            sjis_lo = 0x7C;
        } else if ((u8)string[in_idx] == '.') {
            sisBeginLine(data, &out_idx, has_kerning);
            sjis_hi = 0x81;
            sjis_lo = 0x44;
        } else if (((u8)string[in_idx] >= '0') && ((u8)string[in_idx] <= '9')) {
            sisBeginLine(data, &out_idx, has_kerning);
            sjis_hi = 0x82;
            sjis_lo = string[in_idx] + 0x1F;
        } else if ((u8)string[in_idx] == ':') {
            sisBeginLine(data, &out_idx, has_kerning);
            sjis_hi = 0x81;
            sjis_lo = 0x46;
        } else if (((u8)string[in_idx] >= 'A') && ((u8)string[in_idx] <= 'Z')) {
            sisEndKerning(data, &out_idx, has_kerning);
            sjis_hi = 0x82;
            sjis_lo = string[in_idx] + 0x1F;
        } else if (((u8)string[in_idx] >= 'a') && ((u8)string[in_idx] <= 'z')) {
            sisEndKerning(data, &out_idx, has_kerning);
            sjis_hi = 0x82;
            sjis_lo = string[in_idx] + 0x20;
        } else {
            sisEndKerning(data, &out_idx, has_kerning);
            sjis_hi = (u8)string[in_idx++];
            sjis_lo = (u8)string[in_idx];
        }
        for (lut_idx = 0; lut_idx < 319;
             lut_idx++)
        {
            if ((sjis_hi == var_sislibSjisCodes[lut_idx].lead) &&
                (sjis_lo == var_sislibSjisCodes[lut_idx].trail))
            {
                data[out_idx++] = var_sislibGlyphCodes[lut_idx].hi;
                data[out_idx++] = var_sislibGlyphCodes[lut_idx].lo;
                break;
            }
        }
    }
    data[out_idx] = 0;
    return out_idx;
}


int HSD_SisLib_AddSubtext(HSD_Text* text, float x, float y, const char* fmt, ...)
{
    u8 buffer[128];
    u8 encoded[128];
    s32 x_coord;
    s32 y_coord;
    u8* old_buf;
    SisBuffer* alloc;
    s32 encoded_len;
    s32 copied_bytes;
    u8* new_buf;
    s32 copy_idx;
    u32 required_size;
    u32 old_size;
    va_list args;

    encoded_len = 0;
    alloc = text->alloc_data;
    encoded[0] = 0;
    if (fmt) {
        va_start(args, fmt);
        vsnprintf((char*) buffer, -1, fmt, args);
        va_end(args);
        encoded_len = HSD_SisLib_ConvertASCIIToShiftJIS(encoded, buffer);
    }

    old_size = alloc->size;
    required_size = (alloc->end - (old_buf = alloc->data)) + 0x11;
    required_size = encoded_len + required_size;
    if (old_size < required_size) {
        alloc->size =
            old_size + ((((required_size - old_size) >> 7U) + 1) << 7);
        new_buf = HSD_SisLib_Alloc((s32) alloc->size);
        copy_idx = 0;
        while (copy_idx < sisBufferLength(alloc) + 1) {
            new_buf[copy_idx] = old_buf[copy_idx];
            copy_idx += 1;
        }
        alloc->data = new_buf;
        text->sis_buffer = new_buf;
        alloc->end = new_buf + (alloc->end - old_buf);
        HSD_SisLib_Free(old_buf);
    }

    *alloc->end++ = 7;
    copied_bytes = 0;
    x_coord = (s16) x;
    *alloc->end++ = (u8) (x_coord >> 8);
    *alloc->end++ = (u8) x_coord;
    y_coord = (s16) y;
    *alloc->end++ = (u8) (y_coord >> 8);
    *alloc->end++ = (u8) y_coord;
    *alloc->end++ = 0xC;
    *alloc->end++ = text->text_color.r;
    *alloc->end++ = text->text_color.g;
    *alloc->end++ = text->text_color.b;
    *alloc->end++ = 0xE;
    *alloc->end++ = (u8) (s32) text->default_scale.x;
    *alloc->end++ = (u8) (s32) (256.0F * text->default_scale.x);
    *alloc->end++ = (u8) (s32) text->default_scale.y;
    *alloc->end++ = (u8) (s32) (256.0F * text->default_scale.y);
    for (; copied_bytes < encoded_len; copied_bytes++) {
        *alloc->end++ = encoded[copied_bytes];
    }
    *alloc->end++ = 0xF;
    *alloc->end++ = 0xD;
    *alloc->end = 0;
    return alloc->count++;
}

static inline u8* sisFindSubtext(u8* sis_data, s32 entry_idx, s32* out_size)
{
    s32 unused_r4;
    u8 char_size;
    u8* unused_r3;
    u8* scan_ptr;
    u8 unused_r0;
    u8 unused_r0_2;

    for (;;) {
        switch (*sis_data) {
        case 0:
            return NULL;
        case 12:
            sis_data += 3;
        case 11:
        case 13:
        case 15:
            break;
        case 7:
            entry_idx -= 1;
            if (entry_idx < 0) {
                goto end;
            }
        /* fallthrough */
        case 10:
        case 14:
            sis_data += 4;
            break;
        default:
            sis_data += 1;
            break;
        }
        sis_data += 1;
    }
end:
    if (out_size) {
        *out_size = 0;
        scan_ptr = sis_data + 0xE;
        do {
            char_size = 0;
            if (*scan_ptr >= 32) {
                char_size = 2;
            } else if (*scan_ptr == 10) {
                char_size = 5;
            } else if (*scan_ptr == 11) {
                char_size = 1;
            }
            *out_size += char_size;
            scan_ptr += char_size;
        } while (char_size != 0);
    }
    return sis_data;
}

s32 HSD_SisLib_SetText(HSD_Text* text, s32 entry_idx, char* fmt, ...)
{
    u8 buffer[128];
    u8 encoded[128];
    u8* old_buf;
    u8* playhead;
    SisBuffer* alloc;
    s32 new_size;
    s32 tail_len;
    s32 result;
    s32 old_size;
    u8* entry;
    u8* new_buf;
    s32 copy_idx;
    va_list args;
    s32 i;

    result = 0;

    entry = sisFindSubtext(text->sis_buffer, entry_idx, &old_size);
    if (entry != NULL) {
        alloc = text->alloc_data;
        playhead = entry + 0xE;
        if (fmt != NULL) {
            va_start(args, fmt);
            vsnprintf((char*) buffer, -1, fmt, args);
            va_end(args);
            new_size = HSD_SisLib_ConvertASCIIToShiftJIS(encoded, buffer);
        } else {
            new_size = 0;
        }
        if (old_size < new_size) {
            u32 required_size;

            result = new_size - old_size;
            tail_len = alloc->end - playhead;
            required_size =
                new_size + (alloc->end - (old_buf = alloc->data)) + 1;
            if (alloc->size < required_size) {
                alloc->size +=
                    ((((required_size - alloc->size) >> 7U) + 1) << 7);
                new_buf = HSD_SisLib_Alloc((s32) alloc->size);
                copy_idx = 0;
                while (copy_idx < sisBufferLength(alloc) + 1) {
                    new_buf[copy_idx] = old_buf[copy_idx];
                    copy_idx += 1;
                }
                alloc->data = new_buf;
                text->sis_buffer = new_buf;
                alloc->end = new_buf + (alloc->end - old_buf);
                HSD_SisLib_Free(old_buf);
                playhead = alloc->end - tail_len;
            }
            for (i = tail_len; i > 0; i--) {
                playhead[result + i] = playhead[i];
            }
            alloc->end += result;
        } else if (old_size > new_size) {
            s32 tail_len = alloc->end - playhead;
            s32 shrink_size = old_size - new_size;

            for (i = 0; i < tail_len; i++) {
                playhead[i] = playhead[shrink_size + i];
            }
            alloc->end -= shrink_size;
        }
        for (i = 0; i < new_size; i++) {
            *playhead++ = encoded[i];
        }
        *playhead = 0xF;
        result = 1;
    }
    return result;
}



void HSD_SisLib_SetScale(HSD_Text* text, int entry_idx, float scale_x,
                         float scale_y)
{
    u8* entry = sisFindSubtext(text->sis_buffer, entry_idx, NULL);
    if (entry != NULL) {
        entry[10] = (u8) (s32) scale_x;
        entry[11] = (u8) (s32) (256.0F * scale_x);
        entry[12] = (u8) (s32) scale_y;
        entry[13] = (u8) (s32) (256.0F * scale_y);
    }
}

