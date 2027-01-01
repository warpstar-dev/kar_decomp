#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/fog.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/grglobal.h"
#include "game/grlib.h"
#include "game/gryakuanimfloor.h"
#include "game/grglobaldead.h"
#include "game/grdispbbox.h"
#include "game/grairflow.h"
#include "game/grcoursespline.h"
#include "game/lbspline.h"
#include "game/grrangespline.h"
#include "game/grspline.h"
#include "game/grcommon.h"
#include "game/gryaku.h"
#include "game/dbmap.h"
#include "game/grfog.h"
#include "game/grcoll.h"
#include "game/grwork.h"
#include "game/graudio.h"
#include "game/gryakuaudio.h"
#include "game/gryakudownforcezone.h"
#include "game/gryakucatchzone.h"
#include "game/gryakugondola.h"
#include "game/gryakulib.h"
#include "game/gryakucannon.h"
#include "game/grswitch.h"
#include "game/gryakubreakfloor.h"
#include "game/gryakulighttunnel.h"
#include "game/gryakuinvisibleball.h"
#include "game/gryakurecoveryzone.h"
#include "game/stage.h"
#include "game/gryakuwhispywoods.h"
#include "game/lbvector.h"
#include "game/mpcoll.h"
#include "game/grrail.h"
#include "game/cmwork.h"
#include "game/grnullpos.h"
#include "game/grzonecover.h"
#include "game/lbairride.h"
#include "game/grairglider.h"
#include "game/greventgenerator.h"
#include "game/grcity1.h"
#include "game/gryakubreakhpcoll.h"
#include "game/vecinline.h"
#include "game/gryakulasergate.h"
#include "game/grheat2.h"
#include "game/grvalley2.h"
#include "game/grrough.h"

struct LightList** grGetKirbyLight(void) {
    GrData14* p = grGlobalP->data->lights;
    if (p != NULL) {
        return p->kirby_light;
    }
    return NULL;
}

f32 grGetAirDensity(void) {
    GrData4* p = grGlobalP->data->stage_node;
    if (p != NULL) {
        return p->air_density;
    }
    return 1.21f;
}

s32 grIsCourseOneWay(void) {
    return grGlobalP->data->stage_node->var_one_way;
}

f32 grGetStageMinimapScale(void) {
    return grGlobalP->data->stage_node->minimap_scale;
}

void grGetStageMinimapOffset(Vec3* out) {
    *out = grGlobalP->data->stage_node->minimap_offset;
}

s32 grIsCourse(void) {
    GrData4* p = grGlobalP->data->stage_node;
    if (p != NULL) {
        return p->course;
    }
    return 0;
}

static inline f32 impl(GrGlobal* g, Vec3* pos, Vec3* out) {
    GrData4* info = g->data->stage_node;
    f32 f;

    f = grgravity_CalcNearestNullposGravity(g, pos, out);
    if (!lbEqZero(f)) {
        return f;
    }
    f = grgravity_CalcNearestSplineGravity(g, pos, out);
    if (!lbEqZero(f)) {
        return f;
    }
    if (info != NULL) {
        *out = info->gravity_dir;
        return info->gravity;
    }
    out->x = 0.0f;
    out->y = 1.0f;
    out->z = 0.0f;
    return 0.025f;
}

f32 grGetGravity(Vec3* pos, Vec3* out) {
    return impl(grGlobalP, pos, out);
}

s32 grGetCollisionFaceMaterialId(s32 i) {
    GrCollFace* e;
    e = grGlobalP->face;
    e += i;
    return (e->kind >> 4) & 0xFF;
}

s32 grGetMaterialEffectColumn(s32 i) {
    return grDataCommon->material[i].var_effect_column;
}

s32 grGetMaterialSoundRow(s32 i) {
    return grDataCommon->material[i].sound_row;
}

s32 grGetMaterialBumpRow(s32 i) {
    return grDataCommon->material[i].bump_row;
}

f32 grGetCollisionFaceTraction(s32 i) {
    GrCommonMaterial* t;
    u8 idx = grGetCollisionFaceMaterialId(i);
    t = grDataCommon->material;
    t += idx;
    return t->traction;
}

f32 grGetCollisionFaceFriction(s32 idx) {
    GrCollFace* a = grGlobalP->face;
    GrDataCommon* b = grDataCommon;
    u32 v = a[idx].kind;

    return b->material[(v >> 4) & 0xff].friction;
}

f32 grGetCollisionFaceReflectFactor(s32 i) {
    GrData4* info = grGlobalP->data->stage_node;
    s32 index = (grGlobalP->face[i].flags >> 2) & 7;
    if (!((0 <= index && index < GrCFF_ReflectNumMax) ? 1 : 0)) {
        __assert("grlib.c", 0x10B, "0 <= index && index < GrCFF_ReflectNumMax");
    }
    if (info != NULL) {
        return info->reflect[index];
    }
    return 1.0f;
}

f32 grGetCollisionFaceForcedReflectFactor(s32 i) {
    GrCollFace* e;
    if (grGlobalP->face[i].forced_reflect) {
        s32 index;
        e = grGlobalP->face;
        e += i;
        index = (e->flags >> 10) & 7;
        if (!((0 <= index && index < GrCFF_ForcedReflectNumMax) ? 1 : 0)) {
            __assert("grlib.c", 0x11D, "0 <= index && index < GrCFF_ForcedReflectNumMax");
        }
        return grGlobalP->data->stage_node->forcedReflect[index];
    }
    return 0.0f;
}

s32 grIsFaceCollidable(s32 i) {
    return grGlobalP->face[i].collidable;
}

void grFindNearestCoursePosition(Vec3* a, CoursePos* b) {
    GrGlobal* g = grGetGlobalP();
    GrConnectSpl* connect_spl = g->connect_spl;
    if (connect_spl == 0) {
        __assert("grlib.c", 0x13b, "connect_spl");
    }
    b->id = grcoursespline_FindNearestEnabledSpline(g, a, 0, &b->t);
    b->rate = grcoursespline_NormalizeSplineParamToCourse(connect_spl, b->id, b->t);
}

void grFindCoursePositionOnSpline(Vec3* pos, s32 i, CoursePos* out) {
    GrConnectSpl* connect_spl = grGlobalP->connect_spl;
    if (connect_spl == NULL) {
        __assert("grlib.c", 0x157, "connect_spl");
    }
    {
        GrSplineData* a = connect_spl->spline;
        HSD_Spline* d = grInlGetSpline(a, i);
        out->id = i;
        out->t = splArcLengthNearestParameter(d, pos, 0);
    }
    out->rate = grcoursespline_NormalizeSplineParamToCourse(connect_spl, out->id, out->t);
}

s32 grFindCoursePosition(Vec3* pos, CoursePos* out) {
    return grcoursespline_FindCoursePositionWithFallback(grGetGlobalP(), pos, out);
}

HSD_Spline* grGetConnectSpline(s32 i) {
    GrConnectSpl* connect_spl = grGlobalP->connect_spl;
    if (connect_spl == NULL) {
        __assert("grlib.c", 0x17B, "connect_spl");
    }
    return grInlGetSpline(connect_spl->spline, i);
}

s32 grGetConnectSplineNum(void) {
    GrConnectSpl* p = grGlobalP->connect_spl;
    if (p != NULL) {
        return p->spline->num;
    }
    return 0;
}

/* (pos, &id, &t): the stage range spline at pos and its parameter, 0 = none (cpu.c passes &rider->local_param, &cpu->id, &cpu->param) */
s32 grFindNearestRangePosition(Vec3* pos, s32* id, f32* t) {
    GrGlobal* gp = grGetGlobalP();
    if (gp->range.data == NULL) {
        __assert("grlib.c", 0x1BC, "rangeData");
    }
    return grrangespline_FindNearestRangePositionWithFallback(gp, pos, id, t);
}

/* GrGlobal+0x11C: the stage's range-spline set, read the way grcommon.h's inlines read
 * rail_all (+0x454): the inline takes &gp->range_all, so the field offsets fold into the loads. */

f32 grGetRangeSplineParam(Vec3* pos, s32 i)
{
    GrRange* range = &grGlobalP->range;
    GrRangeData* rangeData = range->data;
    GrRangeSpline* midline = grInlGetRangeSpline(range, i);
    if (rangeData == NULL) {
        __assert("grlib.c", 0x1CD, "rangeData");
    }
    return splArcLengthNearestParameter(&midline->spline, pos, 0);
}

s32 grGetConnectedRanges(s32 idx, s32 which, s32* outId, s32* outDir) {
    GrGlobal* gp = grGlobalP;
    s32 n = 0;
    GrRangeCtPoint* list;
    s32* ids;
    s32* dirs;
    s32 j;
    s32 i;
    GrRangeConnect* l;

    if (which == 0) {
        j = grInlGetRangeStartCtPointId(&gp->range, idx);
    } else {
        j = grInlGetRangeEndCtPointId(&gp->range, idx);
    }
    list = grInlGetRangeCtPoint(&gp->range, j);
    ids = outId;
    dirs = outDir;
    for (i = 0; i < list->connect_num; i++) {
        l = list->connect[i];
        if (idx != l->spl_id && grrangespline_IsSplineEnabled(gp, l->spl_id) != 0) {
            *ids = l->spl_id;
            *dirs = grSplineGetEnd(l->local_param);
            ids++;
            n++;
            dirs++;
        }
    }
    return n;
}

s32 grGetRangePairNum(void) {
    GrRangeData* h = grGlobalP->range.data;
    if (h != NULL) {
        return h->pairNum;
    }
    return 0;
}

