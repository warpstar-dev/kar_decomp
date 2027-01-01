#ifndef GAME_MPCOLL_H
#define GAME_MPCOLL_H

/*
 * Prototypes of the mpcoll functions.  The names with the fn_ prefix rest on weaker evidence than the plain ones.
 */

#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtxtypes.h"
#include "game/mpcolltypes.h"
#include "game/sfxid.h"
#include "game/flagbits.h"

struct MpColl;
struct RdModelGroups;
struct RdModelDObjs;
struct RdMotionGroup;
struct RdModelBranchDesc;
struct RdModelTObjs;
struct GrGlobal;

struct RdWork;
struct HSD_GObj;
void Rider_UpdateSpringDelayedInput(struct RdWork* p); /* 0x80199C14; the definer's RdWork* */
/* Rider_UpdateSpring(p, 0) (the aux rider joint spring with no input); its (void) callers are one-line rider state
 * callbacks that pass the rider through in r3. */
struct RdWork;
void Rider_UpdateSpringNoInput(struct RdWork* p);
void mpRunDefaultCollisionResponse(struct MpColl* p); /* 0x802460D4 */

/*
 * MpColl (`mcp`: HAL's own name, "not find FreeMpColl!! mcp = %x" in mpFreeMpColl and mpcoll.h:0xF9
 * `mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere`; kar_wj MpCollHandle): one map-collision query object,
 * HSD_ObjAlloc'd from mpcoll_handle_pool and kept in a singly linked list. Its contact lists at +0x44 are read by the
 * face kind queries (mpGetDashZone .. mpFindZoneFaceContactByKind): `zones` are ground zones touched as a whole (their
 * face 0 decides), `faces` single (zone, face) contacts; the face kind is grGlobal->zone[zone].face[face].kind &
 * 0x1FFFFFF.
 */

typedef struct MpCollFaceContact {
    s32 zoneId;
    s32 face;
    Vec3 pos; /* the contact point */
    Vec3 contact_ofs; /* the contact point relative to the sphere centre at the contact (mpCalcContactOffset), as MpCollFaceHit.contact_ofs; mpCalcContactOffset(pos, vel, t, &pos, &it) (fn_mpzone_ScanOneZoneCandidate) */
} MpCollFaceContact; /* 0x20 */

/* the report's face lists (mplib.h asserts "cgf_all->coll_info & GrCFK_Under / _Wall / _Top" before each kind's list is
 * read; emmap.c Enemy_KnockbackEnvColl, itmap.c Item_GetEnvContact, mpresponse.c view it the same way).
 * MpCollFace is one touched ground face (`cgf_all`): coll_info has bit 1 (GrCFK_Under), 2 (GrCFK_Wall) and 4
 * (GrCFK_Top) for the kinds it has hits of, each kind its own hit list (hit[0].id is the face id: grGetFaceNormal). */
typedef struct MpCollFaceHit {
    s32 id;                        /* the face id */
    f32 time;                      /* each kind's hit list is kept sorted by it (mpcollreport_InsertSortedFaceContact) */
    Vec3 pos;                      /* the hit point */
    Vec3 contact_ofs;              /* the hit point relative to the sphere centre: the response puts the centre at pos -
                                    * it (mpresponse.c), lbvector_SetLength rescales it to the end radius; the slope
                                    * tests take it as the contact direction (vcmap.c: pi - its angle to
                                    * base_up) */
    s32 on_edge; /* 0 = the sphere met the face's inside, 1 = one of its edges (mpTestSphereVsFace): the response then pushes against contact_ofs instead of along the face normal (mpresponse.c) */
    f32 plane_dist; /* the sphere surface's distance from the face's plane at the start of the move (mpPlaneDistanceMinusRadius; 0 when on_edge); < 0 = it began inside and is put back on the contact first */
    s32 depth;                       /* the response's recursion depth that found the hit (fn_mpresponse_ResolveSphereMotionRecursive); 0 = met by the move itself: a wall hit always counts then (vcCheckNewWallHit); tested == 0 on a wall hit (vcCheckNewWallHit) */
} MpCollFaceHit; /* 0x2C */

/* the per-kind lists are arrays (mpcollreport_InsertSortedFaceContact indexes them with the kind number k; kind k is
 * coll_info bit 1 << k). */
enum {
    MpCollKind_Under = 0,          /* GrCFK_Under */
    MpCollKind_Wall = 1,           /* GrCFK_Wall */
    MpCollKind_Top = 2             /* GrCFK_Top */
};

