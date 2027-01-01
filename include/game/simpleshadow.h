#ifndef GAME_SIMPLESHADOW_H
#define GAME_SIMPLESHADOW_H

/*
 * The simple shadows (0x8027AAA0..0x8027BD90): the drop shadows of riders, machines, enemies, items and weapons. Each is
 * a box volume whose covered pixels are darkened.
 *
 * SimpleShadowSys (simpleShadowSys, .bss 0xD0): SimpleShadow_CreateManager
 * memsets 0xCC bytes, sets the layers to 7 / 6, shadow_blend_dst = 6, draw_enabled = 1, inits the 0x4C-byte volume pool and creates the
 * renderer gobj (GXLink SimpleShadow_GX, proc fn_SimpleShadow_ManagerProc).
 *
 * SimpleShadow: a volume gobj's user data (SimpleShadow_CreateGObj allocates it from sys.pool and copies the template
 * var_simpleShadowInit into it): a box from pos to end, extents.y replaced by the length each frame
 * (SimpleShadow_UpdateTransform), oriented by up.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/objalloctypes.h"

struct HSD_GObj;

typedef struct SimpleShadow {
    /* 0x00 */ Vec3 pos;       /* SimpleShadow_SetEndpoints a; the box origin */
    /* 0x0C */ Vec3 end; /* SimpleShadow_SetEndpoints b: the box's other end (extents.y = |pos - end|) */
    /* 0x18 */ Vec3 extents;   /* SimpleShadow_SetExtents; .y = |pos - end| (SimpleShadow_UpdateTransform) */
    /* 0x24 */ Vec3 up;        /* SimpleShadow_SetUp */
    /* 0x30 */ s32 visible;    /* SimpleShadow_SetRenderEnable 1 / SimpleShadow_SetRenderDisable 0 (SimpleShadow_GetRenderFlag) */
    /* 0x34 */ s32 primary_pass;   /* SimpleShadow_GetPrimaryPassOverride */
    /* 0x38 */ s32 secondary_pass; /* SimpleShadow_GetSecondaryPassOverride */
    /* 0x3C */ s32 point_test; /* SimpleShadow_EnablePointTest / SimpleShadow_DisablePointTest; 0 = SimpleShadow_ContainsPoint says no */
    /* 0x40 */ s32 cache_dirty; /* set by SimpleShadow_UpdateTransform, cleared once the plane cache is rebuilt */
    /* 0x44 */ struct SimpleShadowPlaneCache* plane_cache; /* SimpleShadow_AllocPlaneCache, lazily (freed by SimpleShadow_FreeUserData) */
    /* 0x48 */ s32 group;    /* the volume group it is drawn with (SimpleShadow_SetGroup): 0..7 = an index into
                              * SimpleShadowSys.color / layer_a (SimpleShadow_DrawGroups), 8 = none, drawn on its own */
} SimpleShadow; /* size 0x4C (the pool's object size) */

typedef struct SimpleShadowSys {
    /* 0x00 */ struct HSD_GObj* gobj; /* the renderer gobj */
    /* 0x04 */ s32 in_primary_pass;               /* 1 while the first of the two volume passes is drawn: picks the materials (SimpleShadow_MObjSetup / SimpleShadow_PObjCallback); SimpleShadow_IsPrimaryPass */
    /* 0x08 */ s32 draw_enabled;     /* SimpleShadow_GetDrawEnabled */
    /* 0x0C */ s32 primary_pass;     /* nonzero: the first volume pass is drawn in colour, else only alpha is written (SimpleShadow_SetColorUpdate); fn_SimpleShadow_GetPrimaryPass */
    /* 0x10 */ s32 secondary_pass;   /* the same for the second pass; fn_SimpleShadow_GetSecondaryPass */
    /* 0x14 */ HSD_ObjAllocData pool; /* SimpleShadow, 0x4C each */
    /* 0x40 */ GXColor shadow_color;          /* the colour of the full-screen quad blended over the marked pixels; SimpleShadow_GX passes it to SimpleShadow_DrawScreenQuad; SimpleShadow_CreateManager clears it */
    /* 0x44 */ s32 shadow_blend_src; /* ... its GXSetBlendMode source factor */
    /* 0x48 */ s32 shadow_blend_dst; /* ... and destination factor */
    u8 pad4C[0x6C - 0x4C];
    /* 0x6C */ GXColor color[8];     /* per debug group (SimpleShadow_SetGroupColor) */
    /* 0x8C */ s32 layer_a[8];       /* per debug group (SimpleShadow_SetGroupBlend a; 7 by default) */
    /* 0xAC */ s32 layer_b[8];       /* (b; 6 by default) */
    u8 padCC[0xD0 - 0xCC];
} SimpleShadowSys; /* size 0xD0 */

extern SimpleShadowSys simpleShadowSys;
extern Vec3 var_simpleShadowVolumeVerts[34]; /* the unit box as a 16-sided column: top / bottom pairs, then the two centres */

/* The volumes' point test: a convex hull of planes.  SimpleShadowPlanes (simpleShadowPlanes, .bss 0x3F0) holds the
 * unit box's planes, built once by SimpleShadow_BuildPlanes from a triangle strip (SimpleShadow_InitPlanes resets it and inits the cache pool);
 * each volume's SimpleShadowPlaneCache (SimpleShadow_AllocPlaneCache copies the planes) is re-transformed by its box matrix in
 * SimpleShadow_RebuildPlaneCache and tested by SimpleShadow_IsPointInsidePlanes (inside = behind every plane). */
