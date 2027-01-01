#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/dbmenu.h"
#include "game/dbtext.h"
#include "game/lbaudio.h"

static Menu* dbMenuRoot; /* the root menu */
static Menu* dbMenuCurrent; /* the current menu */

Menu* dbMenuGetCurrent(void)
{
    return dbMenuCurrent;
}

void dbMenuSetCallback(Menu* m, s32 (*cb)(s32))
{
    m->cb = cb;
}

s32 dbMenuCalcWidth(MenuItem* it)
{
    s32 n;
    s32 i;
    s32 vw = 1;
    s32 lw = 1;
    s32 nw = 1;

    for (; it->type != 10; it++) {
        if (it->type == 0 || it->type == 1) {
            n = dbStrLen(it->name) + 1;
            if (n > nw) {
                nw = n;
            }
        } else {
            n = dbStrLen(it->name) + 1;
            if (n > vw) {
                vw = n;
            }
        }
        if ((it->type == 3 || it->type == 4 || it->type == 9) && lw < 3) {
            lw = 3;
        }
        if (it->type == 5 && lw < 10) {
            lw = 10;
        }
        if (it->type == 6 && lw < 2) {
            lw = 2;
        }
        if (it->type == 7 && lw < 4) {
            lw = 4;
        }
        if (it->type == 8 && lw < 8) {
            lw = 8;
        }
        if (it->type == 2) {
            for (i = 0; i < (s32)it->max; i++) {
                n = dbStrLen(it->options[i]);
                if (n > lw) {
                    lw = n;
                }
            }
        }
    }
    vw += lw;
    n = nw + 1;
    if (vw > nw) {
        n = vw + 1;
    }
    return n;
}

static GXColor dbMenuBGColor = { 0x40, 0x50, 0x80, 0x80 };
static GXColor dbMenuTextColor = { 0xE2, 0xE2, 0xE2, 0xFF };
static GXColor var_dbMenuCursorColor = { 0xFF, 0x80, 0x20, 0xFF };
static GXColor var_dbMenuTitleColor = { 0xA0, 0xA0, 0xFF, 0xFF };

static inline GXColor dimColor(GXColor c)
{
    c.r = c.r * 50 / 100;
    c.g = c.g * 50 / 100;
    c.b = c.b * 50 / 100;
    return c;
}

void dbMenuPrint(DbgWin* w)
{
    s32 maxw = 1;
    Menu* menu = w->menu;
    MenuItem* item = menu->items;
    MenuItem* it;
    s32 i;
    s32 n;

    for (it = item; it->type != 10; it++) {
        if (it->type != 0 && it->type != 1) {
            n = dbStrLen(it->name) + 1;
            if (n > maxw) {
                maxw = n;
            }
        }
    }
    dbEraseAllText(w);
    if (menu->flags & 2) {
        dbSetTextColorId(w, 0);
        dbSetTextColor(w, dimColor(dbMenuTextColor));
        dbSetTextColorId(w, 1);
        dbSetTextColor(w, dimColor(var_dbMenuCursorColor));
        dbSetTextColorId(w, 2);
        dbSetTextColor(w, dimColor(var_dbMenuTitleColor));
        dbSetBGColor(w, dimColor(dbMenuBGColor));
    } else {
        dbSetTextColorId(w, 0);
        dbSetTextColor(w, dbMenuTextColor);
        dbSetTextColorId(w, 1);
        dbSetTextColor(w, var_dbMenuCursorColor);
        dbSetTextColorId(w, 2);
        dbSetTextColor(w, var_dbMenuTitleColor);
        dbSetBGColor(w, dbMenuBGColor);
    }
    for (i = 0; i < w->rows; item++, i++) {
        if (item->type == 0) {
            dbSetTextColorId(w, 2);
        } else if (menu->cursor == i) {
            dbSetTextColorId(w, 1);
        } else {
            dbSetTextColorId(w, 0);
        }
        dbSetCursor(w, 0, i);
        dbPutPlainString(w, item->name);
        dbSetCursor(w, maxw, i);
        switch (item->type) {
        case 2:
            dbPutPlainString(w, item->options[*(s32*)item->val]);
            break;
        case 3:
        case 4:
            dbPutString(w, "%d     ", *(s32*)item->val);
            break;
        case 5:
            dbPutString(w, "%d", *(s32*)item->val);
            break;
        case 6:
            dbPutString(w, "%02x", *(u8*)item->val);
            break;
        case 7:
            dbPutString(w, "%04x", *(u16*)item->val);
            break;
        case 8:
            dbPutString(w, "%08x", *(s32*)item->val);
            break;
        case 9:
            dbPutString(w, "%3.2f", *(f32*)item->val);
            break;
        }
    }
}

