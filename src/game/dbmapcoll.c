#include "types.h"
#include "game/dbmap.h"
#include "game/lbdebug.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/lobj.h"
#include "game/grcoll.h"
#include "game/grlib.h"

typedef void (*TUDrawFn)(void*, s32, u32);
GXColor var_dbMapCollMaterialColors[47] = {{0x75, 0x4C, 0x24, 0xFF}, {0xF1, 0xDB, 0xC5, 0xFF}, {0xFF, 0xF2, 0x00, 0xFF}, {0x00, 0xA6, 0x51, 0xFF}, {0x09, 0x5C, 0x32, 0xFF}, {0xB6, 0xB6, 0xAB, 0xFF}, {0x61, 0x61, 0x5F, 0xFF}, {0xD7, 0xFB, 0xFE, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xE5, 0xBC, 0xA7, 0xFF}, {0xC8, 0xBC, 0xA7, 0xFF}, {0xA0, 0x86, 0x66, 0xFF}, {0x73, 0x5C, 0x4D, 0xFF}, {0xE7, 0x93, 0x65, 0xFF}, {0xFF, 0x00, 0x00, 0xFF}, {0xAF, 0xFF, 0x99, 0xFF}, {0xEF, 0xFF, 0xEF, 0xFF}, {0x4F, 0x4F, 0x40, 0xFF}, {0x00, 0x80, 0xFF, 0xFF}, {0x60, 0x60, 0x60, 0xFF}, {0x4C, 0x28, 0x5F, 0xFF}, {0xCA, 0xC5, 0x9A, 0xFF}, {0x8D, 0x8D, 0x8D, 0xFF}, {0xE7, 0x6D, 0x00, 0xFF}, {0xFF, 0xC8, 0xC8, 0xFF}, {0x16, 0x55, 0xA4, 0xFF}, {0x50, 0x50, 0x00, 0xFF}, {0xFF, 0x00, 0x00, 0xFF}, {0x00, 0x00, 0xFF, 0xFF}, {0x00, 0x00, 0xFF, 0xFF}, {0xFF, 0x9A, 0x2E, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0x59, 0x4A, 0x3B, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0x59, 0x4A, 0x3B, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0x59, 0x4A, 0x3B, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}, {0xE8, 0x7A, 0x04, 0xFF}};
GXColor dbMapCollMaterialColorsTranslucent[47] = {{0x75, 0x4C, 0x24, 0xC8}, {0xF1, 0xDB, 0xC5, 0xC8}, {0xFF, 0xF2, 0x00, 0xC8}, {0x00, 0xA6, 0x51, 0xC8}, {0x09, 0x5C, 0x32, 0xC8}, {0xB6, 0xB6, 0xAB, 0xC8}, {0x61, 0x61, 0x5F, 0xC8}, {0xD7, 0xFB, 0xFE, 0xC8}, {0xFF, 0xFF, 0xFF, 0xC8}, {0xE5, 0xBC, 0xA7, 0xC8}, {0xC8, 0xBC, 0xA7, 0xC8}, {0xA0, 0x86, 0x66, 0xC8}, {0x73, 0x5C, 0x4D, 0xC8}, {0xE7, 0x93, 0x65, 0xC8}, {0xFF, 0x00, 0x00, 0xC8}, {0xAF, 0xFF, 0x99, 0xC8}, {0xDF, 0xFF, 0xFF, 0xC8}, {0x4F, 0x4F, 0x40, 0xC8}, {0x00, 0x80, 0xFF, 0xC8}, {0x60, 0x60, 0x60, 0xC8}, {0x4C, 0x28, 0x5F, 0xC8}, {0xCA, 0xC5, 0x9A, 0xC8}, {0x8D, 0x8D, 0x8D, 0xC8}, {0xE7, 0x6D, 0x00, 0xC8}, {0xFF, 0xC8, 0xC8, 0xC8}, {0x16, 0x55, 0xA4, 0xC8}, {0x50, 0x50, 0x00, 0xC8}, {0xFF, 0x00, 0x00, 0xC8}, {0xFF, 0x00, 0xFF, 0xC8}, {0x00, 0x00, 0xFF, 0xC8}, {0xFF, 0x9A, 0x2E, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0x59, 0x4A, 0x3B, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0x59, 0x4A, 0x3B, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0x59, 0x4A, 0x3B, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}, {0xE8, 0x7A, 0x04, 0xC8}};
char String__grcoll_h__2[] = "grcoll.h";
char String__grCollChkFaceIllegal_gcp_id__1[] = "!grCollChkFaceIllegal(gcp, id)";
GXColor dbMapCollIndexColors[6] = {{0x80, 0x00, 0x00, 0xFF}, {0x00, 0x80, 0x00, 0xFF}, {0x00, 0x00, 0x80, 0xFF}, {0x80, 0x80, 0x00, 0xFF}, {0x00, 0x80, 0x80, 0xFF}, {0x80, 0x00, 0x80, 0xFF}};
GXColor dbMapCollIndexColorsTranslucent[6] = {{0x80, 0x00, 0x00, 0xC8}, {0x00, 0x80, 0x00, 0xC8}, {0x00, 0x00, 0x80, 0xC8}, {0x80, 0x80, 0x00, 0xC8}, {0x00, 0x80, 0x80, 0xC8}, {0x80, 0x00, 0x80, 0xC8}};
GXColor dbMapCollKindColors[3] = {{0x80, 0x00, 0x00, 0xFF}, {0x00, 0x80, 0x00, 0xFF}, {0x00, 0x00, 0x80, 0xFF}};
GXColor dbMapCollKindColorsTranslucent[3] = {{0x80, 0x00, 0x00, 0xC8}, {0x00, 0x80, 0x00, 0xC8}, {0x00, 0x00, 0x80, 0xC8}};
GXColor dbMapCollReflectColors[8] = {{0x00, 0x80, 0x00, 0xFF}, {0x80, 0x00, 0x00, 0xFF}, {0x00, 0x00, 0x80, 0xFF}, {0x80, 0x80, 0x00, 0xFF}, {0x00, 0x80, 0x80, 0xFF}, {0x80, 0x00, 0x80, 0xFF}, {0x80, 0x80, 0x80, 0xFF}, {0x00, 0x00, 0x00, 0xFF}};
GXColor dbMapCollReflectColorsTranslucent[8] = {{0x00, 0x80, 0x00, 0xC8}, {0x80, 0x00, 0x00, 0xC8}, {0x00, 0x00, 0x80, 0xC8}, {0x80, 0x80, 0x00, 0xC8}, {0x00, 0x80, 0x80, 0xC8}, {0x80, 0x00, 0x80, 0xC8}, {0x80, 0x80, 0x80, 0xC8}, {0x00, 0x00, 0x00, 0xC8}};
GXColor dbMapCollForcedReflectColors[8] = {{0x00, 0x80, 0x00, 0xFF}, {0x80, 0x00, 0x00, 0xFF}, {0x00, 0x00, 0x80, 0xFF}, {0x80, 0x80, 0x00, 0xFF}, {0x00, 0x80, 0x80, 0xFF}, {0x80, 0x00, 0x80, 0xFF}, {0x80, 0x80, 0x80, 0xFF}, {0x00, 0x00, 0x00, 0xFF}};
GXColor dbMapCollForcedReflectColorsTranslucent[8] = {{0x00, 0x80, 0x00, 0xC8}, {0x80, 0x00, 0x00, 0xC8}, {0x00, 0x00, 0x80, 0xC8}, {0x80, 0x80, 0x00, 0xC8}, {0x00, 0x80, 0x80, 0xC8}, {0x80, 0x00, 0x80, 0xC8}, {0x80, 0x80, 0x80, 0xC8}, {0x00, 0x00, 0x00, 0xC8}};
GXColor dbMapCollFlagColors[11] = {{0x80, 0x80, 0x80, 0xFF}, {0x80, 0x00, 0x00, 0xFF}, {0x00, 0x00, 0x80, 0xFF}, {0x00, 0x80, 0x00, 0xFF}, {0x00, 0x80, 0x80, 0xFF}, {0x80, 0x00, 0x80, 0xFF}, {0x80, 0x80, 0x00, 0xFF}, {0xF2, 0x0D, 0x6E, 0xFF}, {0xE3, 0xB9, 0x94, 0xFF}, {0xE3, 0x75, 0xE2, 0xFF}, {0x00, 0xFF, 0xFF, 0xFF}};
GXColor dbMapCollFlagColorsTranslucent[11] = {{0x80, 0x80, 0x80, 0xC8}, {0x80, 0x00, 0x00, 0xC8}, {0x00, 0x00, 0x80, 0xC8}, {0x00, 0x80, 0x00, 0xC8}, {0x00, 0x80, 0x80, 0xC8}, {0x80, 0x00, 0x80, 0xC8}, {0x80, 0x80, 0x00, 0xC8}, {0xF2, 0x0D, 0x6E, 0xC8}, {0xE3, 0xB9, 0x94, 0xC8}, {0xE3, 0x75, 0xE2, 0xC8}, {0x00, 0xFF, 0xFF, 0xC8}};
u8 var_dbCollNonCollidableColor[3] = {0xFF, 0xFF, 0xFF};
s32 dbMapCollIndexColorNum = 6;
s32 dbMapCollIndexColorNumTranslucent[2] = {6, 0};