HSD_Spline* grGetLeftRangeSpline(s32 i) {
    return grInlGetLeftRangeSpline(grGlobalP, i);
}

HSD_Spline* grGetRightRangeSpline(s32 i) {
    return grInlGetRightRangeSpline(grGlobalP, i);
}

/* GrGlobal+0x11C: the stage's range-spline set, read the way grcommon.h's inlines read
 * rail_all (+0x454): the inline takes &gp->range_all, so the field offsets fold into the loads. */

GrRangeSpline* grGetRangeSpline(s32 i)
{
    return grInlGetRangeSpline(&grGlobalP->range, i);
}

s32 grGetRangeGroup(s32 i) {
    GrGlobal* gp = grGlobalP;
    if (gp->range.data == NULL) {
        __assert("grlib.c", 0x23D, "range->data");
    }
    return gp->range.data->pair[i].group;
}

s32 fn_800CF600(s32 i) {
    GrGlobal* gp = grGlobalP;
    if (gp->range.data == NULL) {
        __assert("grlib.c", 0x24B, "range->data");
    }
    return gp->range.data->pair[i].b0;
}

s32 fn_800CF66C(s32 i) {
    GrGlobal* gp = grGlobalP;
    if (gp->range.data == NULL) {
        __assert("grlib.c", 0x259, "range->data");
    }
    return gp->range.data->pair[i].b1;
}

s32 grGetRangeCtNum(void) {
    GrGlobal* gp = grGlobalP;
    if (gp->range.data == NULL) {
        __assert("grlib.c", 0x268, "rangeData");
    }
    return gp->range.ctNum;
}

f32 grGetRangeCtDistance(s32 a, s32 b)
{
    GrGlobal* gp = grGetGlobalP();
    GrRangeCtPoint* la;
    GrRangeCtPoint* lb;
    s32 id;
    f32 d;
    u8 flag;

    if (gp->range.data == NULL) {
        __assert("grlib.c", 0x279, "rangeData");
    }
    if (a == b) {
        return 0.0f;
    }
    la = grInlGetRangeCtPoint(&gp->range, a);
    lb = grInlGetRangeCtPoint(&gp->range, b);
    grrangespline_FindBestConnectedRangeFromCtpoint(gp, la, lb, &id, &d, &flag);
    return d;
}

s32 grFindRangeBetweenCts(s32 a, s32 b)
{
    GrGlobal* gp = grGetGlobalP();
    GrRangeCtPoint* la;
    GrRangeCtPoint* lb;
    s32 id;
    f32 d;
    u8 flag;

    if (gp->range.data == NULL) {
        __assert("grlib.c", 0x29B, "rangeData");
    }
    if (a == b) {
        return -1;
    }
    la = grInlGetRangeCtPoint(&gp->range, a);
    lb = grInlGetRangeCtPoint(&gp->range, b);
    grrangespline_FindBestConnectedRangeFromCtpoint(gp, la, lb, &id, &d, &flag);
    return id;
}

inline GrData4 *getData4(GrGlobal *gp)
{
  return gp->data->stage_node;
}

s32 grIsCtStepForward(s32 a, s32 b)
{
    GrGlobal* gp = grGetGlobalP();
    GrData4* stage_node = gp->data->stage_node;
    GrRangeCtPoint* la;
    GrRangeCtPoint* lb;
    s32 id;
    f32 d;
    u8 flag;

    if (gp->range.data == NULL) {
        __assert("grlib.c", 0x2BD, "rangeData");
    }
    if (stage_node == NULL || stage_node->var_one_way == 0 || a == b) {
        return 0;
    }
    la = grInlGetRangeCtPoint(&gp->range, a);
    lb = grInlGetRangeCtPoint(&gp->range, b);
    grrangespline_FindBestConnectedRangeFromCtpoint(gp, la, lb, &id, &d, &flag);
    if (id != -1) {
        return flag;
    }
    return 0;
}

s32 grGetRangeRoute(s32 from, s32 to, s32* out) {
    s32 fwd[Gr_RangeSpline_NumMax];
    s32 back[Gr_RangeSpline_NumMax];
    GrRange* range = &grGetGlobalP()->range;
    GrRangeData* data = range->data;
    s32 head_num;
    s32 tail_num;
    s32 cur;
    s32 end;
    s32 tmp;
    u8 dir;
    u16* e;
    s32 i;

    if (from == to) {
        return 0;
    }
    if (data->pair_tbl != NULL) {
    head_num = tail_num = 0;
    cur = from;
    end = to;
    dir = from < to;
    while (cur != end) {
        if (cur > end) {
            tmp = cur;
            cur = end;
            end = tmp;
            dir ^= 1;
        }
        e = grrangespline_GetCtpointPairTableEntry(data->pair_tbl, cur, end);
        if (*e == 0xFFFF) {
            return -1;
        }
        if (dir) {
            if (head_num >= Gr_RangeSpline_NumMax) {
                __assert("grlib.c", 0x302, "head_num < Gr_RangeSpline_NumMax");
            }
            fwd[head_num++] = *e;
        } else {
            if (tail_num >= Gr_RangeSpline_NumMax) {
                __assert("grlib.c", 0x305, "tail_num < Gr_RangeSpline_NumMax");
            }
            back[tail_num++] = *e;
        }
        tmp = grInlGetRangeStartCtPointId(range, *e);
        if (cur == tmp) {
            cur = grInlGetRangeEndCtPointId(range, *e);
        } else {
            cur = tmp;
        }
    }
    if (from < to) {
        for (i = 0; i < head_num; i++) {
            out[i] = fwd[i];
        }
        for (i = 0; i < tail_num; i++) {
            out[head_num + i] = back[tail_num - 1 - i];
        }
    } else {
        for (i = 0; i < tail_num; i++) {
            out[i] = back[i];
        }
        for (i = 0; i < head_num; i++) {
            out[tail_num + i] = fwd[head_num - 1 - i];
        }
    }
    return head_num + tail_num;
    }
    return -1;
}

/* Returns the link list of range spline `id` at `pos`, splitting a list in two when pos falls
 * between two links. */
s32 grSplitRangeAt(s32 id, f32 pos)
{
    GrRange* range;
    GrRangeCtPoint* nl;
    GrRangeConnect* o;
    GrRangeCtPoint* p0;
    GrRangeCtPoint* ol;
    GrRangeConnect* l;
    GrRangeConnect* x;
    GrRangeCtPoint* list;
    s32 i;

    range = &grGetGlobalP()->range;
    if (pos <= 0.0f) {
        return grInlGetRangeStartCtPointId(range, id);
    }
    if (pos >= 1.0f) {
        return grInlGetRangeEndCtPointId(range, id);
    }
    list = grInlGetRangeCtPoint(range, grInlGetRangeStartCtPointId(range, id));
    p0 = list;
    for (i = 0; i < list->connect_num; i++) {
        if (id == list->connect[i]->spl_id) {
            l = list->connect[i];
            break;
        }
    }
    while ((o = l->other_end)->local_param < pos) {
        p0 = l->other_ct;
        for (i = 0; i < p0->connect_num; i++) {
            if (id == p0->connect[i]->spl_id && p0->connect[i]->local_param < p0->connect[i]->other_end->local_param) {
                l = p0->connect[i];
                break;
            }
        }
        if (i == p0->connect_num) {
            __assert("grlib.c", 0x35F, "i != p0->connect_num");
        }
    }
    ol = l->other_ct;
    if (o->local_param == pos) {
        return grInlGetRangeCtPointId(range, ol);
    }
    if (range->ctNumAdd >= Gr_RangeAddCtPoint_Max) {
        __assert("grlib.c", 0x36B, "range->ctNumAdd < Gr_RangeAddCtPoint_Max");
    }
    nl = &range->ct[range->ctNum++];
    nl->connect_num = 0;
    range->ctNumAdd++;
    x = grrangespline_AddCtpointConnection(nl, id, p0, l, pos);
    grrangespline_InitConnectionRecord(l, id, nl, l->local_param, x);
    grrangespline_InitConnectionRecord(o, id, nl, o->local_param, grrangespline_AddCtpointConnection(nl, id, ol, o, pos));
    return grInlGetRangeCtPointId(range, nl);
}

static inline void removeAddedRangeCts(GrRange* range)
{
    s32 ct_point_id;
    GrRangeCtPoint* ctPoint;
    GrRangeCtPoint* ct[2];
    GrRangeConnect* c[2];
    s32 i;

    while (range->ctNumAdd) {
        if (range->ctNum <= 0) {
            __assert("grlib.c", 0x38C, "range->ctNum > 0");
        }
        if (range->ctNumAdd <= 0) {
            __assert("grlib.c", 0x38D, "range->ctNumAdd > 0");
        }
        ct_point_id = range->ctNum - 1;
        ctPoint = grInlGetRangeCtPoint(range, ct_point_id);
        if (ctPoint->connect_num != 2) {
            __assert("grlib.c", 0x392, "ctPoint->connect_num == 2");
        }
        for (i = ctPoint->connect_num - 1; i >= 0; i--) {
            GrRangeConnect* l = ctPoint->connect[i];

            ct[i] = l->other_ct;
            c[i] = l->other_end;
            grrangespline_RemoveLastCtpointConnection(ctPoint, l->other_ct, l);
        }
        if (c[0]->spl_id != c[1]->spl_id) {
            __assert("grlib.c", 0x39B, "c[0]->spl_id == c[1]->spl_id");
        }
        grrangespline_InitConnectionRecord(c[0], c[0]->spl_id, ct[1], c[0]->local_param, c[1]);
        grrangespline_InitConnectionRecord(c[1], c[1]->spl_id, ct[0], c[1]->local_param, c[0]);
        range->ctNum--;
        range->ctNumAdd--;
    }
}