typedef struct MpCollFaceHitList {
    MpCollFaceHit* hits;           /* from mpcoll_report_subentry_pool (1 hit) or mpcoll_report_detail_pool (20) */
    s32 num;
} MpCollFaceHitList;

typedef struct MpCollFace {
    u8 kind;                       /* 1 / 2 / 4: the kind whose first hit is earliest (0: none) */
    u8 coll_info;                  /* GrCFK_* */
    u8 pad2[2];
    MpCollFaceHitList list[3];     /* per kind (MpCollKind_*) */
} MpCollFace;

/* the report's face record at 0x1C0: cur = this frame's face, prev = the last frame's
 * (mpcollreport_RollCurrentFaceToPrevious copies cur to prev and clears cur.id; mpcollreport_ClearFaceHistory
 * clears both ids; grcoll.c mpIsTouchingJoint tests prev.id). */
typedef struct MpCollFaceRecord {
    s32 id;                        /* a face id (-1 = none) */
    Vec3 v;                        /* the face point (mpcollreport_SetCurrentFace) */
} MpCollFaceRecord;
typedef struct MpCollFaceHistory {
    MpCollFaceRecord cur;
    MpCollFaceRecord prev;
} MpCollFaceHistory;

typedef struct MpCollFaceList {
    MpCollFace* face[10];
    s32 n;
} MpCollFaceList; /* 0x2C */

/* The 0x1E0 report: the faces touched, sorted by kind (the first non-empty list decides: Enemy_KnockbackEnvColl). */
typedef struct MpCollReport {
    /* 0x000 */ MpCollFace faces[10]; /* the touched faces (mpcollreport.c: mpcollreport_ClearContactLists clears them) */
    /* 0x118 */ s32 nFaces;
    /* 0x11C */ MpCollFaceList bykind[3]; /* per kind (MpCollKind_*): the faces that have hits of it, in insertion order */
    /* 0x1A0 */ MpCollFace best;    /* faces[nFaces] (or the one before it when that has no hits): mpcollreport_ResetContactsPreserveBest */
    /* 0x1BC */ s32 cap;            /* each hit list's capacity: 1 or 20, the pool kind (mpcollreport_AllocContactLists) */
    /* 0x1C0 */ MpCollFaceHistory history;
} MpCollReport; /* 0x1E0 (mpcoll_report_pool: HSD_ObjAllocInit(.., 0x1E0, 4) in mpcoll_InitReportPool) */

#define MpCollResult_ZoneId_Max 20
#define MpCollResult_ZoneFaceId_Max 20
typedef struct MpCollContacts {
    MpCollReport* report;          /* the 0x1E0 report (mpFreeMpColl frees it with mpcoll_FreeReport into mpcoll_report_pool) */
    s32 zones[MpCollResult_ZoneId_Max];
    s32 zoneResultNum;
    MpCollFaceContact faces[MpCollResult_ZoneFaceId_Max];
    s32 zoneFaceResultNum;
} MpCollContacts;

/*
 * The sphere shape of an MpColl (rp->shape while shape_kind == 0, kar_wj MpCollSphereShape; mpcoll.h:0xF9
 * asserts `mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere` before every use). radius_start/radius_end:
 * the swept sphere's radius at the segment's two ends (kar_wj kar_mpcoll_lerp_sphere_radius lerps them;
 * mpcoll_UpdateSphereAabb passes both to the swept-AABB builder mpresponse_BuildSweptSphereAabbCenterExtents). cur/prev and a/b are the unit views' names.
 */
typedef struct MpCollSpherePair {
    Vec3 a;
    Vec3 b;
} MpCollSpherePair;

/* the sphere's rough-check points (MpCollSphere.rough; 3 per sphere: mpcoll_sphere_rough_check_pool objects are 0x30,
 * vcUpdateRough asserts the index < 3); id is a ground face id (-1 = none), valid while MpColl.rough_enabled. */
typedef struct MpCollRoughPoint {
    Vec3 pos;
    s32 id;
} MpCollRoughPoint;

/* the sphere's control segments (`sphere->ctrlSeg`: mplib.c's "already alloc sphere->ctrlSeg!!", "0 <= ctrlSegId &&
 * ctrlSegId < sphere->ctrlSeg->num"; valid while MpColl.ctrl_seg_enabled, "mpCollChkCtrlSegChk(mcp, Mp_CollKind_All)"):
 * mpUpdateCtrlSegHits casts each segment (moved by mpBuildBasisMtx' matrix) against the ground faces and
 * keeps the nearest hit. */
