#ifndef GAME_DBMAP_H
#define GAME_DBMAP_H

/*
 * the debug map viewers' shared work, .bss dbMap (0x2F90; users 0x80098AD8..0x800AAB9C: the debug menu, the kd-tree
 * view, dbmapspline / dbmapdispbbox / dbmapgravity (tumap + assert file names), the ground fog / light / event /
 * range-route pages).  Names come from the strings the fields feed (dbPutString / OSReport / __assert text).
 */

#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
struct AirflowData;
struct HSD_Spline;
struct GrDispBBox;
struct HSD_DObj;
struct LbKdtree;

struct GrGlobal;

struct DbgWin;

/* 0x2F5C: the light page's edited light (AMB / DIF / DIF_A lines, dbGroundLightPrint). */
typedef struct DbMapLight {
    GXColor amb;            /* 0x2F5C "AMB C %3d %3d %3d" */
    GXColor dif;            /* 0x2F60 "DIF C .. : P .." */
    Vec3 difPos;            /* 0x2F64 */
    GXColor difa;           /* 0x2F70 "DIF_A C .." */
    Vec3 difaPos;           /* 0x2F74 */
} DbMapLight;

#define DbMap_SplBuff_NumMax 3000

/* 0x2F90 */
typedef struct DbMap {
    u8 reset_hold_frames;               /* 0x0000: frames the debug buttons 0x400 + 4 are held together on port 0 (dbMapInput): at 60 GrGlobal.disp_preset resets to 0 */
    u8 pad1[3];
    /* the collision view (dbmapcoll.c, grcoll.h) */
    s32 colorMode;          /* 0x0004 0..5: the face colour scheme, the row of the face draw table (dbMapCollDraw) */
    s32 blend;              /* 0x0008 0 = opaque pass with the alpha 0xFF colours, 1 = the translucent pass with the 0xC8 ones */
    Vec3 lightPos;          /* 0x000C the infinite lights' position (HSD_LObjSetPosition, moved with the C stick) */
    s32 selFace;            /* 0x0018 the highlighted face (clamped to GrGlobal.face_num), -1 = none: drawn in
                             * dbMapCollSelFaceColor; dbMapCollInput steps it */
    /* dbmapspline */
    s32 splKind;            /* 0x001C 0..10: the viewed spline kind (the spline viewer's kind switch) */
    s32 splId;              /* 0x0020 the viewed spline of that kind (0 .. count - 1) */
    s32 ctPointId;          /* 0x0024 "ct_point_id = %d, front = %d" */
    void* splBuff[DbMap_SplBuff_NumMax];    /* 0x0028 each spline's sampled points ("0 <= buffId && buffId < DbMap_SplBuff_NumMax") */
    s32 range_group;                    /* 0x2F08: the range spline group shown */
    /* dbmapdispbbox */
    s32 bbox_sel;                       /* 0x2F0C: the selected entry of the display-bbox list (dbmapdispbbox.c: steps below the
                             * count of bbox_mode; dbMapDispBBoxDrawEntry) */
    s32 bbox_mode;                      /* 0x2F10: 0..2: the display-bbox list mode (dbmapdispbbox.c cycles it, clears bbox_sel; the draw switch) */
    s32 yakuId;             /* 0x2F14 "0 <= id && id < grGetYakuNum(gp)", -1 = none */
    /* dbmapgravity */
    s32 gravityTimer;       /* 0x2F18 */
    s32 gravityIdx;         /* 0x2F1C */
    s32 gravityMode;        /* 0x2F20 */
    /* the kd-tree view: "nodeId %d: depth %d: obj%d: box %d" */
    s32 nodeId;             /* 0x2F24 */
    s32 objKind;            /* 0x2F28 0..2 */
    s32 boxKind;            /* 0x2F2C 0..2 */
    struct DbgWin* menu;    /* 0x2F30 the text window the views print to */
    s32 rail_draw_mode;                 /* 0x2F34: 0..3: the rail draw function dbMapRailDrawFuncs[it] (dbMapRailInput cycles it; dbmaprail.c) */
    s32 rail_sel;                       /* 0x2F38: the rail drawn alone in the single-rail page (dbMapRailInput steps it below the rail count; dbMapRailDrawSelected) */
    s32 dead_sel;                       /* 0x2F3C: the dead zone shown (dbMapDeadInput steps it below grglobaldead_GetConfiguredCount; dbMapDeadDraw) */
    struct DbgWin* infoWin; /* 0x2F40 the ground info line (dbCreateTextWindow, drawn by dbMapInfoPrint) */
    s32 page;              /* 0x2F44 page: 0 fog anim, 1 light, 2 event, 3 range route */
    s32 fogAnim;            /* 0x2F48 "GROUND FOG ANIM %d" */
    s32 event;              /* 0x2F4C "GROUND EVENT %d" */
    struct DbgWin* pageWin; /* 0x2F50 the page window (dbCreateTextWindow, drawn by dbGroundPrint) */
    s32 lightState;         /* 0x2F54 the light page's line (0..5) */
    s32 lightDir;           /* 0x2F58 1 = "COLOR UP", else "COLOR DOWN" */
    DbMapLight light;       /* 0x2F5C */
    s32 rangeRoute;         /* 0x2F80 0 = "RANGE ROUTE %d %d", 1 = "RANGE ROUTE OUTPUT" */
    s32 rangeRouteA;        /* 0x2F84 */
    s32 rangeRouteB;        /* 0x2F88 */
    u8 front : 1;           /* 0x2F8C 0x80 dbmapspline "front = %d" */
    u8 var_ct_report : 1;             /*        0x40 dbmapspline: report the ct point once */
    u8 var_ct_draw_all : 1;             /*        0x20 dbmapspline: draw every range */
    u8 var_bbox_draw_all : 1;             /*        0x10 dbmapdispbbox */
    u8 var_bbox_show_dobjs : 1;             /*        0x08 dbmapdispbbox */
    u8 menuShown : 1;       /*        0x04: menu is shown: dbMapToggleMenu flips it with menu->flags 0x40|0x80 (hidden) */
    u8 b02 : 1;             /*        0x02 */
    u8 b01 : 1;             /*        0x01 */
    u8 pageWinShown : 1;    /* 0x2F8D 0x80 cleared with pageWin->flags 0x40|0x80 (hidden) set, set when cleared */
    u8 difaEnable : 1;      /*        0x40 "DIF_A ENABLE" / "DIF_A DISABLE" */
    u8 rest2F8D : 6;
    u8 pad2F8E[2];
} DbMap;

