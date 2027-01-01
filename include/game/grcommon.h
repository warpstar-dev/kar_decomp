#ifndef GAME_GRCOMMON_H
#define GAME_GRCOMMON_H

/*
 * grcommon.c (its assert file name; grProjectPointOnLine..grSetIdBits): the bit counters. grBuildBitCounter / grBuildRailBitCounter clear one
 * of GrGlobal's bit counters and set the ids of bitCounterIdAll->lists[id] ("bitCounterIdAll->idParamNum > idParamId").
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "game/grglobal.h"
#include "game/grrangespline.h"

#define Gr_RailId_None -1

struct GrGlobal;
struct GrIdList;
struct GrIdListTbl;

struct GrColl;
/* the grparts contact of face id: the moving ground's displacement at pos and its axes */
f32 grGetFaceMoveDelta(struct GrColl* gcp, Vec3* pos, s32 id, Vec3* out_delta, Vec3* in_axis0, Vec3* in_axis1, Vec3* out_axis0,
                Vec3* out_axis1);
f32 grProjectPointOnLine(Vec3* a, Vec3* b, Vec3* p, Vec3* out);
u8* grBuildBitCounter(struct GrGlobal* gp, struct GrIdListTbl* bitCounterIdAll, s32 idParamId);
u8* grBuildRailBitCounter(struct GrGlobal* gp, struct GrIdListTbl* bitCounterIdAll, s32 idParamId);
void grSetIdBits(u8* bits, s32 nbits, struct GrIdList* list);

struct GrPosHdr;
struct GrPosHdr* grGetCurrentEnemypos(struct GrGlobal* gp);
struct GrPosHdr* grGetCurrentItempos(struct GrGlobal* gp);
struct GrAreaDesc* grGetCurrentItemAreapos(struct GrGlobal* gp);
struct GrAreaDesc* grGetCurrentVehicleAreapos(struct GrGlobal* gp);
struct GrPosHdr* grGetCurrentStartpos(struct GrGlobal* gp);
struct GrPosHdr* grGetCurrentVehiclepos(struct GrGlobal* gp);
struct GrZGeneData;
struct GrBoxGeneData;
struct EvDesc;
struct GrZGeneData* grGetZGeneData(struct GrGlobal* gp);
struct GrBoxGeneData* grGetItemData(struct GrGlobal* gp);
struct EvDesc* CityTrial_GetEventParam(struct GrGlobal* gp);
void grClearPicks(s32* arr, s32 n);
s32 grPickUnused(s32* arr, s32 idx, s32 n);
s32 grRollWeightedIndex(s32* arr, s32 n);

s32 grFindMixZoneAtPos(Vec3* pos, struct GrColl* gy);
f32 grcommon_sin(f32 x);
s32 grGetZonePriorityAtPos(struct GrGlobal* gx, Vec3* pos);

struct GrColl;
struct Vec3;
s32 Raycast_Do(struct GrColl* coll, struct Vec3* a, struct Vec3* b, s32 kind, s32 z, struct Vec3* out);
s32 grFindSweptSphereHit(struct GrColl* coll, struct Vec3* a, struct Vec3* b, s32 flags, s32 joints, struct Vec3* out, struct Vec3* pos, f32 rad, f32 rad2);
struct MpCollAabb;
s32 grTestRayVsFace(struct Vec3* a, struct Vec3* dir, struct MpCollAabb* box, struct GrColl* coll, s32 id, s32 kind, s32 z, f32* t,
                struct Vec3* hit, f32 len); /* mpairflow.c's rough-face test */

struct GrColl;
f32 grGetImpactSpeed(f32 angle, struct Vec3* dir, struct GrColl* gcp, s32 id, struct Vec3* pos);
s32 grFindZoneAtPosByKind(struct Vec3* pos, struct GrColl* gy, s32 kind);
f32 grCalcSuperJumpZoneStartFrame(struct Vec3* arg0, struct GrColl* data, s32 idx);

