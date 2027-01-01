#ifndef _GAME_A2D_UNIT_H_
#define _GAME_A2D_UNIT_H_

/*
 * The physical units of the a2d tuning values (C++ only). Every tuned number is multiplied by the factor of its unit, built from
 * a2d_math.h's UnitPow helpers as time ^ a * (length ^ b * 1): a frame is 1/60 s, an hour 3600 s, a kilometre 1000 m. The
 * comment behind a factor is the unit's label in the tuning menus and dumps (KirbyPerform_Print and the like); the three without
 * a label are read off the exponents. unit<Name>() is the factor, Unit<Name> the by-value scalar built from a number in that
 * unit. The names follow the units (no binary name).
 */

#include "types.h"
#include "game/a2d_math.h"
#include "game/a2d_sound.h" /* F32Value */

static inline f32 unitDeg() { return 0.017453292f * (UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* [deg] */
static inline f32 unitPercent() { return 0.01f * (UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* [%] */
static inline f32 unitPercentPerSec() { return 0.01f * (UnitPow<-1>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* [%/s] */
static inline f32 unitDegPerSec() { return 0.017453292f * (UnitPow<-1>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* [deg/s] */
static inline f32 unitKmPerHour() { f32 unit = 1.0f; return unit * (UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(1.0f))); } /* [km/h] */
static inline f32 unitMPerFrame() { f32 unit = 1.0f; return unit * (UnitPow<-1>(0.016666668f) * (UnitPow<1>(1.0f) * UnitPow<0>(1.0f))); } /* [m/f] */
static inline f32 unitFrame() { f32 unit = 1.0f; return unit * (UnitPow<1>(0.016666668f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* [f] */
static inline f32 unitPerFrame() { f32 unit = 1.0f; return unit * (UnitPow<-1>(0.016666668f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* no label: 1 / frame */
static inline f32 unitScalar() { f32 unit = 1.0f; return unit * (UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* no label: a plain number */
static inline f32 unitMPerSecSq() { f32 unit = 1.0f; return unit * (UnitPow<-2>(1.0f) * (UnitPow<1>(1.0f) * UnitPow<0>(1.0f))); } /* [m/s/s] */
static inline f32 unitPerM() { f32 unit = 1.0f; return unit * (UnitPow<0>(1.0f) * (UnitPow<-1>(1.0f) * UnitPow<0>(1.0f))); } /* [1/m] */
static inline f32 unitSec() { f32 unit = 1.0f; return unit * (UnitPow<1>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* [s] */
static inline f32 unitPerSec() { f32 unit = 1.0f; return unit * (UnitPow<-1>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* [/s] */
static inline f32 unitCubicMPerSecSq() { f32 unit = 1.0f; return unit * (UnitPow<-2>(1.0f) * (UnitPow<3>(1.0f) * UnitPow<0>(1.0f))); } /* [m*m*m/s/s] */
static inline f32 unitM() { f32 unit = 1.0f; return unit * (UnitPow<0>(1.0f) * (UnitPow<1>(1.0f) * UnitPow<0>(1.0f))); } /* [m] */
static inline f32 unitRev() { return 6.2831855f * (UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* no label: a whole turn, 2 pi rad */
static inline f32 unitRpm() { return 6.2831855f * (UnitPow<-1>(60.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f))); } /* [rpm] turns per minute */

struct UnitDeg : F32Value { UnitDeg(f32 x) { v = x * unitDeg(); } };
struct UnitPercent : F32Value { UnitPercent(f32 x) { v = x * unitPercent(); } };
struct UnitPercentPerSec : F32Value { UnitPercentPerSec(f32 x) { v = x * unitPercentPerSec(); } };
struct UnitDegPerSec : F32Value { UnitDegPerSec(f32 x) { v = x * unitDegPerSec(); } };
struct UnitKmPerHour : F32Value { UnitKmPerHour(f32 x) { v = x * unitKmPerHour(); } };
struct UnitMPerFrame : F32Value { UnitMPerFrame(f32 x) { v = x * unitMPerFrame(); } };
struct UnitFrame : F32Value { UnitFrame(f32 x) { v = x * unitFrame(); } };
struct UnitPerFrame : F32Value { UnitPerFrame(f32 x) { v = x * unitPerFrame(); } };
struct UnitScalar : F32Value { UnitScalar(f32 x) { v = x * unitScalar(); } };
struct UnitMPerSecSq : F32Value { UnitMPerSecSq(f32 x) { v = x * unitMPerSecSq(); } };
struct UnitPerM : F32Value { UnitPerM(f32 x) { v = x * unitPerM(); } };
struct UnitSec : F32Value { UnitSec(f32 x) { v = x * unitSec(); } };
struct UnitPerSec : F32Value { UnitPerSec(f32 x) { v = x * unitPerSec(); } };
struct UnitCubicMPerSecSq : F32Value { UnitCubicMPerSecSq(f32 x) { v = x * unitCubicMPerSecSq(); } };
struct UnitM : F32Value { UnitM(f32 x) { v = x * unitM(); } };
struct UnitRev : F32Value { UnitRev(f32 x) { v = x * unitRev(); } };
struct UnitRpm : F32Value { UnitRpm(f32 x) { v = x * unitRpm(); } };

/* the absolute value of a quantity; U the unit its limit 0 is given in, with the factor to the stored one as a constant. The instances
 * stand in the first files that use them: MPerFrame game/a2d_kirby.cpp, DegreeUnit and KmPerHourUnit game/a2d_kirbynormal.cpp. */
struct MPerFrame { static inline f32 unit() { return 59.999996f; } };
struct DegreeUnit { static inline f32 unit() { return 0.017453292f; } };
struct KmPerHourUnit { static inline f32 unit() { return 0.2777778f; } };
static inline BOOL FL_AbsGe(f32 a, F32Value w)
{
    return a >= w.v;
}
static inline const f32* FL_AbsRef(const f32* x, f32 lim)
{
    f32 t;
    F32Value w;
    w.v = lim;
    return FL_AbsGe(*x, w) ? x : (t = -*x, &t);
}
template <class U>
inline f32 FL_InUnit(f32 x)
{
    F32Value plain;
    plain.v = x;
    F32ValueOut v(plain);
    return v.v * U::unit();
}
template <class U>
F32ValueResult FL_Abs(F32Value in)
{
    F32ValueResult out;
    out.v = *FL_AbsRef(&in.v, FL_InUnit<U>(0.0f));
    return out;
}

#endif
