/*
 * The pad stick's response: AutoRepeat::GetStickX / GetStickY map a stick axis through its 3-key Hermite curve,
 * GetStickCurveX hands out the X curve.
 */
#include "game/a2d_autorepeatbutton.h"
#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "game/a2d_base.h"
#include "msl/math.h"
#include "game/a2d_hermitcurve.h"
#include "game/a2d_autorepeat.h"
#include "msl/math_inline.h"

void AutoRepeatButton::Update(bool held)
{
    if (held) {
        held_frames++;
        if (held_frames > held_max) {
            held_frames = held_max;
        }
    } else {
        held_frames = 0;
    }
    fired = (held_frames == 1 || held_frames == held_max ||
                  (held_frames > fast_repeat_frames && held_frames % 4 == 0) ||
                  (held_frames > slow_repeat_frames && held_frames % 8 == 0));
}

static inline u32 padButton(u8 port) { return HSD_PadCopyStatus[port].button; }

void AutoRepeatPad::Update(s32 port)
{
    /* the 20 pad button masks the entry's buttons follow, in order */
    u32 t[0x14] = { 0x100, 0x200, 0x400, 0x800, 0x20, 0x40, 0x10, 0x1000, 0x10000, 0x20000, 0x40000, 0x80000, 0x100000, 0x200000, 0x400000, 0x800000, 8, 4, 1, 2 };
    u32 mask = padButton(port);
    u32* p = t;
    AutoRepeatButton* e = buttons;
    s32 i;
    fired = 0;
    for (i = 0; i < 0x14; i++) {
        s8 r;
        if (mask & *p) {
            e->held_frames++;
            if (e->held_frames > e->held_max) {
                e->held_frames = e->held_max;
            }
        } else {
            e->held_frames = 0;
        }
        {
            s16 h = e->held_frames;
            r = 0;
            if (h == 1 || h == e->held_max || (h > e->fast_repeat_frames && h % 4 == 0) || (h > e->slow_repeat_frames && h % 8 == 0)) {
                r = 1;
            }
        }
        e->fired = r;
        if (e->fired) {
            fired |= *p;
        }
        p++;
        e++;
    }
}

/* the stick response curves (x, y, tangent per key) */
HermitCurveCP var_stickCurveX[3] = {
    { 0.1f, 0.0f, 0.0f },
    { 0.7f, 1.0f, 2.98f },
    { 0.0f, 0.0f, 0.0f },
};

HermitCurveCP var_stickCurveY[3] = {
    { 0.1f, 0.0f, 0.0f },
    { 0.7f, 1.0f, 2.98f },
    { 0.0f, 0.0f, 0.0f },
};

f32 AutoRepeat::GetStickX(u8 port)
{
    f32 x = HSD_PadCopyStatus[port].nml_stickX;
    HermitCurve c(var_stickCurveX, 3);
    f32 r = c.Eval(fabs(x));
    if (x >= 0.0f) {
        return r;
    }
    return -r;
}

f32 AutoRepeat::GetStickY(u8 port)
{
    f32 x = HSD_PadCopyStatus[port].nml_stickY;
    HermitCurve c(var_stickCurveY, 3);
    f32 r = c.Eval(fabs(x));
    if (x >= 0.0f) {
        return r;
    }
    return -r;
}

/* the X stick response curve (the debug curve editors' callers take its address) */
HermitCurveCP (&AutoRepeat::GetStickCurveX())[3]
{
    return var_stickCurveX;
}
