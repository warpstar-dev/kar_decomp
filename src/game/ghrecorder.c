#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/replay.h"
#include "game/effect.h"
#include "dolphin/mtxtypes.h"
#include "game/plclearchecker.h"

#define G var_ghReplay

void ghClearRecorder(void)
{
    var_ghReplay = NULL;
}

s32 ghInitRecorder(void) {
    if (G == NULL) {
        ghLoadRecorderBuffer();
        if (G != NULL) {
            G->player = 0;
            G->frame = -1;
            G->idx = 0;
            G->stage = -1;
            G->var_has_best = 0;
            G->rec_buf = 0;
            G->play_buf = 1;
            G->var_restarted = 1;
            return 1;
        }
    }
    return 0;
}

void fn_ghStartRecord(s32 player, s8 b) {
    if (G->stage != (s32)b) { G->stage = (s32)b;

        G->var_has_best = 0;
        G->rec_buf = 0;
        G->play_buf = 1;
        G->buf[G->rec_buf].n = 0x1C20;
        G->buf[G->play_buf].n = 0x1C20;
    }
    G->player = player;
    G->frame = -1;
    G->idx = 0;
    G->var_restarted = 1;
}

void ghFinishLapRecord(void) {
    if (G != NULL) {
        if (G->frame < G->buf[G->play_buf].n) {
            plGetPosition(G->player, &G->buf[G->rec_buf].v[G->idx]);
            G->buf[G->rec_buf].n = G->frame;
            G->var_has_best = 1;
            G->rec_buf ^= 1;
            G->play_buf ^= 1;
        }
        G->frame = -1;
        G->idx = 0;
    }
}

void ghRecordPos(void) {
    if (G != NULL) {
        G->frame++;
        if (G->frame <= 0x1C20 && G->frame % 3 == 0) {
            plGetPosition(G->player, &G->buf[G->rec_buf].v[G->idx]);
            G->idx++;
        }
        G->var_restarted = 0;
    }
}
