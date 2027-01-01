/* The game's three render modes (640 x 480 on a 660-wide VI window: interlaced double-strike with the deflicker vfilter,
 * interlaced without it, progressive) and the table gmSetViConfigure hands to HSD_VISetConfigure */
#include "types.h"
#include "dolphin/gx/GXStruct.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/video.h"
#include "game/gmviconfigure.h"

static GXRenderModeObj gmRenderModeInterlaced = {
    0, 640, 480, 480, 30, 0, 660, 480, 1, 0, 0,
    { { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 },
      { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 } },
    { 8, 8, 10, 12, 10, 8, 8 },
};
static GXRenderModeObj gmRenderModeNoFilter = {
    0, 640, 480, 480, 30, 0, 660, 480, 1, 0, 0,
    { { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 },
      { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 } },
    { 0, 0, 21, 22, 21, 0, 0 },
};
static GXRenderModeObj gmRenderModeProgressive = {
    2, 640, 480, 480, 30, 0, 660, 480, 0, 0, 0,
    { { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 },
      { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 }, { 6, 6 } },
    { 8, 8, 10, 12, 10, 8, 8 },
};
GXRenderModeObj* gmRenderModeTable[3] = { &gmRenderModeInterlaced, &gmRenderModeNoFilter, &gmRenderModeProgressive };

GXRenderModeObj* gmGetViRenderMode(void) {
    return gmRenderModeTable[0];
}

void gmSetViConfigure(s32 mode) {
    if (mode >= 3) {
        __assert("gmviconfigure.c", 0xA7, "0");
    }
    if (mode >= 3) {
        __assert("gmviconfigure.c", 0x86, "0");
    }
    HSD_VISetConfigure(gmRenderModeTable[mode]);
}
