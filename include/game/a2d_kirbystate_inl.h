#ifndef _GAME_A2D_KIRBYSTATE_INL_H_
#define _GAME_A2D_KIRBYSTATE_INL_H_

/*
 * What the files of the Kirby's states (game/a2d_kirbystate.h) calculate with: quantities in their units, vectors by value, the
 * blended tuning values, the anim sets. The functions are inlines without a symbol; their names are ours. How deep they stand in
 * each other and which of them take their values by reference is measured: it decides the registers and stack slots of the callers.
 */

#include "game/a2d_kirby.h"
#include "game/a2d_unit.h"
#include "game/a2d_math.h"
#include "game/a2d_effect.h"
#include "game/fl_jobj.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"

/* quantities in their units (game/a2d_unit.h) */
static inline F32ValueOut operator*(F32Value a, f32 s) { return F32ValueOut(a.v * s); }
static inline F32ValueOut operator+(F32Value a, F32Value b) { return F32ValueOut(a.v + b.v); }
static inline void operator*=(f32& a, F32Value b) { a *= b.v; }
static inline void operator+=(f32& a, F32Value b) { a += b.v; }
static inline void operator+=(F32Value& a, F32Value b) { a.v += b.v; }
static inline void operator-=(F32Value& a, F32Value b) { a.v -= b.v; }
static inline bool operator==(const F32Value& a, F32Value b) { return a.v == b.v; }
static inline bool operator!=(const F32Value& a, F32Value b) { return a.v != b.v; }
static inline bool operator>(const F32Value& a, F32Value b) { return a.v > b.v; }
static inline bool operator<(const F32Value& a, F32Value b) { return a.v < b.v; }
static inline bool operator>=(const F32Value& a, F32Value b) { return a.v >= b.v; }
static inline bool lessThan(f32 a, F32Value b) { return a < b.v; }
static inline bool atLeast(f32 a, F32Value b) { return a >= b.v; }
static inline bool less(const F32Value& a, F32Value b) { return a.v < b.v; }
static inline const F32Value& lesser(const F32Value& a, const F32Value& b) { return less(b, a) ? b : a; }
static inline const F32Value& greater(const F32Value& a, const F32Value& b) { return less(a, b) ? b : a; }
static inline const F32Value& min(const F32Value& a, const F32Value& b) { return lesser(a, b); }
static inline const F32Value& max(const F32Value& a, const F32Value& b) { return greater(a, b); }
static inline f32 get(F32Value u) { return u.v; }
static inline f32 mul(const F32Value& a, F32Value b) { return a.v * b.v; }
static inline f32 mulU(f32 a, F32Value b) { return a * b.v; }
static inline f32 mulDiv(f32 a, f32 m, f32 d) { return a * m / d; }
/* the value handed on as it is: the call makes it an inline's result, which gets its register after the function's own variables */
static inline f32 value(f32 x) { return x; }
static inline const Vec3& ref(const Vec3& v) { return v; }

static inline F32Value& set(F32Value& a, const F32Value& b) { a.v = b.v; return a; }

/* a stored quantity as a number of its unit */
static inline f32 inM(const F32Value& x) { return x.v / unitM(); }
static inline f32 inM(const KirbyScalar& x) { return x.v / unitM(); }
static inline f32 inFrames(const F32Value& x) { return x.v / unitFrame(); }
static inline f32 inPerFrame(const F32Value& x) { return x.v / unitPerFrame(); }
static inline f32 inMPerFrame(f32 x) { return x / unitMPerFrame(); }
static inline f32 inKmPerHour(const F32Value& x) { return x.v / unitKmPerHour(); }
static inline f32 inPercent(const F32Value& x) { return x.v / unitPercent(); }
static inline f32 inRev(const F32Value& x) { return x.v / unitRev(); }
static inline f32 inScalar(f32 x) { return x / unitScalar(); }

static inline Vec operator+(Vec a, const Vec& b) { PSVECAdd(&a, &b, &a); return a; }
static inline Vec operator-(Vec a, const Vec& b) { PSVECSubtract(&a, &b, &a); return a; }
static inline Vec operator*(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }
static inline Vec& operator+=(Vec& a, Vec b) { PSVECAdd(&a, &b, &a); return a; }
static inline Vec& operator-=(Vec& a, const Vec& b) { PSVECSubtract(&a, &b, &a); return a; }
static inline Vec cross(Vec a, const Vec& b) { PSVECCrossProduct(&a, &b, &a); return a; }
static inline f32 dot(const Vec& a, const Vec& b) { return PSVECDotProduct(&a, &b); }
static inline f32 vecMag(Vec v) { return PSVECMag(&v); }
static inline Vec normalize(Vec a) { PSVECNormalize(&a, &a); return a; }

