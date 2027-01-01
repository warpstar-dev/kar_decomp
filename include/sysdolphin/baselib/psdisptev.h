#ifndef SYSDOLPHIN_BASELIB_PSDISPTEV_H
#define SYSDOLPHIN_BASELIB_PSDISPTEV_H

/*
 * psdisptev: Melee sysdolphin/baselib/psdisptev.h declares psSetupTevCommon, psSetupTevInvalidState and
 * psSetupTev, defined in that order; KAR has the same three at 0x804373DC, 0x8043750C and 0x80437518
 * (psSetupTev reads pp->kind through a volatile view: Melee's two reads of the kind word).
 */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void psSetupTevCommon(void); /* Melee psSetupTevCommon (same position) */
void psSetupTevInvalidState(void);
struct HSD_Particle;
void psSetupTev(volatile struct HSD_Particle* p);

extern u32 prevTev[2]; /* Melee psdisptev.c: [0] caches psSetupTev's kind mask, -1 = invalid */

#ifdef __cplusplus
}
#endif

#endif
