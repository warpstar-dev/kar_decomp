#ifndef _KAR_HSD_SISLIB_H_
#define _KAR_HSD_SISLIB_H_

/*
 * KAR sysdolphin SIS text library (Melee sislib.h). Layouts match Melee.
 * Data lives in lib/sislib.c (.sbss 0x805DE558-0x805DE570,
 * .bss 0x8059A848-0x8059A870).
 */

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/gobj.h>

typedef struct SisBlock {
    struct SisBlock* next;
    void* data;
    u32 size;
} SisBlock;

typedef struct SisBuffer {
    u8* end;
    u8* data;
    u32 size;
    u32 count;
} SisBuffer;

typedef struct HSD_Text HSD_Text;
struct HSD_Text {
    /* 0x00 */ f32 pos_x;
    /* 0x04 */ f32 pos_y;
    /* 0x08 */ f32 pos_z;
    /* 0x0C */ f32 box_size_x;
    /* 0x10 */ f32 box_size_y;
    /* 0x14 */ Quaternion scissor; /* clip insets in box units, x top / y bottom / z left / w right; glyphs outside are skipped or cut when use_scissor */
    /* 0x24 */ Vec2 font_size;
    /* 0x2C */ GXColor bg_color;
    /* 0x30 */ GXColor text_color;
    /* 0x34 */ Vec2 default_scale; /* glyph scale (1.0 = 32 units); opcode 1 copies it to scale */
    /* 0x3C */ Vec2 default_spacing; /* extra glyph advance (x) and line gap (y); opcode 1 copies it to spacing */
    /* 0x44 */ u16 default_char_delay; /* opcode 1 copies it to char_delay */
    /* 0x46 */ u16 default_newline_delay; /* opcode 1 copies it to newline_delay */
    /* 0x48 */ u8 default_fitting;
    /* 0x49 */ u8 default_kerning;
    /* 0x4A */ u8 default_alignment;
    /* 0x4B */ u8 var_wait_input;
    /* 0x4C */ u8 depth_compare; /* HSD_SisLib_GXLink: set = HSD_StateSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE), else no Z test (hoshi text.h is_depth_compare) */
    /* 0x4D */ u8 hidden;
    /* 0x4E */ u8 use_scissor; /* enables the scissor clip in the glyph loop */
    /* 0x4F */ u8 font_idx;
    /* 0x50 */ HSD_Text* next;
    /* 0x54 */ HSD_GObj* entity;
    /* 0x58 */ void (*render_callback)(void*);
    /* 0x5C */ u8* sis_buffer;
    /* 0x60 */ u8* wait_cursor; /* SIS position where progressive display stopped (wait_timer / opcode 4) */
    /* 0x64 */ SisBuffer* alloc_data;
    /* 0x68 */ u8* state_stack;
    /* 0x6C */ u16 state_stack_used;
    /* 0x6E */ u16 state_stack_capacity;
    /* 0x70 */ f32 current_width;
    /* 0x74 */ f32 current_height;
    /* 0x78 */ Vec2 spacing; /* current extra advance / line gap (opcode 10 sets it, s16 / 256) */
    /* 0x80 */ Vec2 scale; /* current glyph scale (opcode 14 sets it, u16 / 256) */
    /* 0x88 */ f32 fit_scale;      /* box_size_x / line width when fitting == 1 and the line is wider, else 1 */
    /* 0x8C */ GXColor active_color;
    /* 0x90 */ u16 char_delay; /* frames waited after each glyph / space (opcode 6 arg 0) */
    /* 0x92 */ u16 newline_delay; /* frames waited after a newline, opcode 3 (opcode 6 arg 1) */
    /* 0x94 */ u32 wait_timer; /* frames left before display continues past wait_cursor */
    /* 0x98 */ u32 shown_count; /* display steps shown so far; the renderer skips that many on each pass */
    /* 0x9C */ u8 fitting;
    /* 0x9D */ u8 kerning;
    /* 0x9E */ u8 alignment;
    /* 0x9F */ u8 x9F;
};

