#include "types.h"
#include "msl/string.h"
#include "dolphin/gxcolor.h"
#include "dolphin/os/OSError.h"
#include "msl/stdarg.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/mtxtypes.h"
#include "msl/stdio.h"
#include "sysdolphin/baselib/hsd_3915.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/fog.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/debug.h"
#include "game/dbtext.h"
#include "game/dbmenu.h"

u8 lbl_80556E20[488];

void fn_dbTextInit(void)
{
    memset(lbl_80556E20, 0, 0x1E8);
}

void fn_800AACC0(s32 arg)
{
}

s32 dbStrLen(char* s)
{
    s32 n;

    if (s != NULL) {
        n = 0;
        while (*s++ != 0) {
            n++;
        }
        return n;
    }
    return 0;
}

DbgWin* dbWindowList;  /* the window list */
HSD_GObj* var_dbTextGObj;  /* the text draw GObj (dbInitWindows) */
extern HSD_ObjAllocData textlib_window_alloc_data;
extern HSD_ObjAllocData textlib_cell_buffer_alloc_data;

/* unlinks a window and frees it (and its cell buffer, unless the init callback supplies one) */
void dbDestroyWindow(DbgWin* w)
{
    if (w->init == NULL) {
        HSD_ObjFree(&textlib_cell_buffer_alloc_data, w->buf);
    }
    if (w->next != NULL) {
        w->next->prev = w->prev;
    }
    if (w->prev != NULL) {
        w->prev->next = w->next;
    } else if (w->next != NULL) {
        dbWindowList = w->next;
    } else {
        dbWindowList = NULL;
    }
    HSD_ObjFree(&textlib_window_alloc_data, w);
}

HSD_ObjAllocData textlib_window_alloc_data;      /* the windows (0x40) */
HSD_ObjAllocData textlib_cell_buffer_alloc_data; /* the cell buffers (0xF00) */

void dbDrawWindow(DbgWin* con)
{
    DbgCell local[0x780];
    s32 alloced;
    s32 col;
    s32 row;
    s32 px;
    s32 py;

    if ((con->flags & 0xC0) == 0xC0) {
        return;
    }
    if (con->buf == NULL) {
        alloced = 1;
        con->buf = local;
        if (con->init != NULL) {
            con->init(con);
        }
    } else {
        alloced = 0;
    }
    DrawSetup(con->cw, con->ch, con->font);
    if (!(con->flags & 0x40)) {
        DrawRectangle(con->bg, con->x - 8, con->y - 8, con->cw * con->cols + 8.0f, con->ch * con->rows + 8.0f);
        DrawRectangle(con->bg, con->x - 4, con->y - 4, con->cw * con->cols + 4.0f, con->ch * con->rows + 4.0f);
    }
    if (!(con->flags & 0x80)) {
        py = con->y;
        for (row = 0; row < con->rows; row++) {
            px = con->x;
            for (col = 0; col < con->cols; col++) {
                u8* p = (u8*)&con->buf[col + con->cols * row];
                s32 attr = (p[1] >> 6) & 3;
                s8 ch = p[0];
                if (ch != 0) {
                    DrawASCII(ch, con->colors[attr], px, py);
                }
                px = px + con->cw;
            }
            py = py + con->ch;
        }
        if (con->flags & 0x10) {
            con->blink++;
            if (con->blink > 16) {
                con->blink = 0;
            } else if (con->blink > 8) {
                GXColor k = {0xFF, 0xFF, 0xFF, 0xC0};
                DrawRectangle(k, con->cw * con->cx + con->x, (con->ch * con->cy + con->y) - 4.0f, con->cw, con->ch);
            }
        }
        if (con->after != NULL) {
            con->after(con);
        }
    }
    if (alloced) {
        con->buf = NULL;
    }
}

void dbWindowGX(HSD_GObj* gobj, u32 pass)
{
    DbgWin* w;

    if (pass == 2) {
        HSD_FogSet(NULL);
        for (w = dbWindowList; w != NULL; w = w->next) {
            dbDrawWindow(w);
        }
        HSD_FogSet(fog_GetCurrent());
    }
}

