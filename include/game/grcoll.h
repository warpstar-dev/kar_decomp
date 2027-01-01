#ifndef GAME_GRCOLL_H
#define GAME_GRCOLL_H

/*
 * Prototypes of the grcoll functions.  The fn_grcoll_* names rest on weaker evidence than the plain ones (most come
 * from refs/kar_wj).
 */

#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "dolphin/mtxtypes.h"

#include "game/grlib.h" /* grIsFaceIdInvalid / grGetFaceNormal / grGetCurrentCourseKind are grlib.c's */
struct GrPartsAll;

/* the grcoll joint/zone lookups (grcoll_GetFaceVertices..grcoll_SetJointColl). GrColl is game/grcolltypes.h,
 * GrCollJoint/GrCollZone are game/grglobal.h. */
struct GrColl;
struct GrCollJoint;
struct GrCollZone;
struct HSD_JObj;
void grcoll_GetFaceVertices(struct GrColl* p, s32 i, Vec3* a, Vec3* b, Vec3* c);
void grcoll_GetZoneAxisZ(struct GrColl* p, s32 i, Vec3* out);
void grcoll_GetZoneTranslate(struct GrColl* p, s32 i, Vec3* out);
Vec3* grcoll_GetZoneScale(struct GrColl* p, s32 i);
struct GrCollJoint* grcoll_FindJoint(struct GrColl* p, struct HSD_JObj* jobj);
struct GrCollZone* grcoll_FindZone(struct GrColl* p, struct HSD_JObj* jobj, s32* out);
struct GrCollZone* grcoll_FindZoneByKind(struct GrColl* p, struct HSD_JObj* jobj, s32 kind, s32* out);
void grcoll_SetJointColl(struct GrCollJoint* p, s32 collidable);
/* every yaku coll_func runs it first (breakcoll / breakhpcoll / breakcoral / breakicicle / breakfloor / breakhouse /
 * whispywoods, kinds 21 and 56) with the hitting MpColl, the ground collision and the yaku's own joint */
struct MpColl;
BOOL mpIsTouchingJoint(struct MpColl* o, struct GrColl* p, struct GrCollJoint* id);

struct GrCollDesc;
void grcoll_CountTotals(struct GrColl* total, struct GrCollDesc* coll_desc);
void grcoll_InitJoint(struct GrColl* gcp, struct GrColl* total, struct GrColl* root, struct GrCollDesc* desc, struct GrPartsAll* partsAll, s32 index);
void grcoll_UpdateJoint(struct GrColl* root, struct GrCollDesc* desc, s32 index);
void grcoll_UpdateMoving(struct GrColl* p, struct GrCollDesc* desc);
s32 grcoll_IsJointCollAll(struct GrCollJoint* p, s32 v);

struct GrGlobal;
void grcoll_Update(struct GrGlobal* gp);
void grcoll_SetJointForcedReflect(struct GrCollJoint* p, s32 forced_reflect);
/* sets collidable (as grcoll_SetJointColl does for one joint) on the faces of every joint; gryakuanim_SetCollEnabled */
void grcoll_SetAllJointsColl(struct GrColl* coll, s32 v);

void grcoll_GetFaceEdge(struct GrColl* p, s32 i, s32 edgeId, Vec3* a, Vec3* b);
void grcoll_GetZoneAxisY(struct GrColl* p, s32 i, Vec3* out);

/* grFreeStage's local prototype (frees the GrGlobal.coll tables). */
void grcoll_Free(struct GrGlobal* gp);

struct GXColor;
struct GrGlobal;
struct HSD_GObj;
struct Vec3;
void grLight_Anim(struct HSD_GObj* gobj);
void grLight_GX(struct HSD_GObj* gobj, u32 pass);
void grGetKirbyLightParam(struct GXColor* c0, struct GXColor* c1, struct Vec3* pos);
void grcoll_Init(struct GrGlobal* o);

struct GXColor;
struct GrColl;
struct GrCollDesc;
struct GrPartsAll;
struct HSD_CObj;
struct HSD_GObj;
void grCreateLight(struct HSD_GObj* ground);
void grCreateSecondaryLight(struct HSD_GObj* ground);
void grInitKirbyLight(struct HSD_GObj* gobj);
void grInitLights(struct GrGlobal* gp); /* the stage lights: grCreateLight, grCreateSecondaryLight, grInitKirbyLight, then the area light */
void fn_grFreeLights(struct GrGlobal* gp); /* its shutdown: the ground destroy passes the GrGlobal like its neighbours; only the area light hook goes */
void grcoll_Setup(struct GrColl* pool, struct GrColl* lim, struct GrColl* dst, struct GrCollDesc* c, struct GrPartsAll* partsAll);
struct GrDispBBoxCameraState;
void grDrawRootModel(struct HSD_GObj* gobj, struct HSD_CObj* cobj, s32 player, struct GrDispBBoxCameraState* view, u32 pass);
void grDrawTintQuad(struct HSD_CObj* cobj, struct GXColor* color);

struct HSD_GObj;
void grDrawAnimModel(struct HSD_GObj* gobj, u32 pass);
void grGX(struct HSD_GObj* gobj, u32 pass);
struct GrColl;
struct GrCollDesc;
void grcoll_Clear(struct GrColl* p);
void grcoll_UpdateAll(struct GrColl* root, struct GrCollDesc* desc);

/* named by the assert below */
static inline BOOL grCollChkFaceIllegal(GrColl* gcp, s32 id) { return gcp->face[id].illegal; }

/* grcoll.h:0xDD: a face that must be a legal one, and its normal */
static inline void grCollChkFace(GrColl* gcp, s32 id)
{
    if (grCollChkFaceIllegal(gcp, id)) {
        __assert("grcoll.h", 0xDD, "!grCollChkFaceIllegal(gcp, id)");
    }
}

static inline GrCollFace* grCollGetFace(GrColl* gcp, s32 id)
{
    if (grCollChkFaceIllegal(gcp, id)) {
        __assert("grcoll.h", 0xDD, "!grCollChkFaceIllegal(gcp, id)");
    }
    return &gcp->face[id];
}

static inline Vec3* grCollGetFaceNormal(GrColl* gcp, s32 id)
{
    if (grCollChkFaceIllegal(gcp, id)) {
        __assert("grcoll.h", 0xDD, "!grCollChkFaceIllegal(gcp, id)");
    }
    return &gcp->face[id].normal;
}

/* the face's normal turned round: the direction of a hit into the face */
static inline void grCollGetFaceInvNormal(GrColl* gcp, s32 id, Vec3* v)
{
    Vec3* p;
    grCollGetFace(gcp, id);
    p = &gcp->face[id].normal;
    v->x = -p->x;
    v->y = -p->y;
    v->z = -p->z;
}

#endif