typedef struct MpCollCtrlSegEntry {
    /* 0x00 */ Vec3 start;
    /* 0x0C */ Vec3 d;             /* start + d is the far end */
    /* 0x18 */ f32 max_dist;            /* a face farther from start than this along d does not count (mpUpdateCtrlSegHits); the hit parameter limit */
    /* 0x1C */ s32 face;           /* the face hit (-1: none; mpClearCtrlSegHits) */
    u8 pad20[4];
    /* 0x24 */ Vec3 hit;
    u8 pad30[0x48 - 0x30];
} MpCollCtrlSegEntry; /* 0x48 */
typedef struct MpCollCtrlSeg {
    MpCollCtrlSegEntry seg[5];
    s32 num;
} MpCollCtrlSeg;

typedef struct MpCollSphere {
    /* 0x00 */ MpCollSpherePair cur;
    /* 0x18 */ MpCollSpherePair prev;
    /* 0x30 */ f32 radius_start;
    /* 0x34 */ f32 radius_end;
    /* 0x38 */ Vec3 local_pos; /* the sphere centre in the segment's contact basis: mpInitSphere stores it,
                            * PSMTXMultVec(basis, &it) places pos / next_pos (mpInitSphere,
                            * mpUpdateSweptSphereSegment) */
    /* 0x44 */ MpCollCtrlSeg* ctrlSeg;
    /* 0x48 */ MpCollRoughPoint* rough; /* `sphere->rough` (mplib.c: "already alloc sphere->rough!!") */
} MpCollSphere; /* 0x4C */

typedef struct MpColl {
    /* 0x00 */ struct MpColl* next; /* the live list (mpFreeMpColl unlinks) */
    /* 0x04 */ struct HSD_GObj* owner; /* mpAllocColl(owner): the rider / machine / weapon GObj (NULL for items, enemies, db) */
    /* 0x08 */ Vec3 pos;           /* the query position (mpGetHealZone measures zones against it) */
    /* 0x14 */ Vec3 vel;           /* its velocity (mpPlayZoneFgm: |vel| > fgm->radius plays the zone sound) */
    /* 0x20 */ Vec3 next_pos; /* this step's target position: vel = it - pos (mpUpdateSweptSphereSegment,
                                 * mpresponse.c); = pos at the (re)start (mpInitSphere,
                                 * mpSetSpherePos) */
    /* 0x2C */ MpCollAabb aabb;    /* the swept box (mpcoll_UpdateSphereAabb: mpresponse_BuildSweptSphereAabbCenterExtents(&pos, &pos + vel, &aabb, r0, r1)) */
    /* 0x44 */ MpCollContacts contacts;
    /* 0x320 */ s32 saved_face;    /* the saved response face (mpGetSavedRailContact returns it with saved_rail_t /
                                    * saved_sweep_t; mpClearSavedRailContact sets -1; mpUpdateSavedRailContact
                                    * stores saved_face .. saved_seg_t together) */
    /* 0x324 */ s32 saved_seg;     /* its segment index (mpUpdateSavedRailContact: the j of grRailGetCollSegment(rails, i, j) / grChkRailSplineStartDrawSegId) */
    /* 0x328 */ f32 saved_sweep_t; /* where along the sweep it was met (mpClampPointSegmentParam(pos, pos + vel, ..)); a
                                    * closer hit replaces it */
    /* 0x32C */ f32 saved_seg_t;   /* the parameter along that segment (ClampPointSegmentParam(a, b, ..); grRailGetCollSplineLength(rails, i, j, t)) */
    /* 0x330 */ f32 saved_rail_t; /* the whole rail's spline parameter there (grRailGetCollSplineLength(rails, saved_face, saved_seg, saved_seg_t)): EmWork.rail_t / VcWork mv.rail.param start from it */
    /* 0x334 */ f32 break_speed_loss;          /* the speed a breakable gr yaku takes off it (gryakubreakcommon.c; vcApplyBreakSpeedLoss) */
    /* 0x338 */ u8 var_broke_yaku : 1;    /* set with break_speed_loss (the yaku broke) */
    u8 pad339[0x33C - 0x339];
    /* 0x33C */ s32 shape_kind;    /* 0 = sphere (mpcoll.h:0xF9 assert) */
    /* 0x340 */ MpCollSphere* shape;
    /* 0x344 */ f32 weight;             /* the owner's weight (rider / machine weight, else 0): a hit does it times the squared speed as damage */
    /* 0x348 */ s32 x348;
    /* 0x34C: the switches of the contact tests; the setter of each also resets the state it gates */
    u8 var_face_enabled : 1;            /* 0x80: the sphere against the ground faces (cleared for the spawning enemies, set at the knock-back) */
    u8 zone_enabled : 1;                /* 0x40: the zone contacts: contacts.zones / faces (mpSetSphereZoneEnabled) */
    u8 rail_enabled : 1;                /* 0x20: the rail contact: saved_face .. saved_rail_t (mpSetSphereRailEnabled) */
    u8 rough_enabled : 1;               /* 0x10: the rough-check points, shape->rough (mpSetSphereRoughCheckEnabled) */
    u8 ctrl_seg_enabled : 1;            /* 0x08: the control segments' face hits, shape->ctrlSeg (mpSetSphereCtrlSegEnabled) */
    u8 break_joint_enabled : 1;         /* 0x04: a hit on a joint of type 3 calls its yakumono (mpIsBreakJointFace; "*joint_num < Mp_BreakJoint_Num"); machines only */
    u8 : 2;
    u8 pad34D[3];
} MpColl; /* 0x350 */

