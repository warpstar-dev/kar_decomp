#ifndef _GAME_LBSPLINE_H_
#define _GAME_LBSPLINE_H_

/*
 * lbspline (0x8006B048-0x8006C66C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_Spline;
f32 splArcLengthSquareDistance(struct HSD_Spline* spl, Vec3* p, f32 u);
void splGetCtPoint(struct HSD_Spline* spline, s32 i, Vec3* out);
void splCalcSegPoly(f32* coeffs, struct HSD_Spline* spl, s32 idx);
f32 splArcLengthForwardDistance(struct HSD_Spline* spl, s32 loop, f32 a, f32 b);
f32 splArcLengthDistance(struct HSD_Spline* spl, s32 loop, f32 a, f32 b);
f32 splArcLengthAdvance(struct HSD_Spline* spl, s32 loop, s32 arg2, f32 a, f32 b);
void splCalcSegPoly(f32* coeffs, HSD_Spline* spl, s32 idx);

f32 splArcLengthNearestParameter(struct HSD_Spline* spl, Vec3* pos, s32 loop);

struct HSD_Spline;
f32 splArcLengthNearestPoint(struct HSD_Spline* spl, struct Vec3* pt, struct Vec3* out, s32 arg);
struct HSD_Spline;
void splScale(struct HSD_Spline* sp, f32 scale);

#endif