void dbMapCollInit(void) {
    dbMap.colorMode = 0;
    dbMap.blend = 0;
    dbMap.lightPos.x = 0.0f;
    dbMap.lightPos.y = 1.0f;
    dbMap.lightPos.z = 0.0f;
    dbMap.selFace = -1;
}

extern HSD_LObj* grInfiniteLObj;

/* (Vec3* dir, f32 dx, f32 dy): dbMapCollInput also passes its pad, so no prototype was in scope here */
void dbRotateLightDir();

void dbMapCollInput(s32 port) {
    GrGlobal* gp = grGlobalP;

    if (gp->disp_coll) {
        if (db_ButtonsDown(port) & 0x40) {
            HSD_PadStatus* pad = &HSD_PadMasterStatus[(u8)port];
            Vec3* pos = &dbMap.lightPos;
            HSD_LObj* lp;
            s32 trg;
            s32 rep;
            s32 step;

            dbRotateLightDir(pos, pad, pad->nml_subStickX, pad->nml_subStickY);
            for (lp = grInfiniteLObj; lp != NULL; lp = lp == NULL ? NULL : lp->next) {
                if ((u32)(lp->flags & LOBJ_TYPE_MASK) == LOBJ_INFINITE) {
                    HSD_LObjSetPosition(lp, pos);
                }
            }
            trg = db_ButtonsPressed(port);
            rep = db_ButtonsRepeat(port);
            step = 1;
            if (db_ButtonsDown(port) & 0x800) {
                step = 10;
            }
            if (rep & 0x100) {
                if (trg & 0x100) {
                    dbMap.selFace += step;
                } else {
                    dbMap.selFace += step * 10;
                }
                if (dbMap.selFace >= gp->face_num) {
                    dbMap.selFace = gp->face_num - 1;
                }
            } else if (rep & 0x200) {
                if (trg & 0x200) {
                    dbMap.selFace -= step;
                } else {
                    dbMap.selFace -= step * 10;
                }
                if (dbMap.selFace < 0) {
                    dbMap.selFace = 0;
                }
            }
        } else {
            if (db_ButtonsPressed(port) & 0x200) {
                if (++dbMap.colorMode >= 6) {
                    dbMap.colorMode = 0;
                }
            }
            if (db_ButtonsPressed(port) & 0x400) {
                if (++dbMap.blend >= 2) {
                    dbMap.blend = 0;
                }
            }
        }
    }
}

