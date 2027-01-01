#ifndef _DOLPHIN_OS_OSINTERRUPT_H_
#define _DOLPHIN_OS_OSINTERRUPT_H_

/* Dolphin SDK OSInterrupt.h: the interrupt enable / disable calls. */

#include "types.h"

/* SDK OSInterrupt.h: a set of __OS_INTERRUPT_* bits (OSInterrupt.c's priority table and dispatcher) */
typedef u32 OSInterruptMask;

#ifdef __cplusplus
extern "C" {
#endif

BOOL OSDisableInterrupts(void);
BOOL OSEnableInterrupts(void);
BOOL OSRestoreInterrupts(BOOL level);

#ifdef __cplusplus
}
#endif

#endif
