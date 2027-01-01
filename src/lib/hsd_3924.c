/* HSD debug overlay bar list (Melee sysdolphin baselib hsd_3924.c). */
#include "types.h"
#include "sysdolphin/baselib/hsd_3915.h"
#include "sysdolphin/baselib/list.h"
#include "sysdolphin/baselib/hsdtypes.h"

#include "dolphin/gxcolor.h"
#include "msl/string.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/hsd_3924.h"


#define PAD_STACK(bytes) do { unsigned char _[(bytes)]; } while (0)

static HSD_SList* event_list;
static GXColor bg_color = { 0x40, 0x40, 0x40, 0x00 };

void HSD_DebugText_ClearCallbacks(void)
{
    event_list = NULL;
}

void HSD_DebugText_SetBgColor(GXColor* color)
{
    bg_color = *color;
}

struct EventPriority {
    Event event;
    int priority;
};

void HSD_DebugText_AddCallback(Event event)
{
    HSD_SList* prev = NULL;
    HSD_SList* cur;
    struct EventPriority* data;

    for (cur = event_list; cur != NULL; cur = cur->next) {
        data = cur->data;
        if (event == data->event) {
            return;
        }
        if (data->priority <= 0x80) {
            prev = cur;
        }
    }
    data = HSD_Alloc(sizeof(struct EventPriority));
    data->event = event;
    data->priority = 0x80;
    if (prev != NULL) {
        HSD_SListAllocAndAppend(prev, data);
        return;
    }
    event_list = HSD_SListAllocAndPrepend(event_list, data);
}

static inline s32 count_bar_units(DispItem* item)
{
    s32 total = 0;
    s32 count;

    while ((count = item->content.bars[0].count) > 0) {
        total += count;
        item = (DispItem*) ((DispBar*) item + 1);
    }
    return total;
}

static inline s32 count_text_chars(char* text)
{
    s32 count;
    s32 i;
    s32 len;

    if (text == NULL) {
        return 0;
    }
    count = 0;
    len = strlen(text);
    i = count;
    while (i < len) {
        if ((s8) text[i] != '\\') {
            count++;
        } else {
            i++;
            switch ((s8) text[i]) {
            case 'c':
            case 'C':
                i += 6;
                break;
            }
        }
        i++;
    }
    return count;
}

static const GXColor var_dbTextDefaultColor = { 0xFF, 0xFF, 0xFF, 0xFF };

void HSD_DebugText_Draw(void)
{
    f32 line;
    f32 bar_y;
    f32 bar_x;
    f32 t2;
    GXColor default_col;
    DispItem* bar_draw_ptr;
    s32 char_count;
    s32 count;
    s32 col_pos;
    s32 first;
    HSD_SList* event_node;

    PAD_STACK(4);

    col_pos = 60;
    first = 1;
    line = 1.0F;
    event_node = event_list;
    default_col = var_dbTextDefaultColor;

    while (event_node != NULL) {
        DispItem* item;
        struct EventPriority* data = event_node->data;
        item = data->event();

        while (item != NULL) {
            if (first) {
                if (bg_color.a != 0) {
                    DrawSetup(10.0F, 10.0F, 6);
                    DrawRectangle(bg_color, -10.0F, 5.0F, 620.0F, 10.0F);
                }
                first = 0;
            }
            switch (item->type) {
            case 0: {
                char_count = count_text_chars(item->content.text);
                if (col_pos + char_count > 60) {
                    line -= 1.0F;
                    col_pos = 0;
                    if (bg_color.a != 0) {
                        DrawRectangle(bg_color, -10.0F, (10.0F * line) - 5.0F, 620.0F, 10.0F);
                    }
                }
                DrawSetup(10.0F, 10.0F, 6);
                DrawString(item->content.text, default_col, (f32) (col_pos * 10), 10.0F * line);
                col_pos += char_count + 2;
                break;
            }
            case 2: {
                if (col_pos != 0) {
                    line -= 0.5;
                    if (bg_color.a != 0) {
                        DrawRectangle(bg_color, -10.0F, (10.0F * line) - 5.0F, 620.0F, 5.0F);
                    }
                }
                DrawSetup(10.0F, 10.0F, 24);
                t2 = (10.0F * line) + 2.0F;
                DrawGradientLine(item->content.gradient, 0.0F, t2, 600.0F, t2);
                col_pos = 60;
                break;
            }
            case 1: {
                char_count = count_bar_units(item);
                if (char_count > 0) {
                    if (col_pos != 0) {
                        line -= 0.5;
                        if (bg_color.a != 0) {
                            DrawRectangle(bg_color, -10.0F, (10.0F * line) - 5.0F, 620.0F, 5.0F);
                        }
                    }
                    DrawSetup(10.0F, 10.0F, 12);
                    bar_y = (10.0F * line) + 2.0F;
                    bar_x = 0.0F;
                    bar_draw_ptr = item;
                    while ((count = bar_draw_ptr->content.bars[0].count) > 0) {
                        f32 prev_x;
                        prev_x = bar_x;
                        bar_x += (600.0F / (f32) char_count) * (f32) count;
                        DrawTickLine(bar_draw_ptr->content.bars[0].u.color, prev_x, bar_y, bar_x, bar_y,
                                    (f32) bar_draw_ptr->content.bars[0].count);
                        bar_draw_ptr = (DispItem*) ((DispBar*) bar_draw_ptr + 1);
                    }
                    col_pos = 60;
                }
                break;
            }
            }
            item = item->next;
        }
        event_node = event_node->next;
    }
}
