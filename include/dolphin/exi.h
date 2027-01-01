#ifndef _DOLPHIN_EXI_H_
#define _DOLPHIN_EXI_H_

/* Dolphin SDK EXI callback type (exi.h). */

#include "types.h"
#include "dolphin/os.h"

typedef void (*EXICallback)(s32 chan, OSContext* context);

/* SDK EXIBios.c channel state */
typedef struct EXIControl {
    /* 0x00 */ EXICallback exiCallback;
    /* 0x04 */ EXICallback tcCallback;
    /* 0x08 */ EXICallback extCallback;
    /* 0x0C */ volatile u32 state;
    /* 0x10 */ int immLen;
    /* 0x14 */ u8* immBuf;
    /* 0x18 */ u32 dev;
    /* 0x1C */ u32 id;
    /* 0x20 */ s32 idTime;
    /* 0x24 */ int items;
    /* 0x28 */ struct {
        u32 dev;
        EXICallback callback;
    } queue[3];
} EXIControl; /* size 0x40 */

/* SDK EXIBios.c / EXIUart.c prototypes */
#ifdef __cplusplus
extern "C" {
#endif
BOOL EXIImm(s32 chan, void* buf, s32 len, u32 type, EXICallback callback);
BOOL EXIImmEx(s32 chan, void* buf, s32 len, u32 mode);
BOOL EXIDma(s32 chan, void* buf, s32 len, u32 type, EXICallback callback);
BOOL EXISync(s32 chan);
u32 EXIClearInterrupts(s32 chan, int exi, int tc, int ext);
EXICallback EXISetExiCallback(s32 chan, EXICallback exiCallback);
BOOL EXIProbe(s32 chan);
BOOL EXIAttach(s32 chan, EXICallback extCallback);
BOOL EXIDetach(s32 chan);
BOOL EXISelect(s32 chan, u32 dev, u32 freq);
BOOL EXIDeselect(s32 chan);
BOOL EXILock(s32 chan, u32 dev, EXICallback unlockedCallback);
BOOL EXIUnlock(s32 chan);
u32 EXIGetState(s32 chan);
s32 EXIGetID(s32 chan, u32 dev, u32* id);
#ifdef __cplusplus
}
#endif

/* more functions of this library */
#ifdef __cplusplus
extern "C" {
#endif

void EXI2_EnableInterrupts(void);
void EXI2_Init(volatile u8** inputPendingPtrRef, EXICallback monitorCallback);
void EXI2_Reserve(void);
void EXI2_Unreserve(void);
s32 EXIGetType(s32 chan, u32 dev, u32* type);
void EXIInit(void);
int AMC_IsStub(void);
int EXI2_Poll(void);
int EXI2_ReadN(u8* buf, int n);
int EXI2_WriteN(const u8* bytes, int length);
int EXIProbeEx(s32 chan);

#ifdef __cplusplus
}
#endif

#endif