/* the debug text layer's orthographic camera (dbInitWindows loads it) */
static HSD_WObjDesc devtext_eyepos = { NULL, { 0.0f, 0.0f, 1.0f }, NULL };
static HSD_WObjDesc devtext_interest = { NULL, { 0.0f, 0.0f, 0.0f }, NULL };
static HSD_CameraDescFrustum devtext_CObjDesc = {
    NULL, 0, 3, { 0, 640, 0, 480 }, { 0, 640, 0, 480 }, &devtext_eyepos, &devtext_interest, 0.0f, NULL, 0.0f, 2.0f,
    -20.0f, 500.0f, -20.0f, 660.0f,
};

HSD_GObj* dbInitWindows(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f)
{
    HSD_GObj* gobj;
    HSD_GObj* g;
    HSD_CObj* cobj;

    gobj = GObj_Create(a, b, c);
    if (gobj != NULL) {
        cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&devtext_CObjDesc);
        if (cobj != NULL) {
            GObj_AddObject(gobj, HSD_GObj_CameraKind, cobj);
            GObj_SetupGXLinkMax(gobj, GObj_RenderCamera, f);
            gobj->gxlink_prios = 1ULL << d;
        } else {
            HSD_GObjFree(gobj);
        }
    }
    HSD_ObjAllocInit(&textlib_window_alloc_data, 0x40, 4);
    HSD_ObjAllocInit(&textlib_cell_buffer_alloc_data, 0xF00, 4);
    dbWindowList = NULL;
    g = GObj_Create(a, b, c);
    if (g != NULL) {
        GObj_SetupGXLink(g, dbWindowGX, d, e);
    }
    var_dbTextGObj = g;
    fog_SetCurrent(NULL);
    return g;
}

/* dbCreateTextWindow's colours stay named non-const .sdata2 objects: as const objects or local initializers mwcc
   hoists the four text-colour loads ahead of the window stores (the target copies each one in turn), and the
   background colour has to be pooled before them (a local initializer lands behind them). */
__declspec(section ".sdata2") GXColor var_dbgTextBgColor = { 0x60, 0xD0, 0xB0, 0x70 };
__declspec(section ".sdata2") GXColor var_dbgTextWhite = { 0xFF, 0xFF, 0xFF, 0xFF };
__declspec(section ".sdata2") GXColor var_dbgTextRed = { 0xFF, 0x80, 0x80, 0xFF };
__declspec(section ".sdata2") GXColor var_dbgTextGreen = { 0x80, 0xFF, 0x80, 0xFF };
__declspec(section ".sdata2") GXColor var_dbgTextBlue = { 0x80, 0x80, 0xFF, 0xFF };

DbgWin* dbCreateTextWindow(s32 prio, s32 x, s32 y, s32 cols, s32 rows, void* init)
{
    GXColor bg = var_dbgTextBgColor;
    DbgWin* w;
    DbgWin* last;
    DbgWin* cur;

    w = HSD_ObjAlloc(&textlib_window_alloc_data);
    if (w == NULL) {
        OSReport("TW : Screen alloc Fail\n");
        __assert("textlib.c", 0x83, "0");
    }
    if (w != NULL) {
        w->x = x;
        w->y = y;
        w->cols = cols;
        w->rows = rows;
        w->cx = 0;
        w->cy = 0;
        w->cw = 10.0f;
        w->ch = 16.0f;
        w->bg = bg;
        w->colors[0] = var_dbgTextWhite;
        w->colors[1] = var_dbgTextRed;
        w->colors[2] = var_dbgTextGreen;
        w->colors[3] = var_dbgTextBlue;
        w->prio = prio;
        w->font = 10;
        w->flags = 0x10;
        w->blink = 0;
        w->cur = 0;
        w->prev = NULL;
        w->next = NULL;
        w->init = init;
        w->after = NULL;
        w->menu = NULL;
        if (cols * rows > 0x780) {
            OSReport("textlib buff size over!");
            __assert("textlib.c", 0x192, "0");
        }
        if (init == NULL) {
            w->buf = HSD_ObjAlloc(&textlib_cell_buffer_alloc_data);
            memset(w->buf, 0, rows * (cols * 2));
        } else {
            w->buf = NULL;
        }
        if ((cur = dbWindowList) != NULL) {
            last = NULL;
            while (cur != NULL) {
                if (w->prio < cur->prio) {
                    break;
                }
                last = cur;
                cur = cur->next;
            }
            w->next = cur;
            if (last != NULL) {
                last->next = w;
                w->prev = last;
            } else {
                w->prev = NULL;
                dbWindowList = w;
            }
        } else {
            dbWindowList = w;
        }
    }
    return w;
}