extern DbMap dbMap;


/* the map viewers' draw primitives 0x80098E30..0x8009A3A8 (definers' forms; pass = the GObj render pass). */
void dbMapSetupRender(s32 blend); /* GX setup for the untextured lines / polygons: blend 0 opaque, else alpha */
void dbMapSetupRenderUnlit(s32 blend);
void dbMapDrawSphere(Vec3* pos, GXColor* color, u32 pass, f32 scale);
void dbMapDrawTriangle(Vec3* p0, Vec3* p1, Vec3* p2, GXColor* color, u32 pass);
void dbMapDrawDisc(Vec3* pos, Vec3* dir, GXColor* color, u32 pass, f32 scale);
BOOL dbMapIsColorPass(GXColor* c, u32 pass);
void dbMapSetupBoxRender(GXColor* color); /* GX setup for the colour of the next dbMapDrawOrientedBox draw (dbMapDrawColorBox, dbMapDispBBoxDrawCull) */

struct HSD_GObj;
f32 dbMap_cos(f32 x);
f32 dbMap_sin(f32 x);
void dbMapModelInput(s32 port);
void dbMapCollInput(s32 port);
void dbKdtreeInit(void);
void dbMapToggleMenu(void);
void dbKdtreeUpdate(s32 port);
void dbKdtreeDrawNodeObjs(void* gobj, struct LbKdtree* o, int t, s32 idx, s32 pass);
struct LbKdtree;
/* the kd-tree view's object / box walkers (dbkdtree.c) */
void dbKdtreeDrawSubtreeObjs(void* gobj, struct LbKdtree* kdtree, int nodeId, s32 objKind, s32 pass);
void dbKdtreeDrawLeafObjs(void* gobj, struct LbKdtree* kdtree, int nodeId, s32 objKind, s32 pass);
void dbKdtreeDrawBox(void* gobj, void* o, s32 sel, GXColor* c, u8 width, s32 pass);
void dbKdtreeDrawSubtreeBoxes(void* gobj, struct LbKdtree* kdtree, int nodeId, GXColor* c, u8 width, s32 pass);
void dbKdtreeDrawLeafBoxes(void* gobj, struct LbKdtree* kdtree, int nodeId, GXColor* c, u8 width, s32 pass);
void dbKdtreeDrawObjs(void* gobj, s32 idx, s32 pass);
void dbKdtreeDraw(void* gobj, s32 pass);
void dbKdtreeDrawQueries(void* gobj, s32 pass);
void dbMapCollInit(void);
void dbMapCollReset(s32 port); /* the menu passes the port; the body does not read it */
void dbMapDrawBox(f32* min, f32* max);
void dbMapRoughDraw(struct HSD_GObj* gobj, s32 r, s32 pass);
void dbMapDispBBoxInit(void);
void dbMapDispBBoxPrintSelected(struct HSD_GObj* pg0);
void dbMapDispBBoxUpdate(s32 port);
void dbMapInfoInput(s32 port); /* empty; the menu passes the port */
struct HSD_CObj;
void dbMapDispBBoxDrawFrustum(struct HSD_CObj* cobj, u32 pass);
void dbMapSetupVertexRender(s32 mode, GXColor* c, u8 nrm);
void dbMapGravityDrawTube(struct HSD_Spline* spl, s32 closed, f32 r);
void dbMapGravityDrawArrow(Vec3* tip, Vec3* tail, GXColor* color, u32 mode, f32 len, f32 width);
void dbMapGravityDrawGravitySpline(s32 mode, s32 idx, s32 pass);
void dbMapGravityDrawAirflowSpline(s32 mode, s32 idx, s32 pass);
void dbMapGravityDrawGravityRange(s32 idx, u32 pass);
void dbMapGravityDrawAirflowRange(s32 idx, u32 pass);
void dbMapGravityDrawAirflow(struct AirflowData* h, u32 mode);
void dbMapGravityDrawAirflowObj(s32 mode, s32 idx, s32 pass);
void dbMapGravityDrawAirflowObjs(s32 arg0, s32 pass);
void dbMapGravityDrawPlayerGravity(s32 pass);
void dbMapAreaLightDraw(struct HSD_GObj* gobj, u32 pass); /* grGX passes the stage GObj (unused) */
void dbMapPositionDrawAll(struct HSD_GObj* gobj, s32 pass); /* grGX passes the stage GObj (unused) */
void dbMapGravityInit(void);
void dbMapGravityInput(s32 port);
void dbMapRailInit(void);
void dbMapRailInput(s32 port);
void dbKdtreeDrawRailSeg(struct HSD_GObj* gobj, s32 id, u32 pass);
void dbMapDrawConnectSpline(s32 idx, s32 pass);
void dbMapDrawConnectSplines(s32 pass);
void dbMapDrawRange(s32 id, u32 pass);
void dbMapDrawRangeMidline(s32 id, u32 pass);
void dbMapDrawRouteStartRange(s32 id, u32 pass);
void dbMapDrawRouteEndRange(s32 id, u32 pass);
void fn_800A98DC(void);
void dbMapDeadInit(void);
void dbMapDeadInput(s32 port);
void dbMapInfoPrint(s32 w);
void dbMapInfoInit(void);
void dbMapInfoUpdateVisible(void);
void dbGroundPrint(struct DbgWin* w);
void dbGroundInput(s32 port);
void dbGroundHide(void);
void dbGroundShow(void);
void dbGroundInit(void);
void dbGroundLightPrint(struct DbgWin* db);
void dbGroundLightEditColor(s32 arg0, s32 held, s32 press, u8 alpha, GXColor* c);
void dbGroundLightInput(s32 port);
void dbGroundLightInit(void);

