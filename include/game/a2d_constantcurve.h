#ifndef _GAME_A2D_CONSTANTCURVE_H_
#define _GAME_A2D_CONSTANTCURVE_H_

/* The constant (step) curve: each key's y holds up to the next key; WidgetConstantCurveEdit edits such curves, and the item places of a course
 * are drawn from one (TopRideItem_SpawnTimed). HermitCurve, LinearCurve and this one each have a copy of the key count and the key search,
 * and here the copies come out among the list's template members (a2d_itemmgr.cpp): they are members of a class template, in the order
 * below. The template's name and its members' names are ours. */

#include "types.h"
#include "game/a2d_linearcurve.h"

extern "C++" {
template <class C>
struct Curve {
    C* curve;
    s32 n;
    Curve() {}
    Curve(C* c, s32 num) : curve(c), n(num) {}
    const C& operator[](s32 i) const { return curve[i]; }
    s32 FindKey(f32 x) const;               /* the index of the last key at or below x (-1 before the first key) */
    f32 Integrate(f32 a, f32 b) const;      /* the area under the curve from a to b; outside the keys the end keys' y holds */
    f32 Eval(f32 t) const;                  /* the y of the last key at or below t, the end keys' y outside the keys */
    s32 CountKeys() const;                  /* the length of the x-ascending run */
    /* the curve editor's edits, as HermitCurveT's (game/a2d_hermitcurve.h) */
    bool InsertKey(C& c);
    bool DeleteKey(s32 idx);
    bool SortKey();
};
typedef Curve<LinearCurveCP> ConstantCurve;

template <class C>
f32 Curve<C>::Eval(f32 t) const
{
    s32 i = FindKey(t);
    if (i < 0) {
        return curve[0].y;
    }
    if (i >= CountKeys() - 1) {
        return curve[CountKeys() - 1].y;
    }
    const C& key = curve[i];
    return key.y;
}

template <class C>
s32 Curve<C>::FindKey(f32 x) const
{
    s32 i;
    for (i = 0; i < n; i++) {
        if (i != 0 && curve[i - 1].x > curve[i].x) {
            break;
        }
        if (curve[i].x > x) {
            break;
        }
    }
    return i - 1;
}

template <class C>
f32 Curve<C>::Integrate(f32 a, f32 b) const
{
    s32 i = FindKey(a);
    s32 j = FindKey(b);
    f32 sum = 0.0f;
    if (i < 0) {
        i++;
        sum += curve[0].y * (curve[0].x - a);
    } else if (i >= CountKeys() - 1) {
        sum -= (a - curve[j].x) * curve[j].y;
    } else {
        const C& p = curve[i];
        f32 part = p.y * (a - p.x);
        sum -= part;
    }
    for (s32 k = i; k < j; k++) {
        sum += curve[k].y * (curve[k + 1].x - curve[k].x);
    }
    if (j < 0) {
        sum -= curve[0].y * (curve[0].x - b);
    } else if (j >= CountKeys() - 1) {
        sum += (b - curve[j].x) * curve[j].y;
    } else {
        const C& p = curve[j];
        f32 part = p.y * (b - p.x);
        sum += part;
    }
    return sum;
}
template <class C>
s32 Curve<C>::CountKeys() const
{
    s32 i;
    for (i = 1; i < n; i++) {
        if (curve[i].x < curve[i - 1].x) {
            break;
        }
    }
    return i;
}


template <class C>
bool Curve<C>::SortKey()
{
    s32 i = CountKeys();
    s32 j;
    s32 k;
    if (i >= n) {
        return false;
    }
    C t = curve[i];
    for (j = 0; j < i; j++) {
        if (curve[j].x > t.x) {
            break;
        }
    }
    for (k = i; k > j; k--) {
        curve[k] = curve[k - 1];
    }
    curve[j] = t;
    return true;
}

template <class C>
bool Curve<C>::DeleteKey(s32 idx)
{
    s32 i = CountKeys();
    u32 j;
    if (idx >= i - 1) {
        return false;
    }
    C t = curve[idx];
    for (j = idx; j < i - 1; j++) {
        curve[j] = curve[j + 1];
    }
    curve[i - 1] = t;
    return true;
}

template <class C>
bool Curve<C>::InsertKey(C& c)
{
    s32 i = CountKeys();
    u32 pos;
    u32 j;
    if (i >= n) {
        return false;
    }
    for (pos = 0; pos < i; pos++) {
        if (curve[pos].x > c.x) {
            break;
        }
    }
    for (j = n - 1; j > pos; j--) {
        curve[j] = curve[j - 1];
    }
    curve[pos] = c;
    return true;
}
}

#endif
