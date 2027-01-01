#ifndef _GAME_A2D_AUTOREPEATBUTTON_H_
#define _GAME_A2D_AUTOREPEATBUTTON_H_

/* AutoRepeatButton: one pad button's repeat state, stepped once a frame. `fired` is set on the first frame, at held_max, every
 * 4th frame past fast_repeat_frames and every 8th past slow_repeat_frames; held_frames is capped at held_max. */

#include "types.h"

struct AutoRepeatButton {
    AutoRepeatButton() : slow_repeat_frames(10), fast_repeat_frames(40), held_max(80), held_frames(0) {}
    virtual ~AutoRepeatButton() {}
    void Update(bool held);
    bool isPressed() const { return fired != 0; }

    s8 slow_repeat_frames;      /* 0x4 ctor 10 */
    s8 fast_repeat_frames;      /* 0x5 ctor 40 */
    s8 held_max;                /* 0x6 ctor 80 */
    s8 fired;                   /* 0x7 fired this frame */
    s16 held_frames;            /* 0x8 */
};                              /* 0xC */

#endif
