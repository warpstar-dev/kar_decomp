#ifndef _KAR_GAME_RDMASH_H_
#define _KAR_GAME_RDMASH_H_

#include "types.h"

/* RdWork.mash (0x4A8): a mash-out counter. RdMash_Start / Rider_StartMash start it (timer = t, counting / accept_button from the args;
 * counting: count up to the rider common data's limit in max); RdMash_Update / Rider_UpdateMash take dt off timer for each
 * stick direction change (dx / dy: -1 / 1) and, with accept_button, each A press (trigger 0x100); changed = this frame (only while counting). The
 * ability states count timer down too. split out of rdwork.h: the machine has one too (VcWork.mash 0xB2C: vcStartMash
 * starts it, vcUpdateMash hands it to RdMash_Update with the rider's work, vcClearMashCount / vcClearMashChanged clear
 * count / max and changed). */
typedef struct RdMash {
    f32 timer;
    s8 dx;
    s8 dy;
    u8 count;
    u8 max;
    u8 changed : 1;
    u8 counting : 1;
    u8 accept_button : 1;
} RdMash; /* size 0xC */

struct RdWork;
void RdMash_ClearChanged(RdMash* s);
void RdMash_Start(RdMash* s, f32 timer, s32 counting, s32 accept_button);
s32 RdMash_Update(struct RdWork* o, RdMash* s, f32 dt);
void RdMash_ClearCount(RdMash* s);

struct RdWork;
void Rider_ClearMashCount(struct RdWork* p);

#endif