/* mpcoll / mpresponse helpers. */
void mpcoll_UpdateSphereAabb(MpColl* p);                                 /* 0x802414DC: rebuilds p->aabb from pos, pos + vel and the sphere radii */
f32 mpcoll_GetSphereRadius(MpColl* c, f32 t); /* the sphere radius at sweep time t (radius_start..radius_end) */
f32 mpcollreport_SignedPlaneDistance(Vec3* a, Vec3* b, Vec3* n); /* 0x80242B78 */
s32 mpCalcTriangleNormal(Vec3* a, Vec3* b, Vec3* c, Vec3* out);       /* 0x8024347C */
void mpApplyTwoTransforms(MtxPtr a, MtxPtr b, Vec3* src, Vec3* dst); /* 0x802440AC */
f32 mpClampPointSegmentParam(Vec3* a, Vec3* b, Vec3* c); /* 0x8024421C */
BOOL mpIsMtxEqual(MtxPtr a, MtxPtr b);
MpColl* mpAllocColl(struct HSD_GObj* owner);            /* 0x80241228: a handle from mpcoll_handle_pool, linked on mpcollFirstCollObj */
MpColl* mpAllocSphereHandle(struct HSD_GObj* owner); /* 0x80245B4C: mpAllocColl(owner) with a sphere shape */
void mpFreeSphereHandle(MpColl* p);                  /* 0x80245ED0 */
void mpresponse_ExpandAabbWithPoint(Vec3* min, Vec3* max, Vec3* v); /* 0x8024A608 */
void mpresponse_VecMin(Vec3* a, Vec3* b);                          /* 0x8024A684 */
void mpresponse_VecMax(Vec3* a, Vec3* b);                          /* 0x8024A6C4 */
void mpresponse_BuildAabbCenterExtents(MpCollAabb* box, Vec3* min, Vec3* max); /* 0x8024A704 */
void mpresponse_BuildSphereAabbCenterExtents(Vec3* c, MpCollAabb* box, f32 r);             /* 0x8024A790 */
void mpresponse_BuildCapsuleAabbCenterExtents(Vec3* p, Vec3* q, MpCollAabb* box, f32 r);  /* 0x8024A86C */
void mpresponse_BuildSweptSphereAabbCenterExtents(Vec3* p, Vec3* q, MpCollAabb* box, f32 r1, f32 r2); /* 0x8024A9C0: the swept-sphere box */
void mpresponse_BuildSegmentAabbCenterExtents(Vec3* p, Vec3* q, MpCollAabb* box);         /* 0x8024AC68 */
void mpBuildPointAabbCenterExtents(Vec3* src, MpCollAabb* dst);                /* 0x8024AD8C */

