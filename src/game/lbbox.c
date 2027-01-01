/* The six faces of an axis-aligned box given by its minimum and maximum corner: normals and corner points. */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/lbkdcoll.h"

static Vec3 lbBoxFaceNormals[6] = {
    { 0.0f, 1.0f, 0.0f },
    { 0.0f, -1.0f, 0.0f },
    { -1.0f, 0.0f, 0.0f },
    { 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, -1.0f },
};

/* the corner numbers of each face, in drawing order */
static s32 lbBoxFaceCorners[6][4] = {
    { 4, 5, 6, 7 },
    { 0, 3, 2, 1 },
    { 1, 2, 6, 5 },
    { 0, 4, 7, 3 },
    { 2, 3, 7, 6 },
    { 0, 1, 5, 4 },
};

/* x, y, z of each corner: 0 = from the first point, 1 = from the second */
static s32 lbBoxCornerSides[8][3] = {
    { 0, 0, 0 },
    { 1, 0, 0 },
    { 1, 0, 1 },
    { 0, 0, 1 },
    { 0, 1, 0 },
    { 1, 1, 0 },
    { 1, 1, 1 },
    { 0, 1, 1 },
};

Vec3* lbBoxGetFaceNormal(s32 face) {
    return &lbBoxFaceNormals[face];
}

void lbBoxGetFaceCorner(Vec3* a, Vec3* b, s32 face, s32 corner, Vec3* out) {
    out->x = lbBoxCornerSides[lbBoxFaceCorners[face][corner]][0] == 0 ? a->x : b->x;
    out->y = lbBoxCornerSides[lbBoxFaceCorners[face][corner]][1] == 0 ? a->y : b->y;
    out->z = lbBoxCornerSides[lbBoxFaceCorners[face][corner]][2] == 0 ? a->z : b->z;
}
