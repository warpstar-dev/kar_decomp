/* SIS text library core (sysdolphin baselib sislib.c), ported from the Melee
   decomp. KAR drops 803A5D30/803A5DA0/803A5E70/803A5FBC (5DA0 is inlined into
   5F50) and adds HSD_SisLib_CountNewlines. */
#include <sysdolphin/baselib/sislib.h>
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/archive.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"

HSD_WObjDesc var_sislibEyeDesc = {
    NULL,
    { 0.0f, 0.0f, 300.0f },
    NULL,
};

HSD_WObjDesc var_sislibInterestDesc = {
    NULL,
    { 0.0f, 0.0f, 0.0f },
    NULL,
};

HSD_CameraDescPerspective var_sislibCameraDesc = {
    NULL,
    0,
    3,
    { 0, 640, 0, 480 },
    { 0, 640, 0, 480 },
    &var_sislibEyeDesc,
    &var_sislibInterestDesc,
    0.0f,
    NULL,
    0.1f,
    32768.0f,
    30.0f,
    1.3333f,
};

/* .sbss/.bss are emitted in reverse declaration order. */
u8** sis_tables[5]; /* the text table of each loaded file */
static HSD_Archive* archives[5];
sislib_UnkAlloc3* canvas_head;
HSD_Text* text_head;
SisBlock* used_head;
SisBlock* free_head;
static SisBlock* heap_start;
static u32 heap_size;

void* HSD_SisLib_Alloc(s32 size)
{
    SisBlock* best;
    SisBlock* alloc_tail;
    s32 remainder;
    SisBlock* free_cur;
    SisBlock* alloc_cur;

    best = NULL;
    alloc_tail = NULL;
    free_cur = free_head;
    alloc_cur = used_head;
    if (size == 0) {
        OSReport("ZERO byte alloc\n");
        OSPanic("sislib.c", 0x61, "");
    }
    remainder = size % 4;
    if (remainder != 0) {
        size += 4 - remainder;
    }
    while (alloc_cur != NULL) {
        alloc_tail = alloc_cur;
        alloc_cur = alloc_cur->next;
    }
    for (;;) {
        if (free_cur->size == (u32) size) {
            best = free_cur;
            break;
        }
        if (free_cur->size > (u32) size) {
            if (best != NULL) {
                if (best->size > free_cur->size) {
                    best = free_cur;
                }
            } else {
                best = free_cur;
            }
        }
        free_cur = free_cur->next;
        if (free_cur == NULL) {
            break;
        }
    }
    if (best == NULL) {
        OSReport("Memory Empty\n");
        OSPanic("sislib.c", 0x7B, "");
    }

    free_cur = free_head;

    if (free_cur == best) {
        int remaining_size;
        u8* data_ptr;
        SisBlock* next_free;

        data_ptr = (u8*) free_head->data;
        next_free = free_head->next;
        remaining_size = size;
        remaining_size = (free_head->size - remaining_size) - (sizeof(SisBlock));
        if (remaining_size < 0) {
            OSReport("Memory Empty\n");
            OSPanic("sislib.c", 0x84, "");
        }
        free_head = (SisBlock*) (data_ptr + size);
        free_head->next = next_free;
        free_head->data = free_head + 1;
        free_head->size = remaining_size;
        best->size = size;
    } else {
        while (free_cur->next != best) {
            free_cur = free_cur->next;
        }
        free_cur->next = best->next;
    }
    best->next = NULL;
    if (alloc_tail != NULL) {
        alloc_tail->next = best;
    }
    if (used_head == NULL) {
        used_head = best;
    }
    return best->data;
}

