#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "game/grlib.h"
#include "msl/runtime.h"
#include "game/dbmap.h"
#include "game/grcoll.h"
#include "game/lbdebug.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grzonecover.h"
#include "game/lbkdcoll.h"

/* one row per collision face kind */
#define DBZONE_KINDS 0x35
typedef void (*DbZoneFaceDraw)(HSD_GObj* gobj, s32 pass, s32 zoneId, s32 faceId, GXColor* colors);

/* face kinds (GrCollZoneFace::kind) */
u32 dbMapZoneFaceKinds[DBZONE_KINDS] = {
    0x00000000, 0x10000000, 0x00000001, 0x10000001, 0x20000000, 0x30000000,
    0x00000002, 0x10000002, 0x00000003, 0x10000003, 0x00000004, 0x02000004,
    0x10000004, 0x12000004, 0x00000005, 0x02000005, 0x00000006, 0x00000007,
    0x02000007, 0x04000007, 0x00000008, 0x00000009, 0x0000000A, 0x1000000A,
    0x0000000B, 0x0200000B, 0x0400000B, 0x0000000C, 0x0000000D, 0x0000000E,
    0x0000000F, 0x00000010, 0x00000011, 0x00000012, 0x00000013, 0x00000014,
    0x00000015, 0x00000016, 0x00000017, 0x00000018, 0x00000019, 0x0000001A,
    0x0200001A, 0x0000001B, 0x0000001C, 0x0000001D, 0x0000001E, 0x0000001F,
    0x00000020, 0x02000020, 0x00000021, 0x00000022, 0x00000023
};

/* translucent face colours (pass 2) */
GXColor dbMapZoneFaceColorsXlu[DBZONE_KINDS] = {
    { 0xB5, 0xB6, 0xAD, 0xC8 }, { 0x82, 0x82, 0x82, 0xC8 }, { 0x00, 0xB6, 0xAD, 0xC8 }, { 0x00, 0x82, 0x82, 0xC8 },
    { 0xDC, 0xDC, 0xDC, 0xC8 }, { 0x64, 0x64, 0x64, 0xC8 }, { 0xC0, 0x5A, 0x00, 0xC8 }, { 0x80, 0x3C, 0x00, 0xC8 },
    { 0xC0, 0x5A, 0x50, 0xC8 }, { 0x80, 0x3C, 0x50, 0xC8 }, { 0x00, 0xC8, 0xC8, 0xC8 }, { 0x00, 0x00, 0xC8, 0xC8 },
    { 0x00, 0x28, 0x28, 0xC8 }, { 0x00, 0x00, 0x28, 0xC8 }, { 0x00, 0x00, 0xFF, 0xC8 }, { 0x13, 0x13, 0x13, 0xC8 },
    { 0xFF, 0xFF, 0xFF, 0xC8 }, { 0x7C, 0xC5, 0x76, 0xC8 }, { 0x7C, 0xC5, 0x76, 0xC8 }, { 0x7C, 0xC5, 0x76, 0xC8 },
    { 0x7D, 0xC5, 0xB8, 0xC8 }, { 0x80, 0xFF, 0x00, 0xC8 }, { 0xFF, 0xFF, 0x80, 0xC8 }, { 0xC0, 0xC0, 0x80, 0xC8 },
    { 0xFF, 0x00, 0x00, 0xC8 }, { 0xFF, 0xB4, 0xB4, 0xC8 }, { 0x50, 0x00, 0x00, 0xC8 }, { 0xC6, 0x00, 0xFF, 0xC8 },
    { 0x50, 0x00, 0x76, 0xC8 }, { 0xEC, 0xA8, 0xFF, 0xC8 }, { 0x00, 0xFF, 0xFF, 0xC8 }, { 0x50, 0x50, 0x00, 0xC8 },
    { 0xFF, 0xAD, 0x37, 0xC8 }, { 0xFF, 0x98, 0xE5, 0xC8 }, { 0xFF, 0x00, 0xBF, 0xC8 }, { 0x2E, 0xB8, 0xFF, 0xC8 },
    { 0x14, 0x6A, 0x1A, 0xC8 }, { 0xFF, 0xC7, 0xF1, 0xC8 }, { 0x78, 0x00, 0x5A, 0xC8 }, { 0x00, 0x00, 0x96, 0xC8 },
    { 0x00, 0xFC, 0xFF, 0xC8 }, { 0xFB, 0xAC, 0xFC, 0xC8 }, { 0xC4, 0xFC, 0xAC, 0xC8 }, { 0xD7, 0xF3, 0xFF, 0xC8 },
    { 0xFF, 0xE3, 0xC1, 0xC8 }, { 0xB2, 0x93, 0x83, 0xC8 }, { 0xAA, 0xDE, 0x78, 0xC8 }, { 0xFF, 0xFF, 0xB9, 0xC8 },
    { 0xE3, 0x75, 0xE2, 0xC8 }, { 0xB3, 0x2D, 0xF8, 0xC8 }, { 0xFF, 0xFF, 0xFF, 0xC8 }, { 0xE3, 0xB9, 0x94, 0xC8 },
    { 0xF2, 0x0D, 0x6E, 0xC8 }
};