/* the report pool and mpcollreport.c. */
struct GrColl;
MpCollReport* mpcoll_AllocReport(void);                            /* 0x802416CC: from mpcoll_report_pool, 1-hit lists */
void mpcoll_FreeReport(MpCollReport* p);                           /* 0x8024170C */
void mpcollreport_AllocContactLists(MpCollReport* p, s32 type);    /* type 1 / 20: the hit pool (sets cap) */
void mpcollreport_ClearAllContacts(MpCollReport* p);
void mpcollreport_ResetContactsPreserveBest(MpCollReport* p);
void mpcollreport_ClearContactLists(MpCollReport* p);
void mpcollreport_InsertSortedFaceContact(MpCollReport* m, s32 idx, struct GrColl* gc, s32 id, Vec3* a, Vec3* b, s32 c, s32 ev, f32 t, f32 d);
void mpcollreport_RemoveFaceHit(MpCollReport* m, s32 entry, u8 kind, s32 idx);
void mpcollreport_FreeContactLists(MpCollReport* p);

/* the handle reset helpers (mpcoll.c). */
void mpcollreport_ClearFaceHistory(MpCollFaceHistory* p);          /* 0x80242B10 */
void mpcollreport_RollCurrentFaceToPrevious(MpCollFaceHistory* p); /* 0x80242B20 */
void mpcollreport_ClearCurrentFace(MpCollFaceRecord* p);           /* 0x80242B4C: id = -1 */
void mpcollreport_SetCurrentFace(MpCollFaceRecord* p, s32 id, Vec3* v); /* 0x80242B58 */
struct GrColl;
BOOL mpIsBreakJointFace(MpColl* p, struct GrColl* coll, s32 face);             /* break_joint_enabled and the face's joint is type 3 */
void mpBuildBasisMtx(Vec3* a, Vec3* b, Vec3* c, f32 (*m)[4]); /* mpmath.c */
struct HSD_CObj;
f32 (*fn_rdBuildOffsetViewMtx(struct HSD_CObj* cobj, Vec3* t2, Vec3* t1, Mtx out))[4]; /* rdmachine.c */
void mpClearCtrlSegHits(MpColl* mcp);                              /* 0x8024ADB8: every probe segment's face = -1 */
void mpUpdateCtrlSegHits(MpColl* obj, struct GrColl* coll, s32 flags); /* 0x8024AE90 */
void mpAllocSphereRoughCheck(MpColl* p);                          /* sphere->rough from mpcoll_sphere_rough_check_pool */
void mpSetSphereRoughCheckVectors(MpColl* mcp, Vec3* a, Vec3* b, Vec3* c); /* rough[0..2].pos */
s32 mpGetSavedRailContact(MpColl* p, f32* a, f32* b);             /* 0x80247E00: saved_face (-1: none), *a = saved_rail_t, *b = saved_sweep_t */
void mpClearZoneContacts(MpColl* p);                        /* 0x8024B49C: contacts.nZones / nFaces = 0 */
void mpClearSphereRoughCheckHits(MpColl* mcp);                       /* 0x8024C4F0: the rough-check point ids = -1 (rough_enabled) */
void mpUpdateSphereRoughCheckHits(MpColl* o, struct GrColl* c, Vec3* pos, Vec3* ofs, s32 flags); /* 0x8024C5B4: the rough-check points against GrColl.rough */
void mpClearSavedRailContact(MpColl* p);                   /* 0x8024DA44: saved_face = -1 */

s32 mpGetDashZone(struct MpColl* obj);
s32 mpGetSpinZone(struct MpColl* obj);
s32 mpGetFloorSwitchZone(struct MpColl* obj);
s32 fn_mpGetTestSwitchZone(struct MpColl* obj);

void mpRunPassThroughCollisionResponse(MpColl* p);
void mpRunUnderCollisionResponse(MpColl* p);
void mpRunNoWallPushCollisionResponse(MpColl* p);
/* mpresponse.c's sphere collision step (mpRunDefaultCollisionResponse .. fn_mpRunTwoPassCollisionResponse call it with fixed arguments) */
void mpresponse_RunSphereCollisionResponse(MpColl* o, s32 norm, s32 a2, s32 mask, s32 flags, s32 max, s32 maxdepth);
/* the rest of mpresponse.c (0x802480E8) */
void mpresponse_ComputeSphereContactResponseVector(MpColl* o, struct GrColl* t, s32 idx, Vec3* base, s32 norm, Vec3* out, f32 len);
void fn_mpresponse_ResolveSphereMotionRecursive(MpColl* o, struct GrColl* t, s32 idx, s32 max, s32 norm, s32 a5, s32 mask, s32 flags,
                                                s32 s8, s32 depth, s32 maxdepth, s32 s11);