void grRemoveAddedRangeCts(void)
{
    GrGlobal* gp = grGetGlobalP();

    if (gp->range.data == NULL) {
        __assert("grlib.c", 0x3B2, "rangeData");
    }
    removeAddedRangeCts(&gp->range);
}

BOOL grHasRangeData(void) {
    return grGlobalP->range.data != NULL;
}

f32 grGetForwardCourseDistance(s32 a, f32 pa, s32 b, f32 pb) {
    HSD_Spline** segs;
    s32 k;
    GrConnectSpl* connect_spl = grGlobalP->connect_spl;
    f32 rem;
    f32 d;
    GrSplineData* p;
    f32 best;
    GrIdList* ct;

    s32 i;
    BOOL found;
    s32 spl_id0_ix;
    s32 n;
    if (connect_spl == NULL) {
        __assert("grlib.c", 0x3D4, "connect_spl");
    }
    p = connect_spl->spline;
    if (p->num == 1) {
        return splArcLengthForwardDistance(p->data[0], connect_spl->loop, pa, pb);
    }
    best = -1.0f;
    if (a == b && pa <= pb) {
        return splArcLengthForwardDistance(p->data[a], 0, pa, pb);
    }
    rem = 1.0f - pa;
    for (i = 0; i < connect_spl->spl_paths[a].num; i++) {
        ct = &connect_spl->course_paths[connect_spl->spl_paths[a].ids[i]];
        for (spl_id0_ix = 0; spl_id0_ix < ct->num && a != ct->ids[spl_id0_ix]; spl_id0_ix++) {
        }
        if (spl_id0_ix == ct->num) {
            __assert("grlib.c", 0x3ED, "spl_id0_ix != ct->num");
        }
        segs = p->data;
        k = spl_id0_ix + 1;
        found = FALSE;
        d = rem * segs[a]->totalLength;
        for (;;) {
            if (k == ct->num) {
                if (!connect_spl->loop) {
                    break;
                }
                k = 0;
            }
            n = ct->ids[k];
            if (b == n) {
                found = TRUE;
                break;
            }
            if (k == spl_id0_ix) {
                break;
            }
            k++;
            d += segs[n]->totalLength;
        }
        if (found) {
            d = pb * segs[b]->totalLength + d;
            if (-1.0f == best || d < best) {
                best = d;
            }
        }
    }
    return best;
}

static inline s32 id(s32 v) { return v; }
static inline GrSplineData* idList(GrSplineData* v) { return v; }

static inline f32 calc(GrConnectSpl* gr, GrSplineData* l, s32 a, s32 b, s32 p, f32 x, f32 y, f32 k) {
    s32 i;
    f32 t;
    f32 r = 3.4028235e+38f;
    for (i = 0; i < gr->ct_spls[p].num; i++) {
        if (gr->ct_spls[p].ids[i] == id(b)) {
            t = splArcLengthDistance(l->data[a], 0, x, k);
            if (p == gr->spl_ends[b].start) {
                r = t + splArcLengthDistance(l->data[b], 0, y, 0.0f);
            } else {
                r = t + splArcLengthDistance(l->data[b], 0, y, 1.0f);
            }
        }
    }
    return r;
}

f32 grGetCourseDistance(s32 a, f32 x, s32 b, f32 y) {
    GrSplineData* l;
    GrConnectSpl* connect_spl;
    f32 r1;
    f32 r2;

    connect_spl = grGlobalP->connect_spl;
    if (connect_spl == NULL) {
        __assert("grlib.c", 0x446, "connect_spl");
    }
    l = connect_spl->spline;
    if (connect_spl->spline->num == 1) {
        return splArcLengthDistance(connect_spl->spline->data[0], connect_spl->loop, x, y);
    }
    if (a == b) {
        return splArcLengthDistance(l->data[a], 0, x, y);
    }
    r1 = calc(connect_spl, l, a, b, connect_spl->spl_ends[a].start, x, y, 0.0f);
    r2 = calc(connect_spl, idList(connect_spl->spline), a, b, connect_spl->spl_ends[a].end, x, y, 1.0f);
    if (3.4028235e+38f == r1 && 3.4028235e+38f == r2) {
        return (-1.0f);
    }
    if (r1 < r2) {
        return r1;
    }
    return r2;
}

s32 grGetStartposNum(void) {
    GrGlobal* gp = grGetGlobalP();
    if (grGetCurrentStartpos(gp) != NULL) {
        return grGetCurrentStartpos(gp)->count;
    }
    return 0;
}

void grGetStartpos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = num >= 0 && num < grGetStartposNum();
    if (!ok) {
        OSReport("num = %d\n", num);
        __assert("grlib.c", 0x481, "0 <= num && num < grGetStartposNum()");
    }
    p = &gp->startpos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetEnemyposNum(void) {
    GrGlobal* gp = grGetGlobalP();
    if (grGetCurrentEnemypos(gp) != NULL) {
        return grGetCurrentEnemypos(gp)->count;
    }
    return 0;
}

void grGetEnemypos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = num >= 0 && num < grGetEnemyposNum();
    if (!ok) {
        __assert("grlib.c", 0x4A5, "(0 <= num) && (num < grGetEnemyposNum())");
    }
    p = &gp->enemypos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetGravityposNum(void) {
    return grGlobalP->data->postbl->gravity->count;
}

void grGetGravitypos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = FALSE;
    if (num >= 0 && num < grGetGravityposNum()) {
        ok = TRUE;
    }
    if (!ok) {
        __assert("grlib.c", 0x4C4, "0 <= num && num < grGetGravityposNum()");
    }
    p = &gp->gravitypos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetAirflowposNum(void) {
    return grGlobalP->data->postbl->airflow->count;
}

void grGetAirflowpos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = FALSE;
    if (num >= 0 && num < grGetAirflowposNum()) {
        ok = TRUE;
    }
    if (!ok) {
        __assert("grlib.c", 0x4E3, "0 <= num && num < grGetAirflowposNum()");
    }
    p = &gp->airflowpos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetConveyerposNum(void) {
    return grGlobalP->data->postbl->conveyer->count;
}

void grGetConveyerpos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = FALSE;
    if (num >= 0 && num < grGetConveyerposNum()) {
        ok = TRUE;
    }
    if (!ok) {
        __assert("grlib.c", 0x502, "0 <= num && num < grGetConveyerposNum()");
    }
    p = &gp->conveyerpos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetItemposNum(void) {
    GrGlobal* gp = grGetGlobalP();
    if (grGetCurrentItempos(gp) != NULL) {
        return grGetCurrentItempos(gp)->count;
    }
    return 0;
}

void grGetItempos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = num >= 0 && num < grGetItemposNum();
    if (!ok) {
        __assert("grlib.c", 0x527, "0 <= num && num < grGetItemposNum()");
    }
    p = &gp->itempos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetEventposNum(void) {
    GrPosHdr* h = grGlobalP->data->postbl->event;
    if (h != NULL) {
        return h->count;
    }
    return 0;
}

void grGetEventpos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = num >= 0 && num < grGetEventposNum();
    if (!ok) {
        __assert("grlib.c", 0x54C, "0 <= num && num < grGetEventposNum()");
    }
    p = &gp->eventpos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetVehicleposNum(void) {
    GrGlobal* gp = grGetGlobalP();
    if (grGetCurrentVehiclepos(gp) != NULL) {
        return grGetCurrentVehiclepos(gp)->count;
    }
    return 0;
}

void grGetVehiclepos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = num >= 0 && num < grGetVehicleposNum();
    if (!ok) {
        __assert("grlib.c", 0x57E, "0 <= num && num < grGetVehicleposNum()");
    }
    p = &gp->vehiclepos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetYakumonoposNum(void) {
    GrPosHdr* h = grGlobalP->data->postbl->yakumono;
    if (h != NULL) {
        return h->count;
    }
    return 0;
}

void grGetYakumonopos(s32 num, Vec3* pos, Vec3* a, Vec3* b) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = num >= 0 && num < grGetYakumonoposNum();
    if (!ok) {
        __assert("grlib.c", 0x5A3, "0 <= num && num < grGetYakumonoposNum()");
    }
    p = &gp->yakumonopos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
}

s32 grGetItemAreaposNum(void) {
    GrGlobal* gp = grGetGlobalP();
    if (grGetCurrentItemAreapos(gp) != NULL) {
        return grGetCurrentItemAreapos(gp)->count / 2;
    }
    return 0;
}

void grGetItemAreapos(s32 num, Vec3* pos, Vec3* a, Vec3* b, Vec3* c) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = num >= 0 && num < grGetItemAreaposNum();
    if (!ok) {
        __assert("grlib.c", 0x5CA, "0 <= num && num < grGetItemAreaposNum()");
    }
    p = &gp->itemareapos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
    c->x = 0.0f;
    c->y = 1.0f;
    c->z = 0.0f;
}

s32 grGetVehicleAreaposNum(void) {
    GrGlobal* gp = grGetGlobalP();
    if (grGetCurrentVehicleAreapos(gp) != NULL) {
        return grGetCurrentVehicleAreapos(gp)->count / 2;
    }
    return 0;
}

