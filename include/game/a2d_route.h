#ifndef _GAME_A2D_ROUTE_H_
#define _GAME_A2D_ROUTE_H_

/*
 * ResultRoute (vtable __vt__11ResultRoute): one point of the course Route (Singleton<Route>), built on
 * the stack and read by value: +0x04 pos, +0x10/+0x14 the query (lateral offset, distance), +0x18
 * height, +0x1C dir, +0x28 width, +0x2C bank, +0x30 segment index, +0x34 the segment.
 *   __ct__11ResultRouteFRC3Vec     project a world position onto the route
 *   __ct__11ResultRouteFff  the route point at (lateral offset, distance along the route; wraps)
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

extern "C" {
void Route_GetGoalPos(void* unused, struct FL_JObj* obj, Vec3* p0, Vec3* p1);
void Route_GetStartPos(const struct Route* route, s32 idx, Vec3* pos, Vec3* dir);
/* does the move p -> q cross the goal line: 1 one way, -1 the other way, 0 not; out1 / out2 the distances of p and q from it when 1, else 0 */
s32 Route_CrossGoalLine(const struct Route* self, struct Vec* p, const struct Vec& q, f32* out1, f32* out2);
}

#endif