HSD_ObjAllocData dbMenu_alloc_data; 

inline u8 lo8(volatile u8 x) { return (u8)x; }
inline u16 lo16(volatile u16 x) { return (u16)x; }

s32 dbMenuIncValue(Menu* menu)
{
    s32 ret = 0;
    s32 s;
    u32 u;
    u32* p;

    switch (menu->items[menu->cursor].type) {
    case 2:
        if ((f32)*(s32*)menu->items[menu->cursor].val < menu->items[menu->cursor].max - 1.0f) {
            (*(s32*)menu->items[menu->cursor].val)++;
            ret = 1;
            lbaudio_PlayCursorSFX();
        }
        break;
    case 3:
        lbaudio_PlayCountSFX();
    case 4:
        if ((f32)*(s32*)menu->items[menu->cursor].val + menu->items[menu->cursor].step <= menu->items[menu->cursor].max) {
            ret = 1;
            *(s32*)menu->items[menu->cursor].val += menu->items[menu->cursor].step;
        }
        break;
    case 6:
        s = menu->items[menu->cursor].step;
        if (*(u8*)menu->items[menu->cursor].val + lo8(s) <= 0xFF) {
            *(u8*)menu->items[menu->cursor].val += s;
        } else {
            *(u8*)menu->items[menu->cursor].val -= (u8)(0x100 - (u8)s);
        }
        ret = 1;
        lbaudio_PlayCountSFX();
        break;
    case 7:
        s = menu->items[menu->cursor].step;
        if (*(u16*)menu->items[menu->cursor].val + lo16(s) <= 0xFFFF) {
            *(u16*)menu->items[menu->cursor].val += s;
        } else {
            *(u16*)menu->items[menu->cursor].val -= (u16)(0x10000 - (u16)s);
        }
        ret = 1;
        lbaudio_PlayCountSFX();
        break;
    case 5:
    case 8:
        p = (u32*)menu->items[menu->cursor].val;
        u = menu->items[menu->cursor].step;
        if (*p + u <= 0xFFFFFFFF) {
            *p += u;
        } else {
            *p -= (u32)(0x100000000LL - u);
        }
        ret = 1;
        lbaudio_PlayCountSFX();
        break;
    case 9:
        if (*(f32*)menu->items[menu->cursor].val + menu->items[menu->cursor].step <= menu->items[menu->cursor].max) {
            *(f32*)menu->items[menu->cursor].val += menu->items[menu->cursor].step;
            ret = 1;
            lbaudio_PlayCountSFX();
        }
        break;
    }
    return ret;
}