void grGetVehicleAreapos(s32 num, Vec3* pos, Vec3* a, Vec3* b, Vec3* c) {
    GrGlobal* gp = grGetGlobalP();
    GrPos* p;
    BOOL ok;
    ok = num >= 0 && num < grGetVehicleAreaposNum();
    if (!ok) {
        __assert("grlib.c", 0x5F4, "0 <= num && num < grGetVehicleAreaposNum()");
    }
    p = &gp->vehicleareapos[num];
    *pos = p->pos;
    *a = p->a;
    *b = p->b;
    c->x = 0.0f;
    c->y = 1.0f;
    c->z = 0.0f;
}

s32 grIsFaceIdInvalid(s32 i) {
    GrGlobal* gp = grGlobalP;
    if (i > -1 && i < gp->face_num) {
        return 0;
    }
    return 1;
}

void grGetFaceNormal(s32 i, Vec3* out) {
    GrGlobal* gp = grGetGlobalP();
    *out = *grCollGetFaceNormal(&gp->coll, i);
}

s32 grIsMoveFace(s32 i) {
    return (grGlobalP->face[i].flags >> 5) & 1;
}

s32 fn_grIsNoBounceFace(s32 i) {
    return (grGlobalP->face[i].flags >> 13) & 1;
}

s32 fn_grIsWallLaunchFace(s32 i) {
    return (grGlobalP->face[i].flags >> 14) & 1;
}

s32 fn_grIsAdhereFace(s32 i) {
    return (grGlobalP->face[i].flags >> 17) & 1;
}

void grCallAdhereUpdateFunc(s32 i, s32 a) {
    gryaku_CallAdhereUpdateFunc(grGlobalP->face[i].joint->param, i, a);
}

BOOL grIsAirWallFace(s32 i) {
    return (u8)(grGlobalP->face[i].kind >> 4) == 0x1E;
}

s32 fn_grIsNoStuckFace(s32 i) {
    return (grGlobalP->face[i].flags >> 19) & 1;
}

s32 grIsSkyGardenFace(s32 i) {
    return (grGlobalP->face[i].flags >> 20) & 1;
}

s32 grIsKanseiFace(s32 i) {
    return (grGlobalP->face[i].flags >> 21) & 1;
}

s32 grIsDoyoFace(s32 i) {
    return (grGlobalP->face[i].flags >> 22) & 1;
}

s32 grIsNoSpeedLossFace(s32 i) {
    return (grGlobalP->face[i].flags >> 23) & 1;
}

s32 EnvColl_RaycastAny(Vec3* a, Vec3* b, Vec3* c) {
    s32 r;
    Raycast_Start();
    r = Raycast_Do(&grGlobalP->coll, a, b, 7, 0, c);
    Raycast_End();
    return r;
}

s32 EnvColl_Raycast(Vec3* a, Vec3* b, Vec3* c) {
    s32 r;
    Raycast_Start();
    r = Raycast_Do(&grGlobalP->coll, a, b, 1, 0, c);
    Raycast_End();
    return r;
}

s32 EnvColl_RaycastWall(Vec3* a, Vec3* b, Vec3* c) {
    s32 r;
    Raycast_Start();
    r = Raycast_Do(&grGlobalP->coll, a, b, 2, 0, c);
    Raycast_End();
    return r;
}

s32 fn_EnvColl_RaycastAnyTagged(Vec3* a, Vec3* b, Vec3* c) {
    s32 r;
    Raycast_Start();
    r = Raycast_Do(&grGlobalP->coll, a, b, 7, 1, c);
    Raycast_End();
    return r;
}

s32 grCastSphereAll(Vec3* a, Vec3* b, Vec3* c, Vec3* d, f32 f) {
    s32 r;
    Raycast_Start();
    r = grFindSweptSphereHit(&grGlobalP->coll, a, b, 7, 1, c, d, f, f);
    Raycast_End();
    return r;
}

s32 grCastSphereGround(Vec3* a, Vec3* b, Vec3* c, Vec3* d, f32 f) {
    s32 r;
    Raycast_Start();
    r = grFindSweptSphereHit(&grGlobalP->coll, a, b, 1, 1, c, d, f, f);
    Raycast_End();
    return r;
}

s32 grGetCurrentCourseKind(void)
{
    return grGlobalP->kind;
}

s32 fn_grIsAnimModelFogOn(void)
{
    GrData4* p = grGlobalP->data->stage_node;
    if (p != NULL) {
        return p->fog_flags & 1;
    }
    return 0;
}

s32 grIsEffectFogOn(void)
{
    GrData4* p = grGlobalP->data->stage_node;
    if (p != NULL) {
        return p->fog_flags & 2;
    }
    return 0;
}

void grEnableFog(void)
{
    if (grGlobalP->fog != NULL) {
        HSD_FogSet(fog_GetCurrent());
    }
}

void grDisableFog(void)
{
    if (grGlobalP->fog != NULL) {
        HSD_FogSet(NULL);
    }
}

HSD_Fog* grGetFog(void)
{
    HSD_GObj* p = grGlobalP->fog;
    if (p != NULL) {
        return p->hsd_obj;
    }
    return NULL;
}

void grSetFogEndScale(f32 end_scale)
{
    HSD_GObj* p = grGlobalP->fog;
    if (p != NULL) {
        HSD_Fog* fog = p->hsd_obj;
        if (fog != NULL) {
            fog->end_scale = end_scale;
        }
    }
}

void grGetRoughNormal(s32 i, Vec3* out)
{
    GrCollFace* p = grGlobalP->coll.rough[i].face;
    *out = p->normal;
}

f32 grGetRoughScaleAir(s32 a)
{
    GrCommonMaterial* t = grDataCommon->material;
    return t[grGetRoughGroundType(a)].rough_scale_air;
}

f32 grGetRoughScaleGround(s32 a)
{
    GrCommonMaterial* t = grDataCommon->material;
    return t[grGetRoughGroundType(a)].rough_scale_ground;
}

s32 grGetRoughGroundType(s32 a)
{
    return grrough_GetGroundType(&grGlobalP->coll, a);
}

void fn_grGetRoughVertices(s32 a, Vec3* out)
{
    grrough_GetVertices(&grGlobalP->coll, a, out);
}

s32 grIsInvalidZone(s32 a)
{
    GrGlobal* g = grGlobalP;
    if (a > -1 && a < g->coll.zone_num) {
        return 0;
    }
    return 1;
}

s32 grIsDashZone(s32 i)
{
    GrGlobal* g = grGlobalP;
    GrCollZone* e = g->zone;
    s32 x = grGetKindCZK(e[i].face[0].kind);
    return x == 0 || x == 1;
}

s32 grIsSuperJumpZone(s32 i)
{
    GrGlobal* g = grGlobalP;
    GrCollZone* e = g->zone;
    return grGetKindCZK(e[i].face[0].kind) == 7;
}

s32 grIsJumpZone(s32 i)
{
    GrGlobal* g = grGlobalP;
    GrCollZone* e = g->zone;
    return grGetKindCZK(e[i].face[0].kind) == 9;
}

static inline s32 rdKind(u32 v) { return v >> 28; }
void grGetDashZoneParam(s32 idx, Vec3* pos, f32* a, f32* b, s32* frame)
{
    GrGlobal* g;
    s32 ok;
    GrData4* stg;
    s32 index;
    s32 type;
    GrCommonDash* d;
    u32 v;
    g = grGlobalP;
    stg = getData4(g);
    v = g->coll.zone[idx].face[0].kind;
    index = rdKind(v);
    type = grGetKindCZK(v);

    ok = 0;
    if (index >= 0 && index < GrDashZone_Num) {
        ok = 1;
    }
    if (!ok) {
        __assert("grlib.c", 0x7F0, "index >= 0 && index < GrDashZone_Num");
    }
    d = &grDataCommon->dashZone[index];
    if (type == 0) {
        pos->x = 0.0f;
        pos->y = 0.0f;
        pos->z = 0.0f;
    } else if (type == 1) {
        grcoll_GetZoneAxisZ(&grGlobalP->coll, idx, pos);
    } else {
        OSReport("zoneId = %d, kind = %d", idx, type);
        __assert("grlib.c", 0x7FA, "0");
    }
    *a = d->amount;
    *b = d->impulse;
    *frame = d->frame;
    if (index < 2) {
        *a *= stg->dash_zone_scale[index].x;
        *b *= stg->dash_zone_scale[index].y;
        *frame = *frame * stg->dash_zone_scale[index].z;
        if (*frame <= 0) {
            __assert("grlib.c", 0x807, "*frame > 0");
        }
    }
}

s32 grIsDashGateZone(s32 i)
{
    GrGlobal* g = grGlobalP;
    GrCollZone* e = g->coll.zone;
    s32 x = grGetKindCZK(e[i].face[0].kind);
    return x == 2 || x == 3;
}

s32 grIsDashRingZone(s32 i)
{
    GrGlobal* g = grGlobalP;
    GrCollZone* e = g->coll.zone;
    return grGetKindCZK(e[i].face[0].kind) == 4;
}

