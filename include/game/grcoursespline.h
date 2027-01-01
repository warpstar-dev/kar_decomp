#ifndef GAME_GRCOURSESPLINE_H
#define GAME_GRCOURSESPLINE_H

/* grcoursespline.c ("grcoursespline.c" asserts): the course splines of GrGlobal.connect_spl (game/grglobal.h) and the
 * course position lookups on them. */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct GrGlobal;
struct GrConnectSpl;
struct GrSplineData;
struct GrIdList;

/* the nearest-segment searches' result */
#define GrSearchSpline_Found 0

/* a course-spline position, the output of grFindCoursePosition (grcoursespline FindCoursePositionWithFallback): the
 * spline id (grGetConnectSpline), the course rate (courseRate0) and the spline parameter t (fed to
 * splArcLengthTangent). */
typedef struct CoursePos {
    s32 id;
    f32 rate;
    f32 t;
} CoursePos;

f32 grcoursespline_SumPathSegmentLengths(struct GrSplineData* pool, struct GrIdList* idx);
f32 grcoursespline_NormalizeSplineParamToCourse(struct GrConnectSpl* c, s32 id, f32 t);
void grcoursespline_BuildEndpointConnectionIds(struct GrGlobal* obj);
void grcoursespline_CollectConnectedCoursePaths(struct GrConnectSpl* g, s32 node, s32 goal, s32* path, s32* course_ct_num,
                                                   struct GrIdList* out, s32* course_ct_data_num);
void grcoursespline_BuildCoursePathList(struct GrGlobal* obj);
void grcoursespline_BuildCourseGraph(struct GrGlobal* obj);
void grcoursespline_Init(struct GrGlobal* obj);
void grcoursespline_InsertSegmentsIntoKdtree(struct GrGlobal* obj);
void grcoursespline_Destroy(struct GrGlobal* obj);
s32 grcoursespline_FindNearestEnabledSpline(struct GrGlobal* obj, Vec3* pos, s32 loop, f32* out);
void grcoursespline_SetSplineEnabled(struct GrGlobal* obj, s32 i, s32 val);
s32 grcoursespline_IsSplineEnabled(struct GrGlobal* obj, s32 i);
s32 grcoursespline_QueryNearestEnabledSegment(f32 lv, struct GrGlobal* obj, Vec3* pos, s32* outId, f32* outT, f32* dist);
s32 grcoursespline_ExpandNearestSegmentSearch(struct GrGlobal* obj, Vec3* pos, CoursePos* out, s32 from, s32 to, f32 range);
s32 grcoursespline_FindCoursePositionWithFallback(struct GrGlobal* obj, Vec3* pos, CoursePos* out);

struct GrGlobal;
void grInitSplines(struct GrGlobal* p);

struct GrGlobal;
void grDestroySplines(struct GrGlobal* p);

#endif