typedef struct SimpleShadowPlane {
    /* 0x00 */ Vec3 pos;
    /* 0x0C */ Vec3 nrm;
} SimpleShadowPlane; /* size 0x18 */

typedef struct SimpleShadowPlaneCache {
    /* 0x000 */ s32 valid;              /* 0 at alloc; SimpleShadow_RebuildPlaneCache only rebuilds while it is 0 */
    /* 0x004 */ s32 n;
    /* 0x008 */ SimpleShadowPlane planes[40];
} SimpleShadowPlaneCache; /* size 0x3C8 (the pool's object size) */

typedef struct SimpleShadowPlanes {
    /* 0x000 */ s32 n;
    /* 0x004 */ SimpleShadowPlane planes[40];
    /* 0x3C4 */ HSD_ObjAllocData pool; /* SimpleShadowPlaneCache */
} SimpleShadowPlanes; /* size 0x3F0 */

extern SimpleShadowPlanes simpleShadowPlanes;

/* the volume functions' definer forms (SimpleShadow_CreateGObj .. SimpleShadow_SetGroupBlend), for their callers */
struct HSD_GObj;
void SimpleShadow_CreateManager(void);      /* SimpleShadow_CreateManager: init simpleShadowSys */
void SimpleShadow_DestroyAll(void);
struct HSD_GObj* SimpleShadow_CreateGObj(void* desc);
void SimpleShadow_SetExtents(struct HSD_GObj* gobj, Vec3* v);
void SimpleShadow_SetUp(struct HSD_GObj* gobj, Vec3* in);
void SimpleShadow_SetEndpoints(struct HSD_GObj* gobj, Vec3* a, Vec3* b);
void SimpleShadow_SetRenderEnable(struct HSD_GObj* gobj); /* SimpleShadow_SetRenderEnable: visible = 1 */
void SimpleShadow_SetRenderDisable(struct HSD_GObj* gobj);     /* visible = 0 */
void SimpleShadow_EnablePointTest(struct HSD_GObj* gobj);
BOOL SimpleShadow_ContainsPoint(struct HSD_GObj* gobj, Vec3* p);
void SimpleShadow_SetGroupBlend(s32 i, s32 a, s32 b);
void SimpleShadow_SetGroupColor(s32 i, GXColor w);
/* 0x7F while p is inside a volume (plink 15, kind 8; simpleshadow.c), else 0xFF: the cameras' erase alpha */
u8 SimpleShadow_GetEraseAlphaAt(Vec3* p); /* the alpha byte for HSD_SetEraseColor (camera.c passes it unmasked) */
struct HSD_GObj;
void SimpleShadow_DestroyGObj(struct HSD_GObj* gobj);
void SimpleShadow_DisablePointTest(struct HSD_GObj* gobj);
s32 SimpleShadow_GetDrawEnabled(void);
s32 fn_SimpleShadow_GetPrimaryPass(void);
s32 fn_SimpleShadow_GetSecondaryPass(void);
s32 SimpleShadow_GetPrimaryPassOverride(struct HSD_GObj* gobj);
s32 SimpleShadow_GetSecondaryPassOverride(struct HSD_GObj* gobj);
s32 SimpleShadow_GetRenderFlag(struct HSD_GObj* gobj);
struct HSD_GObj;
/* the shadow MObj / PObj classes (SimpleShadow_MObjInfoInit, SimpleShadow_PObjInfoInit) that SimpleShadow_CreateJoint
 * loads its joint with, and the shadow PObj disp's vertex-desc cache (cleared to NULL on teardown) */
extern struct HSD_MObjInfo SimpleShadow_MObjInfo;
extern struct HSD_PObjInfo SimpleShadow_PObjInfo;
void* SimpleShadow_CreateJoint(void* desc);
SimpleShadowPlaneCache* SimpleShadow_AllocPlaneCache(void);
void SimpleShadow_FreePlaneCache(SimpleShadowPlaneCache* p);
s32 SimpleShadow_IsPointInsidePlanes(SimpleShadowPlaneCache* h, Vec3* v);
void SimpleShadow_SetColorUpdate(s32 on);
void SimpleShadow_UpdateTransform(struct HSD_GObj* gobj);
struct HSD_GObj;
struct HSD_PObj;
void SimpleShadow_PObjCallback(struct HSD_PObj* p, Mtx a, Mtx b, u32 c);
void SimpleShadow_InitPlanes(void);
s32 SimpleShadow_GetGroup(struct HSD_GObj* gobj);
void SimpleShadow_SetGroup(struct HSD_GObj* gobj, s32 group);
void SimpleShadow_ResetVtxCache(void);
void SimpleShadow_MObjInfoInit(void);
/* definer prototypes (the volume renderer and the plane cache) */
void SimpleShadow_GX(struct HSD_GObj* skip, u32 pass);
void fn_SimpleShadow_ManagerProc(struct HSD_GObj* gobj);
void SimpleShadow_AppendToGroup(struct HSD_GObj* gobj, struct HSD_GObj** group);
void SimpleShadow_DrawGroups(struct HSD_GObj* lists[][12]);
void SimpleShadow_RebuildPlaneCache(SimpleShadowPlaneCache* d, Mtx m);
void SimpleShadow_PObjInfoInit(void);
void SimpleShadow_BuildPlanes(u8* strip, Vec3* verts);

#endif