static inline GrData4* __ir5(GrData4* v)
{
    return v;
}
inline static void grGetDashGateZoneParam(GrGlobal* g, GrColl* sub, s32 idx, Vec3* pos, f32* a, f32* b, s32* frame)
{
    u32 v;
    s32 ok;
    s32 type;
    s32 index;
    GrData4* stg;
    GrCommonDash* d;
    stg = __ir5(g->data->stage_node);
    v = sub->zone[idx].face[0].kind;
    index = id(v >> 28);
    type = id(grGetKindCZK(v));
    ok = 0;
    if ((index >= 0) && (index < GrDashGate_Num)) {
        ok = 1;
    }
    if (!ok) {
        __assert("grlib.c", 0x843, "index >= 0 && index < GrDashGate_Num");
    }
    d = &grDataCommon->dashGate[index];
    if (type == 2) {
        pos->x = 0.0f;
        pos->y = 0.0f;
        pos->z = 0.0f;
    } else if (type == 3) {
        grcoll_GetZoneAxisZ(sub, idx, pos);
    } else {
        OSReport("grGetDashGateZoneParam : illegal kind = %d", type);
        __assert("grlib.c", 0x850, "0");
    }
    *a = d->amount;
    *b = d->impulse;
    *frame = d->frame;
    if (index < 2) {
        *a *= stg->dash_gate_scale[index].x;
        *b *= stg->dash_gate_scale[index].y;
        *frame = (*frame) * stg->dash_gate_scale[index].z;
        if ((*frame) <= 0) {
            __assert("grlib.c", 0x85E, "*frame > 0");
        }
    }
}

static inline GrData4* getStageNode(GrGlobal* g) { return g->data->stage_node; }
inline static void get4(GrGlobal* g, GrColl* sub, u32 v, s32 idx, Vec3* pos, f32* a, f32* b, s32* frame)
{
    GrCommonDash* d;
    s32 index;
    s32 ok;
    GrData4* stg;
    stg = getStageNode(g);
    index = id(v >> 28);
    ok = 0;
    if ((index >= 0) && (index < GrDashRing_Num)) {
        ok = 1;
    }
    if (!ok) {
        __assert("grlib.c", 0x872, "index >= 0 && index < GrDashRing_Num");
    }
    d = &grDataCommon->dashRing[index];
    grcoll_GetZoneAxisZ(sub, idx, pos);
    *a = d->amount;
    *b = d->impulse;
    *frame = d->frame;
    if (index < 2) {
        *a *= stg->dash_ring_scale[index].x;
        *b *= stg->dash_ring_scale[index].y;
        *frame = (*frame) * stg->dash_ring_scale[index].z;
        if ((*frame) <= 0) {
            __assert("grlib.c", 0x882, "*frame > 0");
        }
    }
}

void grQueryDashZone(s32 idx, Vec3* pos, f32* a, f32* b, s32* frame)
{
    GrGlobal* g;
    GrColl* sub;
    s32 type;
    u32 v;
    GrColl* new_var2;
    s32 new_var3;
    g = grGlobalP;

    new_var2 = (0, &g->coll);
    sub = &g->coll;
    v = (*new_var2).zone[idx].face[0].kind;
    type = grGetKindCZK(v);
    if ((type == 2) || (type == 3)) {
        grGetDashGateZoneParam(g, sub, idx, pos, a, b, frame);
    } else {
        if (type == 4) {
            new_var3 = idx;
            get4(g, sub, v, new_var3, pos, a, b, frame);
        } else {
            OSReport("zoneId = %d, kind = %d", idx, type);
            __assert("grlib.c", 0x8B2, "0");
        }
    }
}
/* The assert message of a WarpIn zone getter that sits here in the pool but has no code left in the DOL
 * (dead-stripped; GrCZK_WarpIn zones are unimplemented): kept as data so the pool keeps its place. */
static char String_Debug__grGetKindCZK_WarpIn[] = "grGetKindCZK(zoneKind) == GrCZK_WarpIn";

s32 grIsCopyWheelZone(s32 i)
{
    GrGlobal* g = grGlobalP;
    GrCollZone* e = g->zone;
    return grGetKindCZK(e[i].face[0].kind) == 0xF;
}

void grGetSuperJumpZoneParam(s32 idx, struct HSD_AnimJoint** a, s32* b, s32* c)
{
    GrGlobal* g = grGlobalP;
    GrCollZone* e = &g->zone[idx];
    GrSuperJumpZoneParam* info = e->superJump;
    u32 zoneKind = e->face[0].kind;

    if (grGetKindCZK(zoneKind) != GrCZK_SuperJump) {
        __assert("grlib.c", 0x8DE, "grGetKindCZK(zoneKind) == GrCZK_SuperJump");
    }
    *a = (*g->data->sub_anim_data->superJump)[info->anim_index];
    *b = info->sfx;
    if (c != NULL) {
        *c = info->flag;
    }
}

void grGetJumpZoneParam(s32 idx, struct HSD_AnimJoint** a, s32* b, s32* c)
{
    GrGlobal* g = grGlobalP;
    GrCollZone* e = &g->zone[idx];
    GrJumpZoneParam* info = e->jump;
    u32 zoneKind = e->face[0].kind;

    if (grGetKindCZK(zoneKind) != GrCZK_Jump) {
        __assert("grlib.c", 0x8F5, "grGetKindCZK(zoneKind) == GrCZK_Jump");
    }
    *a = (*g->data->sub_anim_data->jump)[info->anim_index];
    *b = info->sfx;
    if (c != NULL) {
        *c = info->flag;
    }
}

BOOL grGetSpinZoneParam(s32 idx)
{
    u32 zoneKind = grGlobalP->zone[idx].face[0].kind;
    s32 index = zoneKind >> 28;

    if (grGetKindCZK(zoneKind) != GrCZK_Spin) {
        __assert("grlib.c", 0x90C, "grGetKindCZK(zoneKind) == GrCZK_Spin");
    }
    if (index >= GrSpinZone_Num) {
        __assert("grlib.c", 0x90D, "index < GrSpinZone_Num");
    }
    return index != 0;
}

void grPlaySpinPanelFgm(s32 idx)
{
    HSD_GObj* gobj = grGlobalP->zone[idx].voidPtr;
    if (gobj != NULL && grYakuCheckGObjYakumono(gobj) != 0) {
        GroundYaku* gyp = gobj->user_data;
        if (gyp != NULL && gyp->data->fgm_param != NULL) {
            graudio_PlayFgmEntryId(&gyp->fgm, 0);
        }
    }
}

f32 fn_grGetDownforce(s32 idx, Vec3* pos, s32* out)
{
    return fn_gryakudownforcezone_QueryForceVector(idx, pos, out);
}

s32 fn_grGetCatchZoneYakuKind(s32 idx)
{
    return fn_gryakucatchzone_GetTargetYakuKind(idx);
}

struct HSD_GObj* fn_grFindCatchYaku(s32 idx, HSD_GObj* user)
{
    return fn_gryakucatchzone_FindCatchTargetForPlayer(idx, user);
}

s32 grYakuStartRide(struct HSD_GObj* a, struct HSD_GObj* b)
{
    switch (grYakuGetKind(a)) {
    case 46:
        return gryakugondola_StartRide(a, b);
    case 48:
        return 1;
    case 47:
    default:
        return 0;
    }
}

void grGetYakuReferencePositionAndVectors(struct HSD_GObj* gobj, Vec3* b, Vec3* c, Vec3* d)
{
    switch (grYakuGetKind(gobj)) {
    case 46:
        gryakugondola_GetReferencePositionAndVectors(gobj, b, c, d);
        break;
    case 48:
        gryakucannon_GetReferencePositionAndVectors(gobj, b, c, d);
        break;
    case 47:
    default:
        __assert("grlib.c", 0x96E, "0");
        break;
    }
}

void grYakuReplaceUser(struct HSD_GObj* a, struct HSD_GObj* b, struct HSD_GObj* c)
{
    switch (grYakuGetKind(a)) {
    case 46:
        gryakugondola_ReplaceCurrentUserGobj(a, b, c);
        break;
    case 48:
        gryakucannon_ReplaceQueuedUserGobj(a, b, c);
        break;
    case 47:
    default:
        __assert("grlib.c", 0x984, "0");
        break;
    }
}

void grGetCannonAnimJoint(struct HSD_GObj* yakuGObj, struct HSD_AnimJoint** b)
{
    if (grYakuGetKind(yakuGObj) != Gr_YakuKind_Cannon) {
        __assert("grlib.c", 0x990, "grYakuGetKind(yakuGObj) == Gr_YakuKind_Cannon");
    }
    gryakucannon_GetLaunchAnimJoint(yakuGObj, b);
}

void fn_grTriggerFloorSwitch(struct HSD_GObj* gobj, s32 idx)
{
    grSwitchTrigger(gobj, idx);
}

void fn_grTriggerSwitch(HSD_GObj* gobj, s32 idx) {
    grSwitchTrigger(gobj, idx);
}

static inline BOOL grChkIllegalZoneId(s32 zoneId)
{
    GrGlobal* g = grGetGlobalP();
    if (zoneId > -1 && zoneId < g->coll.zone_num) {
        return FALSE;
    }
    return TRUE;
}

BOOL grGetSwitchZoneYakuKind(s32 zoneId, s32* out)
{
    GrGlobal* g = grGlobalP;
    s32 kind;

    if (grChkIllegalZoneId(zoneId)) {
        __assert("grlib.c", 0x9BE, "!grChkIllegalZoneId(zoneId)");
    }
    kind = grGetKindCZK(g->zone[zoneId].face[0].kind);
    if (kind == 12 || kind == 13) {
        GrGlobal* g2 = grGlobalP;
        HSD_GObj* p = g2->switchAll.zone[g->zone[zoneId].switchParam->refId].gobj;
        s32 r;
        if (p != NULL) {
            r = grYakuGetKind(p);
        } else {
            r = -1;
        }
        *out = r;
        return TRUE;
    }
    return FALSE;
}

