#ifndef _DOLPHIN_SI_H_
#define _DOLPHIN_SI_H_

/* Dolphin SDK SI (serial interface: SIBios.c, SISamplingRate.c). */

#include "types.h"

struct OSContext;
/* SDK SI callbacks */
typedef void (*SICallback)(s32 chan, u32 sr, struct OSContext* context);
typedef void (*SITypeAndStatusCallback)(s32 chan, u32 type);

#ifdef __cplusplus
extern "C" {
#endif

BOOL SIBusy(void);
u32 SIDisablePolling(u32 poll);
u32 SIEnablePolling(u32 poll);
BOOL SIGetResponse(s32 chan, void* data);
u32 SIGetStatus(s32 chan);
u32 SIGetType(s32 chan);
u32 SIDecodeType(u32 type);
u32 SIProbe(s32 chan);
char* SIGetTypeString(u32 type);
void SIInit(void);
BOOL SIIsChanBusy(s32 chan);
void SIRefreshSamplingRate(void);
void SISetCommand(s32 chan, u32 command);
void SISetSamplingRate(u32 msec);
u32 SISetXY(u32 x, u32 y);
void SITransferCommands(void);
/* the callback-typed ones */
BOOL SITransfer(s32 chan, void* output, u32 outputBytes, void* input, u32 inputBytes, SICallback callback, s64 delay);
u32 SIGetTypeAsync(s32 chan, SITypeAndStatusCallback callback);
u32 CompleteTransfer(void);
/* SIBios.c's polling handlers: the handler is os.h's __OSInterruptHandler */
BOOL SIRegisterPollingHandler(void (*handler)(s16 interrupt, struct OSContext* context));
BOOL SIUnregisterPollingHandler(void (*handler)(s16 interrupt, struct OSContext* context));

#ifdef __cplusplus
}
#endif

#endif