void dbMapCollReset(s32 port) {
    if (grGlobalP->disp_coll) {
        dbMap.colorMode = 0;
        dbMap.blend = 0;
        dbMap.lightPos.x = 0.0f;
        dbMap.lightPos.y = 1.0f;
        dbMap.lightPos.z = 0.0f;
        dbMap.selFace = -1;
    }
}

const GXColor dbMapCollSelFaceColor = {0xF2, 0x0D, 0x6E, 0xC8};

static inline void GNormal3f32(f32 x, f32 y, f32 z)
{
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}

static inline Vec3* gGetNormal(GrColl* sub, s32 idx)
{
    if (sub->face[idx].illegal) {
        __assert(String__grcoll_h__2, 0xDD, String__grCollChkFaceIllegal_gcp_id__1);
    }
    return &sub->face[idx].normal;
}

static inline void gDrawTri(GrColl* sub, s32 idx, GXColor color)
{
    Vec3 v0;
    Vec3 v1;
    Vec3 v2;
    Vec3* n;

    if (sub->face[idx].illegal) {
        return;
    }
    if (!sub->face[idx].collidable) {
        color.r = var_dbCollNonCollidableColor[0];
        color.g = var_dbCollNonCollidableColor[1];
        color.b = var_dbCollNonCollidableColor[2];
    }
    grcoll_GetFaceVertices(sub, idx, &v0, &v1, &v2);
    n = gGetNormal(sub, idx);
    if (dbMap.selFace == idx) {
        GXSetChanMatColor(4, dbMapCollSelFaceColor);
    } else {
        GXSetChanMatColor(4, color);
    }
    GXBegin(0x90, 0, 3);
    GXWGFifo.f32 = v0.x;
    GXWGFifo.f32 = v0.y;
    GXWGFifo.f32 = v0.z;
    GNormal3f32(n->x, n->y, n->z);
    GXWGFifo.f32 = v1.x;
    GXWGFifo.f32 = v1.y;
    GXWGFifo.f32 = v1.z;
    GNormal3f32(n->x, n->y, n->z);
    GXWGFifo.f32 = v2.x;
    GXWGFifo.f32 = v2.y;
    GXWGFifo.f32 = v2.z;
    GNormal3f32(n->x, n->y, n->z);
}