s32 dbMenuDecValue(Menu* menu)
{
    s32 ret = 0;
    s32 s;
    f32 f;

    switch (menu->items[menu->cursor].type) {
    case 2:
        if ((f32)*(s32*)menu->items[menu->cursor].val > menu->items[menu->cursor].min) {
            (*(s32*)menu->items[menu->cursor].val)--;
            ret = 1;
            lbaudio_PlayCursorSFX();
        }
        break;
    case 3:
        lbaudio_PlayCountSFX();
    case 4:
        if ((f32)*(s32*)menu->items[menu->cursor].val - menu->items[menu->cursor].step >= menu->items[menu->cursor].min) {
            ret = 1;
            *(s32*)menu->items[menu->cursor].val -= menu->items[menu->cursor].step;
        }
        break;
    case 6:
        s = menu->items[menu->cursor].step;
        if (*(u8*)menu->items[menu->cursor].val - (u8)s >= 0) {
            *(u8*)menu->items[menu->cursor].val -= s;
        } else {
            *(u8*)menu->items[menu->cursor].val += (u8)(0x100 - (u8)s);
        }
        ret = 1;
        lbaudio_PlayCountSFX();
        break;
    case 7:
        s = menu->items[menu->cursor].step;
        if (*(u16*)menu->items[menu->cursor].val - (u16)s >= 0) {
            *(u16*)menu->items[menu->cursor].val -= s;
        } else {
            *(u16*)menu->items[menu->cursor].val += (u16)(0x10000 - (u16)s);
        }
        ret = 1;
        lbaudio_PlayCountSFX();
        break;
    case 5:
    case 8:
        *(u32*)menu->items[menu->cursor].val -= (u32)menu->items[menu->cursor].step;
        ret = 1;
        lbaudio_PlayCountSFX();
        break;
    case 9:
        if (*(f32*)menu->items[menu->cursor].val - menu->items[menu->cursor].step >= menu->items[menu->cursor].min) {
            *(f32*)menu->items[menu->cursor].val -= menu->items[menu->cursor].step;
            ret = 1;
            lbaudio_PlayCountSFX();
        }
        break;
    }
    return ret;
}

typedef s32 (*DbgCb)(s32);
static inline void dbgMenuEvent(Menu* m, s32 ev)
{
    DbgCb cb = ((DbgCb*)m->items)[(m->cursor << 3) + 1];
    if (cb != NULL) {
        if (cb(ev) == 0 && dbMenuCurrent != NULL &&
            dbMenuCurrent->cb != NULL)
        {
            dbMenuCurrent->cb(ev);
        }
    } else if (dbMenuCurrent != NULL && dbMenuCurrent->cb != NULL) {
        dbMenuCurrent->cb(ev);
    }
}

static inline s32 dbgMenuPrev(Menu* m)
{
    s32 i;
    for (i = m->cursor - 1; i >= 0; i--) {
        if (m->items[i].type != 0) {
            return i;
        }
    }
    return -1;
}

static inline s32 dbgMenuNext(Menu* m)
{
    s32 i;
    for (i = m->cursor + 1; i < m->win->rows; i++) {
        if (m->items[i].type != 0) {
            return i;
        }
    }
    return -1;
}

void dbMenuInputThink(Menu* m)
{
    HSD_PadStatus* pad = (HSD_PadStatus*)HSD_PadCopyStatus;
    u32 btn;
    s32 i;
    u32 trig;
    u32 held = pad->button;
    trig = pad->trigger;

    if (held & 0x20) {
        btn = held;
    } else {
        btn = pad->repeat;
    }
    if (trig & 0x1000) {
        dbgMenuEvent(m, 6);
    } else if (btn & 0x10000) {
        i = dbgMenuPrev(m);
        if (i != -1) {
            m->cursor = i;
            lbaudio_PlayCursorSFX();
        }
    } else if (btn & 0x20000) {
        i = dbgMenuNext(m);
        if (i != -1) {
            m->cursor = i;
            lbaudio_PlayCursorSFX();
        }
    } else if (btn & 0x80000) {
        if (dbMenuIncValue(m)) {
            dbgMenuEvent(m, 3);
        }
    } else if (btn & 0x40000) {
        if (dbMenuDecValue(m)) {
            dbgMenuEvent(m, 2);
        }
    } else if (trig & 0x100) {
        dbgMenuEvent(m, 1);
    } else if (trig & 0x200) {
        dbgMenuEvent(m, 0);
    }
}