/* opaque face colours (pass 0) */
GXColor dbMapZoneFaceColors[DBZONE_KINDS] = {
    { 0xB5, 0xB6, 0xAD, 0xFF }, { 0x82, 0x82, 0x82, 0xFF }, { 0x00, 0xB6, 0xAD, 0xFF }, { 0x00, 0x82, 0x82, 0xFF },
    { 0xDC, 0xDC, 0xDC, 0xFF }, { 0x64, 0x64, 0x64, 0xFF }, { 0xC0, 0x5A, 0x00, 0xFF }, { 0x80, 0x3C, 0x00, 0xFF },
    { 0xC0, 0x5A, 0x50, 0xFF }, { 0x80, 0x3C, 0x50, 0xFF }, { 0x00, 0xC8, 0xC8, 0xFF }, { 0x00, 0x00, 0xC8, 0xFF },
    { 0x00, 0x28, 0x28, 0xFF }, { 0x00, 0x00, 0x28, 0xFF }, { 0x00, 0x00, 0xFF, 0xFF }, { 0x13, 0x13, 0x13, 0xFF },
    { 0xFF, 0xFF, 0xFF, 0xFF }, { 0x7C, 0xC5, 0x76, 0xFF }, { 0x7C, 0xC5, 0x76, 0xFF }, { 0x7C, 0xC5, 0x76, 0xFF },
    { 0x7D, 0xC5, 0xB8, 0xFF }, { 0x80, 0xFF, 0x00, 0xFF }, { 0xFF, 0xFF, 0x80, 0xFF }, { 0xC0, 0xC0, 0x80, 0xFF },
    { 0xFF, 0x00, 0x00, 0xFF }, { 0xFF, 0xB4, 0xB4, 0xFF }, { 0x50, 0x00, 0x00, 0xFF }, { 0xC6, 0x00, 0xFF, 0xFF },
    { 0x50, 0x00, 0x76, 0xFF }, { 0xEC, 0xA8, 0xFF, 0xFF }, { 0x00, 0xFF, 0xFF, 0xFF }, { 0x50, 0x50, 0x00, 0xFF },
    { 0xFF, 0xAD, 0x37, 0xFF }, { 0xFF, 0x98, 0xE5, 0xFF }, { 0xFF, 0x00, 0xBF, 0xFF }, { 0x2E, 0xB8, 0xFF, 0xFF },
    { 0x14, 0x6A, 0x1A, 0xFF }, { 0xFF, 0xC7, 0xF1, 0xFF }, { 0x78, 0x00, 0x5A, 0xFF }, { 0x00, 0x00, 0x96, 0xFF },
    { 0x00, 0xFC, 0xFF, 0xFF }, { 0xFB, 0xAC, 0xFC, 0xFF }, { 0xC4, 0xFC, 0xAC, 0xFF }, { 0xD7, 0xF3, 0xFF, 0xFF },
    { 0xFF, 0xE3, 0xC1, 0xFF }, { 0xB2, 0x93, 0x83, 0xFF }, { 0xAA, 0xDE, 0x78, 0xFF }, { 0xFF, 0xFF, 0xB9, 0xFF },
    { 0xE3, 0x75, 0xE2, 0xFF }, { 0xB3, 0x2D, 0xF8, 0xFF }, { 0xFF, 0xFF, 0xFF, 0xFF }, { 0xE3, 0xB9, 0x94, 0xFF },
    { 0xF2, 0x0D, 0x6E, 0xFF }
};