static inline void gSetup(void)
{
    f32 m[3][4];

    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxDesc(10, 1);
    GXSetVtxAttrFmt(0, 10, 0, 4, 0);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXLoadPosMtxImm(m, 0);
    PSMTXInvXpose(m, m);
    GXLoadNrmMtxImm(m, 0);
    GXSetCurrentMtx(0);
}

void dbMapCollDrawIndexOpaque(HSD_GObj* gobj, s32 idx, s32 mode)
{
    if (mode == 0) {
        gSetup();
        dbMapSetupRender(mode);
        gDrawTri(&((GrGlobal*)gobj->user_data)->coll, idx, dbMapCollIndexColors[idx % dbMapCollIndexColorNum]);
    }
}

void dbMapCollDrawIndexTranslucent(HSD_GObj* gobj, s32 idx, u32 mode)
{
    if (mode == 2) {
        gSetup();
        dbMapSetupRender(mode);
        gDrawTri(&((GrGlobal*)gobj->user_data)->coll, idx, dbMapCollIndexColorsTranslucent[idx % dbMapCollIndexColorNumTranslucent[0]]);
    }
}

#define drawTri drawTri_8009E29C

static inline s32 getKind(HSD_GObj* gobj, s32 idx, s32 i)
{
    u32 flags;

    flags = ((GrGlobal*)gobj->user_data)->coll.face[idx].kind;
    if (flags & GrCFK_Under) {
        i = 0;
    } else if (flags & GrCFK_Wall) {
        i = 1;
    } else if (flags & GrCFK_Top) {
        i = 2;
    }
    return i;
}