s32 mpresponse_ProcessBreakJoints(MpColl* o, struct GrColl* t, s32 idx);
s32 mpresponse_CheckCrushContactNormals(MpColl* o, struct GrColl* t, s32 idx, s32 d);
void mpresponse_GetContactNormal(struct GrColl* gcp, s32 id, s32 flag, Vec3* v, Vec3* out);
s32 mpresponse_PushOutSphereFromContacts(MpColl* mcp, struct GrColl* gcp, s32 idx, Vec3* pos);
void mpresponse_ResolveContactPushoutLoop(MpColl* a, struct GrColl* b, s32 c, Vec3* d);
/* their mp callees */
void mpTestSweptSphereVsColl(MpColl* o, struct GrColl* t, s32 idx, s32 a5, s32 flags, s32 depth, s32 s11);
void mpRollContacts(MpColl* p);
void mpClearContactLists(MpColl* p);
void mpResolveMovingJointCollision(MpColl* o, struct GrColl* c, s32 a2, s32 a3, s32 a4, s32 flags, s32 a6, s32 a7, Vec3* outPos,
                                             f32* outT, Vec3* outSeg, MpCollAabb* outBox);
void fn_mpRunZoneOnlyCollisionResponse(MpColl* p);
s32 mpGetSuperJumpZone(struct MpColl* o, f32* out);
s32 mpGetJumpCamZone(struct MpColl* o);
s32 mpGetJumpZone(struct MpColl* o);
s32 mpGetCopyWheelZone(struct MpColl* obj);
s32 mpGetDownforceZone(struct MpColl* obj);
s32 mpGetCatchZone(struct MpColl* obj);
s32 fn_80247284(struct MpColl* obj);
s32 mpGetCannonCamZone(struct MpColl* obj);
s32 mpGetGondolaExitZone(struct MpColl* obj);
s32 mpGetContactZone(struct MpColl* obj);
s32 mpGetNoTakeoffZone(struct MpColl* obj);
s32 fn_80247678(struct MpColl* obj);
s32 mpGetFgmZone(struct MpColl* obj);
s32 mpGetCastleChamberZone(struct MpColl* obj);
void mpPlayZoneFgm(struct MpColl* obj, s32 blk);
s32 mpGetHealZone(struct MpColl* obj);
f32 mpGetFaceMoveDelta(Vec3* pos, s32 i, Vec3* out, Vec3* a, Vec3* b, Vec3* c, Vec3* d);

f32 mpPlaneDistanceMinusRadius(Vec3* a, Vec3* b, Vec3* n, f32 d);
s32 mpSolveSweptSphereVsPoint(Vec3* p0, Vec3* p1, Vec3* d, f32* out, f32 h, f32 r0, f32 r1);
s32 mpSolveSweptSphereVsEdge(Vec3* p, Vec3* n, Vec3* c0, Vec3* d, f32* out, f32* out2, f32 h, f32 r0, f32 r1);
s32 mpTryNormalize(Vec3* v, Vec3* out);
s32 mpIsPointInPolygon(Vec3* v, Vec3* n, Vec3* p, s32 count);
s32 mpGetTriangleOutsideEdgeMask(Vec3* v, Vec3* n, Vec3* p); /* the 3-vertex point-in-polygon test (mpGetOutsideEdgeMask(v, n, p, 3)) */
void mpTransformAxisPair(Mtx a, Mtx b, Vec3* p0, Vec3* p1, Vec3* o0, Vec3* o1);
void mpProjectPointOnLine(Vec3* a, Vec3* b, Vec3* c, f32* t, Vec3* out);
void mpUpdateBestSweptContact(Vec3* a, Vec3* b, Vec3* c, Vec3* d, f32* best, Vec3* out, Vec3* res, f32 t, f32 s);
void mpUpdateBestSweptPointContact(Vec3* a, Vec3* d, Vec3* p, f32* best, Vec3* hit, Vec3* out, f32 dummy, f32 t);
s32 mpTestSphereVsFace(Vec3* pos, Vec3* vel, Vec3* dirIn, MpCollAabb* box, struct GrColl* gc, s32 id, s32 flags, f32* out, f32 rad, f32 rad2,
                f32 lenIn, Vec3* outPos, Vec3* outBase, s32* kind, f32* t);
