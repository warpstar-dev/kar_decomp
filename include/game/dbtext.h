#ifndef GAME_DBTEXT_H
#define GAME_DBTEXT_H

/*
 * Debug text windows (db, 0x800AA974..0x800ABBE8): a list of character-cell consoles the debug menus
 * print into.  dbCreateTextWindow allocates one from textlib_window_alloc_data and links it by priority into the list
 * dbWindowList (walked through `next` by the draw callback dbWindowGX); dbPutString
 * formats into the cell buffer at the cursor, scrolling at the last row.  the layout is the one
 * the 12 window units carried locally (all identical); names are theirs.
 */

#include "types.h"
#include "dolphin/gxcolor.h"

/* One character cell (2 bytes): the character and the colour slot it was printed with. */
typedef struct DbgCell {
    s8 ch;
    u8 color : 2;
    u8 rest : 6;
} DbgCell;

typedef struct DbgWin DbgWin;
struct DbgWin {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ u8 cols;
    /* 0x05 */ u8 rows;
    /* 0x06 */ u8 cx; /* cursor column */
    /* 0x07 */ u8 cy; /* cursor row */
    /* 0x08 */ f32 cw; /* cell width */
    /* 0x0C */ f32 ch; /* cell height */
    /* 0x10 */ GXColor bg;
    /* 0x14 */ GXColor colors[4]; /* text colour slots, `cur` selects one */
    /* 0x24 */ s8 prio;
    /* 0x25 */ u8 font;
    /* 0x26 */ u8 flags;
    /* 0x27 */ u8 blink : 6;
    /* 0x27 */ u8 cur : 2;
    /* 0x28 */ DbgCell* buf; /* rows * cols cells */
    /* 0x2C */ DbgWin* prev;
    /* 0x30 */ DbgWin* next;
    /* 0x34 */ void (*init)(DbgWin* w);  /* called before the draw when buf is NULL (dbDrawWindow lends it a stack buffer) */
    /* 0x38 */ void (*after)(DbgWin* w); /* called after the text is drawn (dbDrawWindow) */
    /* 0x3C */ struct Menu* menu; /* the debug menu shown in the window (game/dbmenu.h) */
}; /* size 0x40 */

#ifdef __cplusplus
extern "C" {
#endif

DbgWin* dbCreateTextWindow(s32 prio, s32 x, s32 y, s32 cols, s32 rows, void* init);
void dbSetCursor(DbgWin* w, s32 x, s32 y);
void dbSetCursorColumn(DbgWin* w, s32 x);
void dbSetCellSize(DbgWin* w, f32 cw, f32 ch);
s32 dbSetTextColorId(DbgWin* w, s32 c);
GXColor dbSetTextColor(DbgWin* w, GXColor c);
GXColor dbSetBGColor(DbgWin* w, GXColor c);
void dbEraseAllText(DbgWin* w);
void dbPutString(DbgWin* w, char* fmt, ...);

struct HSD_GObj;
void dbGroundRangeRoutePrint(struct DbgWin* w);
void dbGroundRangeRouteInput(s32 port);
void dbGroundRangeRouteInit(void);
void dbWindowGX(struct HSD_GObj* gobj, u32 pass);

void fn_dbTextInit(void);

struct DbgWin;
s32 dbStrLen(char* s);
void fn_800AACC0(s32 arg);
void dbPutPlainString(struct DbgWin* w, char* str);

struct HSD_GObj;
void dbGroundRangeRouteDraw(struct HSD_GObj* ground, u32 pass); /* the definer form (dbgroundrangeroute.c had HSD_GObj*) */
struct HSD_GObj* dbInitWindows(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f);
void dbDestroyWindow(DbgWin* w);
void dbDrawWindow(DbgWin* con);

void dbGroundRangeRouteEditPoints(s32 held, s32 trig, s32* arg2, s32* arg3);
void dbGroundRangeRouteOutput(void);

#ifdef __cplusplus
}
#endif

#endif
