#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/video.h"
#include "dolphin/vi.h"
#include "dolphin/os.h"
#include "dolphin/os/OSContext.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/ai.h"
#include "dolphin/gx.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "dolphin/exi.h"
#include "dolphin/base/PPCArch.h"
#include "dolphin/os/OSBootInfo.h"
#include "dolphin/os/OSError.h"

static void ScreenReport(void* xfb, u16 xfbW, u16 xfbH, GXColor yuv, s32 x, s32 y, s32 leading, const char* string)
{
    u8* ptr;
    s32 width;
    u32 i;
    u32 j;
    u32 image[72];
    u32 k;
    u32 l;
    u8 Y;
    u32 pixel;
    s32 col;

loop_1:
    if (xfbH - 24 >= y) {
        ptr = (u8*)xfb + ((x + (y * xfbW)) * 2);
        col = x;

        while ((s8)*string != 0) {
            if ((s8)*string == '\n') {
                string++;
                y += leading;
                goto loop_1;
            }

            if (xfbW - 48 < col) {
                y += leading;
                goto loop_1;
            }

            for (i = 0; i < 24; i++) {
                j = (i & 7) + ((i >> 3) * 24);
                image[j + 0] = 0;
                image[j + 8] = 0;
                image[j + 16] = 0;
            }

            string = OSGetFontTexel((char*)string, image, 0, 6, &width);

            for (i = 0; i < 24; i++) {
                j = (i & 7) + ((i >> 3) * 24);

                for (k = 0; k < 24; k++) {
                    l = j + (k & 0xFFFFFFF8);

                    Y = (image[l] >> ((7 - (k & 7)) * 4)) & 0xF;
                    if (Y != 0) {
                        Y = (((yuv.r * (Y * 0xEF)) / 255) / 15) + 0x10;
                        pixel = k + (i * xfbW);
                        ptr[pixel * 2] = Y;

                        if ((col + k) & 1) {
                            ptr[(pixel * 2) - 1] = yuv.g;
                            ptr[(pixel * 2) + 1] = yuv.b;
                        } else {
                            ptr[(pixel * 2) - 1] = yuv.b;
                            ptr[(pixel * 2) + 1] = yuv.g;
                        }
                    }
                }
            }

            ptr += width * 2;
            col += width;
        }
    }
}

volatile u16 __VIRegs[59] : 0xCC002000;

static void ConfigureVideo(u16 xfbW, u16 xfbH) {
    GXRenderModeObj mode;

    mode.fbWidth = xfbW;
    mode.efbHeight = 480;
    mode.xfbHeight = xfbH;
    mode.viXOrigin = 40;
    mode.viWidth = 640;
    mode.viHeight = xfbH;

    switch (VIGetTvFormat()) {
    case 0:
    case 2:
        if (__VIRegs[0x36] & 1) {
            mode.viTVmode = 2;
            mode.viYOrigin = 0;
            mode.xFBmode = 0;
        } else {
            mode.viTVmode = 0;
            mode.viYOrigin = 0;
            mode.xFBmode = 1;
        }
        break;
    case 5:
        mode.viTVmode = 20;
        mode.viYOrigin = 0;
        mode.xFBmode = 1;
        break;
    case 1:
        mode.viTVmode = 4;
        mode.viYOrigin = 47;
        mode.xFBmode = 1;
        break;
    default:
        break;
    }

    VIConfigure(&mode);
    VIConfigurePan(0, 0, 640, 480);
}

typedef struct OSFatalParam {
    GXColor fg;
    GXColor bg;
    const char* msg;
} OSFatalParam;
static OSFatalParam FatalParam;
static OSContext FatalContext;
u32 __OSBusClock : 0x800000F8;
static void Halt(void);

#define OS_TIMER_CLOCK (__OSBusClock / 4)
#define OSMillisecondsToTicks(msec) ((msec) * (OS_TIMER_CLOCK / 1000))

