#ifndef _DOLPHIN_MIX_H_
#define _DOLPHIN_MIX_H_

/* Dolphin SDK mix.h (AX mixer, mix.c). */

#include "types.h"

struct _AXVPB;

/* one voice's mixer settings, by voice index (mix.c __MIXChannel) */
typedef struct MIXChannel {
    struct _AXVPB* axvpb;
    u32 mode;
    int input;
    int auxA;
    int auxB;
    int pan;
    int span;
    int fader;
    int l;
    int r;
    int f;
    int b;
    int l1;
    int r1;
    u16 v; u16 v1;
    u16 vL; u16 vL1;
    u16 vR; u16 vR1;
    u16 vS; u16 vS1;
    u16 vAL; u16 vAL1;
    u16 vAR; u16 vAR1;
    u16 vAS; u16 vAS1;
    u16 vBL; u16 vBL1;
    u16 vBR; u16 vBR1;
    u16 vBS; u16 vBS1;
} MIXChannel;

#ifdef __cplusplus
extern "C" {
#endif

void MIXInit(void);
void MIXInitChannel(struct _AXVPB* axvpb, u32 mode, int input, int auxA, int auxB, int pan, int span, int fader);
void MIXReleaseChannel(struct _AXVPB* axvpb);
void MIXUpdateSettings(void);

#ifdef __cplusplus
}
#endif

#endif
