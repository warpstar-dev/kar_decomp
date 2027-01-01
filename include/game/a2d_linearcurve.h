#ifndef _GAME_A2D_LINEARCURVE_H_
#define _GAME_A2D_LINEARCURVE_H_

/* the linear curve key, the curve and its helpers, kept out of game/a2d_bginfo.h so the rumble handles
 * (game/a2d_rumble.h) can play a LinearCurve without the course info blocks. */

#include "types.h"

/* One key of a linear curve, x ascending (the "static LinearCurveCP %s[%d] = {" dump of RumbleInfo_Print prints one
 * "x, y," line per key and stops at the key count LinearCurve::GetKeyCount returns). */
typedef struct LinearCurveCP {
    f32 x;
    f32 y;
} LinearCurveCP;
/* the curve between two neighbouring keys at x: their y interpolated linearly (LinearCurve::Eval's segment) */
extern "C" f32 LinearCurveCP_Lerp(const LinearCurveCP* a, const LinearCurveCP* b, f32 x);

/* A curve by reference: its keys and their count (RumbleInfo_GetByName(label), a2d_rumbleinfo.cpp's GetCurve(id), a CurveRumbleHandle's
 * curve: game/a2d_rumble.h, (time, power) keys). LinearCurveT is this template's structural name, as game/a2d_hermitcurve.h
 * HermitCurveT, whose members it has: GetKeyCount counts the keys of the x-ascending run, FindKey gives the last key at or below v in
 * it (-1 before the first key), Eval the curve's y at x = t: the end keys' y outside the keys, else the two keys around t interpolated.
 * The members' instances stand behind the first files that use them: GetKeyCount game/a2d_rumbleinfo.cpp, Eval and FindKey
 * game/a2d_rumblemgr.cpp. */
extern "C++" {
template <class CP>
struct LinearCurveT {
    CP* curve;
    s32 n;
    LinearCurveT() {}
    LinearCurveT(CP* c, s32 num) : curve(c), n(num) {}
    LinearCurveT(const LinearCurveT& o) : curve(o.curve), n(o.n) {}
    CP* keys() const { return curve; }
    const CP& operator[](s32 i) const { return curve[i]; }
    s32 size() const { return n; }
    s32 FindKey(f32 v) const;
    f32 Eval(f32 t) const;
    s32 GetKeyCount() const;
};

template <class CP>
f32 LinearCurveT<CP>::Eval(f32 t) const
{
    s32 i = FindKey(t);
    if (i < 0) {
        return curve[0].y;
    }
    if (i >= GetKeyCount() - 1) {
        return curve[GetKeyCount() - 1].y;
    }
    return LinearCurveCP_Lerp(&curve[i], &curve[i + 1], t);
}

template <class CP>
s32 LinearCurveT<CP>::GetKeyCount() const
{
    s32 i;
    for (i = 1; i < n; i++) {
        if (curve[i].x < curve[i - 1].x) {
            break;
        }
    }
    return i;
}

template <class CP>
s32 LinearCurveT<CP>::FindKey(f32 v) const
{
    s32 i;
    for (i = 0; i < n; i++) {
        if (i != 0 && curve[i - 1].x > curve[i].x) {
            break;
        }
        if (curve[i].x > v) {
            break;
        }
    }
    return i - 1;
}
}
typedef LinearCurveT<LinearCurveCP> LinearCurve;

extern "C" {
/* the envelope editor's key edits (WidgetRumble::Envelope, a2d_widgetrumble.cpp) */
u8 LinearCurve_InsertKey(LinearCurve* a, LinearCurveCP* k);
s32 LinearCurve_RemoveKey(LinearCurve* a, s32 idx);
s32 LinearCurve_RestoreKey(LinearCurve* c);
}

#endif
