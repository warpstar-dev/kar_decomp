#ifndef _GAME_A2D_TOPRIDECLEAR_H_
#define _GAME_A2D_TOPRIDECLEAR_H_

#include "types.h"

/* One Top Ride course's clear-checker row of ByteArray_1 (.rodata 0x8048A028, 7 rows of 0x28), read by the two
 * per-course objective checkers GameSession_Kirby_Update and GameSession_Update (refs/kar_wj TopRide_CheckPerCourseObjectives / _B):
 * id is the course's first clear kind (the checkers unlock id .. id + 5); a run whose value is <= thr[i] unlocks ids[i],
 * mode[0] for game mode 1 (GameSession_Kirby_Update), mode[1] for mode 2 (GameSession_Update). */
typedef struct T_8048A028 {
    u8 id;
    u8 pad1[3];
    u32 lim4;           /* GameSession_Kirby_Update: a value below it unlocks id + 4 */
    struct T_8048A028_mode {
        u32 thr[2];
        u8 ids[2];
        u8 pad[2];
    } mode[2];          /* 0x08, 0x14 */
    u32 leadFrames;                    /* 0x20: TopRide_CheckSessionFinalizeObjectives: a human winner at least this many frames (b - a) ahead of the second unlocks clearId */
    s8 clearId;
    u8 pad25[3];
} T_8048A028;

extern "C" {
extern const T_8048A028 ByteArray_1[7];
/* the Top Ride counters these checks count and test (gmGetClearcheckerTopRideCounters; GmTopRideCounters in game/gmglobal.h) */
struct GmTopRideCounters;
struct GmTopRideCounters* TopRide_GetCounters(void);
}

#endif
