#ifndef _DOLPHIN_AI_H_
#define _DOLPHIN_AI_H_

/* Dolphin SDK audio interface callbacks (ai.h). */

#include "types.h"

typedef void (*AISCallback)(u32 count);
typedef void (*AIDCallback)(void);

/* SDK ai.h prototypes */
#ifdef __cplusplus
extern "C" {
#endif
void AISetStreamPlayState(u32 state);
void AISetStreamVolLeft(u8 vol);
u8 AIGetStreamVolLeft(void);
void AISetStreamVolRight(u8 vol);
u8 AIGetStreamVolRight(void);
u32 AIGetStreamSampleRate(void);
void AISetDSPSampleRate(u32 rate);
#ifdef __cplusplus
}
#endif

/* more functions of this library */
#ifdef __cplusplus
extern "C" {
#endif

u32 AIGetDSPSampleRate(void);
u32 AIGetStreamPlayState(void);
void AIInit(u8* stack);
void AIInitDMA(u32 start_addr, u32 length);
AIDCallback AIRegisterDMACallback(AIDCallback callback);
void AIStartDMA(void);
void AIStopDMA(void);
void __AICallbackStackSwitch(void* cb);
void __AI_SRC_INIT(void);

#ifdef __cplusplus
}
#endif

#endif