BOOL grGetSwitchZoneState(s32 zoneId, s32* out)
{
    GrGlobal* g = grGlobalP;
    s32 kind;

    if (grChkIllegalZoneId(zoneId)) {
        __assert("grlib.c", 0x9E0, "!grChkIllegalZoneId(zoneId)");
    }
    kind = grGetKindCZK(g->zone[zoneId].face[0].kind);
    if (kind == 12 || kind == 13) {
        HSD_GObj* p = grGlobalP->switchAll.zone[g->zone[zoneId].switchParam->refId].gobj;
        if (p != NULL) {
            switch (grYakuGetKind(p)) {
            case 44:
                *out = grYakuRisingCube_IsUp(p);
                break;
            case 45:
                *out = grYakuRisingCubeCtrl_IsUp(p);
                break;
            case 43:
                *out = fn_gryakuinvisibleball_IsVisibleOrRestoreState(p);
                break;
            case 50:
                *out = fn_grYakuPushOutWallCtrl_IsActive(p);
                break;
            case 58:
                *out = grYakuLaserGateCtrl_IsActive(p);
                break;
            default:
                *out = 0;
                break;
            }
        } else {
            *out = 0;
        }
        return TRUE;
    }
    return FALSE;
}

f32 fn_grUpdateRecovery(s32 idx, s32 ply, f32 delta)
{
    return grYakuRecoveryZone_TryRecover(idx, ply, delta);
}

s32 grGetLighthouseHeal(Vec3* a, f32* b, f32 f)
{
    if (stGetCurrentStageKind() == 9) {
        return Lighthouse_GetHealAtPos(a, b, f);
    }
    return 0;
}

static inline GrCollFace* getFace(GrGlobal* g, s32 i)
{
    return &g->face[i];
}

void grTriggerAnimFloor(s32 i)
{
    GrGlobal* g = grGlobalP;
    if (g->face[i].joint->type == 4) {
        gryakuanimfloor_SetExternalTriggerFlag(g->face[i].joint->param);
    }
}

BOOL fn_grIsConveyorFace(s32 i)
{
    GrGlobal* g = grGlobalP;
    BOOL bad;
    if (i > -1 && i < g->face_num) {
        bad = FALSE;
    } else {
        bad = TRUE;
    }
    if (!bad) {
        switch (g->face[i].joint->type) {
        case 1:
        case 2:
            return TRUE;
        default:
            return FALSE;
        }
    }
    return FALSE;
}

static inline BOOL chkIllegal(GrGlobal* g, s32 i)
{
    BOOL bad;
    if (i > -1 && i < g->face_num) {
        bad = FALSE;
    } else {
        bad = TRUE;
    }
    return bad;
}

static inline BOOL isKind12(GrGlobal* g, s32 i)
{
    if (!chkIllegal(g, i)) {
        switch (g->face[i].joint->type) {
        case 1:
        case 2:
            return TRUE;
        default:
            return FALSE;
        }
    }
    return FALSE;
}

BOOL grIsConveyorFaceChanged(s32 a, s32 b)
{
    s32 kb;
    BOOL ret;
    GrGlobal* g = grGlobalP;
    GrCollJoint* oa;
    GrCollJoint* ob;
    s32 ka;

    ret = FALSE;
    if (a == b) {
        return ret;
    }
    if (chkIllegal(g, a)) {
        return isKind12(g, b);
    }
    if (chkIllegal(g, b)) {
        return isKind12(g, a);
    }
    oa = g->face[a].joint;
    ob = g->face[b].joint;
    if (oa->type != ob->type) {
        return TRUE;
    }
    switch (oa->type) {
    case 1:
        if (oa->conveyer->spline != ob->conveyer->spline) {
            return TRUE;
        }
        break;
    case 2:
        if (oa->conveyer->spline != g->face[b].joint->conveyer->spline) {
            return TRUE;
        }
        break;
    default:
        return ret;
    }
    kb = id(g->face[b].flags);
    kb = (kb >> 6) & 0xF;
    ka = (s32)g->face[a].flags >> 6;
    if ((ka & 0xF) != kb) {
        return TRUE;
    }
    return ret;
}

BOOL grIsSwingFloorFace(s32 i)
{
    switch (grGlobalP->face[i].joint->type) {
    case 5:
        return TRUE;
    default:
        return FALSE;
    }
}

void grGetScaledJObjTranslation(HSD_JObj* jobj, Vec3* out)
{
    f32 s;
    HSD_JObjGetTranslation(jobj, out);
    s = grGetStageScale();
    out->x *= s;
    out->y *= s;
    out->z *= s;
}

f32 grGetStageScale(void)
{
    GrData4* p = grGlobalP->data->stage_node;
    if (p != NULL) {
        return p->scale;
    }
    return 1.0f;
}

BOOL grIsRailCamOnCourse(s32 i)
{
    if (fn_grGetRailItem(&grGlobalP->rail_all, i)->desc->cam_on_course == 1) {
        return TRUE;
    }
    return FALSE;
}

void grGetRailThrustParam(s32 i, f32* a, f32* b, f32 param)
{
    GrRailDesc* rail_param;
    BOOL ok;
    s32 k;

    rail_param = fn_grGetRailItem(&grGlobalP->rail_all, i)->desc;
    ok = 0.0f <= param && param <= 1.0f;
    if (!ok) {
        OSReport("param = %f\n", param);
        __assert("grlib.c", 0xB12, "0.0F <= param && param <= 1.0F");
    }
    if (0.0 != rail_param->data[0].param) {
        OSReport("rail_param->data[0].param = %f\n", rail_param->data[0].param);
        __assert("grlib.c", 0xB13, "rail_param->data[0].param == 0.0");
    }
    for (k = 1; k < rail_param->keyNum; k++) {
        if (param < rail_param->data[k].param) {
            break;
        }
    }
    *b = rail_param->data[k - 1].b;
    *a = rail_param->data[k - 1].a;
}

static inline void getRot(HSD_JObj* jobj, Mtx m)
{
    Quaternion q;
    HSD_JObjGetRotation(jobj, &q);
    HSD_MkRotationMtx(m, &q);
}

/* the target indexes the entries as a pointer array (i * 2 + 1: the lwzx form), not entries[i].data */
static inline GrRailMtx* getMtx(GrRailAll* rail_all, s32 i)
{
    return ((GrRailMtx**)rail_all->entries)[i * 2 + 1];
}

static inline void calcRailPoint(GrRailAll* rail_all, s32 i, Vec3* pos, Vec3* v0, Vec3* v1, f32 f)
{
    HSD_JObj* jobj;
    GrRailMtx* mtx;
    Mtx m;

    fn_grGetRailItem(rail_all, i);
    fn_grGetRailItem(rail_all, i);
    jobj = rail_all->entries[i].jobj;
    grRailSetAnimRatio(rail_all, i, f);
    grGetScaledJObjTranslation(jobj, pos);
    getRot(jobj, m);
    v0->x = m[0][0];
    v0->y = m[1][0];
    v0->z = m[2][0];
    v1->x = m[0][1];
    v1->y = m[1][1];
    v1->z = m[2][1];
    if (grRailHasPart(rail_all, i)) {
        mtx = getMtx(rail_all, i);
        mpApplyTwoTransforms(mtx->inv, mtx->mtx, pos, pos);
        mpTransformAxisPair(mtx->inv, mtx->mtx, v0, v1, v0, v1);
    } else {
        lbvector_NormalizeWithAxisFallback(v1, v1);
        lbvector_NormalizeWithAxisFallback(v0, v0);
    }
}

void grGetRailPoint(s32 i, f32 f, Vec3* pos, Vec3* v0, Vec3* v1)
{
    calcRailPoint(&grGlobalP->rail_all, i, pos, v0, v1, f);
}

/* grGetRailMoveDelta keeps its own form of fn_grGetRailItem's checks: with grcommon.h's the registers differ */
static inline s32 getNum(GrRailData* t)
{
    if (t != NULL) {
        return t->num;
    }
    return 0;
}

static inline void chkRailId(GrRailAll* rail_all, s32 i)
{
    BOOL ok;
    if (rail_all->data == NULL) {
        __assert("grcommon.h", 0x113, "rail_all->data");
    }
    ok = Gr_RailId_None < i && i < getNum(rail_all->data);
    if (!ok) {
        OSReport("rail_id = %d\n", i);
        __assert("grcommon.h", 0x114, "Gr_RailId_None < rail_id && rail_id < grGetRailDataNum(rail_all)");
    }
}

static inline void calcRailMoveDelta(GrRailAll* rail_all, s32 i, Vec3* pos, f32 f)
{
    GrRailEntry* e;
    GrRailMtx* mtx;
    HSD_JObj* jobj;
    Vec3 tmp;

    if (grRailHasPart(rail_all, i)) {
        chkRailId(rail_all, i);
        e = &rail_all->entries[i];
        jobj = e->jobj;
        mtx = e->data;
        grRailSetAnimRatio(rail_all, i, f);
        grGetScaledJObjTranslation(jobj, pos);
        mpApplyTwoTransforms(mtx->inv, mtx->prev, pos, &tmp);
        mpApplyTwoTransforms(mtx->inv, mtx->mtx, pos, pos);
        pos->x -= tmp.x;
        pos->y -= tmp.y;
        pos->z -= tmp.z;
    } else {
        pos->x = 0.0f;
        pos->y = 0.0f;
        pos->z = 0.0f;
    }
}

void grGetRailMoveDelta(s32 i, Vec3* pos, f32 f)
{
    calcRailMoveDelta(&grGlobalP->rail_all, i, pos, f);
}

f32 grGetRailLength(s32 i)
{
    GrGlobal* g = grGetGlobalP();
    return fn_grGetRailPathSplineData()->rail->data[fn_grGetRailItem(&g->rail_all, i)->var_path_spline]->totalLength;
}

