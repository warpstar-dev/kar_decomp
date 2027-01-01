#include "types.h"
#include <dolphin/pad.h>
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "sysdolphin/baselib/debugconsole_main.h"
#include "sysdolphin/baselib/hsd_393C.h"
#include "sysdolphin/baselib/hsd_397E.h"
#include "dolphin/pad.h"
#include "msl/stdio.h"
#include "msl/runtime.h"
#include "dolphin/base/PPCArch.h"

/* debug-console text templates (.sdata pointers to .data strings), defined before the functions that draw them */
extern char* dcMemDumpTitle;
extern char* dcMemDumpRowFormat;
extern char* dcMemDumpBottom;
extern char* dcAddrInputRule;
extern char* dcAddrInputFormat;
extern char* dcBatTitleData;
extern char* dcBatTitleInst;
extern char* dcBatRowFormat;
extern char* dcBatAddrFormat;
extern char* dcBatBottom;
extern char* dcSprTitle;
extern char* dcSprHeader;
extern char* dcSprRowFormat;
extern char* dcSprGekkoOnly;
extern char* dcSprBlankRow;
extern char* dcSprBottom;

/* Melee debugconsole_main.c StackFrame */ typedef struct StackFrame {
    struct StackFrame* back_chain;
    u32 saved_lr;
} StackFrame;

static DebugConsole debugConsole;
extern char String__Push_START_Button[];
static s32 dcDebugLevel;
extern DebugConsoleNode dcCursorNode;
extern DebugConsoleNode dcEndNode;
extern char String__PUSH_START_BUTTON_TO_SEE_INSTRUCTION[];
extern DcMenu dcMainMenu;
extern DcMemDumpNode dcMemDumpNode;
extern DcAddrInputNode dcAddrInputNode;
extern DcSprNode dcSprNode;
extern DcMenu dcMemDumpMenu;
extern DcMenu dcAddrInputMenu;
static u32 dcStartDelay;


