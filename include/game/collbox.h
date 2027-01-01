#ifndef _GAME_COLLBOX_H_
#define _GAME_COLLBOX_H_

#include "game/kar_vec.h"

/*
 * the axis-aligned bounding box of the collision geometry (0x1C; no RTTI name, the name is its units' own):
 * a valid flag (set once it holds a point) and the min / max corners.  Every collision triangle starts with its own
 * (CollDObjDesc::Tri), CollDObjDesc::box bounds them all (CollDObjDesc's ctor merges them with Box_Merge), the segment query
 * (T_80385FA0's ctor, game/colldobjdesc.h) tests a swept box against both; WidgetCourse::Map::box (game/a2d_widgetcourse.h) bounds the route.
 * Its operations, C definers 0x80384F70-0x8038528C, follow; then the triangle itself.
 */
typedef struct Box {
    u8 valid;
    /* the default ctor of Vec zeroes the corners and a new box is empty:
     * the inlined Box() is the `valid = 0; min = max = 0` head of Tri's ctor (vector<Tri>::assign) */
    Vec min;
    Vec max;
    Box() : valid(0) {}
    ~Box() {}   /* trivial; it makes a Tri temporary a cleanup object (vector<Tri>::assign) */
} Box;

extern "C" {
Box* Box_AddPoint(Box* a, const Vec3* b);   /* grow by a point (the first point sets both corners and valid) */
void Box_Merge(Box* dst, Box* src);    /* grow by another box (unless src is empty; an empty dst takes src) */
Box* Box_Expand(Box* s, f32 f);     /* pad by f on every side */
u8 Box_Overlaps(const Box* a, const Box* b);     /* overlap test (strict, x / z / y) */
}

/* a collision triangle's vertex (0x18) */
typedef struct Vert {
    Vert();     /* zeroes p */
    Vec p;    /* 0x00 position */
    const struct HSD_VtxDescList* desc;  /* 0x0C the face corner's attribute list (game/pobjdesc.h PObjDescVertex::desc) */
    const u8* dl_addr;    /* the face corner's PObjDescVertex::dl_addr */
    u8 corner;  /* the first vertex at its position on an open or folded edge (CollDObjDesc's ctor's outline list): the
                 * segment query (T_80385FA0's ctor) tests a sphere around it only when set */
    u8 edge;    /* the vertex starts an open or folded edge (CollDObjDesc's ctor: no twin edge, or the two faces fold) */
} Vert;

/* a collision triangle (0x70; CollDObjDesc::Tri: CollDObjDesc's ctor builds them from the DObj's faces) */
typedef struct Tri {
    Box box;    /* 0x00 its own bounds */
    Vert v[3];  /* 0x1C */
    Vec n;    /* 0x64 the face normal */
    inline Tri(const struct Face& face);   /* from a decoded face (game/pobjdesc.h): vector<Tri>::assign's temporaries */
    void DrawTri() const;            /* the debug draw of its outline, the corners pushed out along n */
} Tri;

/* an edge of a triangle (0xC): its two end vertices and the face normal; the element of CollDObjDesc's ctor's open-edge
 * list (std::list<Edge>, msl/list_t.h; game/a2d_colldobjdesc.cpp) */
typedef struct Edge {
    Vert* a;
    Vert* b;
    Vec3* n;
    Edge(Vert* pa, Vert* pb, Vec3* pn) : a(pa), b(pb), n(pn) {}
} Edge;

/* vector<Tri> (CollDObjDesc::tris) is C++ only: Vector<Tri>, game/colldobjdesc.h */

#endif