s32 grGetNextRail(s32 i)
{
    return fn_grGetRailItem(&grGlobalP->rail_all, i)->desc->next_index;
}

void grGetNextRails(s32 i, s32* out)
{
    GrRailItem* e = fn_grGetRailItem(&grGlobalP->rail_all, i);
    out[0] = e->next_rail[0];
    out[1] = e->next_rail[1];
    out[2] = e->next_rail[2];
}

s32 grGetPrevRail(s32 i)
{
    return fn_grGetRailItem(&grGlobalP->rail_all, i)->desc->prev_index;
}

void grGetPrevRails(s32 i, s32* out)
{
    GrRailItem* e = fn_grGetRailItem(&grGlobalP->rail_all, i);
    out[0] = e->prev_rail[0];
    out[1] = e->prev_rail[1];
    out[2] = e->prev_rail[2];
}

BOOL grIsInvalidRail(s32 i)
{
    GrGlobal* g = grGlobalP;
    if (i > -1 && i < grGetRailDataNum(&g->rail_all)) {
        return FALSE;
    }
    return TRUE;
}

static inline f32* getValP(s32 id)
{
    return &grDataCommon->var_railDash[id];
}

BOOL grGetRailDashParam(s32 i, f32* out, f32 param)
{
    GrRailDesc* rail_param;
    BOOL ok;
    s32 k;
    s32 id;

    rail_param = fn_grGetRailItem(&grGlobalP->rail_all, i)->desc;
    ok = 0.0f <= param && param <= 1.0f;
    if (!ok) {
        __assert("grlib.c", 0xBCF, "0.0F <= param && param <= 1.0F");
    }
    if (0.0f != rail_param->dash_data[0].param) {
        __assert("grlib.c", 0xBD0, "rail_param->dash_data[0].param == 0.0F");
    }
    for (k = 1; k < rail_param->idKeyNum; k++) {
        if (param < rail_param->dash_data[k].param) {
            break;
        }
    }
    id = rail_param->dash_data[k - 1].id;
    if (id != -1) {
        *out = *getValP(id);
        return TRUE;
    }
    return FALSE;
}

BOOL fn_grFindNextRailDash(s32 i, s32* id, f32* nt, s32* nid, f32 param)
{
    GrRailDesc* rail_param;
    BOOL ok;
    s32 k;

    rail_param = fn_grGetRailItem(&grGlobalP->rail_all, i)->desc;
    ok = 0.0f <= param && param <= 1.0f;
    if (!ok) {
        __assert("grlib.c", 0xBF1, "0.0F <= param && param <= 1.0F");
    }
    if (0.0f != rail_param->dash_data[0].param) {
        __assert("grlib.c", 0xBF2, "rail_param->dash_data[0].param == 0.0F");
    }
    for (k = 1; k < rail_param->idKeyNum; k++) {
        if (param < rail_param->dash_data[k].param) {
            break;
        }
    }
    *id = rail_param->dash_data[k - 1].id;
    if (k < rail_param->idKeyNum) {
        *nt = rail_param->dash_data[k].param;
        *nid = rail_param->dash_data[k].id;
        return TRUE;
    }
    return FALSE;
}

s32 grGetRailGroundType(s32 i, f32 param)
{
    GrRailDesc* rail_param;
    BOOL ok;
    s32 k;

    rail_param = fn_grGetRailItem(&grGlobalP->rail_all, i)->desc;
    ok = 0.0f <= param && param <= 1.0f;
    if (!ok) {
        __assert("grlib.c", 0xC11, "0.0F <= param && param <= 1.0F");
    }
    if (0.0f != rail_param->dash_data[0].param) {
        __assert("grlib.c", 0xC12, "rail_param->dash_data[0].param == 0.0F");
    }
    for (k = 1; k < rail_param->idKeyNum2; k++) {
        if (param < rail_param->idKeys2[k].param) {
            break;
        }
    }
    return rail_param->idKeys2[k - 1].id;
}

static inline s32 findIdKey2(GrRailDesc* c, f32 t)
{
    s32 i;

    for (i = 1; i < c->idKeyNum2; i++) {
        if (t < c->idKeys2[i].param) {
            break;
        }
    }
    return c->idKeys2[i - 1].id;
}

f32 grGetRailTraction(s32 rail_id, f32 t)
{
    GrGlobal* g = grGlobalP;
    GrDataCommon* e = grDataCommon;
    GrRailDesc* rail_param;
    s32 ok;

    rail_param = fn_grGetRailItem(&g->rail_all, rail_id)->desc;

    ok = 0.0f <= t && t <= 1.0f;
    if (!ok) {
        __assert("grlib.c", 0xC11, "0.0F <= param && param <= 1.0F");
    }
    if (0.0f != rail_param->dash_data[0].param) {
        __assert("grlib.c", 0xC12, "rail_param->dash_data[0].param == 0.0F");
    }
    return e->material[findIdKey2(rail_param, t)].traction;
}

f32 grGetRailFriction(s32 rail_id, f32 t)
{
    GrGlobal* g = grGlobalP;
    GrDataCommon* e = grDataCommon;
    GrRailDesc* c;
    s32 ok;

    c = fn_grGetRailItem(&g->rail_all, rail_id)->desc;

    ok = 0.0f <= t && t <= 1.0f;
    if (!ok) {
        __assert("grlib.c", 0xC11, "0.0F <= param && param <= 1.0F");
    }
    if (0.0f != c->dash_data[0].param) {
        __assert("grlib.c", 0xC12, "rail_param->dash_data[0].param == 0.0F");
    }
    return e->material[findIdKey2(c, t)].friction;
}

f32 grGetRailReflect(s32 rail_id, f32 param)
{
    return grDataCommon->railReflect;
}

s32 grGetRailDownLeapTarget(s32 rail_id, f32 param)
{
    GrRailDesc* rail_param;
    s32 i;
    s32 ok;

    rail_param = fn_grGetRailItem(&grGlobalP->rail_all, rail_id)->desc;

    ok = 0.0f <= param && param <= 1.0f;
    if (!ok) {
        __assert("grlib.c", 0xC45, "0.0F <= param && param <= 1.0F");
    }
    if (rail_param->leap_data != NULL) {
        if (0.0f != rail_param->leap_data[0].param) {
            __assert("grlib.c", 0xC48, "rail_param->leap_data[0].param == 0.0F");
        }
        for (i = 1; i < rail_param->leapKeyNum; i++) {
            if (param < rail_param->leap_data[i].param) {
                break;
            }
        }
        return rail_param->leap_data[i - 1].a;
    }
    return -1;
}

s32 grGetRailUpLeapTarget(s32 rail_id, f32 param)
{
    GrRailDesc* rail_param;
    s32 i;
    s32 ok;

    rail_param = fn_grGetRailItem(&grGlobalP->rail_all, rail_id)->desc;

    ok = 0.0f <= param && param <= 1.0f;
    if (!ok) {
        __assert("grlib.c", 0xC60, "0.0F <= param && param <= 1.0F");
    }
    if (rail_param->leap_data != NULL) {
        if (0.0f != rail_param->leap_data[0].param) {
            __assert("grlib.c", 0xC63, "rail_param->leap_data[0].param == 0.0F");
        }
        for (i = 1; i < rail_param->leapKeyNum; i++) {
            if (param < rail_param->leap_data[i].param) {
                break;
            }
        }
        return rail_param->leap_data[i - 1].b;
    }
    return -1;
}

s32 grGetRailGroup(s32 rail_id)
{
    return fn_grGetRailItem(&grGlobalP->rail_all, rail_id)->var_group;
}

/* the point is inside the zone when it is behind all six face planes */
static inline s32 isInside(GrCollZone* zone, Vec3* p)
{
    s32 i;
    for (i = 0; i < 6; i++) {
        GrCollZoneFace* face = &zone->face[i];
        Vec3* q = face->vtx[0];
        if (face->normal.x * (p->x - q->x) + face->normal.y * (p->y - q->y) + face->normal.z * (p->z - q->z) >=
            0.0f) {
            return 0;
        }
    }
    return 1;
}

s32 grIsPointInZone(s32 idx, Vec3* p)
{
    return isInside(&grGlobalP->zone[idx], p);
}

void grGetPartsTranslate(s32 idx, Vec3* out)
{
    HSD_JObj* jobj = grGlobalP->partsAll.parts[idx].jobj;

    HSD_MtxGetTranslate(HSD_JObjGetMtxPtr(jobj), out);
}

void grGetPartsAxisZ(s32 idx, Vec3* out)
{
    HSD_JObj* jobj = grGlobalP->partsAll.parts[idx].jobj;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);

    out->x = m[0][2];
    out->y = m[1][2];
    out->z = m[2][2];
}

void grGetPartsAxisY(s32 idx, Vec3* out)
{
    HSD_JObj* jobj = grGlobalP->partsAll.parts[idx].jobj;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);

    out->x = m[0][1];
    out->y = m[1][1];
    out->z = m[2][1];
}

void grGetPartsAxisX(s32 idx, Vec3* out)
{
    HSD_JObj* jobj = grGlobalP->partsAll.parts[idx].jobj;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);

    out->x = m[0][0];
    out->y = m[1][0];
    out->z = m[2][0];
}

CmRegion* grGetCamRegions(void)
{
    GrData44* p;

    if (grGlobalP != NULL) {
        p = grGlobalP->data->cam_regions;
        if (p != NULL) {
            return p->regions;
        }
    }
    return 0;
}

s32 grGetCamRegionNum(void)
{
    GrData44* p;

    if (grGlobalP != NULL) {
        p = grGlobalP->data->cam_regions;
        if (p != NULL) {
            return p->region_num;
        }
    }
    return 0;
}

