#ifndef GAME_REPLAY_H
#define GAME_REPLAY_H

/*
 * the two-buffer position recorder of ghCreate..ghUpdatePos (frame/idx cursors, up to 2401 positions
 * per buffer).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

typedef struct RBuf {
    Vec3 v[2401];
    s32 n;
} RBuf;

typedef struct Replay {
    RBuf buf[2];
    s32 player; /* whose positions are recorded (plGetPosition) */
    s32 frame;
    s32 idx;
    s32 stage; /* the stage the buffers belong to: fn_ghStartRecord drops them when it changes; -1 = none */
    u8 var_has_best : 1;    /* a lap was kept: the ghost follows play_buf */
    u8 rec_buf : 1;         /* index of the buffer being recorded */
    u8 play_buf : 1;        /* index of the best lap's buffer; the two swap at a better lap */
    u8 var_restarted : 1;   /* set by the start, cleared by the first position recorded */
    u8 rest : 4;
} Replay;

extern Replay* var_ghReplay; /* the ghost recorder's buffer, NULL when none is allocated */


#endif
