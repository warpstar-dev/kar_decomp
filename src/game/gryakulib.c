#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/random.h"
#include "game/grwork.h"
#include "game/gryakulib.h"
#include "game/lbairride.h"
#include "game/grcoll.h"
#include "game/grcity1.h"
#include "game/gryakuwhispywoods.h"
#include "game/grdesert1.h"
#include "game/gryakubreakhouse.h"
#include "game/gryakurecoveryzone.h"

s32 grYakuCheckGObjYakumono(HSD_GObj* gobj) {
    return HSD_GObjGetId(gobj) == 0xF;
}

s32 grYakuGetKind(HSD_GObj* yakuGObj) {
    if (!grYakuCheckGObjYakumono(yakuGObj)) {
        __assert("gryakulib.c", 0x2D, "grYakuCheckGObjYakumono(yakuGObj)");
    }
    return ((GroundYaku*)yakuGObj->user_data)->kind;
}

s32 grYakuGetState(HSD_GObj* gobj) {
    if (grYakuCheckGObjYakumono(gobj)) {
        return ((GroundYaku*)gobj->user_data)->state;
    }
    return -1;
}

void gryakulib_GetModelRootPosition(HSD_GObj* gobj, Vec3* out) {
    if (((GroundYaku*)gobj->user_data)->data->model_data == NULL) {
        __assert("gryakulib.c", 0x4C, "yaku_data->model_data");
    }
    JObj_GetWorldPosition(GET_JOBJ(gobj), NULL, out);
}

void gryakulib_GetAnchorWorldTranslate(HSD_GObj* gobj, s32 idx, Vec3* out)
{
    HSD_MtxGetTranslate(HSD_JObjGetMtxPtr(((GroundYaku*) gobj->user_data)->partsAll.parts[idx].jobj), out);
}

void gryakulib_GetAnchorWorldAxisZ(HSD_GObj* gobj, s32 idx, Vec3* out)
{
    f32 (*m)[4] = HSD_JObjGetMtxPtr(((GroundYaku*) gobj->user_data)->partsAll.parts[idx].jobj);
    out->x = m[0][2];
    out->y = m[1][2];
    out->z = m[2][2];
}

void gryakulib_GetAnchorWorldAxisX(HSD_GObj* gobj, s32 idx, Vec3* out)
{
    f32 (*m)[4] = HSD_JObjGetMtxPtr(((GroundYaku*) gobj->user_data)->partsAll.parts[idx].jobj);
    out->x = m[0][0];
    out->y = m[1][0];
    out->z = m[2][0];
}

void gryakulib_BreakNearbyCityTargets(struct Vec3* pos, f32 f) {
    if (grGetCurrentCourseKind() == 9) {
        grCity1_BreakNearbyTargets(pos, f);
    }
}

s32 gryakulib_GetStageYakuNum(s32 key) {
    switch (grGetCurrentCourseKind()) {
    case 9:
        return grcity1_GetYakuNum(key);
    case 2:
        return grdesert1_GetYakuNum(key);
    default:
        return 0;
    }
}

s32 fn_grYakuFindActiveRockPos(Vec3* out) {
    return grYakuBreakRock_FindActivePos(out);
}

struct Vec3;
s32 fn_grYakuFindRecoveryZonePos(struct Vec3* pos, struct Vec3* out) {
    return fn_gryakurecoveryzone_FindNearestActiveRecoveryzonePos(pos, out);
}

s32 fn_grYakuFindLighthouseLightPos(struct Vec3* pos, struct Vec3* out) {
    return Lighthouse_FindNearestLightPos(pos, out);
}

static inline s32 binom(s32 n, s32 k)
{
    s32 tbl[17];
    s32 i;
    s32 j;
    if (k > n - k) {
        k = n - k;
    }
    if (k == 0) {
        return 1;
    }
    if (k == 1) {
        return n;
    }
    if (k > 17) {
        return 0;
    }
    for (j = 1; j < k; j++) {
        tbl[j] = j + 2;
    }
    for (j = 3; j <= n - k + 1; j++) {
        tbl[0] = j;
        for (i = 1; i < k; i++) {
            tbl[i] += tbl[i - 1];
        }
    }
    return tbl[k - 1];
}

static inline u32 nextComb(u32 x)
{
    u32 lo = x & -x;
    u32 t = x + lo;
    return t | ((((t & -t) / lo) >> 1) - 1);
}

static inline u32 nth(u32 v, s32 r)
{
    s32 i;
    for (i = 0; i < r; i++) {
        v = nextComb(v);
    }
    return v;
}

u32 gryakulib_RandomChooseKOfNMask(s32 n, s32 k) {
    s32 r = HSD_Randi(binom(n, k));
    return nth((1 << k) - 1, r);
}

struct HitObject* grYakuGetHitColl(HSD_GObj* gobj) {
    return ((GroundYaku*)gobj->user_data)->hit_coll;
}
