#ifndef _DOLPHIN_VI_H_
#define _DOLPHIN_VI_H_

/* Dolphin SDK video interface (vi.h / vifuncs.h): prototypes. */

#include "types.h"

typedef void (*VIRetraceCallback)(u32 retraceCount);

/* The SDK vi.c's private types: the timing table entry (size 0x28) and the HorVer position state
 * (size 0x58). Type names as in the SDK headers (refs: mkdd include/dolphin/vi.h); field names as in
 * the melee / ac-decomp vi.c. */
typedef struct VITimingInfo {
    u8 equ;
    u16 acv;
    u16 prbOdd;
    u16 prbEven;
    u16 psbOdd;
    u16 psbEven;
    u8 bs1;
    u8 bs2;
    u8 bs3;
    u8 bs4;
    u16 be1;
    u16 be2;
    u16 be3;
    u16 be4;
    u16 nhlines;
    u16 hlw;
    u8 hsy;
    u8 hcs;
    u8 hce;
    u8 hbe640;
    u16 hbs640;
    u8 hbeCCIR656;
    u16 hbsCCIR656;
} VITimingInfo;

typedef struct VIPositionInfo {
    u16 DispPosX;
    u16 DispPosY;
    u16 DispSizeX;
    u16 DispSizeY;
    u16 AdjustedDispPosX;
    u16 AdjustedDispPosY;
    u16 AdjustedDispSizeY;
    u16 AdjustedPanPosY;
    u16 AdjustedPanSizeY;
    u16 FBSizeX;
    u16 FBSizeY;
    u16 PanPosX;
    u16 PanPosY;
    u16 PanSizeX;
    u16 PanSizeY;
    s32 FBMode;
    u32 nonInter;
    u32 tv;
    u8 wordPerLine;
    u8 std;
    u8 wpl;
    u32 bufAddr;
    u32 tfbb;
    u32 bfbb;
    u8 xof;
    BOOL black;
    BOOL threeD;
    u32 rbufAddr;
    u32 rtfbb;
    u32 rbfbb;
    VITimingInfo* timing;
} VIPositionInfo;


#ifdef __cplusplus
extern "C" {
#endif
void VIInit(void);
void VIFlush(void);
void VIWaitForRetrace(void);
void VISetNextFrameBuffer(void* fb);
void VISetBlack(BOOL black);
u32 VIGetRetraceCount(void);
u32 VIGetTvFormat(void);
VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback cb);
VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback cb);
#ifdef __cplusplus
}
#endif

/* more functions of this library */
#ifdef __cplusplus
extern "C" {
#endif

struct GXRenderModeObj;
struct OSContext;

void VIConfigure(struct GXRenderModeObj* rm);
void VIConfigurePan(u16 xOrg, u16 yOrg, u16 width, u16 height);
u32 VIGetCurrentLine(void);
u32 VIGetDTVStatus(void);
u32 VIGetNextField(void);
void __VIInit(s32 mode);

#ifdef __cplusplus
}
#endif

#endif