f32 mpGetFacePushOutLimit(struct GrColl* p, s32 i, f32 x); /* 0x80244880: -x, or a pool constant when the face's flags have 0x10000 */
s32 mpTestSphereVsFaceEdges(Vec3* pos, Vec3* dir, struct GrColl* coll, s32 id, f32* best, Vec3* hit, Vec3* res, s32 mask, f32 f0, f32 f1,
                f32 rad);
struct Vec3;
void mpInitSphere(MpColl* p, Vec3* pos, Vec3* fwd, Vec3* up, Vec3* local_pos, s32 n, f32 radius, f32 weight);
void mpSetSpherePos(MpColl* p, struct Vec3* obj, Vec3* a, Vec3* b);
void mpUpdateSweptSphereSegment(MpColl* p, Vec3* pos, Vec3* fwd, Vec3* up, s32 n, f32 weight, f32 radius); /* radius -1.0f: keep the current one */
void mpRunFirstContactCollisionResponse(MpColl* p);
void fn_mpRunTwoPassCollisionResponse(MpColl* p);
s32 mpGetDashGateZone(MpColl* obj);
void mpPlayDashZoneFgm(MpColl* o, s32 id);
s32 mpGetSwitchZone(MpColl* obj);

void mpcollreport_ClearFace(MpCollReport* p, s32 idx);
/* the MpColl.flags setters (mpAllocSphereHandle sets their defaults) */
void mpSetSphereFaceEnabled(MpColl* p, s32 on);
void mpSetSphereBreakJointEnabled(MpColl* p, s32 on);
void mpSetSphereZoneEnabled(MpColl* p, s32 on);
void mpSetSphereRailEnabled(MpColl* p, s32 on);
void mpSetSphereRoughCheckEnabled(MpColl* p, s32 on);
void mpSetSphereCtrlSegEnabled(MpColl* p, s32 on);
void fn_mpTouchContactZone(struct MpColl* arg, s32 idx);
void fn_mpHandleDownforceZoneAudio(struct MpColl* obj, s32 idx); /* VcWork's env_sphere and the downforce zone hit */
void mpPushSwingFloor(s32 i, Vec3* a, Vec3* b);
s32 mpGetLocalDeadZone(MpColl* obj);

struct PartsVisDesc;
void rdInitModelGroups(struct PartsVisDesc* group_desc, struct RdModelGroups* p, struct RdModelDObjs* b);
void Rider_DetachModel(struct RdWork* obj, struct RdModelDObjs* dobjs, struct RdModelBranchDesc* desc); /* the definer's form (Rider_DetachModel) */
void Rider_AttachModel(struct RdWork* r, struct RdModelDObjs* dobjs, struct RdModelTObjs* tobjs, struct RdModelGroups* groups,
                 struct RdModelBranchDesc* desc); /* the definer's form */
void Rider_SetHurtState(struct RdWork* p, s32 a); /* the definer's form */

/* the collision kd tree: mpcoll_Init stores lbKdCollCreate() here; the mp responders and debug views query it */
struct LbKdColl;
extern struct LbKdColl* mpcollKdColl;
/* the MpColl handle pool (mpcoll_Init initialises it; mpAllocColl allocates, the mpcoll.c free returns to it) */
struct HSD_ObjAllocData;
extern struct HSD_ObjAllocData mpcoll_handle_pool;

struct MpColl;
struct RdWork;
void Rider_SetupSecondModelJoints(struct RdWork* r);
s32 mpGetRangeZoneId(struct MpColl* obj);

struct GrColl;
struct MpColl;
struct RdWork;
struct Vec3;
void Rider_AllocSecondModelJoints(struct RdWork* p);
void Rider_ResetSpring(struct RdWork* p);
void Rider_TickSpringDelay(struct RdWork* p);
void Rider_DecayKnockbackVel(struct RdWork* p);
void mpInit(void);
void mpcoll_Init(void);
void mpClearContacts(struct MpColl* p);
void mpResetAllContacts(struct MpColl* p);
void mpFreeMpColl(struct MpColl* obj);
void mpcoll_InitReportPool(void);
void mpcoll_InitReportSubpools(void);
s32 mpIsPointInTriangle(struct Vec3* v, struct Vec3* n, struct Vec3* p);
s32 mpGetQuadOutsideEdgeMask(struct Vec3* v, struct Vec3* n, struct Vec3* p);
s32 mpFindZoneFaceContactByKind(struct MpColl* obj, s32 type, u8** out);
void mpzone_ScanSweptSphereZones(struct MpColl* o, struct GrColl* c, struct Vec3* pos, struct Vec3* vel, s32 flags, f32 r1, f32 r2);