static inline void drawTri(GrColl* sub, s32 idx, GXColor color)
{
    Vec3 v0;
    Vec3 v1;
    Vec3 v2;
    Vec3* n;

    if (sub->face[idx].illegal) {
        return;
    }
    if (!sub->face[idx].collidable) {
        color.r = var_dbCollNonCollidableColor[0];
        color.g = var_dbCollNonCollidableColor[1];
        color.b = var_dbCollNonCollidableColor[2];
    }
    grcoll_GetFaceVertices(sub, idx, &v0, &v1, &v2);
    n = gGetNormal(sub, idx);
    if (dbMap.selFace == idx) {
        GXSetChanMatColor(4, dbMapCollSelFaceColor);
    } else {
        GXSetChanMatColor(4, color);
    }
    GXBegin(0x90, 0, 3);
    GXWGFifo.f32 = v0.x;
    GXWGFifo.f32 = v0.y;
    GXWGFifo.f32 = v0.z;
    GXNormal3f32(n->x, n->y, n->z);
    GXWGFifo.f32 = v1.x;
    GXWGFifo.f32 = v1.y;
    GXWGFifo.f32 = v1.z;
    GXNormal3f32(n->x, n->y, n->z);
    GXWGFifo.f32 = v2.x;
    GXWGFifo.f32 = v2.y;
    GXWGFifo.f32 = v2.z;
    GXNormal3f32(n->x, n->y, n->z);
}

static inline void drawTriK(HSD_GObj* gobj, s32 idx, GXColor* colors, s32 i)
{
    GrColl* sub = &((GrGlobal*)gobj->user_data)->coll;
    drawTri(sub, idx, colors[getKind(gobj, idx, i)]);
}

/* old-style definition: its two callers below leave out i, which a prototype would refuse */
void dbMapCollDrawFaceByKind(gobj, idx, colors, i) HSD_GObj* gobj; s32 idx; GXColor* colors; s32 i; {
    drawTriK(gobj, idx, colors, i);
}

#undef drawTri

