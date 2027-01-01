#ifndef _KAR_HSD_SPLINE_H_
#define _KAR_HSD_SPLINE_H_

#include <sysdolphin/baselib/forward.h>

#define SPLINE_LINEAR 0 /* HSD_Spline.type */

struct HSD_Spline {
    /*  +0 */ u8 type;
    /*  +2 */ s16 numcv;
    /*  +4 */ f32 tension;
    /*  +8 */ Vec3* cv;
    /*  +C */ f32 totalLength;
    /* +10 */ f32* segLength;
    /* +14 */ f32 (*segPoly)[5];
};

#ifdef __cplusplus
extern "C" {
#endif
f32 splGetHelmite(f32 fterm, f32 time, f32 p0, f32 p1, f32 d0, f32 d1);
void splGetSplinePoint(Vec3* p, HSD_Spline* spline, f32 u);
f32 splArcLengthGetParameter(HSD_Spline* spl, f32 arg1);
void splArcLengthPoint(Vec3* vec3, HSD_Spline* spline, f32 farg0);
void splArcLengthTangent(Vec3* p, HSD_Spline* spline, f32 u);


struct Vec3;
void splGetBSplinePoint(struct Vec3* p, struct Vec3* cp, f32 u);
f32 splArcLength(const f32* coeffs, f32 start, f32 result);

#ifdef __cplusplus
}
#endif

#endif
