#ifndef _DOLPHIN_PAD_H_
#define _DOLPHIN_PAD_H_

/* Dolphin SDK pad status (pad.h). */

#include "types.h"

#include "dolphin/padtypes.h"

/* more functions of this library */
#ifdef __cplusplus
extern "C" {
#endif

struct OSContext;

typedef void (*PADSamplingCallback)(void);

void PADClamp(PADStatus* status);
void PADControlMotor(s32 chan, u32 command);
BOOL PADInit(void);
u32 PADRead(PADStatus* status);
BOOL PADRecalibrate(u32 mask);
BOOL PADReset(u32 mask);
void PADSetSpec(u32 spec);
BOOL __PADDisableRecalibration(BOOL disable);

void PADSetSamplingRate(u32 msec);
PADSamplingCallback PADSetSamplingCallback(PADSamplingCallback callback);
extern u32 __PADFixBits; /* SIBios.c */
extern u32 __PADSpec;
struct OSContext;
void SPEC2_MakeStatus(s32 chan, PADStatus* status, u32 data[2]);

#ifdef __cplusplus
}
#endif

#endif
