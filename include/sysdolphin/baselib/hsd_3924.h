#ifndef SYSDOLPHIN_BASELIB_HSD_3924_H
#define SYSDOLPHIN_BASELIB_HSD_3924_H

/* lib/hsd_3924.c (Melee sysdolphin baselib hsd_3924.c): the debug overlay's event list and background colour. */

#include "types.h"
#include "dolphin/gxcolor.h"

struct HSD_GObj;

/* one stretch of a bar line: its length in units (the row ends at a count <= 0) and colour */
typedef struct DispBar {
    s32 count;
    union {
        GXColor color;
        u32 rgba; /* hsd_392A.c stores the colour as one word */
    } u;
} DispBar;

/* one point of a gradient line (DrawGradientLine): the position along it, 0..1 (the row ends at a negative one), and
 * the colour there */
typedef struct DispGradient {
    f32 pos;
    union {
        GXColor color;
        u32 rgba;
    } u;
} DispGradient;

/* one line of the overlay: what an event-list callback returns, linked by next */
typedef struct DispItem {
    /* 0x00 */ struct DispItem* next;
    /* 0x04 */ s32 type; /* 0 text, 1 bars, 2 gradient */
    /* 0x08 */ union {
        u8 bytes[0x80];
        char text[0x80];
        DispBar bars[16];
        DispGradient gradient[16];
    } content;
} DispItem; /* 0x88 */

void HSD_DebugText_ClearCallbacks(void);               /* clears the event list */
void HSD_DebugText_SetBgColor(GXColor* color);     /* sets the background colour */
typedef DispItem* (*Event)(void);   /* an event-list callback */
void HSD_DebugText_AddCallback(Event event);       /* adds an event */
void HSD_DebugText_Draw(void);
struct HSD_GObj* HSD_DebugText_CreateCamera(u16 class_id, u8 p_link, u8 obj_kind, u8 render_prio); /* hsd_3982.c */

#endif
