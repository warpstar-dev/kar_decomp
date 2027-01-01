#ifndef _GAME_A2D_HERMITCURVE_H_
#define _GAME_A2D_HERMITCURVE_H_

/* the Hermite curve key and reference, split out of game/a2d_bginfo.h so the Kirby tuning block (game/a2d_kirby.h
 * KirbyHermitCurve) and the curve helpers' callers can use them without the course info blocks. */

#include "types.h"

/* One key of a Hermite curve, x ascending (HermitCurve::GetKeyCount counts the keys until x drops; WidgetHermitCurveEdit(.., 5)
 * edits 5). Type name from the RumbleHandle2 dump ("HermitCurveCP   RumbleHandle2::onCurve_[5] = {"). */
typedef struct HermitCurveCP {
    f32 x;
    f32 y;
    f32 z;
} HermitCurveCP;

/* A curve by reference: its keys and their count (HermitCurve below: the word of the WidgetHermitCurveEdit RTTI; HermitCurveT is this
 * template's structural name). GetKeyCount counts the keys of the x-ascending run, FindKey gives the last key at or below v in it (-1
 * before the first key), Eval the curve's y at x = t: the end keys' y outside the keys, else the Hermite blend of the two keys
 * around t. The members' instances stand behind game/a2d_gamemodenormal.cpp, the first file that evaluates a curve, in the order this
 * declaration order gives. Built on the stack around a KirbyHermitCurve's keys (n = 5), the rumble curves (a2d_rumblemgr.cpp) or the
 * stick response tables (AutoRepeat::GetStickX / GetStickY, n = 3); WidgetHermitCurveEdit::Graph's keys
 * (game/a2d_curveedit.h HermitCurveKeys) start with one. The counterpart of game/a2d_bginfo.h LinearCurve. */
extern "C" f32 HermitCurveCP_Eval(const HermitCurveCP* a, const HermitCurveCP* b, f32 t);
extern "C" f32 HermitCurveCP_EvalSlope(const HermitCurveCP* a, const HermitCurveCP* b, f32 t);

extern "C++" {
/* the number of elements of an array */
template <class T, s32 N>
inline s32 countof(T (&)[N]) { return N; }

template <class CP>
struct HermitCurveT {
    CP* key;
    s32 n;
    HermitCurveT() {}
    HermitCurveT(CP* k, s32 count) : key(k), n(count) {}
    CP* keys() const { return key; }
    const CP& operator[](s32 i) const { return key[i]; }
    s32 FindKey(f32 v) const;
    f32 Eval(f32 t) const;
    f32 EvalSlope(f32 t) const;             /* the curve's slope at x = t, 0 outside the keys */
    s32 GetKeyCount() const;
    /* the curve editors' edits: the keys in use are the ascending run at the front. SortKey sorts the first key behind the run back in,
     * DeleteKey moves key idx out of the run, InsertKey inserts c in order; true when they did something */
    bool InsertKey(CP& c);
    bool DeleteKey(s32 idx);
    bool SortKey();
};

template <class CP>
f32 HermitCurveT<CP>::Eval(f32 t) const
{
    s32 i = FindKey(t);
    if (i < 0) {
        return key[0].y;
    }
    if (i >= GetKeyCount() - 1) {
        return key[GetKeyCount() - 1].y;
    }
    return HermitCurveCP_Eval(&key[i], &key[i + 1], t);
}

template <class CP>
f32 HermitCurveT<CP>::EvalSlope(f32 t) const
{
    s32 i = FindKey(t);
    if (i < 0 || GetKeyCount() - 1 <= i) {
        return 0.0f;
    }
    return HermitCurveCP_EvalSlope(&key[i], &key[i + 1], t);
}

template <class CP>
s32 HermitCurveT<CP>::GetKeyCount() const
{
    s32 i;
    for (i = 1; i < n; i++) {
        if (key[i].x < key[i - 1].x) {
            break;
        }
    }
    return i;
}

template <class CP>
s32 HermitCurveT<CP>::FindKey(f32 v) const
{
    s32 i;
    for (i = 0; i < n; i++) {
        if (i != 0 && key[i - 1].x > key[i].x) {
            break;
        }
        if (key[i].x > v) {
            break;
        }
    }
    return i - 1;
}


template <class CP>
bool HermitCurveT<CP>::SortKey()
{
    s32 i = GetKeyCount();
    s32 j;
    s32 k;
    if (i >= n) {
        return false;
    }
    CP t = key[i];
    for (j = 0; j < i; j++) {
        if (key[j].x > t.x) {
            break;
        }
    }
    for (k = i; k > j; k--) {
        key[k] = key[k - 1];
    }
    key[j] = t;
    return true;
}

template <class CP>
bool HermitCurveT<CP>::DeleteKey(s32 idx)
{
    s32 i = GetKeyCount();
    u32 j;
    if (idx >= i - 1) {
        return false;
    }
    CP t = key[idx];
    for (j = idx; j < i - 1; j++) {
        key[j] = key[j + 1];
    }
    key[i - 1] = t;
    return true;
}

template <class CP>
bool HermitCurveT<CP>::InsertKey(CP& c)
{
    s32 i = GetKeyCount();
    u32 pos;
    u32 j;
    if (i >= n) {
        return false;
    }
    for (pos = 0; pos < i; pos++) {
        if (key[pos].x > c.x) {
            break;
        }
    }
    for (j = n - 1; j > pos; j--) {
        key[j] = key[j - 1];
    }
    key[pos] = c;
    return true;
}
}
typedef HermitCurveT<HermitCurveCP> HermitCurve;

/* the key count of a key array */
inline s32 countOf(HermitCurveCP* key, s32 n)
{
    HermitCurve s;
    s.key = key;
    s.n = n;
    return s.GetKeyCount();
}

extern "C" {
/* the curve between two neighbouring keys at x = t: the cubic Hermite blend of their y with their z as slopes (HermitCurveCP_Eval,
 * HermitCurve::Eval's segment) and the same blend spelled out (HermitCurveCP_EvalSlope, HermitCurve::EvalSlope's segment) */
f32 HermitCurveCP_Eval(const HermitCurveCP* a, const HermitCurveCP* b, f32 t);
f32 HermitCurveCP_EvalSlope(const HermitCurveCP* a, const HermitCurveCP* b, f32 t);
/* the cubic Hermite blend at t of point p0 / tangent m0 to point p1 / tangent m1 */
f32 FL_Hermite(f32 t, const f32* p0, const f32* m0, const f32* p1, const f32* m1);
}

#endif