void OSFatal(GXColor fg, GXColor bg, const char* msg) {
    OSBootInfo* bootInfo = (OSBootInfo*)0x80000000;
    u32 count;
    OSTime t;

    (s32)OSDisableInterrupts();
    OSDisableScheduler();
    OSClearContext(&FatalContext);
    OSSetCurrentContext(&FatalContext);
    __OSStopAudioSystem();
    AISetStreamVolLeft(0);
    AISetStreamVolRight(0);
    VIInit();
    VISetBlack(TRUE);
    VIFlush();
    (s32)OSEnableInterrupts();

    count = VIGetRetraceCount();
    while ((s32)VIGetRetraceCount() - (s32)count < 1)
        ;

    t = OSGetTime();
    while (__OSCallResetFunctions(FALSE) == FALSE && OSGetTime() - t < OSMillisecondsToTicks(1000))
        ;

    (s32)OSDisableInterrupts();
    __OSCallResetFunctions(TRUE);
    __OSSetExceptionHandler(8, (__OSExceptionHandler)OSDefaultExceptionHandler);
    GXAbortFrame();

    OSSetArenaLo((void*)0x81200000);
    OSSetArenaHi(bootInfo->FSTLocation);
    FatalParam.fg = fg;
    FatalParam.bg = bg;
    FatalParam.msg = msg;
    OSSwitchFiber((u32)Halt, (u32)OSGetArenaHi());
}

volatile u32 __EXIRegs[16] : 0xCC006800;

static inline void ScreenClear(void* xfb, u16 xfbW, u16 xfbH, GXColor yuv)
{
    int i;
    int j;
    u8* ptr;

    ptr = xfb;
    for (i = 0; i < xfbH; i++) {
        for (j = 0; j < xfbW; j += 2) {
            *ptr++ = yuv.r;
            *ptr++ = yuv.g;
            *ptr++ = yuv.r;
            *ptr++ = yuv.b;
        }
    }
}

static inline GXColor RGB2YUV(GXColor rgb)
{
    f32 Y;
    f32 Cb;
    f32 Cr;
    GXColor yuv;

    Y = 0.5f + (16.0f + ((0.098f * (f32)rgb.b) + ((0.257f * (f32)rgb.r) + (0.504f * (f32)rgb.g))));
    Cb = 0.5f + (128.0f + ((0.439f * (f32)rgb.b) + ((-0.148f * (f32)rgb.r) - (0.291f * (f32)rgb.g))));
    Cr = 0.5f + (128.0f + (((0.439f * (f32)rgb.r) - (0.368f * (f32)rgb.g)) - (0.071f * (f32)rgb.b)));

    yuv.r = (Y > 235.0f) ? 235.0f : (Y < 16.0f) ? 16.0f : Y;
    yuv.g = (Cb > 240.0f) ? 240.0f : (Cb < 16.0f) ? 16.0f : Cb;
    yuv.b = (Cr > 240.0f) ? 240.0f : (Cr < 16.0f) ? 16.0f : Cr;
    yuv.a = 0;

    return yuv;
}

static void Halt(void)
{
    u32 count;
    OSFontHeader* fontData;
    void* xfb;
    u32 len;
    OSFatalParam* fp;

    (s32)OSEnableInterrupts();
    fp = &FatalParam;
    len = strlen(fp->msg) + 1;
    fp->msg = memmove(OSAllocFromArenaLo(len, 32), fp->msg, len);

    (void*)EXISetExiCallback(0, 0);
    (void*)EXISetExiCallback(2, 0);
    while (!EXILock(0, 1, 0)) {
        while ((__EXIRegs[3] & 1) == 1) {
        }
        EXIDeselect(0);
        EXIUnlock(0);
    }
    EXIUnlock(0);
    while ((__EXIRegs[3] & 1) == 1) {
    }

    if (OSGetFontEncode() == 1) {
        fontData = OSAllocFromArenaLo(0x90EE4, 32);
    } else {
        fontData = OSAllocFromArenaLo(0x10120, 32);
    }
    OSLoadFont(fontData, OSGetArenaLo());

    xfb = OSAllocFromArenaLo(0x96000, 32);
    ScreenClear(xfb, 640, 480, RGB2YUV(fp->bg));
    VISetNextFrameBuffer(xfb);
    ConfigureVideo(640, 480);
    VIFlush();

    count = VIGetRetraceCount();
    do {
    } while ((s32)(VIGetRetraceCount() - count) < 2);

    ScreenReport(xfb, 640, 480, RGB2YUV(fp->fg), 48, 100, fontData->leading, fp->msg);
    DCFlushRange(xfb, 0x96000);
    VISetBlack(0);
    VIFlush();

    count = VIGetRetraceCount();
    do {
    } while ((s32)(VIGetRetraceCount() - count) < 1);

    (s32)OSDisableInterrupts();
    OSReport("%s\n", fp->msg);
    PPCHalt();
}
