#ifndef _GAME_RDSIGNAL_H_
#define _GAME_RDSIGNAL_H_

/*
 * a motion script's signals: tested and cleared by the state callbacks.
 */

#include "types.h"
#include "game/rdwork.h"
#include "game/vcwork.h"

static inline s32 rdTestClearFireSignal(RdWork* p) {
    if (p->script_signals.fire_signal) {
        p->script_signals.fire_signal = 0;
        return 1;
    }
    return 0;
}

static inline s32 rdTestClearFrameSignal(RdWork* p) {
    if (p->script_signals.frame_signal) {
        p->script_signals.frame_signal = 0;
        return 1;
    }
    return 0;
}

static inline s32 vcTestClearFrameSignal(VcWork* p) {
    if (p->script_signals.frame_signal) {
        p->script_signals.frame_signal = 0;
        return 1;
    }
    return 0;
}

#endif