void HSD_SisLib_Free(void* ptr)
{
    SisBlock* free_cur;
    SisBlock* free_tail;
    SisBlock* alloc_prev;
    SisBlock* alloc_cur;

    free_cur = free_head;
    free_tail = NULL;
    alloc_cur = used_head;
    alloc_prev = NULL;
    while (alloc_cur != NULL) {
        if (alloc_cur->data == ptr) {
            break;
        }
        alloc_prev = alloc_cur;
        alloc_cur = alloc_cur->next;
    }
    if (alloc_cur == NULL) {
        return;
    }
    if ((u8*) free_cur == ((u8*) alloc_cur->data + alloc_cur->size)) {
        SisBlock* old_next;
        u32 new_size;

        old_next = free_cur->next;
        new_size = free_cur->size + alloc_cur->size + sizeof(SisBlock);

        if (alloc_prev != NULL) {
            alloc_prev->next = alloc_cur->next;
        } else {
            used_head = alloc_cur->next;
        }
        free_head = alloc_cur;
        alloc_cur->next = old_next;
        free_head->data = free_head + 1;
        free_head->size = new_size;
        return;
    }
    while (free_cur != NULL) {
        free_tail = free_cur;
        free_cur = free_cur->next;
    }
    if (free_tail != NULL) {
        free_tail->next = alloc_cur;
    }
    if (alloc_prev != NULL) {
        alloc_prev->next = alloc_cur->next;
    } else {
        used_head = alloc_cur->next;
    }
    alloc_cur->next = NULL;
}

void HSD_SisLib_FreeText(void* ptr)
{
    HSD_Text* next_text;
    SisBuffer* alloc;
    HSD_Text* curr;
    HSD_Text* last;

    last = NULL;
    curr = text_head;
    while (curr != NULL) {
        next_text = curr->next;
        if (curr == ptr) {
            if (last != NULL) {
                last->next = next_text;
            } else {
                text_head = next_text;
            }
            alloc = curr->alloc_data;
            if (alloc != NULL) {
                if (alloc->data != NULL) {
                    HSD_SisLib_Free(alloc->data);
                }
                HSD_SisLib_Free(curr->alloc_data);
            }
            if (curr->state_stack != NULL) {
                HSD_SisLib_Free(curr->state_stack);
            }
            HSD_SisLib_Free(curr);
            return;
        }
        last = curr;
        curr = next_text;
    }
}

HSD_Text* HSD_SisLib_CreateGObj(int font_idx, s32 context_id, f32 pos_x,
                              f32 pos_y, f32 pos_z, f32 box_w, f32 box_h)
{
    HSD_Text* list_cur;
    HSD_Text* list_tail;
    sislib_UnkAlloc3* cam_entry;
    HSD_GObj* gobj;
    int cam_idx;
    HSD_Text* text;

    cam_idx = context_id; /// this is the context id that comes from
                          /// HSD_SisLib_CreateTextCanvas, it essentially tells us
                          /// which camera to use
    list_tail = NULL;
    cam_entry = NULL;
    gobj = NULL;
    list_cur = text_head;
    if (cam_idx >= 0) {
        cam_entry = canvas_head;
        while (1) {
            if (cam_entry->font_idx == font_idx && --cam_idx < 0) {
                break;
            }

            if (cam_entry == NULL) {
                OSReport("unknow camera\n");
                return NULL;
            }
            cam_entry = cam_entry->next;
        }
        gobj = GObj_Create(cam_entry->class_id, cam_entry->p_link, cam_entry->p_prio);
        GObj_SetupGXLink(gobj, HSD_SisLib_GXLink, cam_entry->gx_link,
                         cam_entry->gx_prio);
    }
    while (list_cur != NULL) {
        list_tail = list_cur;
        list_cur = list_cur->next;
    }
    text = HSD_SisLib_Alloc(sizeof(HSD_Text));
    if (text_head == NULL) {
        text_head = text;
    }
    if (list_tail != NULL) {
        list_tail->next = text;
    }
    if (gobj != NULL) {
        GObj_InitUserData(gobj, cam_entry->class_id, HSD_SisLib_FreeText, text);
    }
    text->next = NULL;
    text->entity = gobj;
    text->pos_x = pos_x;
    text->pos_y = pos_y;
    text->pos_z = pos_z;
    text->box_size_x = box_w;
    text->box_size_y = box_h;
    text->scissor.w = 0.0f;
    text->scissor.z = 0.0f;
    text->scissor.y = 0.0f;
    text->scissor.x = 0.0f;
    text->font_size.y = 1.0f;
    text->font_size.x = 1.0f;
    text->alloc_data = NULL;
    text->state_stack = 0;
    text->sis_buffer = 0;
    text->bg_color.a = 0;
    text->bg_color.b = 0;
    text->bg_color.g = 0;
    text->bg_color.r = 0;
    text->text_color.a = 0xFF;
    text->text_color.b = 0xFF;
    text->text_color.g = 0xFF;
    text->text_color.r = 0xFF;
    text->default_scale.y = 1.0f;
    text->default_scale.x = 1.0f;
    text->default_spacing.y = 0.0f;
    text->default_spacing.x = 0.0f;
    text->default_newline_delay = 0;
    text->default_char_delay = 0;
    text->default_alignment = 0;
    text->default_fitting = 0;
    text->default_kerning = 0;
    text->state_stack_capacity = 0;
    text->state_stack_used = 0;
    text->use_scissor = 0;
    text->hidden = 0;
    text->depth_compare = 0;
    text->render_callback = 0;
    text->font_idx = font_idx;
    return text;
}

