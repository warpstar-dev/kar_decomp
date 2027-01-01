#include "types.h"
#include "dolphin/si.h"
#include "dolphin/os.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "dolphin/vi.h"





/* .data block starting at the SDK version string */

/* .bss block starting at Packet */

#define SI_MAX_CHAN 4
#define CHAN_NONE -1
#define SI_CHAN0_BIT 0x80000000
#define SI_ERROR_UNDER_RUN 0x0001
#define SI_ERROR_OVER_RUN 0x0002
#define SI_ERROR_COLLISION 0x0004
#define SI_ERROR_NO_RESPONSE 0x0008
#define SI_ERROR_WRST 0x0010
#define SI_ERROR_RDST 0x0020
#define SI_ERROR_UNKNOWN 0x0040
#define SI_ERROR_BUSY 0x0080
#define SI_MAX_COMCSR_INLNGTH 128
#define SI_MAX_COMCSR_OUTLNGTH 128

#define SI_TYPE_MASK 0x18000000u
#define SI_TYPE_N64 0x00000000u
#define SI_TYPE_DOLPHIN 0x08000000u
#define SI_TYPE_GC SI_TYPE_DOLPHIN
#define SI_GC_WIRELESS 0x80000000
#define SI_GC_NOMOTOR 0x20000000
#define SI_GC_STANDARD 0x01000000
#define SI_WIRELESS_RECEIVED 0x40000000
#define SI_WIRELESS_IR 0x04000000
#define SI_WIRELESS_STATE 0x02000000
#define SI_WIRELESS_ORIGIN 0x00200000
#define SI_WIRELESS_FIX_ID 0x00100000
#define SI_WIRELESS_TYPE 0x000f0000
#define SI_WIRELESS_LITE_MASK 0x000c0000
#define SI_WIRELESS_LITE 0x00040000
#define SI_WIRELESS_CONT_MASK 0x00080000
#define SI_WIRELESS_CONT 0x00000000
#define SI_WIRELESS_ID 0x00c0ff00
#define SI_WIRELESS_TYPE_ID (SI_WIRELESS_TYPE | SI_WIRELESS_ID)

#define ROUND(n, a) (((u32) (n) + (a) - 1) & ~((a) - 1))

volatile u32 __SIRegs[64] : 0xCC006400;
u32 __OSBusClock : 0x800000F8;
#define OS_TIMER_CLOCK (__OSBusClock / 4)
#define OSMillisecondsToTicks(msec) ((msec) * (OS_TIMER_CLOCK / 1000))
#define OSMicrosecondsToTicks(usec) (((usec) * (OS_TIMER_CLOCK / 125000)) / 8)



typedef struct XY {
    u16 line;
    u8 count;
} XY;

static XY XYNTSC[12] = {
    { 246, 2 }, { 15, 18 }, { 30, 9 },  { 44, 6 },  { 52, 5 },  { 65, 4 },
    { 87, 3 },  { 87, 3 },  { 87, 3 },  { 131, 2 }, { 131, 2 }, { 131, 2 },
};

static XY XYPAL[12] = {
    { 296, 2 }, { 15, 21 }, { 29, 11 }, { 45, 7 },  { 52, 6 },  { 63, 5 },
    { 78, 4 },  { 104, 3 }, { 104, 3 }, { 104, 3 }, { 104, 3 }, { 156, 2 },
};

static u32 SamplingRate;

volatile u16 __VIRegs[59] : 0xCC002000;

void SISetSamplingRate(u32 msec)
{
    XY* xy;
    BOOL progressive;
    BOOL enabled;

    if (msec > 11) {
        msec = 11;
    }

    enabled = OSDisableInterrupts();

    SamplingRate = msec;

    switch (VIGetTvFormat()) {
    case 0:
    case 2:
    case 5:
        xy = XYNTSC;
        break;
    case 1:
        xy = XYPAL;
        break;
    default:
        OSReport("SISetSamplingRate: unknown TV format. Use default.");
        msec = 0;
        xy = XYNTSC;
        break;
    }

    progressive = __VIRegs[54] & 1;
    SISetXY((progressive ? 2u : 1u) * xy[msec].line, xy[msec].count);
    OSRestoreInterrupts(enabled);
}

void SIRefreshSamplingRate(void)
{
    SISetSamplingRate(SamplingRate);
}