/* A text canvas (HSD_SisLib_CreateTextCanvas): its members are that function's parameters (Melee names); texts made
   on it (HSD_SisLib_CreateGObj) get a gobj from class_id/p_link/p_prio and a GX link from gx_link/gx_prio. */
typedef struct sislib_UnkAlloc3 {
    /* 0x0 */ struct sislib_UnkAlloc3* next;
    /* 0x4 */ HSD_GObj* camera;    /* the canvas's ortho camera gobj (NULL with a parent gobj) */
    /* 0x8 */ u16 class_id;
    /* 0xA */ u16 font_idx;
    /* 0xC */ u8 p_link;
    /* 0xD */ u8 p_prio;
    /* 0xE */ u8 gx_link;
    /* 0xF */ u8 gx_prio;
} sislib_UnkAlloc3;

/* c-TD: SIS glyph/SJIS code records (hsd_3A64.c / hsd_3A76.c). */
typedef struct SisGlyphCode {
    u8 hi;
    u8 lo;
} SisGlyphCode;

typedef struct SjisChar {
    u8 lead;
    u8 trail;
} SjisChar;
extern SisGlyphCode var_sislibGlyphCodes[320]; /* sislib_font.c */
extern SjisChar var_sislibSjisCodes[320];     /* sislib_font.c */

/* Melee sislib_font.h: the built-in font's 32x32 I4 glyph images and per-glyph proportional margins. */
typedef struct TextGlyphTexture {
    u8 data[512];
} TextGlyphTexture;
extern TextGlyphTexture HSD_SisLib_FontAtlas[319]; /* sislib_font.c */

typedef struct TextGlyphMetrics {
    u8 left;
    u8 right;
} TextGlyphMetrics;
extern TextGlyphMetrics var_sislibGlyphMetrics[320]; /* sislib_font.c */

typedef struct HSD_Archive HSD_Archive;

extern SisBlock* free_head;
extern SisBlock* used_head;
extern HSD_Text* text_head;
extern sislib_UnkAlloc3* canvas_head;
extern u8** sis_tables[];

void* HSD_SisLib_Alloc(s32 size);
void HSD_SisLib_Free(void* ptr);
void HSD_SisLib_FreeText(void* ptr);
HSD_Text* HSD_SisLib_CreateGObj(int font_idx, s32 context_id, f32 pos_x, f32 pos_y,
                              f32 pos_z, f32 box_w, f32 box_h);
void HSD_SisLib_Destroy(HSD_Text* text);
void HSD_SisLib_FreeFontArchive(s32 font_idx);
void HSD_SisLib_CreateHeap(u32 size);
void HSD_SisLib_ClearCanvasCamera(void* gobj);
int HSD_SisLib_CreateTextCanvas(int font_idx, HSD_GObj* parent_gobj, u16 class_id, u8 p_link,
                        u8 p_prio, u8 gx_link, u8 gx_prio, u8 render_prio);
void HSD_SisLib_LoadSisFile(s32 font_idx, char* archive_name, char* symbol_name);
void HSD_SisLib_SetSisText(HSD_Text* text, s32 sis_idx);
int HSD_SisLib_CountNewlines(HSD_Text* text, int sis_idx);
HSD_Text* HSD_SisLib_Create(int font_idx, int context_id);
s32 HSD_SisLib_ConvertASCIIToShiftJIS(u8* data, u8* string);
int HSD_SisLib_AddSubtext(HSD_Text* text, f32 x, f32 y, const char* fmt, ...);
s32 HSD_SisLib_SetText(HSD_Text* text, s32 entry_idx, char* fmt, ...);
void HSD_SisLib_SetScale(HSD_Text* text, int entry_idx, f32 scale_x, f32 scale_y);
void HSD_SisLib_PushState(HSD_Text* text, const u8* cursor, u8 flags);
u8* HSD_SisLib_PopState(HSD_Text* text, s32 flags);
void HSD_SisLib_DetermineHeightAndWidth(u8* cursor, HSD_Text* text, f32* out_width, f32* out_height);
void HSD_SisLib_GXLink(HSD_GObj* gobj, u32 pass);
HSD_Archive* HSD_SisLib_LoadArchive(char* path);
void HSD_SisLib_FreeArchive(HSD_Archive* archive);

#endif
