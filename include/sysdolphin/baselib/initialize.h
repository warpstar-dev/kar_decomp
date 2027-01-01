#ifndef _KAR_HSD_INITIALIZE_H_
#define _KAR_HSD_INITIALIZE_H_

/* HSD initialize.c memory report (HSD_MemReport, Melee sysdolphin/baselib/initialize.h). */

#include "types.h"

typedef struct HSD_MemReport {
    u32 total;
    u32 system;
    u32 xfb;
    u32 gxfifo;
    u32 heap;
    u8 pad[0x2C - 0x14];
} HSD_MemReport;

void HSD_SetHeap(s32 heap);
void HSD_GetNextArena(u32* lo, u32* hi);

void HSD_StartRender(s32 pass);
void HSD_EndRender(void);

s32 HSD_GetHeap(void);
void HSD_ClearHeap(void);

void HSD_InitComponent(void);
BOOL HSD_SetInitParameter(s32 param, ...);
s32 HSD_GetCurrentRenderPass(void);
void HSD_SetPixelFormat(s32 pix_fmt, s32 z_fmt);
void HSD_ObjDumpStat(void);

void _HSD_NeedCacheInvalidate(s32 flags);

/* the rest of initialize.c's functions. */
struct GXRenderModeObj;
void** HSD_AllocateXFB(s32 nbuffer, struct GXRenderModeObj* rm);
void* HSD_AllocateFifo(u32 size);
void HSD_OSInit(void);
void HSD_DVDInit(void);
/* the default memory callbacks HSD_OSInit installs */
void* _HSD_MemAllocDefaultCB(u32 size, u32 align, u32 flag);
void _HSD_MemFreeDefaultCB(void* p);
u32 _HSD_MemGetRemainDefaultCB(void);
void _HSD_MemClearDefaultCB(void);
BOOL HSD_MemCheckOwnDefaultCB(u32 addr);

#endif
