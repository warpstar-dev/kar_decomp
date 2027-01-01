#ifndef SYSDOLPHIN_BASELIB_DEBUGCONSOLE_MAIN_H
#define SYSDOLPHIN_BASELIB_DEBUGCONSOLE_MAIN_H

/*
 * debugconsole_main (0x8043F820-0x8043FD04; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/padtypes.h"
#include "dolphin/os/OSContext.h"
#include "sysdolphin/baselib/hsd_3915.h"

struct GXRenderModeObj;

/* one debug-font glyph (Melee hsd_3915.h DebugFontGlyph; DebugConsole.font: the font bitmap, 0x80 glyphs; drawn by dcMemDumpDraw and the
   other conPutc copies through hsd_3915's DrawGlyphXFB / DrawGlyphXFBField) */
typedef struct DebugFontGlyph {
    u8 d[0x38];
} DebugFontGlyph;
extern DebugFontGlyph HSD_DebugFontAtlas[0x80]; /* hsd_3915.c */
/* debugconsole_main.c state (Melee hsd_804CF810, 0xD8): text cursor, framebuffers, debug font, pad state and the menu stack. */
typedef struct DebugConsoleNode {
    struct DebugConsoleNode* next;
    void (*callback)(struct DebugConsoleNode*); /* on push */
    void (*draw)(void*);
    s32 (*input)(void*);
} DebugConsoleNode;
/* The node kinds of debugconsole_main.c (lib/debugconsole_main.c), named after the nodes they type. */
/* start-button prompt nodes (dcStartNode, dcStartNodeWait): dcStartWaitInput / dcStartInput count frames */
typedef struct DcStartNode {
    DebugConsoleNode node;
    s32 count;
} DcStartNode;
/* the debug menus (dcMainMenu, dcMemDumpMenu, dcAddrInputMenu): a node whose draw is dcMenuDraw (entry list + cursor) */
typedef struct DcMenu {
    DebugConsoleNode node;
    char** entries;
    s32 index;
} DcMenu;
/* memory dump node (dcMemDumpNode): dcMemDumpDraw draws the rows at addr, dcMemDumpInput steps it */
typedef struct DcMemDumpNode {
    DebugConsoleNode node;
    u32 addr;
} DcMemDumpNode;
/* address input node (dcAddrInputNode): dcAddrInputInput edits the hex digit at the cursor, then pushes req */
typedef struct DcAddrInputNode {
    DebugConsoleNode node;
    u32 addr;
    s32 digit;
    DebugConsoleNode* req;
} DcAddrInputNode;
/* SPR list node (dcSprNode): dcSprDraw draws dcSprTable[top..], dcSprInput moves the cursor */
typedef struct DcSprNode {
    DebugConsoleNode node;
    u32 top; /* first dcSprTable entry shown */
    u32 sel; /* cursor row below top */
    u32 x18;
} DcSprNode;
typedef struct DebugConsole {
    u8 mode : 1;               /* 0x00 draw-char variant (Melee x0_b7) */
    u8 interlace : 1;          /* 0x00 (Melee x0_b6) */
    u8 restart : 1;            /* 0x00 menu stack changed: re-walk it */
    u8 rest : 5;
    s32 x;                     /* 0x04 pen position */
    s32 y;                     /* 0x08 */
    s32 col;                   /* 0x0C cursor cell */
    s32 row;                   /* 0x10 */
    s32 rowOfs;                /* 0x14 scroll */
    s32 colOfs;                /* 0x18 */
    s32 lines;                 /* 0x1C text rows ((h - 0x50) / 14) */
    s32 columns;               /* 0x20 text columns ((w - 0x28) / 11) */
    void* xfb[2];              /* 0x24 */
    void* vi_xfb;              /* 0x2C the video library's XFB (HSD_VIData.xfb[last].buffer, set by dcStart; copied under the console) */
    struct GXRenderModeObj* rmode; /* 0x30 */
    s32 cur_xfb;               /* 0x34 */
    s32 num_xfb;               /* 0x38 */
    s32 fb_width;              /* 0x3C */
    s32 fb_height;             /* 0x40 */
    s32 stride;                /* 0x44 */
    s32 fb_size;               /* 0x48 */
    DebugFontGlyph* font;      /* 0x4C */
    GlyphEntry* color;         /* 0x50 the palette of the pixel writers */
    PADStatus now[4];          /* 0x54 */
    PADStatus prev[4];         /* 0x84 */
    s32 chan;                  /* 0xB4 */
    s32 rep;                   /* 0xB8 */
    u32 trig;                  /* 0xBC */
    u32 held;                  /* 0xC0 */
    s32 reset;                 /* 0xC4 */
    s32 box_col;               /* 0xC8 */
    s32 box_row;               /* 0xCC */
    DebugConsoleNode* queue;   /* 0xD0 */
    OSContext* context;        /* 0xD4 */
} DebugConsole;
/* one row of the SPR viewer table (dcSprTable; Melee debugconsole_main.c struct SPREntry): the callback draws the
   register's decoded fields (dcSprDrawBAT for the BATs, dcSprDrawDSISR.. stubs for the rest) */
typedef struct SPREntry {
    u32 spr;
    char* name;
    char* description;
    void (*callback)(s32);
} SPREntry;

#ifdef __cplusplus
extern "C" {
#endif

void* dcDebugThread(void* unused);

/* SPR viewer callbacks (dcSprTable) */
void dcSprDrawBAT(s32 keycode);
void dcSprDrawDSISR(s32 spr);
void dcSprDrawSRR(s32 spr);
void dcSprDrawXER(s32 spr);
void dcSprDrawDMA(s32 spr);
void dcSprDrawGQR(s32 spr);
void dcSprDrawHID(s32 spr);
void dcSprDrawIABR(s32 spr);
void dcSprDrawICTC(s32 spr);
void dcSprDrawL2CR(s32 spr);
void dcSprDrawMMCR(s32 spr);
void dcSprDrawPMC(s32 spr);
void dcSprDrawTHRM(s32 spr);
void dcSprDrawWPAR(s32 spr);
void Exception_ReportCodeline(s32 error, u32 dsisr, u32 dar, OSContext* ctx);
void Exception_ReportStackTrace(OSContext* ctx, int max_depth);
void dcDecrementerHandler(void* self, void* ctx);
void Exception_StoreDebugLevel(s32 level);
void dcStart(void *value);
void dcSetStartDelay(u32 size);
void dcPanicCallback(OSContext* ctx, ...);
void dcErrorHandler(s32 error, OSContext* ctx, ...);
void dcInstallHandlers(void* console_cb, void* handler, u32 invert_mask);

#ifdef __cplusplus
}
#endif

#endif