void HSD_SisLib_Destroy(HSD_Text* text)
{
    HSD_Text* curr = text_head;
    while (curr != NULL) {
        HSD_Text* next = curr->next;
        if (curr == text) {
            if (curr->entity != NULL) {
                HSD_GObjFree(curr->entity);
                curr->entity = NULL;
            } else {
                HSD_SisLib_FreeText(curr);
            }
            return;
        }
        curr = next;
    }
}

static inline void freeFontTexts(s32 font_idx)
{
    HSD_Text* curr = text_head;
    while (curr != NULL) {
        HSD_Text* next = curr->next;
        if (curr->font_idx == font_idx) {
            if (curr->entity != NULL) {
                HSD_GObjFree(curr->entity);
                curr->entity = NULL;
            } else {
                HSD_SisLib_FreeText(curr);
            }
        }
        curr = next;
    }
}

static inline void freeFont(s32 font_idx)
{
    sislib_UnkAlloc3* curr;
    sislib_UnkAlloc3* next;
    sislib_UnkAlloc3* last = NULL;

    freeFontTexts(font_idx);

    curr = canvas_head;
    while (curr != NULL) {
        next = curr->next;
        if (curr->font_idx == font_idx) {
            if (curr->camera != 0U) {
                HSD_GObjFree(curr->camera);
                curr->camera = 0;
            }
            if (last != NULL) {
                last->next = next;
            } else {
                canvas_head = next;
            }
            HSD_SisLib_Free(curr);
        }
        last = curr;
        curr = next;
    }
}

void HSD_SisLib_FreeFontArchive(s32 font_idx)
{
    HSD_Archive** archive_ptr;

    freeFont(font_idx);
    archive_ptr = &archives[font_idx];
    if (*archive_ptr != NULL) {
        HSD_SisLib_FreeArchive(*archive_ptr);
        *archive_ptr = NULL;
        sis_tables[font_idx] = NULL;
    }
}

void HSD_SisLib_CreateHeap(u32 size)
{
    int i;

    heap_size = size;
    used_head = NULL;
    free_head = heap_start = HSD_Alloc(heap_size);
    free_head->next = NULL;
    free_head->data = free_head + 1;
    free_head->size = heap_size - sizeof(SisBlock);
    text_head = NULL;
    canvas_head = NULL;

    for (i = 0; i < 5; i++) {
        archives[i] = NULL;
        sis_tables[i] = NULL;
    }
}

/// GObj "remove" function callback
void HSD_SisLib_ClearCanvasCamera(void* gobj)
{
    sislib_UnkAlloc3* curr = canvas_head;
    while (curr != NULL) {
        if (curr->camera == gobj) {
            curr->camera = 0U;
            return;
        }
        curr = curr->next;
    }
}

