#ifndef _DOLPHIN_BASE_PPCARCH_H_
#define _DOLPHIN_BASE_PPCARCH_H_

/* Dolphin SDK PPCArch.c (special-purpose register access). */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void PPCDisableSpeculation(void);
void PPCHalt(void);
u32 PPCMffpscr(void);
u32 PPCMfhid0(void);
u32 PPCMfhid2(void);
u32 PPCMfl2cr(void);
u32 PPCMfmsr(void);
void PPCMtfpscr(u32 newFPSCR);
void PPCMthid0(u32 value);
void PPCMthid2(u32 value);
void PPCMtl2cr(u32 value);
void PPCMtdec(u32 value);
void PPCMtmmcr0(u32 value);
void PPCMtmmcr1(u32 value);
void PPCMtmsr(u32 value);
void PPCMtpmc1(u32 value);
void PPCMtpmc2(u32 value);
void PPCMtpmc3(u32 value);
void PPCMtpmc4(u32 value);
void PPCMtwpar(u32 value);
void PPCSetFpNonIEEEMode(void);
void PPCSync(void);

#ifdef __cplusplus
}
#endif

#endif