void dbMapCollDraw(struct HSD_GObj* gobj, u32 pass);
void dbMapRoughDrawAll(struct HSD_GObj* gobj, u32 pass);
void dbMapMpCollDrawAll(u32 flags, u32 pass);
void dbMapRailDrawAll(struct HSD_GObj* gobj, s32 pass);
void dbMapRailDrawSelected(struct HSD_GObj* gobj, s32 pass);
void Raycast_Start(void);
void Raycast_End(void);
void fn_KdCollect_Start(void);
void fn_KdCollect_End(void);
void dbMapDeadDraw(struct HSD_GObj* gobj, s32 pass); /* grGX passes the stage GObj */

void dbMapCollDrawIndexOpaque(struct HSD_GObj* gobj, s32 idx, s32 mode);
void dbMapCollDrawIndexTranslucent(struct HSD_GObj* gobj, s32 idx, u32 mode);
void dbMapCollDrawKindOpaque(void* gobj, s32 idx, u32 pass);
void dbMapCollDrawKindTranslucent(void* gobj, s32 idx, u32 pass);
void dbMapCollDrawMaterialOpaque(struct HSD_GObj* gobj, s32 idx, s32 mode);
void dbMapCollDrawMaterialTranslucent(struct HSD_GObj* gobj, s32 idx, u32 mode);
void dbMapCollDrawReflectOpaque(void* gobj, s32 idx, u32 pass);
void dbMapCollDrawReflectTranslucent(void* gobj, s32 idx, u32 pass);
void dbMapCollDrawFlagOpaque(void* gobj, s32 idx, u32 pass);
void dbMapCollDrawFlagTranslucent(void* gobj, s32 idx, u32 pass);