GlyphEntry dcPaletteNormal[4] = {
    { { 0x10, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x46, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x7C, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0xB3, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
};
GlyphEntry dcPaletteInverse[4] = {
    { { 0xB3, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x7C, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x46, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x10, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
};
GlyphEntry dcPaletteBlank[4] = {
    { { 0x10, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x10, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x10, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x10, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
};
SPREntry dcSprTable[] = {
    {0x9, "CTR", "Count Register", 0},
    {0x3F5, "DABR", "Data Address Breakpoint", 0},
    {0x13, "DAR", "Data Address Register", 0},
    {0x219, "DBAT0L", "Data Block Address Translation", dcSprDrawBAT},
    {0x218, "DBAT0U", "Data Block Address Translation", dcSprDrawBAT},
    {0x21B, "DBAT1L", "Data Block Address Translation", dcSprDrawBAT},
    {0x21A, "DBAT1U", "Data Block Address Translation", dcSprDrawBAT},
    {0x21D, "DBAT2L", "Data Block Address Translation", dcSprDrawBAT},
    {0x21C, "DBAT2U", "Data Block Address Translation", dcSprDrawBAT},
    {0x21F, "DBAT3L", "Data Block Address Translation", dcSprDrawBAT},
    {0x21E, "DBAT3U", "Data Block Address Translation", dcSprDrawBAT},
    {0x16, "DEC", "Descrimenter", 0},
    {0x12, "DSISR", "Data Access/Alignment Exception", dcSprDrawDSISR},
    {0x11A, "EAR", "External Access", 0},
    {0x211, "IBAT0L", "Inst Block Address Translation", dcSprDrawBAT},
    {0x210, "IBAT0U", "Inst Block Address Translation", dcSprDrawBAT},
    {0x213, "IBAT1L", "Inst Block Address Translation", dcSprDrawBAT},
    {0x212, "IBAT1U", "Inst Block Address Translation", dcSprDrawBAT},
    {0x215, "IBAT2L", "Inst Block Address Translation", dcSprDrawBAT},
    {0x214, "IBAT2U", "Inst Block Address Translation", dcSprDrawBAT},
    {0x217, "IBAT3L", "Inst Block Address Translation", dcSprDrawBAT},
    {0x216, "IBAT3U", "Inst Block Address Translation", dcSprDrawBAT},
    {0x8, "LR", "Link Register", 0},
    {0x11F, "PVR", "Processor Version", 0},
    {0x3BF, "SDA", "Sample Data Address", 0},
    {0x19, "SDR1", "Page Table Format", 0},
    {0x110, "SPRG0", "For Operation System", 0},
    {0x111, "SPRG1", "For Operation System", 0},
    {0x112, "SPRG2", "For Operation System", 0},
    {0x113, "SPRG3", "For Operation System", 0},
    {0x1A, "SRR0", "Machine Status Save/Restore", dcSprDrawSRR},
    {0x1B, "SRR1", "Machine Status Save/Restore", dcSprDrawSRR},
    {0x3AF, "USDA", "Sample Data Address", 0},
    {0x1, "XER", "?", dcSprDrawXER},
    {0, 0, 0, 0},
    {0x39B, "DMA_L", "Direct Memory Access", dcSprDrawDMA},
    {0x39A, "DMA_U", "Direct Memory Access", dcSprDrawDMA},
    {0x390, "GQR0", "Graphics Quantization", dcSprDrawGQR},
    {0x391, "GQR1", "Graphics Quantization", dcSprDrawGQR},
    {0x392, "GQR2", "Graphics Quantization", dcSprDrawGQR},
    {0x393, "GQR3", "Graphics Quantization", dcSprDrawGQR},
    {0x394, "GQR4", "Graphics Quantization", dcSprDrawGQR},
    {0x395, "GQR5", "Graphics Quantization", dcSprDrawGQR},
    {0x396, "GQR6", "Graphics Quantization", dcSprDrawGQR},
    {0x397, "GQR7", "Graphics Quantization", dcSprDrawGQR},
    {0x3F0, "HID0", "Hardware Implementation Depend", dcSprDrawHID},
    {0x3F1, "HID1", "Hardware Implementation Depend", dcSprDrawHID},
    {0x398, "HID2", "Hardware Implementation Depend", dcSprDrawHID},
    {0x3F2, "IABR", "Instruction Breakpoint", dcSprDrawIABR},
    {0x3FB, "ICTC", "Instruction Cache Throttle Control", dcSprDrawICTC},
    {0x3F9, "L2CR", "L2 Cache Control", dcSprDrawL2CR},
    {0x3B8, "MMCR0", "Perf. Moniter Mode Control", dcSprDrawMMCR},
    {0x3BC, "MMCR1", "Perf. Monitor Mode Control", dcSprDrawMMCR},
    {0x3B9, "PMC1", "Performance Monitor Counter", dcSprDrawPMC},
    {0x3BA, "PMC2", "Performance Monitor Counter", dcSprDrawPMC},
    {0x3BD, "PMC3", "Performance Monitor Counter", dcSprDrawPMC},
    {0x3BE, "PMC4", "Performance Monitor Counter", dcSprDrawPMC},
    {0x3BB, "SIA", "Sample Instruction Address", 0},
    {0x3FC, "THRM1", "Thermal Managiment", dcSprDrawTHRM},
    {0x3FD, "THRM2", "Thermal Managiment", dcSprDrawTHRM},
    {0x3FE, "THRM3", "Thermal Managiment", dcSprDrawTHRM},
    {0x3A8, "UMMCR0", "Perf. Moniter Mode Control", dcSprDrawMMCR},
    {0x3AC, "UMMCR1", "Perf. Moniter Mode Control", dcSprDrawMMCR},
    {0x3A9, "UPMC1", "Performance Monitor Counter", dcSprDrawPMC},
    {0x3AA, "UPMC2", "Performance Monitor Counter", dcSprDrawPMC},
    {0x3AD, "UPMC3", "Performance Monitor Counter", dcSprDrawPMC},
    {0x3AE, "UPMC4", "Performance Monitor Counter", dcSprDrawPMC},
    {0x3AB, "USIA", "Sample Instruction Address", 0},
    {0x399, "WPAR", "Write Pipe Address", dcSprDrawWPAR}
};

extern char* dcMainMenuEntries[];
extern char* dcMemDumpMenuEntries[];
extern char* dcAddrInputMenuEntries[];
/* CPU context dump (the "DUMP CPU CONTEXT" menu entry of dcMainMenuInput) */
static inline void DumpGPR(OSContext* ctx)
{
    int i;

    OSReport("- GPR -----------------------------------------------\n");
    i = 0;
    do {
        OSReport("R%02d=%08X(%11d) R%02d=%08X(%11d)\n", i, ctx->gpr[i], ctx->gpr[i], i + 0x10, ctx->gpr[i + 0x10], ctx->gpr[i + 0x10]);
        i++;
    } while (i < 0x10);
}
static inline void DumpFPR(OSContext* ctx)
{
    OSContext tmp;
    int i;
    OSContext* saved;
    s32 irq;

    if (!(ctx->state & 1)) {
        return;
    }
    irq = OSDisableInterrupts();
    saved = OSGetCurrentContext();
    OSClearContext(&tmp);
    OSSetCurrentContext(&tmp);
    OSReport("- FPR -----------------------------------------------\n");
    for (i = 0; i < 32; i++) {
        OSReport("FP%02d=%08X:%08X (%e)\n", i, *(u32*)&ctx->fpr[i], *((u32*)&ctx->fpr[i] + 1), ctx->fpr[i]);
    }
    OSReport("- PSF -----------------------------------------------\n");
    for (i = 0; i < 32; i++) {
        OSReport("PS%02d=%08X:%08X (%e, %e)\n", i, *(u32*)&ctx->fpr[i], *((u32*)&ctx->fpr[i] + 1), *(f32*)&ctx->fpr[i], *((f32*)&ctx->fpr[i] + 1));
    }
    OSClearContext(&tmp);
    OSSetCurrentContext(saved);
    OSRestoreInterrupts(irq);
}
static inline void DumpMisc(OSContext* ctx)
{
    int i;

    OSReport("- MISC ----------------------------------------------\n");
    OSReport("SRR0=%08X SRR1=%08X\n", ctx->srr0, ctx->srr1);
    OSReport("CR  =%08X LR  =%08X\n", ctx->cr, ctx->lr);
    OSReport("CTR =%08X XER =%08X\n", ctx->ctr, ctx->xer);
    OSReport("FPSCR=%08X\n", ctx->fpscr);
    i = 0;
    do {
        OSReport("GQR%d=%08X GQR%d=%08X\n", i, ((u32*)ctx)[i], i + 4, ((u32*)ctx)[0x1B4 / 4 + i]);
        i++;
    } while (i < 4);
}

/* Never called (mwcc drops it from .text): its codegen creates the dump strings here, ahead of the stack-trace
   texts, which is where the .data string pool has them (Melee's debugconsole_main.c gprmsg()/unused() do the same). */
static void DumpContext_unused(OSContext* ctx)
{
    DumpGPR(ctx);
    DumpFPR(ctx);
    DumpMisc(ctx);
}

void Exception_ReportStackTrace(OSContext* ctx, int max_depth)
{
    u32 i;
    StackFrame* frame;
    OSReport("- STACK ---------------------------------------------\n");
    OSReport(" Address:  Back Chain  LR Save\n");

    frame = (StackFrame*) ctx->gpr[1];
    for (i = 0;
         frame != NULL && (u32) frame != 0xFFFFFFFF && i < (u32) max_depth;
         i++)
    {
        if ((u32) frame < 0x80000000u) {
            break;
        }
        if ((s64) (u32) frame >= (s64) OSGetPhysicalMemSize() + 0x800000000) {
            break;
        }
        OSReport("%08X:   %08X   %08X\n", frame, frame->back_chain,
                 frame->saved_lr);
        frame = frame->back_chain;
    }
}

static void Exception_ReportFPSCR(OSContext* p)
{
    OSReport("FPSCR: %08X\n", p->fpscr);
    if (p->fpscr & 0x20000000) {
        OSReport(" INVALID_OPERATION (");
        if (p->fpscr & 0x01000000) {
            OSReport(" SNAN");
        }
        if (p->fpscr & 0x00800000) {
            OSReport(" ISI");
        }
        if (p->fpscr & 0x00400000) {
            OSReport(" IDI");
        }
        if (p->fpscr & 0x00200000) {
            OSReport(" ZDZ");
        }
        if (p->fpscr & 0x00100000) {
            OSReport(" IMZ");
        }
        if (p->fpscr & 0x00080000) {
            OSReport(" VC");
        }
        if (p->fpscr & 0x00000400) {
            OSReport(" SOFT");
        }
        if (p->fpscr & 0x00000200) {
            OSReport(" SQRT");
        }
        if (p->fpscr & 0x00000100) {
            OSReport(" CVI");
        }
        OSReport(" )");
    }
    if (p->fpscr & 0x10000000) {
        OSReport(" OVERFLOW");
    }
    if (p->fpscr & 0x08000000) {
        OSReport(" UNDERFLOW");
    }
    if (p->fpscr & 0x04000000) {
        OSReport(" ZERO_DIVIDE");
    }
    if (p->fpscr & 0x02000000) {
        OSReport(" INEXACT_RESULT");
    }
    OSReport("\n");
}

void Exception_ReportCodeline(s32 error, u32 dsisr, u32 dar, OSContext* ctx)
{
    u16 e;

    OSReport("- UNHANDLED EXCEPTION -------------------------------\n");
    OSReport("DSISR=%08X DAR=%08X\n", dsisr, dar);
    e = error;
    OSReport("ERROR %d: ", e);
    switch (e) {
    case 0:
        OSReport("(SYSTEM RESET)\n");
        break;
    case 1:
        OSReport("(MACHINE CHECK)\n");
        break;
    case 2:
        OSReport("(DSI)\n");
        OSReport("Instruction at %08X (read from SRR0) attempted\nto access invalid address %08X (read from DAR)\n", ctx->srr0, dar);
        if (dsisr & 0x02000000) {
            OSReport("Store operation.\n");
        } else {
            OSReport("Load operation.\n");
        }
        if (dsisr & 0x40000000) {
            OSReport("No appropriate page entry or DBAT exist.\n");
        }
        if (dsisr & 0x08000000) {
            OSReport("Memory access is not permitted by the page or DBAT.\n");
        }
        if (dsisr & 0x00400000) {
            OSReport("DABR match occurs.\n");
        }
        break;
    case 3:
        OSReport("(ISI)\n");
        OSReport("Attempted to fetch instruction from invalid address\n%08X (read from SRR0)\n", ctx->srr0);
        if (ctx->srr1 & 0x40000000) {
            OSReport("No appropriate page entry or IBAT exist.\n");
        }
        if (ctx->srr1 & 0x10000000) {
            OSReport("Illegal address.\n");
        }
        if (ctx->srr1 & 0x08000000) {
            OSReport("Memory access is not permitted by the page or IBAT.\n");
        }
        break;
    case 4:
        OSReport("(EXTERNAL INTERRUPT)\n");
        break;
    case 5:
        OSReport("(ALIGNMNET)\n");
        OSReport("Instruction at %08X (read from SRR0) attempted\nto access unaligned address %08X (read from DAR)\n", ctx->srr0, dar);
        break;
    case 6: {
        u32 srr1;
        char* kind;
        char* type;

        OSReport("(PROGRAM)\n");
        srr1 = ctx->srr1;
        type = (srr1 & 0x10000) ? "around" : "at";
        if (srr1 & 0x100000) {
            kind = "IEEE floating point enabled program exception";
        } else if (srr1 & 0x80000) {
            kind = "Illegal instruction";
        } else if (srr1 & 0x40000) {
            kind = "Privileged instruction";
        } else if (srr1 & 0x20000) {
            kind = "Trap program exception";
        } else {
            kind = "Unknown type of program exception";
        }
        OSReport("%s %s %08X (read from SRR0)\n", kind, type, ctx->srr0);
        if (ctx->srr1 & 0x100000) {
            if (PPCMfmsr()) {
                OSFillFPUContext(ctx);
            }
            Exception_ReportFPSCR(ctx);
        }
        break;
    }
    case 7:
        OSReport("(FLOATING POINT)\n");
        break;
    case 8:
        OSReport("(DECREMENTER)\n");
        break;
    case 9:
        OSReport("(SYSTEM CALL)\n");
        break;
    case 10:
        OSReport("(TRACE)\n");
        break;
    case 11:
        OSReport("(PERFORMANCE MONITOR)\n");
        break;
    case 12:
        OSReport("(BREAKPOINT)\n");
        break;
    case 13:
        OSReport("(SYSTEM INTERRPUT)\n");
        break;
    case 14:
        OSReport("(THERMAL INTERRPUT)\n");
        break;
    case 15:
        OSReport("(PROTECTION)\n");
        OSReport("attempted to access physical memory %08X.\n", dar);
        switch (dsisr) {
        case 1:
            OSReport("  in OS_PROTECT_CHAN0 range.\n");
            break;
        case 2:
            OSReport("  in OS_PROTECT_CHAN1 range.\n");
            break;
        case 4:
            OSReport("  in OS_PROTECT_CHAN2 range.\n");
            break;
        case 8:
            OSReport("  in OS_PROTECT_CHAN3 range.\n");
            break;
        case 16:
            OSReport("  out of memory (OS_PROTECT_ADDRERR_BIT).\n");
            break;
        }
        break;
    case 16:
        OSReport("(FPE)\n");
        Exception_ReportFPSCR(ctx);
        break;
    default:
        OSReport("(UNKNOWN)\n");
        break;
    }
}

static inline DebugFontGlyph* getFont(void) { return debugConsole.font; }
inline void conPrint(char* s)
{
    s32 x = debugConsole.x;
    s32 y = debugConsole.y;
    s32 i;
    s32 f7 = debugConsole.mode;
    s32 f6 = debugConsole.interlace;
    DebugFontGlyph* font = debugConsole.font;
    char c;

    for (i = 0; (c = s[i]) != 0; i++) {
        switch (c) {
        case '\r':
            continue;
        case '\n':
            x = debugConsole.x;
            y += 0xE;
        }
        if (f7) {
            DrawGlyphXFBField(&font[c & 0x7F], x, y, f6, debugConsole.xfb[debugConsole.cur_xfb], debugConsole.fb_width,
                        debugConsole.fb_height, debugConsole.stride, debugConsole.color);
        } else {
            DrawGlyphXFB(&font[c & 0x7F], x, y, debugConsole.xfb[debugConsole.cur_xfb], debugConsole.fb_width,
                        debugConsole.fb_height, debugConsole.stride, debugConsole.color);
        }
        x += 0xB;
    }
}

static inline void conPutc(s8 c)
{
    s32 f7 = debugConsole.mode;
    s32 f6 = debugConsole.interlace;
    if (f7) {
        DrawGlyphXFBField(&debugConsole.font[c & 0x7F], debugConsole.x, debugConsole.y, f6,
                    debugConsole.xfb[debugConsole.cur_xfb], debugConsole.fb_width, debugConsole.fb_height, debugConsole.stride,
                    debugConsole.color);
    } else {
        DrawGlyphXFB(&debugConsole.font[c & 0x7F], debugConsole.x, debugConsole.y,
                    debugConsole.xfb[debugConsole.cur_xfb], debugConsole.fb_width, debugConsole.fb_height, debugConsole.stride,
                    debugConsole.color);
    }
}

static inline void conRule(s32 width, s32* i)
{
    conPutc('+');
    debugConsole.x += 11;
    for (*i = 0; *i < width; (*i)++) {
        conPutc('-');
        debugConsole.x += 11;
    }
    conPutc('+');
    debugConsole.x += 11;
}
static void dcMenuDraw(void* data)
{
    DcMenu* dp = data;
    s32 width;
    s32 k;
    s32 i;
    s32 cur_row;
    s32 col_start;
    s32 j;

    width = strlen(dp->entries[0]);
    col_start = debugConsole.box_col;
    debugConsole.color = dcPaletteNormal;
    
    cur_row = debugConsole.box_row;
    debugConsole.x = col_start * 11 + 20;
    debugConsole.y = (debugConsole.fb_height - 40) - (cur_row + 1) * 14;
    conRule(width, &i);
    cur_row--;
    for (i = 0; dp->entries[i] != NULL; i++) {
        debugConsole.x = col_start * 11 + 20;
        debugConsole.y = (debugConsole.fb_height - 40) - (cur_row-- + 1) * 14;
        conPutc('|');
        if (i == dp->index) {
            debugConsole.color = dcPaletteInverse;
        } else {
            debugConsole.color = dcPaletteNormal;
        }
        debugConsole.x += 11;
        conPrint(dp->entries[i]);
        {
            s32 len = strlen(dp->entries[i]);
            debugConsole.x += len * 11;
        }
        debugConsole.color = dcPaletteNormal;
        conPutc('|');
    }
    debugConsole.color = dcPaletteNormal;
    debugConsole.x = col_start * 11 + 20;
    debugConsole.y = (debugConsole.fb_height - 40) - (cur_row + 1) * 14;
    conRule(width, &i);
    debugConsole.box_col += 4;
    debugConsole.box_row -= dp->index + 1;
}

static inline GlyphEntry* swapColor(GlyphEntry* n)
{
    GlyphEntry* o = debugConsole.color;
    debugConsole.color = n;
    return o;
}
static inline void conPrintPushStart(void)
{
    volatile char *s3, *s2, *s1, *s0;
    s32 x = debugConsole.x;
    s32 y = debugConsole.y;
    s32 f7 = debugConsole.mode;
    s32 f6 = debugConsole.interlace;
    DebugFontGlyph* font = debugConsole.font;

    s0 = String__Push_START_Button; s1 = String__Push_START_Button; s2 = String__Push_START_Button; s3 = String__Push_START_Button;
    for (; *s3 != 0; s0++, s1++, s2++, s3++) {
        switch (*s0) {
        case '\r':
            continue;
        case '\n':
            x = debugConsole.x;
            y += 0xE;
        }
        if (f7) {
            DrawGlyphXFBField(&font[*s1 & 0x7F], x, y, f6, debugConsole.xfb[debugConsole.cur_xfb], debugConsole.fb_width,
                        debugConsole.fb_height, debugConsole.stride, debugConsole.color);
        } else {
            DrawGlyphXFB(&font[*s2 & 0x7F], x, y, debugConsole.xfb[debugConsole.cur_xfb], debugConsole.fb_width,
                        debugConsole.fb_height, debugConsole.stride, debugConsole.color);
        }
        x += 0xB;
    }
}
static void dcStartDraw(void)
{
    GlyphEntry* saved = swapColor(dcPaletteInverse);
    s32 lines = debugConsole.lines;
    s32 x;
    x = (debugConsole.columns - 0x15) * 11 + 20;
    debugConsole.x = x;
    debugConsole.y = (debugConsole.fb_height - 0x28) - (lines + 1) * 14;
    if (dcDebugLevel >= 1) {
        conPrintPushStart();
    }
    debugConsole.color = saved;
}

static inline void removeNode(DebugConsoleNode* r)
{
    DebugConsoleNode* p;
    if (r != NULL && debugConsole.queue != NULL) {
        if (debugConsole.queue == r) {
            debugConsole.queue = debugConsole.queue->next;
            r->next = NULL;
            debugConsole.restart = 1;
        } else {
            for (p = debugConsole.queue; p != NULL; p = p->next) {
                if (p->next == r) {
                    p->next = r->next;
                    r->next = NULL;
                    debugConsole.restart = 1;
                    break;
                }
            }
        }
    }
}
static inline void replaceTop(DebugConsoleNode* r)
{
    if (dcDebugLevel < 1) {
        return;
    }
    if (debugConsole.queue != r) {
        if (debugConsole.queue == NULL) {
            debugConsole.queue = r;
            r->next = NULL;
        } else {
            removeNode(r);
            r->next = debugConsole.queue->next;
            debugConsole.queue->next = NULL;
            debugConsole.queue = r;
        }
        if (r->callback != NULL) {
            r->callback(r);
        }
        debugConsole.restart = 1;
    }
}
static s32 dcStartWaitInput(DcStartNode* node)
{
    DebugConsole* s = &debugConsole;

    if (s->trig & 0x1000) {
        replaceTop(&dcCursorNode);
        debugConsole.rowOfs = 0;
        node->count = 0;
        return 1;
    }
    if (node->count < 0x78) {
        node->count++;
    } else {
        node->count = 0;
        s->rowOfs = s->rowOfs + s->lines;
        if (!ReportConsole_ReadCharAt(0, s->rowOfs) && !ReportConsole_ReadCharAt(0, s->rowOfs + 1)) {
            s->rowOfs = 0;
            replaceTop(&dcCursorNode);
        }
        return 1;
    }
    return 0;
}

static inline void clearQueue(void)
{
    DebugConsoleNode* r = debugConsole.queue;
    while (r != NULL) {
        DebugConsoleNode* next = r->next;
        r->next = NULL;
        r = next;
    }
    debugConsole.queue = NULL;
}
static inline void setOnlyNode(DebugConsoleNode* r)
{
    if (r != NULL) {
        void (*cb)(DebugConsoleNode*) = r->callback;
        r->next = NULL;
        debugConsole.queue = r;
        if (cb != NULL) {
            cb(r);
        }
    }
}
static inline void resetToEndNode(void)
{
    clearQueue();
    setOnlyNode(&dcEndNode);
    debugConsole.restart = 1;
}
static s32 dcStartInput(DcStartNode* node)
{
    DebugConsole* s;
    if (node->count < 0x78) {
        node->count++;
    } else {
        node->count = 0;
        s = &debugConsole;
        s->rowOfs = s->rowOfs + s->lines;
        if (!ReportConsole_ReadCharAt(0, s->rowOfs) && !ReportConsole_ReadCharAt(0, s->rowOfs + 1)) {
            s->rowOfs = 0;
            resetToEndNode();
        }
        return 1;
    }
    return 0;
}

static inline void conPrintVolatile(volatile char* str)
{
    volatile char *s3, *s2, *s1, *s0;
    s32 x = debugConsole.x;
    s32 y = debugConsole.y;
    s32 f7 = debugConsole.mode;
    s32 f6 = debugConsole.interlace;
    DebugFontGlyph* font = debugConsole.font;

    s0 = str; s1 = str; s2 = str; s3 = str;
    for (; *s3 != 0; s0++, s1++, s2++, s3++) {
        switch (*s0) {
        case '\r':
            continue;
        case '\n':
            x = debugConsole.x;
            y += 0xE;
        }
        if (f7) {
            DrawGlyphXFBField(&font[*s1 & 0x7F], x, y, f6, debugConsole.xfb[debugConsole.cur_xfb], debugConsole.fb_width,
                        debugConsole.fb_height, debugConsole.stride, debugConsole.color);
        } else {
            DrawGlyphXFB(&font[*s2 & 0x7F], x, y, debugConsole.xfb[debugConsole.cur_xfb], debugConsole.fb_width,
                        debugConsole.fb_height, debugConsole.stride, debugConsole.color);
        }
        x += 0xB;
    }
}
static void dcCursorDraw(void* arg)
{
    u32 row;
    s32 col;
    u8 ch;
    GlyphEntry* saved;

    col = debugConsole.col + debugConsole.colOfs;
    row = debugConsole.row + debugConsole.rowOfs;
    for (; col >= 0; col--) {
        ch = ReportConsole_ReadCharAt(col, row);
        if (ch) {
            break;
        }
    }
    if (!ch) {
        if (col < 0) {
            col = 0;
        }
        ch = 0x20;
    }
    saved = swapColor(dcPaletteInverse);
    { s32 r = debugConsole.row;
    debugConsole.x = col * 11 + 20;
    debugConsole.y = (debugConsole.fb_height - 0x28) - (r + 1) * 14; }
    conPutc(ch);
    if (debugConsole.queue == arg) {
        s32 lines = debugConsole.lines;
        debugConsole.x = (debugConsole.columns - 0x27) * 11 + 20;
        debugConsole.y = (debugConsole.fb_height - 0x28) - (lines + 1) * 14;
        conPrintVolatile((volatile char*)String__PUSH_START_BUTTON_TO_SEE_INSTRUCTION);
    }
    debugConsole.color = saved;
}

char String__Push_START_Button[] = "<< Push START Button >>";
DcStartNode dcStartNodeWait = {{NULL, NULL, (void (*)(void*))dcStartDraw, (s32 (*)(void*))dcStartWaitInput}, 0};
DcStartNode dcStartNode = {{NULL, NULL, (void (*)(void*))dcStartDraw, (s32 (*)(void*))dcStartInput}, 0};
DebugConsoleNode dcEndNode = {NULL, NULL, (void (*)(void*))dcStartDraw, NULL};

static inline void pushNode(DebugConsoleNode* r)
{
    if (r != NULL) {
        removeNode(r);
        r->next = debugConsole.queue;
        debugConsole.queue = r;
        if (r->callback != NULL) {
            r->callback(r);
        }
        debugConsole.restart = 1;
    }
}
static inline s32 readHexAtCursor(void)
{
    s32 saved_x;
    s32 saved_y;
    s32 result;
    s32 i;
    u8 ch;

    result = 0;
    ReportConsole_GetPos(&saved_x, &saved_y);
    ReportConsole_SetPos(debugConsole.col + debugConsole.colOfs, debugConsole.row + debugConsole.rowOfs);
    for (i = 0; i < 8; i++) {
        ch = ReportConsole_ReadChar();
        if (ch == 0) {
            ch = ReportConsole_ReadChar();
            if (ch == 0) {
                break;
            }
        }
        if (ch >= '0' && ch <= '9') {
            result = (result << 4) + ch - '0';
        } else if (ch >= 'A' && ch <= 'F') {
            result = (result << 4) + ch - 'A' + 10;
        } else if (ch >= 'a' && ch <= 'f') {
            result = (result << 4) + ch - 'a' + 10;
        } else {
            break;
        }
    }
    result = (result & 0x0FFFFFF0) | (s32)0x80000000;
    ReportConsole_SetPos(saved_x, saved_y);
    return result;
}
static s32 dcCursorInput(void)
{
    u32 bit;
    s32 new_col;
    s32 new_scroll;

    bit = 1;
    while (bit <= debugConsole.trig) {
        switch (debugConsole.trig & bit) {
        case 0x8:
            if (debugConsole.row < debugConsole.lines - 1) {
                debugConsole.row = debugConsole.row + 1;
            } else {
                debugConsole.rowOfs += 1;
            }
            return 1;
        case 0x4:
            if (debugConsole.row > 0) {
                debugConsole.row -= 1;
            } else if (debugConsole.rowOfs > 0) {
                debugConsole.rowOfs -= 1;
            } else {
                break;
            }
            return 1;
        case 0x1:
            if (debugConsole.col > 0) {
                debugConsole.col -= 1;
            } else if (debugConsole.colOfs > 0) {
                debugConsole.colOfs -= 1;
            } else {
                break;
            }
            while (!ReportConsole_ReadCharAt(debugConsole.col + debugConsole.colOfs, debugConsole.row + debugConsole.rowOfs)) {
                if (debugConsole.col > 0) {
                    debugConsole.col -= 1;
                } else if (debugConsole.colOfs > 0) {
                    debugConsole.colOfs -= 1;
                } else {
                    break;
                }
            }
            return 1;
        case 0x2:
            new_col = debugConsole.col;
            new_scroll = debugConsole.colOfs;
            if ((u32)new_col < (u32)(debugConsole.columns - 1)) {
                new_col += 1;
            } else {
                new_scroll += 1;
            }
            if (ReportConsole_ReadCharAt(new_col + new_scroll, debugConsole.row + debugConsole.rowOfs)) {
                debugConsole.col = new_col;
                debugConsole.colOfs = new_scroll;
                return 1;
            }
            break;
        case 0x100:
            dcAddrInputNode.addr = readHexAtCursor();
            dcAddrInputNode.req = &dcMemDumpNode.node;
            pushNode(&dcAddrInputNode.node);
            return 1;
        case 0x400:
            dcAddrInputNode.req = &dcMemDumpNode.node;
            pushNode(&dcAddrInputNode.node);
            return 1;
        case 0x1000:
            pushNode(&dcMainMenu.node);
            return 1;
        default:
            break;
        }
        bit <<= 1;
    }
    return 0;
}

__declspec(section ".data") char String__PUSH_START_BUTTON_TO_SEE_INSTRUCTION[] = "<<PUSH START BUTTON TO SEE INSTRUCTION>>";
__declspec(section ".data") DebugConsoleNode dcCursorNode = {NULL, NULL, dcCursorDraw, (s32 (*)(void*))dcCursorInput};

static inline s32 menuInput(DcMenu* data)
{
    u32 bit;
    u32 flags = debugConsole.trig;
    bit = 1;

    while (bit <= flags) {
        switch (flags & bit) {
        case 0x8: {
            s32 counter = data->index;
            if (counter > 0) {
                data->index = counter - 1;
            } else {
                char** base = data->entries;
                s32 count = 0;
                while (base[count + 1] != 0) {
                    count++;
                }
                data->index = count;
            }
            return 1;
        }
        case 0x4: {
            if (data->entries[data->index + 1] != 0) {
                data->index++;
            } else {
                data->index = 0;
            }
            return 1;
        }
        case 0x100:
            return 2;
        case 0x200:
        case 0x1000:
            return -1;
        default:
            bit <<= 1;
            break;
        }
    }
    return 0;
}
static inline void popToNode(DebugConsoleNode* r)
{
    DebugConsoleNode* n;
    if (r == NULL) {
        return;
    }
    if (debugConsole.queue == NULL) {
        return;
    }
    {
        while (debugConsole.queue != NULL && debugConsole.queue != r) {
            n = debugConsole.queue->next;
            debugConsole.queue->next = NULL;
            debugConsole.queue = n;
        }
        if (debugConsole.queue == r) {
            n = r->next;
            r->next = NULL;
            debugConsole.queue = n;
        }
        debugConsole.restart = 1;
    }
}
static s32 dcMainMenuInput(void* arg)
{
    DcMenu* data = arg;
    switch (menuInput(data)) {
    case 1:
        return 1;
    case 2: {
        u32 cmd = data->index;
        switch (cmd) {
        case 0:
            debugConsole.trig = 8;
            return 0;
        case 1:
            debugConsole.trig = 4;
            return 0;
        case 2:
            debugConsole.trig = 1;
            return 0;
        case 3:
            debugConsole.trig = 2;
            return 0;
        case 4:
            debugConsole.trig = 0x100;
            goto remove_return_0;
        case 5:
            debugConsole.trig = 0x400;
        remove_return_0:
            popToNode(&data->node);
            return 0;
        case 6: {
            OSContext** ctx_ptr;
            s32 saved;

            if (*(ctx_ptr = &debugConsole.context) != NULL) {
                saved = ReportConsole_SetEnabled(1);
                DumpGPR(*ctx_ptr);
                DumpFPR(*ctx_ptr);
                DumpMisc(*ctx_ptr);
                ReportConsole_SetEnabled(saved);
            }
            popToNode(&data->node);
            return 1;
        }
        case 7:
            replaceTop(&dcSprNode.node);
            return 1;
        case 8:
            clearQueue();
            debugConsole.restart = 1;
            return 1;
        default:
            break;
        }
        break;
    }
    case -1:
        popToNode(&data->node);
        return 1;
    }
    return 0;
}

static void dcMemDumpOpen(void)
{
    u32 old = dcAddrInputNode.addr;
    u32 memsize;

    memsize = OSGetPhysicalMemSize();
    old &= 0x0FFFFFFF;
    dcMemDumpNode.addr = (old + memsize) % memsize + 0x80000000;
}

char* dcMainMenuEntries[10] = {"MOVE CURSOR UP        (UP)", "MOVE CURSOR DOWN    (DOWN)", "MOVE CURSOR LEFT    (LEFT)", "MOVE CURSOR RIGHT  (RIGHT)", "MEM DUMP AT CURSOR     (A)", "MEM DUMP               (X)", "DUMP CPU CONTEXT          ", "SPR                       ", "QUIT                      ", NULL};
DcMenu dcMainMenu = {{NULL, NULL, dcMenuDraw, dcMainMenuInput}, dcMainMenuEntries, 0};
char* dcMemDumpTitle = "+- MEMORY DUMP ------------------------------+";
char* dcMemDumpRowFormat = "|%08X=%08X:%08X:%08X:%08X|";
char* dcMemDumpBottom = "+--------------------------------------------+";

static void dcMemDumpDraw(void)
{
    s32 w;
    u32* addr;
    s32 i;
    char buf[64];
    GlyphEntry* saved;
    addr = (u32*)dcMemDumpNode.addr;
    w = (debugConsole.columns - 0x2E) / 2;
    saved = swapColor(dcPaletteNormal);
    debugConsole.x = w * 11 + 20;

    debugConsole.y = debugConsole.fb_height - 0x7C;
    conPrint(dcMemDumpTitle);
    for (i = 0; i < 4; i++) {
        debugConsole.x = w * 11 + 20;
        { s32 row = 4 - i; debugConsole.y = (debugConsole.fb_height - 0x28) - (row + 1) * 14; }
        sprintf(buf, dcMemDumpRowFormat, addr, addr[0], addr[1], addr[2], addr[3]);
        conPrint(buf);
        {
            u32 memsize = OSGetPhysicalMemSize();
            addr = (u32*)(((((u32)addr & 0x0FFFFFFF) + memsize + 0x10) % memsize) + 0x80000000);
        }
    }
    debugConsole.x = w * 11 + 20;
    debugConsole.y = debugConsole.fb_height - 0x36;
    conPrint(dcMemDumpBottom);
    debugConsole.color = saved;
}

static inline void stepAddr(s32 d)
{
    DcMemDumpNode* m = &dcMemDumpNode;
    u32 a = m->addr;
    u32 size = OSGetPhysicalMemSize();
    m->addr = ((a & 0x0FFFFFFF) + size + d) % size + 0x80000000;
}
static s32 dcMemDumpInput(DebugConsoleNode* node)
{
    u32 bit;
    u32 btn = debugConsole.trig;
    u8* p;
    s32 i;
    s32 j;
    s32 k;

    for (bit = 1; bit <= btn; bit <<= 1) {
        switch (btn & bit) {
        case 0x8:
            stepAddr(-0x10);
            return 1;
        case 0x4:
            stepAddr(0x10);
            return 1;
        case 0x1:
            stepAddr(-0x40);
            return 1;
        case 0x2:
            stepAddr(0x40);
            return 1;
        case 0x400:
            ReportConsole_SetEnabled(1);
            p = (u8*)dcMemDumpNode.addr;
            if (ReportConsole_ReadCharAt(0, 0)) {
                OSReport("\n");
            }
            for (i = 0; i < 4; i++) {
                OSReport("[%08X", p);
                for (j = 0; j < 4; j++) {
                    OSReport(":");
                    for (k = 0; k < 4; k++) {
                        OSReport("%02X", *p++);
                    }
                }
                OSReport("]\n");
            }
            ReportConsole_SetEnabled(0);
            popToNode(node);
            debugConsole.col = 0;
            debugConsole.row = 0;
            debugConsole.colOfs = 0;
            debugConsole.rowOfs = 0;
            return 1;
        case 0x100:
            dcAddrInputNode.req = &dcMemDumpNode.node;
            dcAddrInputNode.addr = dcMemDumpNode.addr;
            pushNode(&dcAddrInputNode.node);
            return 1;
        case 0x200:
            popToNode(node);
            return 1;
        case 0x1000:
            pushNode(&dcMemDumpMenu.node);
            return 1;
        }
    }
    return 0;
}

__declspec(section ".data") DcMemDumpNode dcMemDumpNode = {
    {NULL, (void (*)(DebugConsoleNode*))dcMemDumpOpen, (void (*)(void*))dcMemDumpDraw, (s32 (*)(void*))dcMemDumpInput}, 0,
};
static s32 dcMemDumpMenuInput(void* arg)
{
    DcMenu* data = arg;

    switch (menuInput(data)) {
    case 1:
        return 1;
    case 2:
        switch ((u32)data->index) {
        case 0:
            debugConsole.trig = 8;
            break;
        case 1:
            debugConsole.trig = 4;
            break;
        case 2:
            debugConsole.trig = 1;
            break;
        case 3:
            debugConsole.trig = 2;
            break;
        case 4:
            debugConsole.trig = 0x100;
            break;
        case 5:
            debugConsole.trig = 0x400;
            break;
        case 6:
            debugConsole.trig = 0x200;
            break;
        }
        popToNode(&data->node);
        return 0;
    case -1:
        popToNode(&data->node);
        return 1;
    default:
        return 0;
    }
}

static void dcAddrInputOpen(void)
{
    dcAddrInputNode.addr = (dcAddrInputNode.addr & 0x0FFFFFF0) | 0x80000000;
}

static void dcAddrInputDraw(void)
{
    s32 h;
    GlyphEntry* saved;
    char buf[0x28];

    h = (debugConsole.columns - 30) / 2;
    sprintf(buf, dcAddrInputFormat, dcAddrInputNode.addr & 0x0FFFFFFF);
    saved = swapColor(dcPaletteNormal);
    debugConsole.x = h * 11 + 20;
    debugConsole.y = debugConsole.fb_height - 0x52;
    conPrint(dcAddrInputRule);
    debugConsole.x = h * 11 + 20;
    debugConsole.y = debugConsole.fb_height - 0x44;
    conPrint(buf);
    debugConsole.x = h * 11 + 20;
    debugConsole.y = debugConsole.fb_height - 0x36;
    conPrint(dcAddrInputRule);
    { s32 i = dcAddrInputNode.digit;
    debugConsole.color = dcPaletteInverse;
    debugConsole.y = debugConsole.fb_height - 0x44;
    debugConsole.x = (h + 0x13 + i) * 11 + 20;
    conPutc((buf + 0x13)[i]); }
    debugConsole.color = saved;
}

static s32 dcAddrInputInput(DebugConsoleNode* node)
{
    u32 bit = 1;
    u32 addr = dcAddrInputNode.addr;
    s32 shift = 0x18 - dcAddrInputNode.digit * 4;
    u32 mask = 0xF << shift;

    for (; bit <= debugConsole.trig; bit <<= 1) {
        switch (debugConsole.trig & bit) {
        case 0x8:
            dcAddrInputNode.addr = (addr & ~mask) | ((((addr >> shift) - 1) & 0xF) << shift);
            return 1;
        case 0x4:
            dcAddrInputNode.addr = (addr & ~mask) | ((((addr >> shift) + 1) & 0xF) << shift);
            return 1;
        case 0x1:
            if (dcAddrInputNode.digit > 0) {
                dcAddrInputNode.digit--;
            }
            return 1;
        case 0x2:
            if (dcAddrInputNode.digit < 5) {
                dcAddrInputNode.digit++;
            }
            return 1;
        case 0x100:
            if ((dcAddrInputNode.addr & 0x0FFFFFFF) < OSGetPhysicalMemSize()) {
                replaceTop(dcAddrInputNode.req);
                return 1;
            }
            break;
        case 0x400:
            dcAddrInputNode.addr = addr & ~mask;
            return 1;
        case 0x200:
            popToNode(node);
            return 1;
        case 0x1000:
            pushNode(&dcAddrInputMenu.node);
            return 1;
        }
    }
    return 0;
}

char* dcMemDumpMenuEntries[8] = {"ADDRESS - 10h      (UP)", "ADDRESS + 10h    (DOWN)", "ADDRESS - 40h    (LEFT)", "ADDRESS + 40h   (RIGHT)", "NEW ADDRESS         (A)", "DUMP TO CONSOLE     (X)", "CLOSE               (B)", NULL};
DcMenu dcMemDumpMenu = {{NULL, NULL, dcMenuDraw, dcMemDumpMenuInput}, dcMemDumpMenuEntries, 0};
char* dcAddrInputRule = "+--------------------------+";
char* dcAddrInputFormat = "| INPUT ADDRESS : 8%07X |";
DcAddrInputNode dcAddrInputNode = {{NULL, (void (*)(DebugConsoleNode*))dcAddrInputOpen, (void (*)(void*))dcAddrInputDraw, (s32 (*)(void*))dcAddrInputInput}, 0, 0, NULL};

static s32 dcAddrInputMenuInput(void* arg)
{
    DcMenu* data = arg;

    switch (menuInput(data)) {
    case 1:
        return 1;
    case 2:
        switch ((u32)data->index) {
        case 0:
            debugConsole.trig = 8;
            break;
        case 1:
            debugConsole.trig = 4;
            break;
        case 2:
            debugConsole.trig = 1;
            break;
        case 3:
            debugConsole.trig = 2;
            break;
        case 4:
            debugConsole.trig = 0x100;
            break;
        case 5:
            debugConsole.trig = 0x400;
            break;
        case 6:
            debugConsole.trig = 0x200;
            break;
        }
        popToNode(&data->node);
        return 0;
    case -1:
        popToNode(&data->node);
        return 1;
    default:
        return 0;
    }
}

char* dcAddrInputMenuEntries[8] = {"DECREMENT NUM AT CURSOR   (UP)", "INCREMENT NUM AT CURSOR (DOWN)", "MOVE CURSOR TO LEFT     (LEFT)", "MOVE CURSOR TO RIGHT   (RIGHT)", "MEMORY DUMP                (A)", "CLEAR NUM AT CURSOR        (X)", "CLOSE                      (B)", NULL};
DcMenu dcAddrInputMenu = {{NULL, NULL, dcMenuDraw, dcAddrInputMenuInput}, dcAddrInputMenuEntries, 0};
char* dcBatTitleData = "+- DBAT ------------------------+";
char* dcBatTitleInst = "+- IBAT ------------------------+";
char* dcBatRowFormat = "| %d BL xxxxxxxxxxx  %c%c %c%c%c%c %s |";
char* dcBatAddrFormat = "|   BEPI %08X BRPN %08X |";
char* dcBatBottom = "+-------------------------------+";

void dcSprDrawBAT(s32 keycode)
{
    char buf[64];
    s32 row;
    s32 i;
    s32 bat_u;
    s32 bat_l;
    char* perm;
    char* ptr;
    s32 j;
    s32 ch;
    GlyphEntry* saved;

    saved = debugConsole.color;
    row = debugConsole.lines - 1;
    debugConsole.color = dcPaletteNormal;
    debugConsole.x = 0x106;
    i = row--;
    debugConsole.y = (debugConsole.fb_height - 0x28) - (i + 1) * 14;
    switch (keycode) {
    case 0x218:
    case 0x219:
    case 0x21A:
    case 0x21B:
    case 0x21C:
    case 0x21D:
    case 0x21E:
    case 0x21F:
        conPrint(dcBatTitleData);
        break;
    default:
        conPrint(dcBatTitleInst);
        break;
    }
    i = 0;
    do {
        bat_u = baselib_mfspr(0x219 + i * 2);
        bat_l = baselib_mfspr(0x218 + i * 2);
        switch (bat_u & 3) {
        case 0:
            perm = "N/A";
            break;
        case 2:
            perm = "R/W";
            break;
        default:
        case 1:
            perm = "R/O";
            break;
        }
        sprintf(buf, dcBatRowFormat, i,
                (bat_l & 2) ? 'S' : 's', (bat_l & 1) ? 'U' : 'u', (bat_l & 0x40) ? 'W' : 'w',
                (bat_l & 0x20) ? 'I' : 'i', (bat_l & 0x10) ? 'M' : 'm', (bat_l & 8) ? 'G' : 'G', perm);
        for (j = 0; j < 11; j++) {
            if (bat_l & (1 << (0x1F - (j + 0x13)))) {
                ch = '1';
            } else {
                ch = '0';
            }
            buf[j + 7] = (char)ch;
        }
        debugConsole.x = 0x106;
        debugConsole.y = (debugConsole.fb_height - 0x28) - (row-- + 1) * 14;
        conPrint(buf);
        sprintf(buf, dcBatAddrFormat, bat_l & 0xFFFE0000, bat_u & 0xFFFE0000);
        debugConsole.x = 0x106;
        debugConsole.y = (debugConsole.fb_height - 0x28) - (row-- + 1) * 14;
        conPrint(buf);
        i++;
    } while (i < 4);
    debugConsole.x = 0x106;
    debugConsole.y = (debugConsole.fb_height - 0x28) - (row-- + 1) * 14;
    conPrint(dcBatBottom);
    debugConsole.color = saved;
}

char* dcSprTitle = "+- SPR --------------+";
char* dcSprHeader = "| NO   NAME    VAL   |";
char* dcSprRowFormat = "|%4d %s%s %08X|";
char* dcSprGekkoOnly = "+---- gekko only ----+";
char* dcSprBlankRow = "|                    |";
char* dcSprBottom = "+--------------------+";

void dcSprDrawDSISR(s32 spr) {
}

void dcSprDrawSRR(s32 spr) {
}

void dcSprDrawXER(s32 spr) {
}

void dcSprDrawDMA(s32 spr) {
}

void dcSprDrawGQR(s32 spr) {
}

void dcSprDrawHID(s32 spr) {
}

void dcSprDrawIABR(s32 spr) {
}

void dcSprDrawICTC(s32 spr) {
}

void dcSprDrawL2CR(s32 spr) {
}

void dcSprDrawMMCR(s32 spr) {
}

void dcSprDrawPMC(s32 spr) {
}

void dcSprDrawTHRM(s32 spr) {
}

void dcSprDrawWPAR(s32 spr) {
}

static void dcSprOpen(void) {
}

static void dcSprDraw(void)
{
    GlyphEntry* saved;
    u32 offset;
    
    SPREntry* spr_entry;
    char* padding;
    s32 row;
    u32 i;
    u32 spr_off;
    s32 name_len;
    
    char buf[32];

    saved = debugConsole.color;
    row = debugConsole.lines - 1;
    debugConsole.color = dcPaletteNormal;
    debugConsole.x = 20;
    debugConsole.y = (debugConsole.fb_height - 0x28) - (row-- + 1) * 14;
    conPrint(dcSprTitle);
    debugConsole.x = 20;
    debugConsole.y = (debugConsole.fb_height - 0x28) - (row-- + 1) * 14;
    conPrint(dcSprHeader);
    { 
        i = 0;
        offset = 0;
        while (row > 0) {
            spr_off = dcSprNode.top;
            if (spr_off + i >= 0x45) {
                break;
            }
            spr_entry = (SPREntry*)((u8*)&dcSprTable[spr_off] + offset);
            if (i == dcSprNode.sel) {
                if (spr_entry->callback != 0) {
                    spr_entry->callback(spr_entry->spr);
                }
                debugConsole.color = dcPaletteInverse;
            } else {
                debugConsole.color = dcPaletteNormal;
            }
            debugConsole.x = 20;
            debugConsole.y = (debugConsole.fb_height - 0x28) - (row-- + 1) * 14;
            if (spr_entry->spr == 0) {
                conPrint(dcSprGekkoOnly);
            } else {
                name_len = strlen(spr_entry->name);
                switch (name_len) {
                case 1:
                    padding = "     ";
                    break;
                case 2:
                    padding = "    ";
                    break;
                case 3:
                    padding = "   ";
                    break;
                case 4:
                    padding = "  ";
                    break;
                case 5:
                    padding = " ";
                    break;
                default:
                    padding = "";
                    break;
                }
                sprintf(buf, dcSprRowFormat, spr_entry->spr, spr_entry->name,
                           padding, baselib_mfspr(spr_entry->spr));
                conPrint(buf);
            }
            offset += sizeof(*spr_entry);
            i++;
        }
    }
    debugConsole.color = dcPaletteNormal;
    while (row > 0) {
        debugConsole.x = 20;
        debugConsole.y = (debugConsole.fb_height - 0x28) - (row-- + 1) * 14;
        conPrint(dcSprBlankRow);
    }
    debugConsole.x = 20;
    debugConsole.y = (debugConsole.fb_height - 0x28) - (row + 1) * 14;
    conPrint(dcSprBottom);
    debugConsole.color = saved;
}

static s32 dcSprInput(void* data)
{
    u32 bit = 1;
    u32 spr_off = dcSprNode.top;
    u32 sel = dcSprNode.sel;

    while (bit <= debugConsole.trig) {
        switch (debugConsole.trig & bit) {
        case 0x8:
            if (sel != 0) {
                sel--;
            } else if (spr_off != 0) {
                spr_off--;
            } else {
                sel = debugConsole.lines - 4;
                spr_off = 0x44 - sel;
            }
            dcSprNode.top = spr_off;
            dcSprNode.sel = sel;
            return 1;
        case 0x4:
            if (sel < (u32)(debugConsole.lines - 4)) {
                sel++;
            } else if (spr_off + sel < 0x43) {
                spr_off++;
            } else {
                sel = 0;
                spr_off = 0;
            }
            dcSprNode.top = spr_off;
            dcSprNode.sel = sel;
            return 1;
        case 0x1:
        case 0x2:
        case 0x100:
        case 0x800:
        case 0x400:
        case 0x1000:
            return 1;
        case 0x200:
            popToNode((DebugConsoleNode*)data);
            return 1;
        default:
            bit <<= 1;
            break;
        }
    }
    return 0;
}

static void dcDrawNodes(DebugConsoleNode* n)
{
    if (n == NULL) {
        return;
    }
    if (n->next != NULL) {
        dcDrawNodes(n->next);
    }
    if (n->draw != NULL) {
        n->draw(n);
    }
}

DcSprNode dcSprNode = {{NULL, (void (*)(DebugConsoleNode*))dcSprOpen, (void (*)(void*))dcSprDraw, dcSprInput}, 0, 0, 0};

static inline void drawBackground(void)
{
    DebugConsole* sp = &debugConsole;

    {
        u8* src;
        u32 size;
        u8* dst;
        s32 pos;

        if ((u32) (src = (u8*) sp->vi_xfb) != 0) {
            dst = (u8*) sp->xfb[sp->cur_xfb];
            size = sp->fb_size;

            for (pos = 0; pos < size; pos += 2) {
                dst[pos] = (u8) (((src[pos] - 0x10) & 0xFFFFFF) + 0x10);
                dst[pos + 1] = src[pos + 1];
            }
        } else {
            GlyphEntry** x50_ptr;
            s32 cur_x;
            s32 y_off;
            GlyphEntry* saved_color;
            s32* x40_ptr;
            s32* x8_ptr;
            s32* x4_ptr;
            s32 row;
            s32 col;

            x50_ptr = &sp->color;
            saved_color = *x50_ptr;
            *x50_ptr = dcPaletteBlank;
            x4_ptr = &sp->x;
            x40_ptr = &sp->fb_height;
            x8_ptr = &sp->y;
            row = 0;

            while (row <= sp->lines) {
                y_off = (row + 1) * 14;
                col = 0;
                cur_x = 0x14;

                while (col < sp->columns) {
                    *x4_ptr = 0x14 + col * 11;
                    *x8_ptr = (*x40_ptr - 0x28) - (row + 1) * 14;
                    {
                        s32 interlace = sp->interlace;
                        if (sp->mode != 0) {
                            DrawGlyphXFBField(&sp->font[0x700 / 0x38],
                                        *x4_ptr, *x8_ptr, interlace,
                                        debugConsole.xfb[sp->cur_xfb], sp->fb_width,
                                        *x40_ptr, sp->stride, *x50_ptr);
                        } else {
                            DrawGlyphXFB(&sp->font[0x700 / 0x38],
                                        *x4_ptr, *x8_ptr, debugConsole.xfb[sp->cur_xfb],
                                        sp->fb_width, *x40_ptr, sp->stride, *x50_ptr);
                        }
                    }
                    cur_x += 11;
                    col++;
                }
                row++;
            }
            *x50_ptr = saved_color;
        }
    }
}
static inline void drawReportText(s32 col, s32 row, u32 num_cols, u32 num_rows, s32 x, s32 y,
                                void* xfb_buf, s32 xfb_w, s32 xfb_h, s32 xfb_stride,
                                s32 font_data, GlyphEntry* color_data)
{
    u32 r;
    u32 c;
    s32 mode;
    s32 interlace;
    u8 ch;
    u32 yy = y;

    mode = debugConsole.mode;
    interlace = debugConsole.interlace;
    r = 0;

    while (r < num_rows) {
        ReportConsole_SetPos((s32)(u32)col, row + r);
        c = 0;
        y = yy;
        yy = y - 14;
        for (; c < num_cols; c++) {
            ch = ReportConsole_ReadChar();
            if (ch == 0) {
                break;
            }
            if (mode != 0) {
                DrawGlyphXFBField(&HSD_DebugFontAtlas[ch & 0x7F],
                            x + c * 11, yy, interlace, xfb_buf, xfb_w, xfb_h,
                            xfb_stride, color_data);
            } else {
                DrawGlyphXFB(&HSD_DebugFontAtlas[ch & 0x7F],
                            x + c * 11, yy, xfb_buf, xfb_w, xfb_h, xfb_stride,
                            color_data);
            }
        }
        r++;
    }
}
static inline s32 __aw1(s32 v) { return v; }
static void dcRedraw(void)
{
    drawBackground();
    drawReportText(__aw1(debugConsole.colOfs), debugConsole.rowOfs,debugConsole.columns, (
                 debugConsole.lines), 20, debugConsole.fb_height - 40,
                 debugConsole.xfb[debugConsole.cur_xfb], (debugConsole.fb_width),
                 debugConsole.fb_height, (debugConsole.stride),
                 (s32) HSD_DebugFontAtlas, NULL);
    debugConsole.box_col = 0;
    debugConsole.box_row = debugConsole.lines - 1;
    dcDrawNodes(debugConsole.queue);
    DCFlushRange(debugConsole.xfb[debugConsole.cur_xfb], debugConsole.fb_size);
}

static void dcReadPad(void)
{
    u32 mask = 0;
    s32 i;
    u32 trig;
    PADStatus* n;

    if (OSGetResetSwitchState()) {
        debugConsole.reset = 1;
    } else if (debugConsole.reset != 0) {
        OSResetSystem(1, 0, 0);
        while (1) {
        }
    }
    memcpy(debugConsole.prev, debugConsole.now, sizeof(debugConsole.now));
    PADRead(debugConsole.now);
    PADClamp(debugConsole.now);
    for (i = 0; i < 4; i++) {
        if (debugConsole.now[i].err == -1) {
            mask |= 0x80000000 >> i;
        }
    }
    if (mask != 0) {
        PADReset(mask);
    }
    for (i = 0; i < 4; i++) {
        if (debugConsole.prev[i].err == 0 && debugConsole.now[i].err == 0) {
            break;
        }
    }
    if (i == 4) {
        debugConsole.held = debugConsole.trig = 0;
        return;
    }
    debugConsole.chan = i;
    n = (PADStatus*)((u8*)&debugConsole + 0x54);
    if (mask && mask) { /* empty test keeps mask live (colour fixed point; plain "if (mask)" is 34 B off) */
    }
    {
        u16 b = n[i].button;
        trig = (u16)(b & (debugConsole.prev[i].button ^ b));
        debugConsole.held = b;
    }
    if (trig != 0) {
        debugConsole.rep = 0;
    } else if (n[i].button != 0) {
        if (++debugConsole.rep > 30) {
            trig = n[i].button;
        }
    }
    debugConsole.trig = trig;
}

static inline void DCCall(DebugConsoleNode* node)
{
    if (node->callback != NULL) {
        node->callback(node);
    }
}
static inline void DCInstall(DebugConsoleNode* node)
{
    DebugConsoleNode* old = debugConsole.queue;

    while (old != NULL) {
        DebugConsoleNode* next = old->next;
        old->next = NULL;
        old = next;
    }

    debugConsole.queue = NULL;
    if (node != NULL) {
        node->next = NULL;
        DCCall(debugConsole.queue = node);
    }
    debugConsole.restart = 1;
}
static inline s32 DCRun(void)
{
    DebugConsoleNode* node;
    s32 r;

    do {
        debugConsole.restart = 0;
        for (node = debugConsole.queue; node != NULL && !debugConsole.restart; node = node->next) {
            if (node->input != NULL) {
                r = node->input(node);
                if (r != 0) {
                    return r;
                }
            }
        }
    } while (debugConsole.restart);
    return 0;
}
static inline u32 __ir7(u32 v) { return v; }

void* dcDebugThread(void* unused)
{
    u32 prev;
    u32 v;
    u32 seed;

#define DC_WAIT_FOR(target)                                                  \
    do {                                                                     \
        seed = VIGetRetraceCount();                                                \
        do {                                                                 \
            v = VIGetRetraceCount();                                               \
        } while (v == seed);                                                 \
        prev = v;                                                            \
        do {                                                                 \
            dcReadPad();                                     \
            do {                                                             \
                v = VIGetRetraceCount();                                           \
            } while (v == prev);                                             \
            prev = v;                                                        \
        } while (debugConsole.held != (target));                          \
    } while (0)

    PADSetSamplingRate(0);

    if (dcDebugLevel == 0) {
        DC_WAIT_FOR(0);
        DC_WAIT_FOR(0x70);
        DC_WAIT_FOR(0);
        DC_WAIT_FOR(0x808);
        DC_WAIT_FOR(0);
        DC_WAIT_FOR(0x104);
        DC_WAIT_FOR(0);
        DC_WAIT_FOR(0x201);
        DC_WAIT_FOR(0);
        DC_WAIT_FOR(0x402);
    } else if (dcStartDelay != 0) {
        u32 target = __ir7(VIGetRetraceCount() + dcStartDelay);
        do {
            v = VIGetRetraceCount();
        } while (target > v);
    }

#undef DC_WAIT_FOR

    VIConfigure(debugConsole.rmode);
    VISetPreRetraceCallback(NULL);
    VISetPostRetraceCallback(NULL);
    VISetBlack(0);

    if (dcDebugLevel == 0) {
        DCInstall(&dcStartNode.node);
    } else {
        DCInstall(&dcStartNodeWait.node);
    }

    dcRedraw();

    VISetNextFrameBuffer(debugConsole.xfb[debugConsole.cur_xfb]);

    VIFlush();

    prev = VIGetRetraceCount();
    do {
        v = VIGetRetraceCount();
    } while (v == prev);
    prev = v;

    while (debugConsole.queue != NULL) {
        dcReadPad();

        if (DCRun() != 0) {
            debugConsole.cur_xfb =
                (debugConsole.cur_xfb + 1) % debugConsole.num_xfb;
            dcRedraw();
            VISetNextFrameBuffer(
                debugConsole.xfb[debugConsole.cur_xfb]);
            VIFlush();
        }

        do {
            v = VIGetRetraceCount();
        } while (v == prev);
        prev = v;
    }

    OSPanic("debugconsole_main.c", 0x946, "debug thread finished.");
    return NULL;
}

void dcDecrementerHandler(void* self, void* ctx)
{
    OSLoadContext(ctx);
}

#include "types.h"
#include "dolphin/gxcolor.h"
#include "msl/string.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/os.h"
#include "sysdolphin/baselib/video.h"
#include "sysdolphin/baselib/debugconsole_main.h"
#include "sysdolphin/baselib/hsd_393C.h"

static u8 var_dcThreadStack[0x1000];

void dcStart(void *value)
{
  s32 last;
  s32 i;
  s32 n;
  void *buf;
  BOOL ok;
  ReportConsole_SetEnabled(0);
  memset(&debugConsole, 0, sizeof(DebugConsole));
  HSD_VIWaitXFBFlushNoYield();
  last = HSD_VIGetXFBLastDrawDone();
  if (last != (-1))
  {
    debugConsole.vi_xfb = HSD_VIData.xfb[last].buffer;
  }
  n = HSD_VIData.nb_xfb;
  for (i = 0; i < n; i++)
  {
    if (i == last)
    {
      continue;
    }
    buf = HSD_VIData.xfb[i].buffer;
    debugConsole.xfb[0] = buf;
    if (buf != ((void *) 0))
    {
      break;
    }
  }

  for (i++; i < n; i++)
  {
    if (i == last)
    {
      continue;
    }
    buf = HSD_VIData.xfb[i].buffer;
    debugConsole.xfb[1] = buf;
    if (buf != ((void *) 0))
    {
      break;
    }
  }

  if (debugConsole.xfb[0] == ((void *) 0))
  {
    void **alt = &debugConsole.vi_xfb;
    if (alt != ((void *) 0))
    {
      debugConsole.xfb[0] = *alt;
      *alt = (void *) 0;
    }
  }
  if (debugConsole.xfb[0] == ((void *) 0))
  {
    ok = 0;
  }
  else
  {
    u32 w;
    u32 h;
    HSD_VIInfo *rm = &HSD_VIData;
    debugConsole.num_xfb = (debugConsole.xfb[1] != ((void *) 0)) + 1;
    debugConsole.cur_xfb = 0;
    debugConsole.rmode = &rm->current.vi.rmode;
    w = debugConsole.rmode->fbWidth;
    debugConsole.fb_width = w;
    h = debugConsole.rmode->xfbHeight;
    debugConsole.stride = (((u16) (w + 15)) >> 4) * 32;
    debugConsole.fb_height = h;
    debugConsole.x = 0;
    debugConsole.y = h;
    debugConsole.fb_size = debugConsole.stride * h;
    debugConsole.colOfs = 0;
    debugConsole.rowOfs = 0;
    debugConsole.columns = (w - 40) / 11;
    debugConsole.lines = (h - 80) / 14;
    debugConsole.font = HSD_DebugFontAtlas;
    debugConsole.color = 0;
    debugConsole.reset = 0;
    ok = 1;
  }
  if (!ok)
  {
    GXColor fg = {0xFF, 0xFF, 0xFF, 0xFF};
    GXColor bg = {0x00, 0x00, 0x00, 0xFF};
    OSFatal(fg, bg, "Debug console invoked before\ninitializing sysdolphin baselib.");
  }
  debugConsole.context = value;
  __OSSetExceptionHandler((__OSException)8, (__OSExceptionHandler)dcDecrementerHandler);
  {
    OSThread thread;
    OSCreateThread(&thread, dcDebugThread, (void *) 0, (var_dcThreadStack + 0x1000) - 4, 0x1000, 0, 1);
    OSResumeThread(&thread);
  }
}

#include "types.h"

void Exception_StoreDebugLevel(s32 level)
{
    dcDebugLevel = level;
}

#include "types.h"

void dcSetStartDelay(u32 size)
{
    dcStartDelay = (size + 0xF) >> 4;
}
