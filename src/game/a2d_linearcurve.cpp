#include "types.h"
#include "game/a2d_bginfo.h"

/* the first key whose x drops below its predecessor's (n when the keys ascend) */
static inline s32 findUnsorted(LinearCurve* c)
{
    s32 i;
    for (i = 1; i < c->n; i++) {
        if (c->curve[i].x < c->curve[i - 1].x) {
            break;
        }
    }
    return i;
}

s32 LinearCurve_RestoreKey(LinearCurve* c)
{
    s32 i;
    s32 j;
    s32 k;
    LinearCurveCP* q;

    i = findUnsorted(c);
    if (i >= c->n) {
        return 0;
    }
    q = c->curve;
    LinearCurveCP t = q[i];
    for (j = 0; j < i; q++, j++) {
        if (q->x > t.x) {
            break;
        }
    }
    for (k = i; k > j; k--) {
        c->curve[k] = c->curve[k - 1];
    }
    c->curve[j] = t;
    return 1;
}

s32 LinearCurve_RemoveKey(LinearCurve* a, s32 idx)
{
    s32 i;
    u32 j;

    i = findUnsorted(a);
    if (idx >= i - 1) {
        return 0;
    }
    LinearCurveCP t = a->curve[idx];
    for (j = idx; j < i - 1; j++) {
        a->curve[j] = a->curve[j + 1];
    }
    a->curve[i - 1] = t;
    return 1;
}

/* the first key whose x drops below its predecessor's (n when the keys ascend) */
static inline s32 findFree(LinearCurve* a, s32 n) {
    s32 i;
    for (i = 1; i < n; i++) {
        if (a->curve[i].x < a->curve[i - 1].x) {
            break;
        }
    }
    return i;
}

u8 LinearCurve_InsertKey(LinearCurve* a, LinearCurveCP* k) {
    s32 i;
    u32 pos;
    u32 j;
    s32 n = a->n;

    i = findFree(a, n);
    if (i >= n) {
        return 0;
    }
    for (pos = 0; pos < i; pos++) {
        if (a->curve[pos].x > k->x) {
            break;
        }
    }
    for (j = n - 1; j > pos; j--) {
        a->curve[j] = a->curve[j - 1];
    }
    a->curve[pos] = *k;
    return 1;
}