/* a kind's own drawer, NULL = the plain quad */
DbZoneFaceDraw dbMapZoneFaceDrawers[DBZONE_KINDS] = {
    NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, dbMapZoneDrawFaceNormal,
    NULL, dbMapZoneDrawFaceNormal, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, dbMapZoneDrawFaceMarked, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL
};

static inline s32 findKey(u32 key) {
    s32 i;
    for (i = 0; i < 0x35; i++) {
        if (key == dbMapZoneFaceKinds[i]) {
            return i;
        }
    }
    __assert("dbmapzone.c", 0x113, "0");
    return -1;
}

static inline GrGlobal* zoneGp(HSD_GObj* gobj) { return gobj->user_data; }
/* the drawer of the face kinds 0x02000004 / 0x12000004 (dbMapZoneFaceDrawers): a red disc at the face's centre, across
   its normal, with the zone's x scale as the radius */
void dbMapZoneDrawFaceNormal(HSD_GObj* gobj, s32 pass, s32 zoneId, s32 faceId, GXColor* colors)
{
    GrColl* coll = &zoneGp(gobj)->coll;
    GXColor c = { 0xFF, 0x00, 0x00, 0xFF };
    Vec3 pos;

    grcoll_GetZoneFaceCenter(coll, zoneId, faceId, &pos);
    dbMapDrawDisc(&pos, &coll->zone[zoneId].face[faceId].normal, &c, pass, grcoll_GetZoneScale(coll, zoneId)->x);
}

GXColor var_dbMapZoneDefaultColor = { 0, 0, 0, 255 };

GXColor var_dbMapZoneAmbient = { 128, 128, 128, 128 };

GXColor var_dbMapStageBoundsColor = { 155, 239, 149, 255 };

static inline u32 zoneFaceKindOf(GrColl* coll, s32 zoneId, s32 faceId)
{
    return coll->zone[zoneId].face[faceId].kind;
}

static inline Vec3* zoneFaceNormalOf(GrColl* coll, s32 zoneId, s32 faceId)
{
    return &coll->zone[zoneId].face[faceId].normal;
}

static inline Vec3* zoneFaceVtxOf(GrColl* coll, s32 zoneId, s32 faceId, s32 i)
{
    Vec3* v = coll->zone[zoneId].face[faceId].vtx[i];

    return v;
}

static inline void copyVec(Vec3* d, Vec3* s)
{
    *d = *s;
}

/* the plain quad of one zone face, in its kind's colour while the zone is running */
static inline void drawZoneFace(HSD_GObj* gobj, s32 zoneId, s32 faceId, GXColor* colors)
{
    GrColl* coll = &((GrGlobal*)gobj->user_data)->coll;
    GXColor* col;
    Vec3 quad[4];
    s32 i;
    u32 kind = zoneFaceKindOf(coll, zoneId, faceId);

    if (coll->zone[zoneId].enabled) {
        col = &colors[findKey(kind)];
    } else {
        col = &var_dbMapZoneDefaultColor;
    }
    for (i = 0; i < 4; i++) {
        copyVec(&quad[i], zoneFaceVtxOf(coll, zoneId, faceId, i));
    }
    dbDrawQuad(quad, zoneFaceNormalOf(coll, zoneId, faceId), col, &var_dbMapZoneAmbient);
}

/* the plain quad (the faces whose kind has this drawer in the table); face 0 also gets the zone marker */
void dbMapZoneDrawFaceMarked(HSD_GObj* gobj, s32 pass, s32 zoneId, s32 faceId, GXColor* colors)
{
    Vec3 pos;
    Vec3 dir;
    f32 scale;

    drawZoneFace(gobj, zoneId, faceId, colors);
    if (faceId == 0) {
        GXColor c = { 0x00, 0x93, 0x83, 0xFF };

        grGetEnemyZonePos(&pos, &scale);
        dir.x = 0.0f;
        dir.y = 1.0f;
        dir.z = 0.0f;
        dbMapDrawDisc(&pos, &dir, &c, pass, scale);
    }
}

