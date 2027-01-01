#ifndef _GAME_ENT_H_
#define _GAME_ENT_H_

/* The Ent record used by the fn_80232xxx accessor units (one definition, shared). */

#include "types.h"

typedef struct Ent {
    s32 rider_kind;                     /* -1 = none */
    s32 vc_kind;                        /* 0 star, 1 wheel, -1 = none */
    u8 machine_kind;                    /* 0x13 = none */
    u8 walk_motion : 1;                 /* load the walk motion file as well (preload_motion's second argument) */
    u8 demo_motion : 1;                 /* load the demo motion file instead (its first argument) */
    u8 rest : 6;
} Ent;

typedef struct EntSet {
    Ent e[5];
} EntSet;

/* the set whose files are loaded (Preload_CommitEntries takes a new one when it differs) */
extern EntSet var_preloadEntries;

#endif