f32 grGetDistToBounds(Vec3* pos)
{
    GrData4* b = grGlobalP->data->stage_node;
    f32 d;
    f32 t;

    if (b != NULL) {
        d = pos->x - b->bounds_min.x;
        t = b->bounds_max.x - pos->x;
        if (t < d) {
            d = t;
        }
        t = pos->y - b->bounds_min.y;
        if (t < d) {
            d = t;
        }
        t = b->bounds_max.y - pos->y;
        if (t < d) {
            d = t;
        }
        t = pos->z - b->bounds_min.z;
        if (t < d) {
            d = t;
        }
        t = b->bounds_max.z - pos->z;
        if (t < d) {
            d = t;
        }
        return d;
    }
    return 10000.0f;
}

static inline s32 getCount(GrGlobal* g)
{
    if (grGetCurrentStartpos(g) != NULL) {
        return grGetCurrentStartpos(g)->count;
    }
    return 0;
}

void grGetRebirthPos(CoursePos* pos, s32 idx, Vec3* a, Vec3* b, Vec3* c)
{
    GrGlobal* g = grGlobalP;
    s32 ok;
    GrPos* d;

    if (grGetGlobalDeadPosNum() != 0) {
        grGetGlobalDeadPos(grglobaldead_FindNearestIndex(g, pos), a, b, c);
        return;
    }
    g = grGlobalP;
    ok = idx >= 0 && idx < getCount(g);
    if (!ok) {
        OSReport("num = %d\n", idx);
        __assert("grlib.c", 0x481, "0 <= num && num < grGetStartposNum()");
    }
    d = &g->startpos[idx];
    *a = d->pos;
    *b = d->a;
    *c = d->b;
}

void grGetLocalDeadZoneParam(s32 idx, Vec3* pos, Vec3* a, Vec3* b)
{
    GrCollZone* z = &grGlobalP->zone[idx];
    s32* q = z->voidPtr;
    u32 zoneKind = z->face[0].kind;

    if (grGetKindCZK(zoneKind) != GrCZK_LocalDead) {
        __assert("grlib.c", 0xD4C, "grGetKindCZK(zoneKind) == GrCZK_LocalDead");
    }
    grGetLocalDeadPos(*q, pos, a, b);
}

void grGetZoneTranslate(s32 i, Vec3* out)
{
    GrGlobal* gp = grGlobalP;
    grcoll_GetZoneTranslate(&gp->coll, i, out);
}

s32 grGetMoveZoneNum(void)
{
    return grGlobalP->coll.move_zone_num;
}

/* the zone index of moving zone idx */
u32 grGetMoveZoneIndex(s32 idx)
{
    return grGlobalP->coll.moveZone[idx] - grGlobalP->coll.zone;
}

f32 grGetCourseLength(void)
{
    GrConnectSpl* connect_spl = grGetGlobalP()->connect_spl;

    if (connect_spl == NULL) {
        __assert("grlib.c", 0xD89, "connect_spl");
    }
    return grcoursespline_SumPathSegmentLengths(connect_spl->spline, connect_spl->base_ct);
}

s32 grGetEnemyZonePos(Vec3* pos, f32* scale)
{
    GrColl* p = &grGlobalP->coll;
    s32 idx = grzone_FindZoneByType(p, 0x1D);
    if (idx != -1) {
        grcoll_GetZoneTranslate(p, idx, pos);
        *scale = grcoll_GetZoneScale(p, idx)->x;
        return 1;
    }
    return 0;
}

f32 grGetAirGliderDistance(Vec3* pos)
{
    GrStadiumData* sd = grGlobalP->data->stadium_data;
    Vec3 startPos;

    if (sd != NULL && sd->kind == GrSDK_AirGlider) {
        JObj_GetWorldPosition(grGlobalP->partsAll.parts[sd->airGlider->var_start_part].jobj, NULL, &startPos);
        return startPos.z - pos->z;
    }
    __assert("grlib.c", 0xDBB, "0");
    return 0.0f;
}

void fn_grCreateAirGliderMarker(Vec3* pos)
{
    GrStadiumData* p = grGlobalP->data->stadium_data;

    if (p != NULL && p->kind == GrSDK_AirGlider) {
        fn_grAirGlider_CreateMarker(grGlobalP, pos);
        return;
    }
    __assert("grlib.c", 0xDD0, "0");
}

s32 grGetFacePoint(s32 face, Vec3* pos)
{
    GrGlobal* gp = grGlobalP;

    gryaku_DispatchGetPointFunc(gp->face[face].joint->param, face, pos);
}

s32 fn_grGetHighJumpScore(s32) {
    return 0xF;
}

s32 grGetFogNum(void)
{
    GrFogData* p = grGlobalP->data->fog;
    GrFogEntryTbl* q;

    if (p != NULL) {
        q = p->entry;
        if (q != NULL) {
            return q->num;
        }
    }
    return 0;
}

void grStartFogFade(s32 idx)
{
    grfog_StartFade(grGlobalP, idx);
}

void grStartDefaultFogFade(void)
{
    grfog_StartDefaultFade(grGlobalP);
}

void grSetDragoonFog(void)
{
    GrGlobal* g;

    grfog_SetDefaultIdx(g = grGlobalP, 0xD);
    if (CityEvent_GetCurrentKind() == -1) {
        grfog_StartDefaultFade(g);
    }
}

void grSetHydraFog(void)
{
    GrGlobal* g;

    grfog_SetDefaultIdx(g = grGlobalP, 0xE);
    if (CityEvent_GetCurrentKind() == -1) {
        grfog_StartDefaultFade(g);
    }
}

s32 grIsInMixArea(Vec3* pos)
{
    GrData4* p = grGlobalP->data->stage_node;
    u32 r;

    if (p != NULL) {
        r = grFindMixZoneAtPos(pos, &grGlobalP->coll) != -1;
        if (p->mix_outside_zone != 0) {
            return !r;
        }
        return r;
    }
    return 0;
}

s32 grIsPointInUFO(Vec3* pos)
{
    s32 r;
    HSD_GObj* p = grEventUFO_GetGObj();

    r = 0;

    if (p != NULL && grYakuUFO_IsPointInside(p, pos) != 0) {
        r = 1;
    }
    return r;
}

s32 grGetZoneNum(void)
{
    return grGlobalP->coll.zone_num;
}

u8* grGetLiftBits(void)
{
    if (grGlobalP->kind == 9) {
        return grCity1_GetLiftBits();
    }
    return NULL;
}

u8* grGetPlainsHoleBits(void)
{
    if (grGlobalP->kind == 9) {
        return grCity1_GetPlainsHoleBits();
    }
    return NULL;
}

u8* grGetDoyoLiftBits(void)
{
    if (grGlobalP->kind == 9) {
        return grCity1_GetDoyoLiftBits();
    }
    return NULL;
}

u8* grGetKanseiLiftBits(void)
{
    if (grGlobalP->kind == 9) {
        return grCity1_GetKanseiLiftBits();
    }
    return NULL;
}

u8* grGetCraterRailBits(void)
{
    if (grGlobalP->kind == 9) {
        return grCity1_GetCraterRailBits();
    }
    return NULL;
}

u8* grGetStationFireRailBits(void)
{
    if (grGlobalP->kind == 9) {
        return grCity1_GetStationFireRailBits();
    }
    return NULL;
}

u8* grGetHeat2LiftBits(void)
{
    if (grGlobalP->kind == 1) {
        return grHeat2_GetLiftBits();
    }
    return NULL;
}

u8* grGetHeat2RailBits(void)
{
    if (grGlobalP->kind == 1) {
        return grHeat2_GetRailBits();
    }
    return NULL;
}

u8* grGetValley2RailBits(void)
{
    if (grGlobalP->kind == 4) {
        return grValley2_GetRailBits();
    }
    return NULL;
}

s32 grGetPointStrikePanelNum(void)
{
    GrStadiumData* sd = grGlobalP->data->stadium_data;

    if (sd != NULL && sd->kind == GrSDK_PointStrike) {
        return grGlobalP->ls.pointStrike.panel_num;
    }
    __assert("grlib.c", 0xF1F, "0");
    return 0;
}

static inline HSD_GObj* getObj(s32 i)
{
    GrStadiumData* sd = grGlobalP->data->stadium_data;

    if (sd != NULL && sd->kind == GrSDK_PointStrike) {
        return grGlobalP->ls.pointStrike.panel[i];
    }
    __assert("grlib.c", 0xF2D, "0");
    return NULL;
}

s32 grGetPointStrikePanelScore(s32 idx)
{
    HSD_GObj* obj = getObj(idx);

    switch (grYakuGetKind(obj)) {
    case 0x3E:
        return grYakuPointPanel_GetPoint(obj);
    case 0x3F:
        return grYakuPointTarget_GetPoint(obj);
    default:
        __assert("grlib.c", 0xF41, "0");
        return 0;
    }
}

void grGetPointStrikePanelPos(s32 idx, Vec3* pos)
{
    HSD_GObj* obj = getObj(idx);

    switch (grYakuGetKind(obj)) {
    case 0x3E:
        grYakuPointPanel_GetPos(obj, pos);
        break;
    case 0x3F:
        grYakuPointTarget_GetPos(obj, pos);
        break;
    default:
        __assert("grlib.c", 0xF57, "0");
        break;
    }
}

s32 grIsRapidRiverRail(s32 id)
{
    if (grGlobalP->kind == 9) {
        return grCity1_IsRapidRiverRail(id);
    }
    return 0;
}