static inline struct LbKdtree* grGetKdtree(void) { return grGlobalP->tree; }

/* The stage's splines, checked. The course splines (GrGlobal.connect_spl) and the range splines (GrGlobal.range): the first two only
 * check an id, with the asserts of lines 0x12 / 0x13 and 0x1D / 0x1E; grInlGetLeftRangeSpline / grInlGetRightRangeSpline are named by
 * grrangespline.c's asserts. */
static inline void grInlCheckCourseSplId(GrConnectSpl* connect_spl, s32 course_spl_id)
{
    BOOL ok;
    if (connect_spl == NULL) {
        __assert("grcommon.h", 0x12, "connect_spl");
    }
    ok = 0 <= course_spl_id && course_spl_id < connect_spl->spline->num;
    if (!ok) {
        __assert("grcommon.h", 0x13, "0 <= course_spl_id && course_spl_id < connect_spl->spline->num");
    }
}

static inline void grInlCheckRangeSplId(GrRangeData* rangeData, s32 range_spl_id)
{
    BOOL ok;
    if (rangeData == NULL) {
        __assert("grcommon.h", 0x1D, "rangeData");
    }
    ok = 0 <= range_spl_id && range_spl_id < rangeData->pairNum;
    if (!ok) {
        __assert("grcommon.h", 0x1E, "0 <= range_spl_id && range_spl_id < rangeData->pairNum");
    }
}

static inline HSD_Spline* grInlGetLeftRangeSpline(GrGlobal* gp, s32 range_spl_id)
{
    GrRangeData* rangeData = gp->range.data;
    grInlCheckRangeSplId(rangeData, range_spl_id);
    return rangeData->pair[range_spl_id].spl0;
}

static inline HSD_Spline* grInlGetRightRangeSpline(GrGlobal* gp, s32 range_spl_id)
{
    GrRangeData* rangeData = gp->range.data;
    grInlCheckRangeSplId(rangeData, range_spl_id);
    return rangeData->pair[range_spl_id].spl1;
}

/* the pair's sampled midline */
static inline GrRangeSpline* grInlGetRangeSpline(GrRange* range, s32 range_spl_id)
{
    GrRangeData* rangeData = range->data;
    grInlCheckRangeSplId(rangeData, range_spl_id);
    return &range->midlines[range_spl_id];
}

static inline s32 grInlGetCameraSplNum(GrConnectSpl* connect_spl, s32 course_spl_id)
{
    if (connect_spl->cameraSplCt != NULL) {
        return connect_spl->cameraSplCt[course_spl_id].num;
    }
    return 0;
}

static inline s32 grInlGetCameraSplId(GrConnectSpl* connect_spl, s32 course_spl_id, s32 i)
{
    if (connect_spl->cameraSplCt == NULL) {
        __assert("grcommon.h", 0xA0, "connect_spl->cameraSplCt");
    }
    return connect_spl->cameraSplCt[course_spl_id].ids[i];
}

static inline HSD_Spline* grInlGetSpline(GrSplineData* spl_data, s32 spl_id)
{
    BOOL ok = 0 <= spl_id && spl_id < spl_data->num;
    if (!ok) {
        __assert("grcommon.h", 0xB8, "0 <= spl_id && spl_id < spl_data->num");
    }
    return spl_data->data[spl_id];
}

/* the ct points at a range spline's start and end, and ct point ct_point_id */
static inline s32 grInlGetRangeStartCtPointId(GrRange* range, s32 range_spl_id)
{
    s32 ct_point_id;
    if (range->data == NULL) {
        __assert("grcommon.h", 0xC3, "range->data");
    }
    ct_point_id = range->data->pair[range_spl_id].ct0;
    return ct_point_id;
}