int HSD_SisLib_CreateTextCanvas(int font_idx, HSD_GObj* parent_gobj, u16 class_id,
                        u8 p_link, u8 p_prio, u8 gx_link, u8 gx_prio,
                        u8 render_prio)
{
    sislib_UnkAlloc3* list_tail;
    int count;
    sislib_UnkAlloc3* entry;
    sislib_UnkAlloc3* list_cur;

    list_tail = NULL;
    count = 0;
    list_cur = canvas_head;
    while (list_cur != NULL) {
        list_tail = list_cur;
        if (list_cur->font_idx == font_idx) {
            count += 1;
        }
        list_cur = list_cur->next;
    }
    entry = HSD_SisLib_Alloc(sizeof(sislib_UnkAlloc3));
    if (canvas_head == NULL) {
        canvas_head = entry;
    }
    if (list_tail != NULL) {
        list_tail->next = entry;
    }
    entry->class_id = class_id;
    entry->p_link = p_link;
    entry->p_prio = p_prio;
    entry->gx_link = gx_link;
    entry->gx_prio = gx_prio;
    entry->font_idx = font_idx;
    entry->next = NULL;
    if (parent_gobj != NULL) {
        entry->camera = NULL;
    } else {
        entry->camera = GObj_Create(class_id, p_link, p_prio);
        if (entry->camera != NULL) {
            HSD_CObj* cobj =
                HSD_CObjLoadDesc((HSD_CObjDesc*)&var_sislibCameraDesc);
            if (cobj != NULL) {
                HSD_CObjSetOrtho(cobj, 0.0f, -480.0f, 0.0f, 640.0f);
                {
                    u8 tmp = HSD_GObj_CameraKind;
                    GObj_AddObject(entry->camera, tmp, cobj);
                }
                GObj_SetupGXLinkMax(entry->camera, GObj_RenderCamera, render_prio);
                entry->camera->gxlink_prios = (u64) 1 << gx_link;
                GObj_InitUserData(entry->camera, class_id, HSD_SisLib_ClearCanvasCamera, entry->camera);
            } else {
                HSD_GObjFree(entry->camera);
                entry->camera = NULL;
            }
        }
    }
    return count;
}

void HSD_SisLib_LoadSisFile(s32 font_idx, char* archive_name, char* symbol_name)
{
    HSD_Archive* archive;
    u8** sym;

    archive = HSD_SisLib_LoadArchive(archive_name);
    archives[font_idx] = archive;
    if (archive == NULL) {
        OSReport("Cannot open archive %s.\n", archive_name);
        OSPanic("sislib.c", 0x26F, "");
    }
    sym = (u8**) HSD_ArchiveGetPublicAddress(archives[font_idx],
                                                 symbol_name);
    sis_tables[font_idx] = sym;
    if (sym == NULL) {
        OSReport("Cannot find symbol %s.\n", symbol_name);
        OSPanic("sislib.c", 0x274, "");
    }
}

void HSD_SisLib_SetSisText(HSD_Text* text, s32 sis_idx)
{
    u8** sis_table;
    s32 i;

    sis_table = sis_tables[text->font_idx];
    if (sis_table != NULL) {
        text->sis_buffer = sis_table[sis_idx];
    }
    text->wait_cursor = NULL;
    text->current_height = 0.0f;
    text->current_width = 0.0f;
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
    text->state_stack_used = 0;
    text->shown_count = 0;
    text->wait_timer = 0;
    text->var_wait_input = 0;
    if (text->state_stack != NULL) {
        HSD_SisLib_Free(text->state_stack);
    }
    text->state_stack = HSD_SisLib_Alloc(0x10);
    i = 0;
    text->state_stack_capacity = 0x10;
    while (i < text->state_stack_capacity) {
        text->state_stack[i] = 0;
        i += 1;
    }
}

int HSD_SisLib_CountNewlines(HSD_Text* text, int sis_idx)
{
    u8* p = sis_tables[text->font_idx][sis_idx];
    int count = 0;

    while (*p != 0) {
        if (*p == 3) {
            count++;
        }
        if (*p >= 0x20) {
            p += 2;
            continue;
        }
        switch (*p) {
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 14:
            p += 5;
            break;
        case 12:
            p += 4;
            break;
        case 5:
            p += 3;
            break;
        default:
            p += 1;
            break;
        }
    }
    return count;
}