static inline s32 zoneBoundFinite(Vec3* v)
{
    if (v->x >= 1.0e-5f || v->x <= -1.0e-5f ||
        v->y >= 1.0e-5f || v->y <= -1.0e-5f ||
        v->z >= 1.0e-5f || v->z <= -1.0e-5f) {
        return 0;
    }
    return 1;
}

static inline void drawZoneFaces(const HSD_GObj* cgobj, s32 zoneId, u32 pass, GXColor* colors)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        u32 kind = zoneFaceKindOf(&((GrGlobal*)cgobj->user_data)->coll, zoneId, i);
        if (dbMapZoneFaceDrawers[findKey(kind)] != NULL) {
            ((void (*)(HSD_GObj*, u32, s32, s32, GXColor*))dbMapZoneFaceDrawers[findKey(kind)])((HSD_GObj*)cgobj, pass, zoneId, i, colors);
        } else {
            drawZoneFace((HSD_GObj*)cgobj, zoneId, i, colors);
        }
    }
}

static inline void drawZoneBounds(HSD_GObj* gobj, s32 zoneId, u32 pass)
{
    GrColl* coll = &((GrGlobal*)gobj->user_data)->coll;
    Vec3 min;
    Vec3 max;
    Vec3 pos;

    grcoll_GetZoneTranslate(coll, zoneId, &pos);
    grcoll_GetZoneAxisZ(coll, zoneId, &min);
    grcoll_GetZoneAxisY(coll, zoneId, &max);
    grcoll_GetZoneScale(coll, zoneId);
    if (!zoneBoundFinite(&min) && !zoneBoundFinite(&max)) {
        dbMapDrawAxes(pass, &pos, &min, &max);
    }
}

void dbMapZoneDrawTranslucent(const HSD_GObj* cgobj, s32 zoneId, u32 pass)
{
    if (pass == 2) {
        drawZoneFaces(cgobj, zoneId, pass, dbMapZoneFaceColorsXlu);
    }
    drawZoneBounds((HSD_GObj*)cgobj, zoneId, pass);
}

void dbMapZoneDrawOpaque(const HSD_GObj* cgobj, s32 zoneId, u32 pass)
{
    if (pass == 0) {
        drawZoneFaces(cgobj, zoneId, pass, dbMapZoneFaceColors);
    }
    drawZoneBounds((HSD_GObj*)cgobj, zoneId, pass);
}

extern GXColor var_dbMapStageBoundsColor;

void dbMapZoneDrawAll(struct HSD_GObj* gobj, u32 pass) {
    Vec3 quad[4];
    Vec3 tmp1;
    Vec3 nrm;
    Vec3 tmp2;
    GrGlobal* p = ((HSD_GObj*)gobj)->user_data;
    s32 j;
    s32 i;
    GrData4* q;
    GXColor* col;
    s32 k;
    Vec3* v;
    Vec3* base;

    for (k = 0; k < p->coll.zone_num; k++) {
        dbMapZoneDrawOpaque(gobj, k, pass);
    }
    q = grGlobalP->data->stage_node;
    if (q != NULL) {
        base = &q->bounds_min;
        if (pass == 0) {
            for (i = 0; i < 6; i++) {
                col = &var_dbMapStageBoundsColor;
                nrm = *lbBoxGetFaceNormal(i);
                v = quad;
                for (j = 0; j < 4; j++) {
                    lbBoxGetFaceCorner(base, base + 1, i, j, v);
                    v++;
                }
                dbDrawQuad(quad, &nrm, col, &var_dbMapZoneAmbient);
                tmp1 = quad[0];
                quad[0] = quad[3];
                quad[3] = tmp1;
                tmp2 = quad[1];
                quad[1] = quad[2];
                quad[2] = tmp2;
                nrm.x *= (-1.0f);
                nrm.y *= (-1.0f);
                nrm.z *= (-1.0f);
                dbDrawQuad(quad, &nrm, col, &var_dbMapZoneAmbient);
            }
        }
    }
}