static inline s32 grInlGetRangeEndCtPointId(GrRange* range, s32 range_spl_id)
{
    s32 ct_point_id;
    if (range->data == NULL) {
        __assert("grcommon.h", 0xCE, "range->data");
    }
    ct_point_id = range->data->pair[range_spl_id].ct1;
    return ct_point_id;
}

static inline void grInlSetRangeStartCtPointId(GrRange* range, s32 range_spl_id, s32 ct_point_id)
{
    if (range->data == NULL) {
        __assert("grcommon.h", 0xD9, "range->data");
    }
    range->data->pair[range_spl_id].ct0 = ct_point_id;
}

static inline void grInlSetRangeEndCtPointId(GrRange* range, s32 range_spl_id, s32 ct_point_id)
{
    if (range->data == NULL) {
        __assert("grcommon.h", 0xE4, "range->data");
    }
    range->data->pair[range_spl_id].ct1 = ct_point_id;
}

static inline GrRangeCtPoint* grInlGetRangeCtPoint(GrRange* range, s32 ct_point_id)
{
    BOOL ok;
    if (range->data == NULL) {
        __assert("grcommon.h", 0xEF, "range->data");
    }
    ok = 0 <= ct_point_id && ct_point_id < range->ctNum;
    if (!ok) {
        __assert("grcommon.h", 0xF0, "0 <= ct_point_id && ct_point_id < range->ctNum");
    }
    return &range->ct[ct_point_id];
}

static inline s32 grInlGetRangeCtPointId(GrRange* range, GrRangeCtPoint* ct_point)
{
    if (range->data == NULL) {
        __assert("grcommon.h", 0xFB, "range->data");
    }
    return ct_point - range->ct;
}

/* a stage's rails: their number, and rail rail_id with its two asserts */
static inline s32 grGetRailDataNum(GrRailAll* rail_all)
{
    if (rail_all->data != NULL) {
        return rail_all->data->num;
    }
    return 0;
}

static inline GrRailItem* fn_grGetRailItem(GrRailAll* rail_all, s32 rail_id)
{
    BOOL ok;
    if (rail_all->data == NULL) {
        __assert("grcommon.h", 0x113, "rail_all->data");
    }
    ok = Gr_RailId_None < rail_id && rail_id < grGetRailDataNum(rail_all);
    if (!ok) {
        OSReport("rail_id = %d\n", rail_id);
        __assert("grcommon.h", 0x114, "Gr_RailId_None < rail_id && rail_id < grGetRailDataNum(rail_all)");
    }
    return rail_all->data->rails[rail_id];
}

/* the stage's spline and joint animation tables. The checked getters below stand in front of the rails' coll_spline (0x129),
 * var_path_spline (0x134) and anim_index (0x13F); their return reads the member itself: with the accessor the registers differ */
static inline GrData1C* grGetSplineDataAll(GrGlobal* gp) { return gp->data->spline_data; }
static inline GrData24* grGetSubAnimDataAll(GrGlobal* gp) { return gp->data->sub_anim_data; }

static inline GrData1C* fn_grGetRailCollSplineData(void)
{
    if (grGetSplineDataAll(grGetGlobalP())->rail == NULL) {
        __assert("grcommon.h", 0x129, "grGetSplineDataAll(grGetGlobalP())->rail");
    }
    return grGetGlobalP()->data->spline_data;
}

static inline GrData1C* fn_grGetRailPathSplineData(void)
{
    if (grGetSplineDataAll(grGetGlobalP())->rail == NULL) {
        __assert("grcommon.h", 0x134, "grGetSplineDataAll(grGetGlobalP())->rail");
    }
    return grGetGlobalP()->data->spline_data;
}

static inline GrData24* fn_grGetRailAnimData(void)
{
    if (grGetSubAnimDataAll(grGetGlobalP())->rail == NULL) {
        __assert("grcommon.h", 0x13F, "grGetSubAnimDataAll(grGetGlobalP())->rail");
    }
    return grGetGlobalP()->data->sub_anim_data;
}

#endif