void dbMenuProc(void)
{
    Menu* m = dbMenuRoot;

    while (m != NULL) {
        if (m->flags & 4) {
            m->win->flags |= 0x80;
            m->win->flags |= 0x40;
        } else {
            m->win->flags &= ~0x80;
            m->win->flags &= ~0x40;
            if (m->flags & 1) {
                m->flags &= ~1;
            } else if (!(m->flags & 2)) {
                dbMenuInputThink(m);
            }
        }
        if (m->flags & 0x10) {
            dbMenuClose(m);
            m = NULL;
        } else {
            m = m->next;
        }
    }
}

void* dbMenuInit(s32 prio)
{
    HSD_GObj* gobj;

    HSD_ObjAllocInit(&dbMenu_alloc_data, 0x20, 4);
    dbMenuRoot = NULL;
    gobj = fn_dbGetTextGObj();
    if (gobj != NULL) {
        HSD_GObj_SetupProc(gobj, (HSD_GObjEvent)dbMenuProc, prio);
    }
    return gobj;
}

static inline void doEvent(MenuItem* it, s32 ev)
{
    Menu* g;

    if (it->cb != NULL) {
        if (it->cb(ev) == 0) {
            g = dbMenuCurrent;
            if (g != NULL && g->cb != NULL) {
                g->cb(ev);
            }
        }
    } else {
        g = dbMenuCurrent;
        if (g != NULL && g->cb != NULL) {
            g->cb(ev);
        }
    }
}

static inline s32 firstSel(MenuItem* it)
{
    s32 i = 0;

    for (; it->type != 10; it++, i++) {
        if (it->type != 0) {
            return i;
        }
    }
    return 0;
}

static inline void initMenu(Menu* menu, MenuItem* items, s32 x, s32 y)
{
    s32 n;
    s32 depth;
    s32 w;
    MenuItem* it;
    Menu* p;

    depth = 0;
    n = 0;
    menu->items = items;
    menu->flags = 0;
    menu->next = NULL;
    menu->prev = NULL;
    for (it = menu->items; it->type != 10; it++) {
        n++;
    }
    w = dbMenuCalcWidth(menu->items);
    dbMenuCurrent = menu;
    for (p = dbMenuRoot; p != NULL && p != menu; p = p->next) {
        depth++;
    }
    menu->win = dbCreateTextWindow(depth + 0x78, x, y, w, n, dbMenuPrint);
    if (menu->win != NULL) {
        menu->win->menu = menu;
        menu->cursor = firstSel(menu->items);
        menu->cb = NULL;
        menu->win->flags &= ~0x10;
        dbSetCellSize(menu->win, 10.0f, 17.0f);
        for (it = menu->items; it->type != 10; it++) {
            doEvent(it, 4);
        }
    }
}
Menu* debug_openSubMenu(Menu* parent, MenuItem* items, s32 x, s32 y)
{
    Menu* m;
    DbgWin* w;
    s32 ny;
    s32 nx;

    m = HSD_ObjAlloc(&dbMenu_alloc_data);
    if (m != NULL) {
        if (parent == NULL) {
            dbMenuRoot = m;
            initMenu(m, items, x, y);
        } else {
            w = parent->win;
            ny = w->y + (s32)(w->ch * parent->cursor + y);
            nx = w->x + (s32)(w->cw * w->cols + x);
            initMenu(m, items, nx, ny);
            parent->flags |= 2;
            parent->next = m;
            m->prev = parent;
            m->flags |= 1;
        }
    }
    return m;
}

void dbMenuRequestClose(Menu* m)
{
    m->flags |= 0x10;
}

void dbMenuClose(Menu* m)
{
    Menu* next;
    Menu* parent = m->prev;
    MenuItem* it;

    if (parent != NULL) {
        parent->flags &= ~2;
        parent->next = NULL;
    }
    while (m != NULL) {
        it = m->items;
        dbMenuCurrent = m;
        while (it->type != 10) {
            it++;
        }
        doEvent(it, 5);
        dbDestroyWindow(m->win);
        next = m->next;
        HSD_ObjFree(&dbMenu_alloc_data, m);
        m = next;
    }
    dbMenuCurrent = parent;
    if (parent == NULL) {
        dbMenuRoot = NULL;
    }
}