s32 dbGroundLightIsEditing(void);
void dbGroundLightGetAmbDif(GXColor* amb, GXColor* dif, Vec3* difPos);
s32 dbGroundLightGetDifA(GXColor* difa, Vec3* difaPos);
void dbMapDispBBoxDrawCull(struct HSD_GObj* gobj, u32 mode);
void dbMapDispBBoxDrawEntry(struct GrDispBBox* info, s32 jobj, struct HSD_DObj** dobjs, s32 n, s32 type, s32 idx, u32 pass);

void dbClearRandSeedRecord(void);
void dbMapInit(void);
void dbMapInput(s32 port);
void fn_SphereResponse_Start(void);
void fn_SphereResponse_End(void);

struct GXColor;
void dbMapDrawCylinder(struct Vec3* a, struct Vec3* b, struct GXColor* c, u32 pass, f32 f);
void dbMapDrawOrientedBox(struct Vec3* arg0, struct Vec3* arg1, struct Vec3* fwd, struct Vec3* up);
void dbMapDrawColorBox(struct Vec3* arg0, struct Vec3* arg1, struct Vec3* fwd, struct Vec3* up, struct GXColor* color, u32 pass);
void fn_dbMapDispBBoxOnDirty(struct GrGlobal* gp); /* an empty stub; its one caller (the ground setter of GrGlobal.dispbbox_dirty) passes the stage GrGlobal */

void dbMapDispBBoxDrawSelected(struct HSD_GObj* unused, u32 mode);
void dbMapZoneDrawAll(struct HSD_GObj* gobj, u32 pass);
struct HSD_GObj;
struct MpColl;
void dbMapDrawAxes(s32 kind, Vec3* center, Vec3* dirA, Vec3* dirB);
void dbMapCollBBoxDraw(struct HSD_GObj* gobj, u32 pass);
void dbMapZoneDrawOpaque(const struct HSD_GObj* cgobj, s32 zoneId, u32 pass);
void dbMapMpCollDraw(struct MpColl* o, u32 flags, u32 mode);
void dbMapDispBBoxPrintCullStats(struct HSD_GObj* gobj, s32 player);
struct HSD_GObj;
void dbMapZoneDrawFaceMarked(struct HSD_GObj* gobj, s32 pass, s32 zoneId, s32 faceId, GXColor* colors);
void dbMapZoneDrawTranslucent(const struct HSD_GObj* cgobj, s32 zoneId, u32 pass);
void dbMapZoneDrawFaceNormal(struct HSD_GObj* gobj, s32 pass, s32 zoneId, s32 faceId, GXColor* colors);

extern GXColor var_dbMapZoneAmbient;  /* dbMapZone: the zone quads' ambient colour */
extern GXColor dbMapRoughColor;

#endif