void dbMapCollDrawKindOpaque(void* gobj, s32 idx, u32 pass) {
    Mtx m;

    if (pass == 0) {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(10, 1);
        GXSetVtxAttrFmt(0, 10, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        dbMapCollDrawFaceByKind(gobj, idx, (void*)dbMapCollKindColors);
    }
}

void dbMapCollDrawKindTranslucent(void* gobj, s32 idx, u32 pass) {
    Mtx m;

    if (pass == 2) {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(10, 1);
        GXSetVtxAttrFmt(0, 10, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        dbMapCollDrawFaceByKind(gobj, idx, (void*)dbMapCollKindColorsTranslucent);
    }
}

void dbMapCollDrawMaterialOpaque(HSD_GObj* gobj, s32 idx, s32 mode)
{
    if (mode == 0) {
        gSetup();
        dbMapSetupRender(mode);
        gDrawTri(&((GrGlobal*)gobj->user_data)->coll, idx, var_dbMapCollMaterialColors[grGetCollisionFaceMaterialId(idx)]);
    }
}

void dbMapCollDrawMaterialTranslucent(HSD_GObj* gobj, s32 idx, u32 mode)
{
    if (mode == 2) {
        gSetup();
        dbMapSetupRender(mode);
        gDrawTri(&((GrGlobal*)gobj->user_data)->coll, idx, dbMapCollMaterialColorsTranslucent[grGetCollisionFaceMaterialId(idx)]);
    }
}

static inline void drawTri(HSD_GObj* gobj, s32 idx, GXColor color)
{
    Vec3 v0;
    Vec3 v1;
    Vec3 v2;
    Vec3* n;
    GrColl* sub = &((GrGlobal*)gobj->user_data)->coll;

    if (sub->face[idx].illegal) {
        return;
    }
    if (!sub->face[idx].collidable) {
        color.r = var_dbCollNonCollidableColor[0];
        color.g = var_dbCollNonCollidableColor[1];
        color.b = var_dbCollNonCollidableColor[2];
    }
    grcoll_GetFaceVertices(sub, idx, &v0, &v1, &v2);
    n = gGetNormal(sub, idx);
    if (dbMap.selFace == idx) {
        GXSetChanMatColor(4, dbMapCollSelFaceColor);
    } else {
        GXSetChanMatColor(4, color);
    }
    GXBegin(0x90, 0, 3);
    GXWGFifo.f32 = v0.x;
    GXWGFifo.f32 = v0.y;
    GXWGFifo.f32 = v0.z;
    GXNormal3f32(n->x, n->y, n->z);
    GXWGFifo.f32 = v1.x;
    GXWGFifo.f32 = v1.y;
    GXWGFifo.f32 = v1.z;
    GXNormal3f32(n->x, n->y, n->z);
    GXWGFifo.f32 = v2.x;
    GXWGFifo.f32 = v2.y;
    GXWGFifo.f32 = v2.z;
    GXNormal3f32(n->x, n->y, n->z);
}

static void dbMapCollDrawFaceByReflect(HSD_GObj* gobj, s32 idx, GXColor* colors) {
    drawTri(gobj, idx, colors[(grGlobalP->face[idx].flags >> 2) & 7]);
}

void dbMapCollDrawReflectOpaque(void* gobj, s32 idx, u32 pass) {
    Mtx m;

    if (pass == 0) {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(10, 1);
        GXSetVtxAttrFmt(0, 10, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        dbMapCollDrawFaceByReflect(gobj, idx, (void*)dbMapCollReflectColors);
    }
}

void dbMapCollDrawReflectTranslucent(void* gobj, s32 idx, u32 pass) {
    Mtx m;

    if (pass == 2) {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(10, 1);
        GXSetVtxAttrFmt(0, 10, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        dbMapCollDrawFaceByReflect(gobj, idx, (void*)dbMapCollReflectColorsTranslucent);
    }
}

static void dbMapCollDrawFaceByForcedReflect(HSD_GObj* gobj, s32 idx, GXColor* colors) {
    drawTri(gobj, idx, colors[(grGlobalP->face[idx].flags >> 10) & 7]);
}

static void dbMapCollDrawForcedReflectOpaque(void* gobj, s32 idx, u32 pass) {
    Mtx m;

    if (pass == 0) {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(10, 1);
        GXSetVtxAttrFmt(0, 10, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        dbMapCollDrawFaceByForcedReflect(gobj, idx, (void*)dbMapCollForcedReflectColors);
    }
}

static void dbMapCollDrawForcedReflectTranslucent(void* gobj, s32 idx, u32 pass) {
    Mtx m;

    if (pass == 2) {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(10, 1);
        GXSetVtxAttrFmt(0, 10, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
        GXLoadPosMtxImm(m, 0);
        PSMTXInvXpose(m, m);
        GXLoadNrmMtxImm(m, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        dbMapCollDrawFaceByForcedReflect(gobj, idx, (void*)dbMapCollForcedReflectColorsTranslucent);
    }
}

#define drawTri drawTri_8009F260

static inline void drawTri(HSD_GObj* gobj, s32 i, GXColor color) {
    GrGlobal* gp = gobj->user_data;
    GrColl* coll = &gp->coll;
    Vec3* n;
    Vec3 a;
    Vec3 b;
    Vec3 c;

    if (coll->face[i].illegal) {
        return;
    }
    if (!coll->face[i].collidable) {
        color.r = var_dbCollNonCollidableColor[0];
        color.g = var_dbCollNonCollidableColor[1];
        color.b = var_dbCollNonCollidableColor[2];
    }
    grcoll_GetFaceVertices(coll, i, &a, &b, &c);
    if (coll->face[i].illegal) {
        __assert(String__grcoll_h__2, 0xDD, String__grCollChkFaceIllegal_gcp_id__1);
    }
    n = &coll->face[i].normal;
    if (dbMap.selFace == i) {
        GXSetChanMatColor(4, dbMapCollSelFaceColor);
    } else {
        GXSetChanMatColor(4, color);
    }
    GXBegin(0x90, 0, 3);
    GXWGFifo.f32 = a.x;
    GXWGFifo.f32 = a.y;
    GXWGFifo.f32 = a.z;
    GXNormal3f32(n->x, n->y, n->z);
    GXWGFifo.f32 = b.x;
    GXWGFifo.f32 = b.y;
    GXWGFifo.f32 = b.z;
    GXNormal3f32(n->x, n->y, n->z);
    GXWGFifo.f32 = c.x;
    GXWGFifo.f32 = c.y;
    GXWGFifo.f32 = c.z;
    GXNormal3f32(n->x, n->y, n->z);
}

static void dbMapCollDrawFaceByFlag(HSD_GObj* gobj, s32 i, GXColor* colors) {
    GrGlobal* gp = gobj->user_data;

    if (fn_grIsNoBounceFace(i)) {
        drawTri(gobj, i, colors[1]);
    } else if (fn_grIsWallLaunchFace(i)) {
        drawTri(gobj, i, colors[2]);
    } else if ((gp->coll.face[i].flags & 0x10000) == 0x10000) {
        drawTri(gobj, i, colors[3]);
    } else if ((gp->coll.face[i].flags & 0x8000) == 0x8000) {
        drawTri(gobj, i, colors[4]);
    } else if (fn_grIsAdhereFace(i)) {
        drawTri(gobj, i, colors[5]);
    } else if (fn_grIsNoStuckFace(i)) {
        drawTri(gobj, i, colors[6]);
    } else if (grIsSkyGardenFace(i)) {
        drawTri(gobj, i, colors[7]);
    } else if (grIsKanseiFace(i)) {
        drawTri(gobj, i, colors[8]);
    } else if (grIsDoyoFace(i)) {
        drawTri(gobj, i, colors[9]);
    } else if (grIsNoSpeedLossFace(i)) {
        drawTri(gobj, i, colors[10]);
    } else {
        drawTri(gobj, i, colors[0]);
    }
}

#undef drawTri

void dbMapCollDrawFlagOpaque(void* gobj, s32 idx, u32 pass) {
    f32 mtx[3][4];
    if (pass == 0) {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(0xA, 1);
        GXSetVtxAttrFmt(0, 0xA, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), mtx);
        GXLoadPosMtxImm(mtx, 0);
        PSMTXInvXpose(mtx, mtx);
        GXLoadNrmMtxImm(mtx, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        dbMapCollDrawFaceByFlag(gobj, idx, dbMapCollFlagColors);
    }
}

void dbMapCollDrawFlagTranslucent(void* gobj, s32 idx, u32 pass) {
    f32 mtx[3][4];
    if (pass == 2) {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxDesc(0xA, 1);
        GXSetVtxAttrFmt(0, 0xA, 0, 4, 0);
        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), mtx);
        GXLoadPosMtxImm(mtx, 0);
        PSMTXInvXpose(mtx, mtx);
        GXLoadNrmMtxImm(mtx, 0);
        GXSetCurrentMtx(0);
        dbMapSetupRender(pass);
        dbMapCollDrawFaceByFlag(gobj, idx, dbMapCollFlagColorsTranslucent);
    }
}

struct { TUDrawFn t[6][2]; u32 pad; } dbMapCollDrawFuncs = {{
    {(TUDrawFn)dbMapCollDrawKindOpaque, (TUDrawFn)dbMapCollDrawKindTranslucent},
    {(TUDrawFn)dbMapCollDrawIndexOpaque, (TUDrawFn)dbMapCollDrawIndexTranslucent},
    {(TUDrawFn)dbMapCollDrawMaterialOpaque, (TUDrawFn)dbMapCollDrawMaterialTranslucent},
    {(TUDrawFn)dbMapCollDrawReflectOpaque, (TUDrawFn)dbMapCollDrawReflectTranslucent},
    {(TUDrawFn)dbMapCollDrawForcedReflectOpaque, (TUDrawFn)dbMapCollDrawForcedReflectTranslucent},
    {(TUDrawFn)dbMapCollDrawFlagOpaque, (TUDrawFn)dbMapCollDrawFlagTranslucent},
}, 0};

void dbMapCollDraw(HSD_GObj* gobj, u32 pass) {
    DbMap* g = &dbMap;
    GrGlobal* p = gobj->user_data;
    s32 i;
    s32 m = g->blend;
    if ((m == 0 && pass == 0) || (m == 1 && pass == 2)) {
        for (i = 0; i < p->face_num; i++) {
            dbMapCollDrawFuncs.t[dbMap.colorMode][g->blend](gobj, i, pass);
        }
    }
}