struct MpColl;
struct MpColl* mpcoll_GetFirstCollObj(void);
extern struct MpColl* mpcollFirstCollObj; /* the live list head (mpAllocColl links, mpFreeMpColl unlinks) */
f32 mpComputeAirflowVector(struct HSD_GObj* gobj, struct MpColl* mcp, struct Vec3* out);
f32 fn_mpGetBestStarSlipForce(struct HSD_GObj* gobj, struct MpColl* b, struct Vec3* c);
f32 mpGetConveyorSpeed(struct Vec3* pos, s32 idx, struct Vec3* out);

struct MpColl;
void mpGetSphereOwnerPos(struct MpColl* p, struct Vec3* out);
s32 mpSolveRayPlane(struct Vec3* a, struct Vec3* b, struct Vec3* c, struct Vec3* d, f32* out);
struct GrColl;
struct MpColl;
struct Vec3;
f32 mpClipSegmentToPlanes(Vec3* a, Vec3* b, Vec3** pts, Vec3** nrms, s32 n);
void mpairflow_AccumulateReportZoneAirflow(struct GrGlobal* gp, struct GrColl* gr, struct MpColl* w, struct Vec3* out);
s32 mpGetOutsideEdgeMask(Vec3* v, Vec3* n, Vec3* p, s32 count);
void mpCalcContactOffset(Vec3* a, Vec3* d, f32 s, Vec3* c, Vec3* out); /* mpsphereface.c; fn_mpzone_ScanOneZoneCandidate */

extern struct HSD_ObjAllocData mpcoll_report_pool;

extern struct HSD_ObjAllocData mpcoll_report_detail_pool;
extern struct HSD_ObjAllocData mpcoll_report_subentry_pool;

struct GrRailAll;
s32 mpBuildSweptSphereFaceRay(struct Vec3* a, struct Vec3* b, struct Vec3* c, struct Vec3* d, struct Vec3* p, struct Vec3* r, struct Vec3* n, f32* len, f32 t, f32 s, f32 l);
void mpUpdateSavedRailContact(struct MpColl* o, struct GrRailAll* c, struct Vec3* pos, struct Vec3* off, u32 flags, f32 r0, f32 r1);

/* what MpColl.shape points to (the asserts of mpcoll.h and mplib.h) */
enum { Mp_CollShapeKind_Sphere = 0 };

/* named by the asserts of mpcoll.h (0xF9) and mplib.h */
static inline s32 mpCollGetShapeKind(MpColl* mcp) { return mcp->shape_kind; }

/* mpcoll.h:0xF9: the sphere of a sphere collision */
static inline MpCollSphere* mpCollGetSphere(MpColl* mcp)
{
    if (mpCollGetShapeKind(mcp) != Mp_CollShapeKind_Sphere) {
        __assert("mpcoll.h", 0xF9, "mpCollGetShapeKind(mcp) == Mp_CollShapeKind_Sphere");
    }
    return mcp->shape;
}

/* the kind bits of a collision's parts, tested by the two checks below; the asserts of mplib.c and mplib.h pass the mask of
 * all of them (Mp_CollKind_All; 0x2F is what the default passes hand on, the asserts only prove the two bits) */
enum { Mp_CollKind_Rough = 0x8, Mp_CollKind_CtrlSeg = 0x20, Mp_CollKind_All = 0x2F };

/* the sphere has rough-check points / control segments and they are on */
static inline s32 mpCollChkRoughChk(MpColl* mcp, s32 kind)
{
    MpCollSphere* sphere = mpCollGetSphere(mcp);
    s32 ok = 0;
    if ((kind & Mp_CollKind_Rough) && sphere->rough != NULL && mcp->rough_enabled) {
        ok = 1;
    }
    return ok;
}

static inline s32 mpCollChkCtrlSegChk(MpColl* mcp, s32 kind)
{
    MpCollSphere* sphere = mpCollGetSphere(mcp);
    s32 ok = 0;
    if ((kind & Mp_CollKind_CtrlSeg) && sphere->ctrlSeg != NULL && mcp->ctrl_seg_enabled) {
        ok = 1;
    }
    return ok;
}

#endif