/* <cmath> */
static inline f32 pow(f32 x, f32 y) { return pow((f64)x, (f64)y); }
static inline f32 atan2(f32 y, f32 x) { return atan2((f64)y, (f64)x); }

/* the angle whose cosine is d */
static inline f32 angleOf(f32 d)
{
    if (d >= 1.0f) {
        return 0.0f;
    } else if (d <= -1.0f) {
        return 3.1415927f;
    }
    return acos(d);
}

static inline void rotate(Vec3* v, const Vec& axis, f32 a)
{
    Mtx m;
    PSMTXRotAxisRad(m, &axis, a);
    PSMTXMultVec(m, v, v);
}

/* the rider's handicap and boost, which every tuning value is read with */
static inline f32 handicap(KirbyWork* w) { return w->owner->GetHandicap(); }
static inline f32 handicapClamped(KirbyWork* w) { return w->owner->GetHandicapClamped(); }
static inline f32 boost(KirbyWork* w) { return w->owner->GetBoost(); }

/* the value of a (boost off, boost on, handicap) triple */
static inline f32 blendTriple(f32* c, f32 handicap, f32 boost)
{
    f32 a = FL_Lerp(c[0], c[1], boost);
    f32 b = FL_Lerp(c[2], c[2], boost);
    return FL_Lerp(a, b, handicap);
}
static inline f32 blend(f32* c, f32 handicap, f32 boost) { return blendTriple(c, handicap, boost); }

/* a display mode and no colour; stopFlash also ends the colour anim */
static inline void setDisplay(KirbyWork* work, s32 mode)
{
    work->display.mode = mode;
    work->display.color.r = work->display.color.g = work->display.color.b = work->display.color.a = 0;
}
static inline void setColor(KirbyWork* work, GXColor color)
{
    work->display.color.r = color.r;
    work->display.color.g = color.g;
    work->display.color.b = color.b;
    work->display.color.a = color.a;
}
static inline void stopFlash(KirbyWork* work)
{
    setDisplay(work, 0);
    work->display.colorAnim.script = 0;
    work->display.colorAnim.pos = 0;
    work->display.colorAnim.wait = 0;
    work->display.colorAnim.loopPos = 0;
    work->display.colorAnim.loopCount = 0;
    work->display.colorAnim.var_paused = 0;
    work->display.colorAnim.looping = 0;
}

/* starts one of the Kirby's colour anims */
static inline void flash(KirbyWork* work, s32 anim, s32 mode = 1)
{
    work->display.mode = mode;
    work->display.color.r = work->display.color.g = work->display.color.b = work->display.color.a = 0;
    KirbyColorAnim_Start(&work->display.colorAnim, anim);
}

/* ends the handle's effect and starts another */
static inline void restartEffect(EffectHandle* handle, s32 id, s32 mode, void* joint, Vec3* pos)
{
    EffectHandle_Kill(handle, 0);
    EffectHandle_Set(handle, id, mode, joint, pos, 0);
}

/* the same at a point */
static inline void setEffect(EffectHandle* handle, s32 id, Vec3 pos) { EffectHandle_Set(handle, id, 3, 0, &pos, 0); }
static inline void restartEffectAt(EffectHandle* handle, s32 id, Vec3 pos) { EffectHandle_Kill(handle, 0); setEffect(handle, id, pos); }

/* the Kirby as every state draws it: not in every other frame of a blink */
static inline void drawKirby(KirbyWork*& work)
{
    if (work->blink_time == 0 || (work->blink_time & 1)) {
        work->newArrow->flags |= 0x10;
        work->model->disp();
        if (work->land_frame < 14) {
            work->ob2500->disp();
        }
    }
}

/* puts the found anim set back on its joint, from frame 0 */
static inline void restart(FL_JObjAnimSubTreeFind* a)
{
    HSD_JObjAddAnimAll(a->jobj, a->ajoint, a->mjoint, a->sjoint);
    HSD_JObjReqAnimAll(a->jobj, 0.0f);
}

/* the set plays at rate and loops */
static inline void setRate(FL_JObjAnimSubTreeFind* a, f64 rate)
{
    HSD_ForeachAnim(a->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, rate);
    HSD_ForeachAnim(a->jobj, 6, 0xFFFF, HSD_AObjSetFlags, 3, AOBJ_LOOP);
}

#endif
