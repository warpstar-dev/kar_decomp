#ifndef _DOLPHIN_AR_H_
#define _DOLPHIN_AR_H_

/* Dolphin SDK AR (ARAM DMA and allocator: ar.c). */

#include "types.h"
#include "dolphin/ai.h"

#ifdef __cplusplus
extern "C" {
#endif

AIDCallback ARRegisterDMACallback(AIDCallback callback);
u32 ARAlloc(u32 length);
u32 ARFree(u32* length);
u32 ARInit(u32* stack_index_addr, u32 num_entries);
void ARReset(void);
void ARStartDMA(u32 type, u32 mainmem_addr, u32 aram_addr, u32 length);
void __ARChecksize(void);

u32 ARGetSize(void);

#ifdef __cplusplus
}
#endif

#endif
