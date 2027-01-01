#ifndef _KAR_HSD_RANDOM_H_
#define _KAR_HSD_RANDOM_H_

/*
 * sysdolphin baselib random.c (HSD_Randi 0x8041E668, HSD_Randf), as Melee's
 * sysdolphin/baselib/random.h; the KAR symbols keep their fn_ spelling.
 */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 HSD_Rand(void);
s32 HSD_Randi(s32 max_val); /* [0, max_val) */
f32 HSD_Randf(void);        /* [0, 1) */
void _HSD_RandForgetMemory(void); /* KAR takes no range (kar_wj random.c): resets the pointer when its owner heap goes */

/* the current seed: HSD_Rand* step *HSD_RandSeedPtr; callers point it at a seed of their own (a per-object / replay seed)
 * and restore HSD_RandDefaultSeed (Melee random.c's `static u32 seed = 1`) afterwards */
extern u32* HSD_RandSeedPtr;
extern u32 HSD_RandDefaultSeed;
extern u32 HSD_RandDrawSeed; /* what the main loop points HSD_RandSeedPtr at while it draws */

#ifdef __cplusplus
}
#endif

#endif
