#ifndef SYSDOLPHIN_BASELIB_PSLIST_H
#define SYSDOLPHIN_BASELIB_PSLIST_H

/*
 * pslist (0x80438314-0x8043845C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct HSD_Particle;
s32 psInitParticleList(s32 count);
void psFreeParticleList(void);
struct HSD_Particle* psAllocParticle(struct HSD_Particle** head, s32 linkNo);
void _psListDelete(struct HSD_Particle* pp, struct HSD_Particle* parent);
struct HSD_Particle* _psListGetFirst(s32 linkNo);
struct HSD_Particle* psSortParticleList(s32 linkNo, struct HSD_Particle** outHead0, struct HSD_Particle** outHead1);

#ifdef __cplusplus
}
#endif

#endif
