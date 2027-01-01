#ifndef GAME_DBMENU_H
#define GAME_DBMENU_H

/*
 * Debug menus (db, 0x800ABA6C..0x800ACF40): a stack of item lists, each shown in its own debug text window
 * (game/dbtext.h DbgWin; the window's `menu` points back).  debug_openSubMenu allocates a Menu from
 * dbMenu_alloc_data and opens it beside its parent (or as the root dbMenuRoot); dbMenuProc walks
 * the chain each frame, dbMenuInputThink moves the cursor / edits the value of the current item, and
 * dbMenuRequestClose marks a menu for dbMenuClose to close.  the layouts are the ones the 7 menu files carried
 * locally (dbmenu.c's full views); names are theirs.
 */

#include "types.h"
#include "game/dbtext.h"

struct Vec2;

/* One menu line (0x20): `type` 0/1 label, 2 option list (s32 index into `options`, `max` entries), 3/4 s32, 9 f32
 * stepped by `step` up to `max`, 6 u8, 7 u16, 5/8 u32 stepped by `step` with wrap-around, 10 ends the list.  `cb` gets
 * the item events (dbMenuInputThink: 0 B, 1 A, 2/3 value down/up, 6 Start; 4 when the menu opens); when it returns 0
 * (or is NULL) the menu's own `cb` gets the event. */
typedef struct MenuItem {
    /* 0x00 */ s32 type;
    /* 0x04 */ s32 (*cb)(s32);
    /* 0x08 */ char* name;
    /* 0x0C */ char** options;
    /* 0x10 */ void* val;
    /* 0x14 */ f32 min;
    /* 0x18 */ f32 max;
    /* 0x1C */ f32 step;
} MenuItem;

typedef struct Menu Menu;
struct Menu {
    /* 0x00 */ u8 cursor;
    /* 0x01 */ u8 flags; /* 1 just opened, 2 has a submenu, 4 hidden, 0x10 close */
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ DbgWin* win;
    /* 0x08 */ MenuItem* items;
    /* 0x0C */ s32 (*cb)(s32); /* the menu-wide event callback (dbMenuSetCallback) */
    /* 0x10 */ Menu* next; /* the open submenu */
    /* 0x14 */ Menu* prev; /* the parent */
};

#ifdef __cplusplus
extern "C" {
#endif

Menu* dbMenuGetCurrent(void);
void dbMenuSetCallback(Menu* m, s32 (*cb)(s32));
s32 dbMenuCalcWidth(MenuItem* it);
void dbMenuPrint(DbgWin* w);
s32 dbMenuIncValue(Menu* menu);
s32 dbMenuDecValue(Menu* menu);
void dbMenuInputThink(Menu* m);
void dbMenuProc(void);
void* dbMenuInit(s32 prio);
Menu* debug_openSubMenu(Menu* parent, MenuItem* items, s32 x, s32 y);
void dbMenuRequestClose(Menu* m);
void dbMenuClose(Menu* m);

void dbSetPointSize(f32 size);
void dbDrawPoint(struct Vec2* pos, GXColor* c);

s32 dbMovieTestMenuCallback(s32 ev);
s32 dbMemCardTestMenuCallback(s32 ev);
s32 dbRumbleTestMenuCallback(s32 ev);

#ifdef __cplusplus
}
#endif

void dbCreateSmmenuCanvas(void);
void dbCreateSmmenuText(void);
void dbSoundTestInit(void);

struct HSD_GObj;
struct HSD_GObj* fn_dbGetTextGObj(void);
void dbScrollSmmenuText(struct HSD_GObj* gobj);
s32 dbSubMenuCallback(s32 ev);
void dbRaceStorePlayers(void);
s32 dbRaceNormalMenuCallback(s32 ev);
s32 dbSoundTestMenuCallback(s32 ev);
void dbSoundTestLoadNameTable(void);

void dbDestroySmmenuText(void);
struct HSD_GObj* dbMenuInitScene(void);
s32 dbRaceCitytrialMenuCallback(s32 ev);
s32 dbRaceStadiumMenuCallback(s32 ev);
void* dbGetBgmNameTable(void);

extern MenuItem dbTopMenuItems[];
extern MenuItem dbSoundTestMenuItems[];
extern MenuItem dbRumbleTestMenuItems[];
extern MenuItem dbMovieTestMenuItems[];
extern MenuItem dbMemCardTestMenuItems[];
extern MenuItem dbEndingTestMenuItems[];
extern MenuItem dbLanEmulateMenuItems[];
extern MenuItem dbLanTestMenuItems[];
extern MenuItem dbSyncTestMenuItems[];

extern struct HSD_ObjAllocData dbMenu_alloc_data;

extern s32 dbMenuValues[]; /* the values the debug pages edit (MenuItem.val) */
extern struct HSD_Text* dbSmmenuText; /* the text dbCreateSmmenuText creates */
extern struct HSD_Text* var_dbSmmenuHeadText;

#endif