void dbSetCursor(DbgWin* w, s32 x, s32 y)
{
    if (w->cols <= x) {
        x = w->cols - 1;
    } else if (x < 0) {
        x = 0;
    }
    w->cx = x;
    if (w->rows <= y) {
        y = w->rows - 1;
    } else if (y < 0) {
        y = 0;
    }
    w->cy = y;
}

void dbSetCursorColumn(DbgWin* w, s32 x)
{
    if (w->cols <= x) {
        x = w->cols - 1;
    } else if (x < 0) {
        x = 0;
    }
    w->cx = x;
}

void dbSetCellSize(DbgWin* w, f32 cw, f32 ch)
{
    w->cw = cw;
    w->ch = ch;
}

s32 dbSetTextColorId(DbgWin* w, s32 c)
{
    s32 old = w->cur;
    w->cur = (u8)c;
    return old;
}

GXColor dbSetTextColor(DbgWin* w, GXColor c)
{
    GXColor old = w->colors[w->cur];
    w->colors[w->cur] = c;
    return old;
}

GXColor dbSetBGColor(DbgWin* w, GXColor c)
{
    GXColor old = w->bg;
    w->bg = c;
    return old;
}

void dbEraseAllText(DbgWin* w)
{
    memset(w->buf, 0, w->rows * (w->cols * 2));
}

static inline void newline(DbgWin* w)
{
    u8* p;
    s32 i = 0;
    s32 stride;
    s32 size;

    w->cx = 0;
    if (w->cy < w->rows - 1) {
        w->cy++;
    } else {
        p = (u8*)w->buf;
        stride = w->cols * 2;
        size = stride;
        for (; i < w->rows - 1; i++) {
            memcpy(p, p + stride, size);
            p += stride;
        }
        memset(p, 0, stride);
    }
}

static inline void putstr(DbgWin* w, char* str)
{
    char* s;

    if (str != NULL) {
        for (s = str; *s != 0; s++) {
            if (*s != '\n') {
                s32 idx = w->cx + w->cy * w->cols;
                w->buf[idx].ch = *s;
                w->buf[idx].color = w->cur;
                if (w->cx < w->cols - 1) {
                    w->cx++;
                } else if (!(w->flags & 0x20)) {
                    newline(w);
                }
            } else {
                newline(w);
            }
        }
    }
}

void dbPutPlainString(DbgWin* w, char* str)
{
    putstr(w, str);
}

void dbPutString(DbgWin* w, char* fmt, ...)
{
    va_list args;
    char buf[0x44];

    va_start(args, fmt);
    vsnprintf(buf, -1, fmt, args);
    putstr(w, buf);
}

struct HSD_GObj* fn_dbGetTextGObj(void)
{
    return var_dbTextGObj;
}

void dbSetPointSize(f32 size)
{
    GXSetPointSize(6.0f * size, 5);
}

void dbDrawPoint(Vec2* pos, GXColor* c)
{
    GXBegin(0xB8, 0, 1);
    GXPosition2f32(pos->x, pos->y);
    GXColor4u8(c->r, c->g, c->b, c->a);
}
