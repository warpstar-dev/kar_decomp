#ifndef GAME_FLAGBITS_H
#define GAME_FLAGBITS_H

/*
 * A flag byte spelled as CodeWarrior's MSB-first one-bit fields: b80 is the 0x80 bit ... b01 the 0x01 bit
 * (cf. Melee's UnkFlagStruct). The rider/machine work blocks (the player and machine GObjs' user data) keep
 * most of their state flags in such bytes; units read them as `((Bits*)(p + 0x8E5))->b40` until those blocks
 * are typed. Bits2 is the 2/2/4 split byte next to them.
 */

#include "types.h"

typedef struct { u8 b80:1, b40:1, b20:1, b10:1, b08:1, b04:1, b02:1, b01:1; } Bits;
typedef struct { u8 hi:2, mid:2, lo:4; } Bits2;

/* The draw switches of the rider, machine, enemy, item and weapon work (draw_switch): what the kind's GX callback draws.
 * The spawn sets model, the debug menus store the whole byte. */
typedef struct DrawSwitch {
    u8 var_no_arrow : 1;    /* 0x80: machine: no arrow (vcRenderArrow) */
    u8 no_shadow : 1;       /* 0x40: rider, machine, weapon: no simple shadow */
    u8 trigger : 1;         /* 0x20: rider, machine, item: the trigger (Trigger_DrawCollision) */
    u8 inhale : 1;          /* 0x10: rider, enemy: the inhale capsule (Hit_DrawInhaleCapsule) */
    u8 hit_coll : 1;        /* 0x08: the hit object (Hit_DrawCollision), the riders' swing capsules */
    u8 velocity : 1;        /* 0x04: db<Kind>DrawVelocity */
    u8 axes : 1;            /* 0x02: db<Kind>DrawAxes */
    u8 model : 1;           /* 0x01: the model */
} DrawSwitch;

#endif
