#ifndef GAME_HITCMD_H
#define GAME_HITCMD_H

/*
 * the hitbox frame command (six script words) that the motion-script hit handlers of items (ItemScript_SetHitColl),
 * machines / riders (rdscript.c, vcscript.c), enemies (emscript.c), wn (wnscript.c) and gr (gryakuscript.c)
 * decode word by word into their hit descriptor (HitInit, hitcoll.h: the fields are named after the member they fill;
 * the single letters go to members without a name) before installing it in a hit slot.  h6 (bit 31 of a word) is the
 * flag gryakuscript.c tests.
 */

#include "types.h"

typedef struct HitCmd0 {
    u32 op : 6;
    u32 slot : 3;
    u32 group : 3;
    u32 joint : 8;
    u32 damage : 10;
    u32 hits_ground : 1; /* -> HitCapsuleInit.hits_ground (the six decoders) */
    u32 hits_air : 1;    /* -> HitCapsuleInit.hits_air */
} HitCmd0;
typedef struct HitCmd1 {
    u16 scale;
    s16 x;
} HitCmd1;
typedef struct HitCmd2 {
    s16 y;
    s16 z;
} HitCmd2;
typedef struct HitCmd3 {
    u8 push_out;
    u8 weight;
    u16 amount;
} HitCmd3;
typedef struct HitCmd4 {
    u16 damage_scale;
    u16 amount_scale;
} HitCmd4;
typedef struct HitCmd5 {
    u32 attack_kind : 5;
    u32 ignore_scale : 1;
    u32 var_can_clash : 1;
    u32 always_hit : 1;
    u32 rehit_frames : 8;
    u32 sfx_severity : 3;
    u32 sfx : 4;
    u32 target_kinds : 7;
    u32 var_hits_camera_eye : 1;
    u32 bone_capsule : 1;
} HitCmd5;
typedef struct HitCmd6 { u32 flag : 1; } HitCmd6;
typedef union HitCmd { HitCmd6 h6; HitCmd0 h0; HitCmd1 h1; HitCmd2 h2; HitCmd3 h3; HitCmd4 h4; HitCmd5 h5; } HitCmd;

#endif
