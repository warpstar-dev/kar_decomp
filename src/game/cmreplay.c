#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/spline.h"
#include "game/cmwork.h"
#include "game/lbquake.h"
#include "game/camera.h"
#include "game/lbvector.h"
#include "game/gmglobal.h"
#include "game/plwork.h"
#include "game/grcoursespline.h"
#include "game/plclearchecker.h"
#include "game/cmlib.h"
#include "game/lbnet.h"
#include "game/cmreplay.h"
#include "game/dbcamera.h"
#include "game/grlib.h"
#include "game/vecinline.h"

s32 var_camReplayCourseAndSeed[2] = { -1, 0 }; /* [0] the course kind camReplayInit last saw, [1] the HSD_Rand seed of camReplayPickShot */

static CmReplayTypeDesc var_cmReplayTypeDescs[7] = {
    { camReplayFrontPick, camReplayFrontApply, camReplayFrontUpdate, 10, 0, 400, 0, 1, 1 },
    { camReplayOrbitPick, camReplayOrbitApply, camReplayOrbitUpdate, 10, 0, 300, 0, 1, 1 },
    { camReplayPanPick, camReplayPanApply, camReplayPanUpdate, 10, 0, 200, 0, 1, 1 },
    { camReplayGroupPick, camReplayGroupApply, camReplayGroupUpdate, 10, 0, 400, 0, 1, 1 },
    { fn_camReplayWatchPick, fn_camReplayWatchApply, fn_camReplayWatchUpdate, 10, 0, 400, 0, 1, 1 },
    { camReplayDragPick, camReplayDragApply, camReplayDragUpdate, 10, 0, 400, 0, 1, 1 },
    { camReplayRegionPick, camReplayRegionApply, camReplayRegionUpdate, 0, 0, 400, 0, 1, 1 },
};

static inline f32 absf(f32 x)
{
    if (x < 0.0f) {
        return -x;
    }
    return x;
}

f32 camReplayGetZoomStick(CmMainData* o)
{
    f32 r = 0.0f;
    s32 i;

    if (lbNetIsLinked() != 0) {
        s32 p = lbNetGetGcIndex();
        u32 mode = o->u.replay.mode;

        if (mode == 1) {
            u8* base = (u8*)HSD_PadCopyStatusRows[p];
            for (i = 0; i < 4; i++) {
                HSD_PadStatus* e = (HSD_PadStatus*)(base + (u8)i * 0x44);
                if (e[4].assigned_port != -1) {
                    f32 v = e[4].nml_subStickY;
                    if (absf(v) > 0.5f) {
                        r = v;
                        break;
                    }
                }
            }
        } else if (mode == 0) {
            u8* base = (u8*)HSD_PadCopyStatusRows[p];
            for (i = 0; i < 4; i++) {
                HSD_PadStatus* e = (HSD_PadStatus*)(base + (u8)i * 0x44);
                if (e[4].assigned_port == -1) {
                    f32 v = e[4].nml_subStickY;
                    if (absf(v) > 0.5f) {
                        r = v;
                        break;
                    }
                }
            }
        }
    } else if ((u32)(o->u.replay.mode) != 2) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0) {
                f32 v;
                f32 t;

                plGetControllerIndex(i);
                v = HSD_PadCopyStatus[o->cp->controller_idx].nml_subStickY;
                if (absf(v) > 0.4f) {
                    if (v > 0.0f) {
                        t = (v - 0.4f) / 0.6f;
                    } else {
                        t = (0.4f + v) / 0.6f;
                    }
                } else {
                    t = 0.0f;
                }
                if (absf(t) > 0.5f) {
                    r = t;
                    break;
                }
            }
        }
    }
    return r;
}

CmRegion* camReplayGetRegions(void) {
    return grGetCamRegions();
}

s32 camReplayGetRegionNum(void) {
    return grGetCamRegionNum();
}

/* A course rate (0..1 from the course start) moved one lap on, for regions that wrap over the start (p1 below p0).
 * Plain static: compiled here, so its 1.0f is pooled ahead of camReplayCheckRegion's 0.3f and int-to-float magic;
 * inlined into camReplayCheckRegion, the copy stripped by mwld. */
static f32 unwrapRate(f32 r) {
    return 1.0f + r;
}

static inline s32 inCyclicRange(f32 lo, f32 hi, f32 x) {
    if (lo < hi) {
        if (lo <= x && hi >= x) {
            return 1;
        }
    } else {
        if (lo <= x || hi >= x) {
            return 1;
        }
    }
    return 0;
}

s32 camReplayCheckRegion(s32 player, CmRegion* region, s32 arg2) {
    CoursePos pos;
    Vec3 b;
    Vec3 a;
    HSD_Spline* spl;
    u32 flags;

    flags = region->flags;
    if (!(flags & 0x10)) {
        return 0;
    }
    if (region->mode != 0 && !(flags & 0x20)) {
        return 0;
    }
    if (!(flags & 4)) {
        return 0;
    }
    if (!(flags & 8)) {
        return 0;
    }
    plGetCoursePos(player, &pos);
    if (pos.id == -1) {
        return 0;
    }
    if (region->radius > 0) {
        spl = grGetConnectSpline(pos.id);
        if (spl != NULL) {
            plGetPosition(player, &a);
            splArcLengthPoint(&b, spl, pos.t);
            if ((f32)region->radius < PSVECDistance(&a, &b)) {
                return 0;
            }
        }
    }
    if (arg2 != 0) {
        f32 hi = region->p1.rate;
        f32 lo = region->p0.rate;
        f32 lim;
        f32 lim2;
        f32 t;
        f32 t2;
        if (hi > lo) {
            lim = 0.3f * (hi - lo) + lo;
            t = pos.rate;
            if (t < lo || t > lim) {
                return 0;
            }
        } else {
            lim2 = 0.3f * (unwrapRate(hi) - lo) + lo;
            t2 = pos.rate;
            if (t2 > lo) {
                if (t2 < lo || t2 > lim2) {
                    return 0;
                }
            } else if (unwrapRate(t2) < lo || unwrapRate(t2) > lim2) {
                return 0;
            }
        }
    }
    if ((region->flags & 1) && (region->flags & 2)) {
        if (inCyclicRange(region->p0.rate, region->p1.rate, pos.rate)) {
            return 1;
        }
    } else if (region->flags & 1) {
        if (region->p1.id == pos.id) {
            if (region->t1s > region->p0.rate) {
                if (region->t1s <= pos.rate && region->p1.rate >= pos.rate) {
                    return 1;
                }
            } else {
                if (region->p0.rate <= pos.rate && region->p1.rate >= pos.rate) {
                    return 1;
                }
            }
        } else {
            if (inCyclicRange(region->p0.rate, region->t1s, pos.rate)) {
                return 1;
            }
        }
    } else if (region->flags & 2) {
        if (region->p0.id == pos.id) {
            if (region->t0e < region->p1.rate) {
                if (region->p0.rate <= pos.rate && region->t0e <= pos.rate) {
                    return 1;
                }
            } else {
                if (region->p0.rate <= pos.rate && region->p1.rate >= pos.rate) {
                    return 1;
                }
            }
        } else {
            if (inCyclicRange(region->t0e, region->p1.rate, pos.rate)) {
                return 1;
            }
        }
    } else if (region->p0.id == region->p1.id) {
        if (region->p0.id == pos.id && region->p0.rate <= pos.rate && region->p1.rate >= pos.rate) {
            return 1;
        }
    } else if (region->p0.id == pos.id) {
        if (region->p0.rate <= pos.rate && region->t0e >= pos.rate) {
            return 1;
        }
    } else if (region->p1.id == pos.id) {
        if (region->t1s <= pos.rate && region->p1.rate >= pos.rate) {
            return 1;
        }
    } else if (grGetForwardCourseDistance(region->p0.id, region->p0.t, pos.id, pos.t) >= 0.0f &&
               grGetForwardCourseDistance(pos.id, pos.t, region->p1.id, region->p0.t) >= 0.0f) {
        return 1;
    }
    return 0;
}

/* plain statics, compiled ahead of camReplayFrontUpdate: their constants are pooled in front of its 1e-4f; the linker drops the
 * out-of-line copies */
static BOOL isNear(Vec3* a, Vec3* b)
{
    return PSVECDistance(a, b) < 10.0f;
}

static s32 isNearZero(f32 x) {
    s32 r;
    if (x < 1e-05f && x > -1e-05f) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

s32 camReplayIsEnteringRegion(s32 a, CmRegion* b) {
    return camReplayCheckRegion(a, b, 1);
}

s32 camReplayIsInRegion(s32 a, CmRegion* b) {
    return camReplayCheckRegion(a, b, 0);
}

static inline s32 inList(CmMainData* a, s32 n) {
    s32 i;
    for (i = 0; i < 10; i++) {
        if (a->u.replay.list[i] == n) {
            return 1;
        }
    }
    return 0;
}
/* Plain static (assert line 0x239, ahead of camReplayGetPlayer's 0x2C1): compiled here, so its strings open the
 * .data pool after "cmreplay.c"; auto-inlined into the Update functions, the out-of-line copy stripped. */
static s32 search(CmMainData* a) {
    s32 c;
    s32 max;
    s32 i;
    CmRegion* p;
    c = a->u.replay.player;
    max = grGetCamRegionNum();
    if (max >= Cm_ReplayData_Max) {
        __assert("cmreplay.c", 0x239, "max<Cm_ReplayData_Max");
    }
    p = grGetCamRegions();
    for (i = 0; i < max; i++, p++) {
        if (!inList(a, i) && camReplayCheckRegion(c, p, 1)) {
            return 1;
        }
    }
    return 0;
}
static inline s32 isOk(s32 i) {
    if (i == 5) {
        return 0;
    }
    if (!(u32)plGetRiderGObj(i)) {
        return 0;
    }
    if (plIsFallDeath(i)) {
        return 0;
    }
    return 1;
}

s32 camReplayGetPlayer(CmMainData* p) {
    s32 player;
    s32 i;

    if (p->u.replay.fixed_player != 5) {
        return p->u.replay.fixed_player;
    }
    if (p->u.replay.auto_player) {
        for (i = 0; i < 5; i++) {
            player = gmGetPlayerAtRank(i);
            if (player != 5 && isOk(player)) {
                break;
            }
        }
        if (i == 5 || player == 5) {
            for (player = 0; player < 5; player++) {
                if ((u32)plGetRiderGObj(player)) {
                    break;
                }
            }
            if (player == 5) {
                player = 0;
            }
        }
    } else {
        player = p->u.replay.next_player;
        if (player >= 5) {
            player = 5;
        }
    }
    if (player == 5 || !(u32)plGetRiderGObj(player)) {
        for (player = 0; player < 5; player++) {
            if ((u32)plGetRiderGObj(player)) {
                break;
            }
        }
    }
    if (player >= Cm_Player_Max) {
        OSReport("player not found!\n");
        __assert("cmreplay.c", 0x2C1, "player<Cm_Player_Max");
    }
    return player;
}

CmReplaySel camReplayFrontPick(CmMainData* p) {
    CmReplaySel r = { 0, -1, -1 };
    if ((p->u.replay.shot_mask & 3) == 0) {
        r.type = -1;
    } else {
        r.a = camReplayGetPlayer(p);
        if (r.a == 5) {
            r.type = -1;
        }
    }
    return r;
}

s32 camReplayFrontApply(CmMainData* a, CmReplaySel b) {
    a->u.replay.player = b.a;
    a->node = plGetRiderCam(a->u.replay.player);
    return 1;
}

static inline void getPos(CmMainData* a, Vec3* pos) {
    CmCam* obj = a->node;

    if (obj != NULL) {
        *pos = obj->pos;
        if (obj->copy_kind == 1) {
            pos->y += 1.0f;
        } else if (obj->copy_kind == COPYKIND_WING) {
            pos->y += 1.0f;
        } else if (plGetRiderKind(obj->player) == 2) {
            pos->y += 1.0f;
        }
    } else {
        pos->x = pos->y = pos->z = 0.0f;
    }
}
static inline void calcFrontView(CmMainData* a, CmCameraParam* out) {
    CmCam* obj = a->node;
    Vec3 pos;
    Vec3 at;
    Vec3 side;
    Vec3 up;

    getPos(a, &pos);
    up = obj->up;
    at = obj->front;
    vecCrossTo(&up, &at, &side);
    if (cmVec_Normalize(&side, &side) < 0.0001f) {
        OSReport("%s:%d: Warning: follow front=(%f,%f,%f) up=(%f,%f,%f)\n", "cmreplay.c", 0x420, obj->front.x, obj->front.y, obj->front.z, obj->up.x, obj->up.y, obj->up.z);
    }
    out->interest = pos;
    out->eye = out->interest;
    vecAddScaled(&out->eye, &side, 2.0f);
    vecAddScaled(&out->eye, &up, 2.0f);
    vecAddScaled(&out->eye, &at, 5.0f);
    out->up = up;
    out->fov = 50.0f;
}

s32 camReplayFrontUpdate(CmMainData* a, CmCameraParam* out) {
    calcFrontView(a, out);
    if (search(a)) {
        return 1;
    }
    return 0;
}

CmReplaySel camReplayOrbitPick(CmMainData* p) {
    CmReplaySel r = { 1, -1, -1 };
    if ((p->u.replay.shot_mask & 3) == 0) {
        r.type = -1;
    } else {
        r.a = camReplayGetPlayer(p);
        if (r.a == 5) {
            r.type = -1;
        }
    }
    return r;
}

s32 camReplayOrbitApply(CmMainData* a, CmReplaySel b) {
    a->u.replay.player = b.a;
    a->node = plGetRiderCam(a->u.replay.player);
    a->u.replay.angle = 0.0f;
    return 1;
}

s32 camReplayOrbitUpdate(CmMainData* a, CmCameraParam* out) {
    Vec3 up;
    Vec3 side;
    Vec3 at;
    Vec3 tmp;
    Vec3 pos;
    CmCam* obj;

    obj = a->node;
    getPos(a, &pos);
    up = obj->up;
    at = obj->front;
    vecCrossTo(&up, &at, &side);
    if (cmVec_Normalize(&side, &side) < 0.0001f) {
        OSReport("%s:%d: Warning: follow front=(%f,%f,%f) up=(%f,%f,%f)\n", "cmreplay.c", 0x472, obj->front.x, obj->front.y, obj->front.z, obj->up.x, obj->up.y, obj->up.z);
    }
    a->u.replay.angle += 0.020943951023931952;
    out->interest = pos;
    out->eye = pos;
    tmp.x = tmp.y = tmp.z = 0.0f;
    vecAddScaled(&tmp, &side, 2.0f);
    vecAddScaled(&tmp, &up, 2.0f);
    vecAddScaled(&tmp, &at, 5.0f);
    lbvector_RotateAboutAxis(&tmp, &up, a->u.replay.angle);
    out->eye.x += tmp.x;
    out->eye.y += tmp.y;
    out->eye.z += tmp.z;
    out->up = up;
    out->fov = 50.0f;
    if (search(a)) {
        return 1;
    }
    return 0;
}

CmReplaySel camReplayPanPick(CmMainData* p) {
    CmReplaySel r = { 2, -1, -1 };
    if ((p->u.replay.shot_mask & 3) == 0) {
        r.type = -1;
    } else {
        r.a = camReplayGetPlayer(p);
        if (r.a == 5) {
            r.type = -1;
        }
    }
    return r;
}

s32 camReplayPanApply(CmMainData* a, CmReplaySel b) {
    a->u.replay.player = b.a;
    a->node = plGetRiderCam(a->u.replay.player);
    a->u.replay.progress = -1.0f;
    return 1;
}

s32 camReplayPanUpdate(CmMainData* a, CmCameraParam* out) {
    CmCam* s;
    s32 done;
    Vec3 up;
    Vec3 side;
    Vec3 front;
    Vec3 pos;

    s = a->node;
    done = 0;

    if (s != NULL) {
        pos = s->pos;
        if (s->copy_kind == 1) {
            pos.y += 1.0f;
        } else if (s->copy_kind == COPYKIND_WING) {
            pos.y += 1.0f;
        } else if (plGetRiderKind(s->player) == 2) {
            pos.y += 1.0f;
        }
    } else {
        pos.x = pos.y = pos.z = 0.0f;
    }
    up = s->up;
    front = s->front;
    side = vecCross(&up, &front);
    if (cmVec_Normalize(&side, &side) < 0.0001f) {
        OSReport("%s:%d: Warning: follow front=(%f,%f,%f) up=(%f,%f,%f)\n", "cmreplay.c", 0x4ce, s->front.x, s->front.y, s->front.z, s->up.x, s->up.y, s->up.z);
    }
    a->u.replay.progress += 0.01f;
    if (a->u.replay.progress > 1.0f) {
        a->u.replay.progress = 1.0f;
        done = 1;
    }
    out->interest = pos;
    vecAddScaled(&out->interest, &side, 3.0f * a->u.replay.progress);
    out->eye = pos;
    vecAddScaled(&out->eye, &side, 0.0f);
    vecAddScaled(&out->eye, &up, 2.0f);
    vecAddScaled(&out->eye, &front, 3.5f);
    vecAddScaled(&out->eye, &side, 3.0f * a->u.replay.progress);
    out->up = up;
    out->fov = 50.0f;
    if (done) {
        return 1;
    }
    return 0;
}

CmReplaySel camReplayGroupPick(CmMainData* p) {
    CmReplaySel r = { 3, -1, -1 };
    if ((p->u.replay.shot_mask & 3) == 0) {
        r.type = -1;
    } else {
        r.a = camReplayGetPlayer(p);
        if (r.a == 5) {
            r.type = -1;
        }
    }
    return r;
}

static inline void avg(CmMainData* a, Vec3* out) {
    s32 player = a->u.replay.player;
    Vec3 v;
    Vec3 base;
    Vec3 sum;
    s32 i;
    s32 n;
    Vec3* total = &sum;

    if (player != 5) {
        plGetPosition(player, &base);
        n = 1;
        sum = base;
    } else {
        n = 0;
    }
    for (i = 0; i < 5; i++) {
        if (plGetRiderGObj(i) != NULL && i != player) {
            plGetPosition(i, &v);
            if (isNear(&base, &v)) {
                n++;
                vecAdd(total, total, &v);
            }
        }
    }
    if (n > 1) {
        vecScaleBy(&sum, 1.0f / n);
        vecSub(out, &sum, &base);
        vecScaleBy(out, 1.0f);
    } else {
        out->x = out->y = out->z = 0.0f;
    }
}

s32 camReplayGroupApply(CmMainData* a, CmReplaySel b)
{
    a->u.replay.player = b.a;
    a->node = plGetRiderCam(a->u.replay.player);
    a->u.replay.front = a->node->front;
    avg(a, &a->u.replay.center_ofs);
    return 1;
}

s32 camReplayGroupUpdate(CmMainData* a, CmCameraParam* out) {
    CmCam* obj = a->node;
    Vec3 d;
    Vec3 dir;
    Vec3 side;
    Vec3 tgt;
    Vec3 pos;

    getPos(a, &pos);
    avg(a, &d);
    d.x -= a->u.replay.center_ofs.x;
    d.y -= a->u.replay.center_ofs.y;
    d.z -= a->u.replay.center_ofs.z;
    vecAddScaled(&a->u.replay.center_ofs, &d, 0.1f);
    if (lbvector_AngleBetween(&a->u.replay.front, &obj->front) < 0.008726646f) {
        a->u.replay.front = obj->front;
    } else {
        lbvector_CrossNormalize(&a->u.replay.front, &obj->front, &d);
        lbvector_RotateAboutAxis(&a->u.replay.front, &d, 0.008726646f);
        lbvector_NormalizeWithAxisFallback(&a->u.replay.front, &a->u.replay.front);
    }
    grGetGravity(&pos, &dir);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    tgt = a->u.replay.front;
    side = vecCross(&dir, &tgt);
    if (PSVECMag(&side) > 0.0001f) {
        lbvector_NormalizeWithAxisFallback(&side, &side);
    } else {
        tgt = obj->up;
        tgt.x = -tgt.x;
        tgt.y = -tgt.y;
        tgt.z = -tgt.z;
        side = vecCross(&dir, &tgt);
        if (cmVec_Normalize(&side, &side) < 0.0001f) {
            OSReport("%s:%d: Warning! follow front=(%f,%f,%f) up=(%f,%f,%f)\n", "cmreplay.c", 0x552, obj->front.x, obj->front.y, obj->front.z, obj->up.x, obj->up.y, obj->up.z);
            side.x = dir.y;
            side.y = dir.z;
            side.z = dir.x;
        }
    }
    lbvector_CrossNormalize(&side, &dir, &tgt);
    out->interest = pos;
    out->interest.x += a->u.replay.center_ofs.x;
    out->interest.y += a->u.replay.center_ofs.y;
    out->interest.z += a->u.replay.center_ofs.z;
    vecAddScaled(&out->interest, &tgt, 3.0f);
    out->eye = out->interest;
    { f32 z = 0.0f; vecAddScaled(&out->eye, &side, z); }
    vecAddScaled(&out->eye, &dir, 15.0f);
    vecAddScaled(&out->eye, &tgt, -20.0f);
    out->up = dir;
    out->fov = 50.0f;
    if (search(a)) {
        return 1;
    }
    return 0;
}

CmReplaySel fn_camReplayWatchPick(CmMainData* p) {
    CmReplaySel r = { 4, -1, -1 };
    if ((p->u.replay.shot_mask & 3) == 0) {
        r.type = -1;
    } else {
        r.a = camReplayGetPlayer(p);
        if (r.a == 5) {
            r.type = -1;
        }
    }
    return r;
}

s32 fn_camReplayWatchApply(CmMainData* a, CmReplaySel b) {
    a->u.replay.player = b.a;
    a->node = plGetRiderCam(a->u.replay.player);
    return 1;
}

s32 fn_camReplayWatchUpdate(CmMainData* a, CmCameraParam* out) {
    Vec3 pos;

    getPos(a, &pos);
    out->interest = pos;
    out->eye = out->interest;
    out->eye.x += 10.0f;
    out->eye.y += 10.0f;
    out->up.x = 0.0f;
    out->up.y = 1.0f;
    out->up.z = 0.0f;
    out->fov = 50.0f;
    if (search(a)) {
        return 1;
    }
    return 0;
}

CmReplaySel camReplayDragPick(CmMainData* p) {
    CmReplaySel r = { 5, -1, -1 };
    CmCam* o;
    if ((p->u.replay.shot_mask & 3) == 0) {
        r.type = -1;
    } else {
        o = p->node;
        if (o != NULL && (o->second_jump_cam_zone || o->jump_cam_zone)) {
            r.type = -1;
        } else {
            r.a = camReplayGetPlayer(p);
            if (r.a == 5) {
                r.type = -1;
            }
        }
    }
    return r;
}

s32 camReplayDragApply(CmMainData* a, CmReplaySel b) {
    Vec3 pos;

    a->u.replay.player = b.a;
    a->node = plGetRiderCam(a->u.replay.player);
    getPos(a, &pos);
    vecScaleAdd(&a->u.replay.eye, &a->node->front, -8.0f, &pos);
    a->u.replay.var_up = a->node->up;
    return 1;
}

s32 camReplayDragUpdate(CmMainData* a, CmCameraParam* out) {
    Vec3 d;
    Vec3 up;
    Vec3 pos;
    CmCam* obj = a->node;
    CmCam* o;
    f32 dot;

    getPos(a, &pos);
    out->interest = pos;
    d.x = a->u.replay.eye.x - out->interest.x;
    d.y = a->u.replay.eye.y - out->interest.y;
    d.z = a->u.replay.eye.z - out->interest.z;
    if (PSVECMag(&d) > 0.0001f) {
        lbvector_NormalizeWithAxisFallback(&d, &d);
    } else {
        d.x = -obj->front.x;
        d.y = -obj->front.y;
        d.z = -obj->front.z;
    }
    {
        f32 k = 8.0f;
        a->u.replay.eye.x = d.x * k + out->interest.x;
        a->u.replay.eye.y = d.y * k + out->interest.y;
        a->u.replay.eye.z = d.z * k + out->interest.z;
    }
    out->eye = a->u.replay.eye;
    d.x = out->interest.x - out->eye.x;
    d.y = out->interest.y - out->eye.y;
    d.z = out->interest.z - out->eye.z;
    if (cmVec_Normalize(&d, &d) < 0.0001f) {
        d = a->node->front;
    }
    o = a->node;
    up = o->up;
    dot = d.x * up.x + d.y * up.y + d.z * up.z;
    if (dot > 0.9999f) {
        up.x = -o->front.x;
        up.y = -o->front.y;
        up.z = -o->front.z;
    } else if (dot < -0.9999f) {
        up = o->front;
    }
    out->up = up;
    out->fov = 50.0f;
    o = a->node;
    if (o != NULL && (o->second_jump_cam_zone || o->jump_cam_zone)) {
        a->u.replay.var_cut_request = 1;
    }
    if (search(a)) {
        return 1;
    }
    return 0;
}

CmReplaySel camReplayRegionPick(CmMainData* p) {
    CmReplaySel r = { -1, -1, -1 };
    if ((p->u.replay.shot_mask & 0xB) == 0) {
        r.type = -1;
    }
    return r;
}

s32 camReplayRegionApply(CmMainData* a, CmReplaySel b) {
    CmRegion* c = b.region;
    a->u.replay.player = b.a;
    a->u.replay.region = c;
    a->node = plGetRiderCam(a->u.replay.player);
    a->u.replay.t = 0.0f;
    if (c->timeout < 1) {
        var_cmReplayTypeDescs[6].limit = -1;
    } else {
        var_cmReplayTypeDescs[6].limit = c->timeout;
    }
    return 1;
}

f32 camReplayGetCourseRate(Vec3* pos, CoursePos* sp) {
    Vec3 pt0;
    Vec3 pt1;
    Vec3 pt2;
    Vec3 rel;
    Vec3 dir;
    CoursePos p1;
    CoursePos p2;
    HSD_Spline* spl1;
    HSD_Spline* spl2;
    f32 s1;
    f32 s2;
    f32 t;

    splArcLengthPoint(&pt0, grGetConnectSpline(sp->id), sp->t);
    if (camGetCoursePointAhead(sp->id, 0, &spl1, &s1, sp->t, 10.0f)) {
        splArcLengthPoint(&pt1, spl1, s1);
        grFindNearestCoursePosition(&pt1, &p1);
        if (p1.rate < sp->rate) {
            p1.rate += 1.0f;
        }
    } else {
        p1 = *sp;
        pt1 = pt0;
    }
    if (camGetCoursePointAhead(sp->id, 0, &spl2, &s2, sp->t, -10.0f)) {
        splArcLengthPoint(&pt2, spl2, s2);
        grFindNearestCoursePosition(&pt2, &p2);
        if (p2.rate > sp->rate) {
            p2.rate -= 1.0f;
        }
    } else {
        p2 = *sp;
        pt2 = pt0;
    }
    dir.x = pt2.x - pt1.x;
    dir.y = pt2.y - pt1.y;
    dir.z = pt2.z - pt1.z;
    if (cmVec_Normalize(&dir, &dir) < 1e-05f) {
        return sp->rate;
    }
    rel.x = pos->x - pt1.x;
    rel.y = pos->y - pt1.y;
    rel.z = pos->z - pt1.z;
    if (cmVec_Normalize(&rel, &rel) < 1e-05f) {
        return sp->rate;
    }
    t = floatLerp(p1.rate, p2.rate, vlInner(&dir, &rel));
    if (t < 0.0f) {
        t += 1.0f;
    } else if (t > 1.0f) {
        t -= 1.0f;
    }
    return t;
}

static inline f32 segmentDistance(Vec3* p, Vec3* a, Vec3* b, Vec3* out) {
    f32 dz, dy, dx;
    Vec3 r;
    Vec3 e;
    f32 len2;
    f32 t;
    dx = b->x - a->x;
    dy = b->y - a->y;
    dz = b->z - a->z;
    len2 = dx * dx + dy * dy + dz * dz;
    r.x = p->x - a->x;
    r.y = p->y - a->y;
    r.z = p->z - a->z;
    if (isNearZero(len2)) {
        *out = *a;
        return PSVECMag(&r);
    }
    t = (dx * r.x + dy * r.y + dz * r.z) / len2;
    if (t < 0.0f) {
        *out = *a;
        return PSVECMag(&r);
    } else if (t > 1.0f) {
        *out = *b;
        return PSVECDistance(p, b);
    } else {
        out->x = dx * t + a->x;
        out->y = dy * t + a->y;
        out->z = dz * t + a->z;
        e.x = p->x - out->x;
        e.y = p->y - out->y;
        e.z = p->z - out->z;
        return PSVECMag(&e);
    }
}
#define SNAP_TO_NEARER_END(s, rp) \
    d1 = rp->p0.rate - s; \
    if (d1 < 0.0) { d1 += 1.0f; } \
    d2 = s - rp->p1.rate; \
    if (d2 < 0.0) { d2 += 1.0f; } \
    if (d1 < d2) { s = rp->p0.rate; } else { s = rp->p1.rate; }
s32 camReplayRegionUpdate(CmMainData* a, CmCameraParam* out) {
    Vec3 player;
    Vec3 pos;
    Vec3 target;
    Vec3 up;
    Vec3 closest;
    Vec3 tmp;
    Vec3 v;
    Vec3 cr;
    CoursePos sp;
    Vec3 axis;
    Vec3 proj;
    Vec3 d;
    CmRegion* rp;
    f32 t;
    f32 fovOff;
    f32 fov;
    f32 ang3;

    CmCam* o = a->node;
    rp = a->u.replay.region;
    player = o->pos;
    if (rp->mode == 0) {
        t = 0.0f;
    } else if (rp->mode == 1) {
        f32 len;
        segmentDistance(&player, &rp->camB.eye, &rp->camA.eye, &closest);
        len = PSVECDistance(&rp->camB.eye, &rp->camA.eye);
        if (len < 0.0001f) {
            t = 0.0f;
        } else {
            t = PSVECDistance(&closest, &rp->camA.eye) / len;
        }
    } else if (rp->mode == 2) {
        t = a->u.replay.t;
    } else if (rp->mode == 3) {
        f32 len;
        f32 s;
        f32 d1;
        f32 d2;
        plGetCoursePos(o->player, &sp);
        if (sp.id == -1) {
            return 1;
        }
        len = rp->p1.rate - rp->p0.rate;
        if (len > 0.0f) {
            s = camReplayGetCourseRate(&player, &sp);
            if (s < rp->p0.rate || s > rp->p1.rate) {
                SNAP_TO_NEARER_END(s, rp)
            }
            t = (s - rp->p0.rate) / len;
        } else if (len < 0.0f) {
            len += 1.0f;
            s = camReplayGetCourseRate(&player, &sp);
            if (s < rp->p0.rate && s > rp->p1.rate) {
                SNAP_TO_NEARER_END(s, rp)
            }
            if (s < rp->p1.rate) {
                s += 1.0f;
            }
            t = (s - rp->p0.rate) / len;
        } else {
            t = 0.0f;
        }
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
    }

    if (0.0f == t) {
        up = rp->camA.up;
    } else {
        cr = vecCross(&rp->camA.up, &rp->camB.up);
        if (cmVec_Normalize(&cr, &cr) > 0.0001f) {
            f32 ang = t * lbvector_AngleBetween(&rp->camA.up, &rp->camB.up);
            up = rp->camA.up;
            lbvector_RotateAboutAxis(&up, &cr, ang);
        } else {
            tmp.x = rp->camA.up.x - rp->camB.up.x;
            tmp.y = rp->camA.up.y - rp->camB.up.y;
            tmp.z = rp->camA.up.z - rp->camB.up.z;
            up.x = tmp.x * t + rp->camA.up.x;
            up.y = tmp.y * t + rp->camA.up.y;
            up.z = tmp.z * t + rp->camA.up.z;
            if (cmVec_Normalize(&up, &up) < 0.0001f) {
                up = rp->camA.up;
            }
        }
    }

    if (0.0f == t) {
        target = rp->camA.eye;
    } else {
        tmp.x = rp->camB.eye.x - rp->camA.eye.x;
        tmp.y = rp->camB.eye.y - rp->camA.eye.y;
        tmp.z = rp->camB.eye.z - rp->camA.eye.z;
        target.x = tmp.x * t + rp->camA.eye.x;
        target.y = tmp.y * t + rp->camA.eye.y;
        target.z = tmp.z * t + rp->camA.eye.z;
    }

    if (rp->posMode == 1) {
        pos = player;
    } else {
        if (0.0f == t) {
            pos = rp->camA.interest;
        } else {
            tmp.x = rp->camB.interest.x - rp->camA.interest.x;
            tmp.y = rp->camB.interest.y - rp->camA.interest.y;
            tmp.z = rp->camB.interest.z - rp->camA.interest.z;
            pos.x = tmp.x * t + rp->camA.interest.x;
            pos.y = tmp.y * t + rp->camA.interest.y;
            pos.z = tmp.z * t + rp->camA.interest.z;
        }
        if (rp->posMode == 2) {
            v.x = pos.x - target.x;
            v.y = pos.y - target.y;
            v.z = pos.z - target.z;
            tmp.x = player.x - target.x;
            tmp.y = player.y - target.y;
            tmp.z = player.z - target.z;
            if (vlInner(&v, &tmp) < 0.0f) {
                f32 dd = vlInner(&v, &up);
                tmp.x = up.x * dd;
                tmp.y = up.y * dd;
                tmp.z = up.z * dd;
                v.x = v.x - tmp.x;
                v.y = v.y - tmp.y;
                v.z = v.z - tmp.z;
                v.x = -v.x;
                v.y = -v.y;
                v.z = -v.z;
                v.x = v.x + tmp.x;
                v.y = v.y + tmp.y;
                v.z = v.z + tmp.z;
                pos.x = v.x + target.x;
                pos.y = v.y + target.y;
                pos.z = v.z + target.z;
            }
        }
    }

    if (rp->posMode == 1) {
        f32 lenq;
        Vec3 up = { 0.0f, 1.0f, 0.0f };
        axis = up;
        if (0.0f == t) {
            d.x = rp->camA.interest.x - rp->camA.eye.x;
            d.y = rp->camA.interest.y - rp->camA.eye.y;
            d.z = rp->camA.interest.z - rp->camA.eye.z;
        } else {
            tmp.x = rp->camB.interest.x - rp->camA.interest.x;
            tmp.y = rp->camB.interest.y - rp->camA.interest.y;
            tmp.z = rp->camB.interest.z - rp->camA.interest.z;
            tmp.x = tmp.x * t + rp->camA.interest.x;
            tmp.y = tmp.y * t + rp->camA.interest.y;
            tmp.z = tmp.z * t + rp->camA.interest.z;
            d.x = tmp.x - target.x;
            d.y = tmp.y - target.y;
            d.z = tmp.z - target.z;
        }
        {
            f32 dot1 = vlInner(&d, &axis);
            proj.x = axis.x * -dot1 + d.x;
            proj.y = axis.y * -dot1 + d.y;
            proj.z = axis.z * -dot1 + d.z;
            if (cmVec_Normalize(&proj, &proj) > 0.0001f) {
                f32 lim;
                f32 lim2;
                f32 ang2;
                f32 ang1;
                f32 lenv;
                f32 dot2;
                f32 diff;
                ang1 = lbvector_AngleBetween(&d, &proj);
                if (dot1 < 0.0f) {
                    ang1 = -ang1;
                }
                v.x = pos.x - target.x;
                v.y = pos.y - target.y;
                v.z = pos.z - target.z;
                lenv = PSVECMag(&v);
                dot2 = vlInner(&v, &axis);
                tmp.x = axis.x * -dot2 + v.x;
                tmp.y = axis.y * -dot2 + v.y;
                tmp.z = axis.z * -dot2 + v.z;
                if (cmVec_Normalize(&tmp, &tmp) < 0.0001f) {
                    tmp = proj;
                    ang2 = 3.1415927f;
                } else {
                    ang2 = lbvector_AngleBetween(&v, &tmp);
                }
                if (dot2 < 0.0f) {
                    ang2 = -ang2;
                }
                lim = 0.017453292f * (f32)rp->limitUp + ang1;
                if (ang2 > lim) {
                    cr = vecCross(&tmp, &axis);
                    if (cmVec_Normalize(&cr, &cr) > 0.0001f) {
                        lbvector_RotateAboutAxis(&tmp, &cr, lim);
                        cmVec_Normalize(&tmp, &tmp);
                        v.x = tmp.x * lenv;
                        v.y = tmp.y * lenv;
                        v.z = tmp.z * lenv;
                    }
                } else {
                    lim2 = ang1 - 0.017453292f * (f32)rp->limitDown;
                    if (ang2 < lim2) {
                        cr = vecCross(&tmp, &axis);
                        if (cmVec_Normalize(&cr, &cr) > 0.0001f) {
                            lbvector_RotateAboutAxis(&tmp, &cr, lim2);
                            cmVec_Normalize(&tmp, &tmp);
                            v.x = tmp.x * lenv;
                            v.y = tmp.y * lenv;
                            v.z = tmp.z * lenv;
                        }
                    }
                }
                ang2 = ang2 - ang1;
                if (ang2 > 0.0f) {
                    dbCameraSetAngleUp(ang2);
                    dbCameraSetAngleDown(0.0f);
                } else {
                    dbCameraSetAngleUp(0.0f);
                    dbCameraSetAngleDown(ang2);
                }
                dbCameraSetAngleLeft(0.0f);
                dbCameraSetAngleRight(0.0f);
                {
                    f32 dot3 = vlInner(&v, &axis);
                    tmp.x = axis.x * -dot3 + v.x;
                    tmp.y = axis.y * -dot3 + v.y;
                    tmp.z = axis.z * -dot3 + v.z;
                }
                if (cmVec_Normalize(&tmp, &tmp) < 0.0001f) {
                    tmp = proj;
                }
                cr = vecCross(&proj, &tmp);
                if (PSVECMag(&cr) > 0.0001f) {
                    ang3 = lbvector_AngleBetween(&proj, &tmp);
                    if (vlInner(&cr, &axis) > 0.0f) {
                        lim = 0.017453292f * (f32)rp->limitLeft;
                        if (ang3 > lim) {
                            lbvector_RotateAboutAxis(&v, &axis, -(ang3 - lim));
                            cmVec_Normalize(&v, &v);
                            v.x *= lenv;
                            v.y *= lenv;
                            v.z *= lenv;
                        }
                        dbCameraSetAngleLeft(ang3);
                    } else {
                        lim = 0.017453292f * (f32)rp->limitRight;
                        if (ang3 > lim) {
                            lbvector_RotateAboutAxis(&v, &axis, ang3 - lim);
                            cmVec_Normalize(&v, &v);
                            v.x *= lenv;
                            v.y *= lenv;
                            v.z *= lenv;
                        }
                        dbCameraSetAngleRight(ang3);
                    }
                }
                pos.x = target.x + v.x;
                pos.y = target.y + v.y;
                pos.z = target.z + v.z;
            }
        }
        fovOff = 0.0f;
        if (rp->flags & 0x40) {
            f32 fr = 0.1f * (f32)rp->maxDist;
            f32 nr = 0.1f * (f32)rp->camDist;
            f32 f;
            f32 c;
            v.x = pos.x - target.x;
            v.y = pos.y - target.y;
            v.z = pos.z - target.z;
            lenq = PSVECMag(&v);
            if (lenq > fr) {
                f = (fr - nr) / lenq;
            } else if (lenq > nr) {
                f = (lenq - nr) / lenq;
            } else {
                f = 0.0f;
            }
            c = f < 0.0f ? 0.0f : (f > 1.0f ? 1.0f : f);
            tmp.x = v.x * c + target.x;
            tmp.y = v.y * c + target.y;
            tmp.z = v.z * c + target.z;
            if (PSVECDistance(&pos, &tmp) < 1.0f) {
                if (cmVec_Normalize(&v, &tmp) > 0.0001f) {
                    {
                        f32 k = -1.0f;
                        target.x = tmp.x * k + pos.x;
                        target.y = tmp.y * k + pos.y;
                        target.z = tmp.z * k + pos.z;
                    }
                }
            } else {
                target = tmp;
            }
            dbCameraSetDist(lenq);
        } else if (rp->flags & 0x80) {
            f32 fr = 0.1f * (f32)rp->maxDist;
            f32 nr = 0.1f * (f32)rp->camDist;
            f32 len;
            v.x = pos.x - target.x;
            v.y = pos.y - target.y;
            v.z = pos.z - target.z;
            len = PSVECMag(&v);
            if (len > fr) {
                fovOff = nr;
            } else {
                fovOff = nr * (len / fr);
            }
            dbCameraSetDist(len);
            dbCameraSetFovOffset(fovOff);
        }
    }

    if (0.0f == t) {
        fov = rp->camA.fov;
    } else {
        fov = t * (rp->camB.fov - rp->camA.fov) + rp->camA.fov;
    }
    fov -= fovOff;
    if (fov < 1.0f) {
        fov = 1.0f;
    }
    out->eye = target;
    out->interest = pos;
    out->up = up;
    out->fov = fov;
    if (rp->mode == 2) {
        f32 step = 0.001f * (f32)rp->speed;
        a->u.replay.t += step;
        if (a->u.replay.t > 1.0f) {
            a->u.replay.t = 1.0f;
        }
    }
    if (rp->flags & 0x01000000) {
        return 0;
    }
    if (a->u.replay.frame > 300 && plIsKO(a->u.replay.player)) {
        return 1;
    }
    if (a->u.replay.frame > 1200) {
        return 1;
    }
    return camReplayCheckRegion(a->u.replay.player, rp, 0) == 0;
}

s32 camReplayBlend(CmMainData* c, CmCameraParam* a, CmCameraParam* b, CmCameraParam* out)
{
    Vec3 d;
    f32 t;
    f32 fov;

    c->u.replay.blend++;
    if (c->u.replay.blend < c->u.replay.blend_len) {
        t = (f32)c->u.replay.blend / (f32)c->u.replay.blend_len;
        vecSub(&d, &b->eye, &a->eye);
        vecScaleAdd(&out->eye, &d, t, &a->eye);
        vecSub(&d, &b->interest, &a->interest);
        vecScaleAdd(&out->interest, &d, t, &a->interest);
        vecSub(&d, &b->up, &a->up);
        vecScaleAdd(&out->up, &d, t, &a->up);
        if (PSVECMag(&out->up) > 0.0001f) {
            lbvector_NormalizeWithAxisFallback(&out->up, &out->up);
        } else {
            vecSet(&out->up, 0.0f, 1.0f, 0.0f);
        }
        fov = b->fov - a->fov;
        out->fov = fov * t + a->fov;
        return 0;
    }
    c->u.replay.blend = 0;
    c->u.replay.blend_len = 0;
    *out = *b;
    return 1;
}

s32 camReplayUpdateShot(CmMainData* data)
{
    Vec3 d;
    CmCameraParam a;
    CmCameraParam b;
    s32 ret;
    s32 ok;
    CmReplayTypeDesc* tbl;

    ok = 0;
    if (data->u.replay.now.type != Cm_Replay_Type_None || data->u.replay.next.type != Cm_Replay_Type_None) {
        ok = 1;
    }
    if (!ok) {
        __assert("cmreplay.c", 0x8F6, "data->u.replay.now.type!=Cm_Replay_Type_None||data->u.replay.next.type!=Cm_Replay_Type_None");
    }
    tbl = var_cmReplayTypeDescs;
    if (data->u.replay.now.type != -1) {
        { CmReplayTypeDesc* e = tbl; e += data->u.replay.now.type; ret = e->update(data, &a); }
    }
    if (data->u.replay.next.type != -1) {
        { CmReplayTypeDesc* e = tbl; e += data->u.replay.next.type; e->update(data, &b); }
        ret = 0;
        if (camReplayBlend(data, &a, &b, &data->goal_param)) {
            data->u.replay.prev2 = data->u.replay.prev1;
            data->u.replay.prev1 = data->u.replay.now;
            data->u.replay.now = data->u.replay.next;
            data->u.replay.next.type = -1;
            data->u.replay.next.a = -1;
            data->u.replay.next.b = -1;
            data->u.replay.frame = 0;
            data->u.replay.var_cut_request = 0;
        }
    } else {
        data->goal_param = a;
    }
    d.x = data->goal_param.interest.x - data->goal_param.eye.x;
    d.y = data->goal_param.interest.y - data->goal_param.eye.y;
    d.z = data->goal_param.interest.z - data->goal_param.eye.z;
    cmVec_Normalize(&d, &d);
    data->goal_param.interest.x = data->goal_param.eye.x + d.x;
    data->goal_param.interest.y = data->goal_param.eye.y + d.y;
    data->goal_param.interest.z = data->goal_param.eye.z + d.z;
    return ret;
}

static inline s32 isShotTaken(CmReplaySel t, s32 grpchk, s32 exact) {
    s32 j;
    s32 grp = var_cmReplayTypeDescs[t.type].group;
    for (j = 0; j < 32; j++) {
        CmCamera* ud = cmGetCamera(j);
        if (ud != NULL && ud->maindata != NULL && ud->maindata->kind == 3) {
            CmMainData* d = ud->maindata;
            if (grpchk) {
                if (grp == var_cmReplayTypeDescs[d->u.replay.now.type].group ||
                    grp == var_cmReplayTypeDescs[d->u.replay.next.type].group) {
                    return 1;
                }
            }
            if ((d->u.replay.now.type == t.type && (!exact || (d->u.replay.now.a == t.a && d->u.replay.now.b == t.b))) ||
                (d->u.replay.next.type == t.type && (!exact || (d->u.replay.next.a == t.a && d->u.replay.next.b == t.b)))) {
                return 1;
            }
        }
    }
    return 0;
}

CmReplaySel camReplayPickShot(CmMainData* p, CmReplaySel cur) {
    s32 weight[17];
    CmReplaySel cand[17];
    CmReplaySel res;
    s32 total;
    s32 count;
    s32 cnt;
    CmRegion* it;
    s32 i;
    s32 c;

    total = 0;
    count = 0;
    cnt = grGetCamRegionNum();
    it = grGetCamRegions();
    c = camReplayGetPlayer(p);
    if (c != -1) {
        for (i = 0; i < cnt; i++, it++) {
            if (!inList(p, i) && camReplayCheckRegion(c, it, 1)) {
                res.type = 6;
                res.a = c;
                res.region = it;
                cand[count] = res;
                weight[count] = it->weight;
                total += it->weight;
                count++;
                if (count >= 17) {
                    break;
                }
            }
        }
    }
    if (count == 0) {
        CmReplayTypeDesc* e = var_cmReplayTypeDescs;
        s32 grp = var_cmReplayTypeDescs[cur.type].group;
        s32 g;
        for (i = 0; i < 7; i++, e++) {
            if (i == cur.type && !e->var_can_repeat) {
                continue;
            }
            g = e->group;
            if (grp != 0 && g != 0 && grp == g) {
                continue;
            }
            res = e->pick(p);
            if (res.type == -1) {
                continue;
            }
            if (!isShotTaken(res, !e->var_can_repeat, e->var_can_repeat)) {
                cand[count] = res;
                total += e->weight;
                weight[count] = e->weight;
                count++;
                if (count >= 17) {
                    break;
                }
            }
        }
    }
    if (count != 0) {
        u32* save = HSD_RandSeedPtr;
        s32 v;
        HSD_RandSeedPtr = (u32*)&var_camReplayCourseAndSeed[1];
        v = HSD_Rand();
        HSD_RandSeedPtr = save;
        v = (total * v) / 65536;
        for (i = 0; i < count; i++) {
            if (v < weight[i]) {
                break;
            }
            v -= weight[i];
        }
        if (i >= count) {
            __assert("cmreplay.c", 0x97D, "i<count");
        }
        res = cand[i];
    } else {
        res.type = -1;
        res.a = 0;
        res.b = 0;
    }
    return res;
}

#pragma push
#define OBJS cmGlobal
#pragma inline_max_size(2000)
static inline s32 nextPlayer(s32 cur) {
    s32 i;
    for (i = cur + 1; i < 5; i++) {
        if (isOk(i)) {
            return i;
        }
    }
    for (i = 0; i < 5; i++) {
        if (isOk(i)) {
            return i;
        }
    }
    for (i = 0; i < 5; i++) {
        if ((u32)plGetRiderGObj(i)) {
            return i;
        }
    }
    OSReport("not found player...\n");
    __assert("cmreplay.c", 0x9C2, "0");
    return 0;
}
static inline CmMainData* getCursorMainData(CmGlobal* ob, s32 i) {
    HSD_GObj* o;
    CmCamera* ud;
    if (i < 0 || i >= 32) {
        o = NULL;
    } else {
        o = ob->gobj[0];
    }
    if (o != NULL) {
        ud = o->user_data;
    } else {
        ud = NULL;
    }
    if (ud != NULL) {
        return ud->maindata;
    }
    return NULL;
}
static inline CmCamera* getCursorCamera(CmGlobal* ob, s32 i) {
    HSD_GObj* o;
    if (i < 0 || i >= 32) {
        o = NULL;
    } else {
        o = ob->gobj[0];
    }
    if (o != NULL) {
        return o->user_data;
    }
    return NULL;
}
static inline s32 findPlayerCamera(CmMainData* p, s32 k) {
    HSD_RectF32 b;
    HSD_RectF32 a;
    s32 i;
    CmMainData* d;
    CmCamera* ud;

    camGetViewport(p, &a);
    for (i = 0; i < 32; i++) {
        d = cmGetMainData(i);
        if (d != NULL && d != p) {
            camGetViewport(d, &b);
            if (isNearZero(b.xmin - a.xmin) && isNearZero(b.ymin - a.ymin) && isNearZero(b.xmax - a.xmax) && isNearZero(b.ymax - a.ymax)) {
                ud = cmGetCamera(i);
                if (ud != NULL && ud->has_render_camera && d->node != NULL && d->node->player == k) {
                    return i;
                }
            }
        }
    }
    return -1;
}
static inline s32 fn_isPlayerInSituation(CmMainData* p, s32 k) {
    s32 i = findPlayerCamera(p, k);
    CmMainData* d = cmGetMainData(i);
    if (d != NULL && d != p) {
        if (d->kind == 0xB) {
            d = cmGetMainData(d->u.replay.now.type);
        }
        if (d->kind == 4 || d->kind == 6 || d->kind == 7 || d->kind == 8 || d->kind == 10) {
            return 1;
        }
    }
    return 0;
}
static inline void switchToCamera(CmGlobal** pob, CmMainData* p, s32 idx) {
    HSD_RectF32 b;
    HSD_RectF32 a;
    s32 i;
    s32 n = 0;
    camGetViewport(p, &a);
    for (i = 0; i < 32; i++, *pob = (CmGlobal*)((HSD_GObj**)*pob + 1)) {
        CmMainData* o = getCursorMainData(*pob, i);
        if (o != NULL && o != p) {
            camGetViewport(o, &b);
            if (isNearZero(b.xmin - a.xmin) && isNearZero(b.ymin - a.ymin) && isNearZero(b.xmax - a.xmax) && isNearZero(b.ymax - a.ymax)) {
                CmCamera* ud = getCursorCamera(*pob, i);
                if (ud != NULL) {
                    if (ud->has_render_camera && i == idx) {
                        camSetDisabled(i, 0);
                        camSetInactiveCObj(p->cp->number, camGetCObj(i));
                        n++;
                    } else {
                        camSetDisabled(i, 1);
                    }
                }
            }
        }
    }
    if (n) {
        camSetDisabled(p->cp->number, 1);
    }
}
static inline void disableOtherCameras(CmMainData* p) {
    HSD_RectF32 b;
    HSD_RectF32 a;
    s32 i;
    camGetViewport(p, &a);
    for (i = 0; i < 32; i++) {
        CmMainData* o = cmGetMainData(i);
        if (o != NULL && o != p) {
            camGetViewport(o, &b);
            if (isNearZero(b.xmin - a.xmin) && isNearZero(b.ymin - a.ymin) && isNearZero(b.xmax - a.xmax) && isNearZero(b.ymax - a.ymax)) {
                camSetDisabled(i, 1);
            }
        }
    }
}
static inline void searchPlayerCamera(CmMainData* p, s32 k, HSD_RectF32* a, HSD_RectF32* b, CmGlobal* ob, s32* pi, s32* pidx) {
    CmMainData* d;
    CmCamera* ud;
    for (*pi = 0; *pi < 32; (*pi)++) {
        d = cmGetMainData(*pi);
        if (d != NULL && d != p) {
            camGetViewport(d, b);
            if (isNearZero(b->xmin - a->xmin) && isNearZero(b->ymin - a->ymin) && isNearZero(b->xmax - a->xmax) && isNearZero(b->ymax - a->ymax)) {
                ud = cmGetCamera(*pi);
                if (ud != NULL && ud->has_render_camera && d->node != NULL && d->node->player == k) {
                    *pidx = *pi;
                    return;
                }
            }
        }
    }
    *pidx = -1;
}
static inline void switchToPlayerCamera(CmMainData* p) {
    HSD_RectF32 b;
    HSD_RectF32 a;
    CmGlobal* ob;
    s32 k;
    s32 i;
    s32 idx;
    k = p->u.replay.player;
    camGetViewport(p, &a);
    ob = &OBJS;
    searchPlayerCamera(p, k, &a, &b, ob, &i, &idx);
    if (idx != -1) {
        switchToCamera(&ob, p, idx);
    }
}
static inline void addPlayerTriggers(u32* b) {
    s32 i;
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0) {
            *b |= HSD_PadCopyStatus[plGetControllerIndex(i)].trigger;
        }
    }
}
static inline void applyReplayType(CmReplayTypeDesc* tbl, CmMainData* p, CmReplaySel* pk) { tbl[pk->type].apply(p, *pk); }
static inline void startShot(CmMainData* p, CmReplaySel pk, s32* pi) {
    s32 c;
    s32 cnt;
    CmRegion* it;
    s32 n;
    s32 i;
    CmRegion* q;
    CmReplayTypeDesc* tbl;
    p->u.replay.next = pk;
    tbl = var_cmReplayTypeDescs;
    applyReplayType(tbl, p, &pk);
    c = p->u.replay.player;
    p->u.replay.list[0] = -1;
    p->u.replay.list[1] = -1;
    p->u.replay.list[2] = -1;
    p->u.replay.list[3] = -1;
    p->u.replay.list[4] = -1;
    p->u.replay.list[5] = -1;
    p->u.replay.list[6] = -1;
    p->u.replay.list[7] = -1;
    p->u.replay.list[8] = -1;
    p->u.replay.list[9] = -1;
    cnt = grGetCamRegionNum();
    it = grGetCamRegions();
    if (c != -1) {
        q = it;
        n = 0;
        for (*pi = 0; *pi < cnt; (*pi)++, q++) {
            if (camReplayCheckRegion(c, q, 1)) {
                p->u.replay.list[n] = *pi;
                n++;
            }
        }
    }
    if (tbl[pk.type].var_long_blend) {
        p->u.replay.blend = 0;
        p->u.replay.blend_len = 0x78;
    } else {
        p->u.replay.blend = 0;
        p->u.replay.blend_len = 0;
    }
}
static inline s32 fn_checkPlayerSituation(CmMainData* p, s32 k) { return fn_isPlayerInSituation(p, k); }
static inline void disableOthers(CmMainData* p) { disableOtherCameras(p); }

s32 camReplayThink(CmMainData* p, u8 pad) {
    CmReplaySel sel;
    
    s32 force;
    s32 changed;
    s32 sw;
    u32 btn;
    s32 flag;
    u32 v;
    u32 d;
    
    CmCamera* me;
    CmReplayTypeDesc* tbl;
    s32 tg;
    s32 port;
    u32 mode;
    u8* basea;
    HSD_PadStatus* ea;
    u8* baseb;
    HSD_PadStatus* eb;
    CmCamera* ud;
    u8 k;
    s32 i;
    s32 j;
    s32 idx;
    s16 lim;
    s32 si;
    CmGlobal* ob;

    force = 0;
    changed = 0;
    sw = 0;
    tg = 0;
    { btn = 0; if (lbNetIsLinked()) {
        port = lbNetGetGcIndex();
        mode = p->u.replay.mode;
        if (mode == 1) {
            basea = (u8*)HSD_PadCopyStatusRows[port];
            for (i = 0; i < 4; i++) {
                ea = (HSD_PadStatus*)(basea + (u8)i * 0x44);
                if (ea[4].assigned_port != -1) {
                    btn |= ea[4].trigger;
                }
            }
        } else if (mode == 0) {
            baseb = (u8*)HSD_PadCopyStatusRows[port];
            for (i = 0; i < 4; i++) {
                eb = (HSD_PadStatus*)(baseb + (u8)i * 0x44);
                if (eb[4].assigned_port == -1) {
                    btn |= eb[4].trigger;
                }
            }
        }
    } else if (p->u.replay.mode != 2) {
        addPlayerTriggers(&btn);
    }
    v = camReplayGetZoomStick(p);
    if (btn & 0x160) {
        sw = 1;
    }
    if ((btn & 0x200) && !gmIsInStadium() && !gmIsInCity()) {
        tg = 1;
    } }
    if (v != 0) {
        if ((f32)v > 0.5f) {
            d = -0.05f * ((f32)v - 0.5f);
        } else if ((f32)v < -0.5f) {
            d = -0.05f * (0.5f + (f32)v);
        } else {
            d = 0;
        }
        if (!isNearZero((f32)d)) {
            p->u.replay.zoom += (f32)d;
            if (p->u.replay.zoom < 0.5f) {
                p->u.replay.zoom = 0.5f;
            } else if (p->u.replay.zoom > 1.5f) {
                p->u.replay.zoom = 1.5f;
            }
            me = p->cp;
            for (j = 0; j < 32; j++) {
                ud = cmGetCamera(j);
                if (ud != NULL && ud->viewport_kind == me->viewport_kind && ud->viewport_index == me->viewport_index) {
                    ud->fov_scale = p->u.replay.zoom;
                }
            }
        }
    }
    if (sw) {
        i = nextPlayer(p->u.replay.player);
        if (p->u.replay.player != i) {
            p->u.replay.next_player = i;
            changed = 1;
            p->u.replay.auto_player = 0;
        } else {
            sw = 0;
        }
    }
    if (tg) {
        changed = 1;
        p->u.replay.next_player = p->u.replay.player;
        p->u.replay.auto_player = 0;
        p->u.replay.var_show_player_cam = 1 - p->u.replay.var_show_player_cam;
        p->u.replay.var_auto_return = 0;
    }
    if ((gmIsInStadium() || gmIsInCity()) && p->u.replay.total_frame % 600 == 0) {
        changed = 1;
        force = 1;
    }
    if (p->u.replay.auto_player) {
        if (!isOk(p->u.replay.player)) {
            p->u.replay.lost_timer++;
            if (p->u.replay.lost_timer > 300) {
                sw = 1;
                p->u.replay.lost_timer = 0;
            }
        }
    }
    {
        if (sw && (k = p->u.replay.next_player) != 5 && p->u.replay.player != k) {
            flag = fn_checkPlayerSituation(p, k);
        } else {
            flag = fn_checkPlayerSituation(p, p->u.replay.player);
        }
    }
    if (flag) {
        if (!p->u.replay.var_show_player_cam) {
            changed = 1;
            p->u.replay.var_show_player_cam = 1;
        }
    } else if (p->u.replay.var_auto_return && p->u.replay.var_show_player_cam) {
        changed = 1;
        p->u.replay.var_show_player_cam = 0;
    }
    if (changed) {
        if (force || p->u.replay.var_show_player_cam) {
            if (p->u.replay.next_player != 5) {
                p->u.replay.player = p->u.replay.next_player;
            }
            switchToPlayerCamera(p);
        } else {
            disableOthers(p);
            camSetDisabled(p->cp->number, 0);
            camSetInactiveCObj(p->cp->number, 0);
        }
    }
    if (p->u.replay.blend == 0 || sw) {
        tbl = var_cmReplayTypeDescs;
        lim = tbl[p->u.replay.now.type].limit;
        if (p->u.replay.var_shot_done || (lim != -1 && p->u.replay.frame > lim) || sw || p->u.replay.var_cut_request) {
            sel = camReplayPickShot(p, p->u.replay.now);
            if (sel.type != -1) {
                startShot(p, sel, &si);
            }
        }
    }
    return 0;
}

void camReplayUpdateGoal(CmMainData* c, s32 reset) {
    c->u.replay.var_shot_done = camReplayUpdateShot(c);
    c->u.replay.frame++;
    c->u.replay.total_frame++;
}

void camReplayUpdateView(CmMainData* c) {
    c->kind_param = c->goal_param;
    camSetListenerPos(c, &c->kind_param.eye);
}

#define near4(b, a) (isNearZero((b)->xmin - (a)->xmin) && isNearZero((b)->ymin - (a)->ymin) && isNearZero((b)->xmax - (a)->xmax) && isNearZero((b)->ymax - (a)->ymax))
static inline s32 enableOnlyCamera(CmMainData* p, s32 found) {
    HSD_RectF32 b;
    HSD_RectF32 a;
    s32 j;
    s32 n = 0;
        camGetViewport(p, &a);
        for (j = 0; j < 32; j++) {
            CmMainData* o = cmGetMainData(j);
            if (o != NULL && o != p) {
                camGetViewport(o, &b);
                if (near4(&b, &a)) {
                    CmCamera* ud = cmGetCamera(j);
                    if (ud != NULL) {
                        if (ud->has_render_camera && j == found) {
                            camSetDisabled(j, 0);
                            camSetInactiveCObj(p->cp->number, camGetCObj(j));
                            n++;
                        } else {
                            camSetDisabled(j, 1);
                        }
                    }
                }
            }
        }
    return n;
}

void camReplayInit(CmMainData* p, CmReplayArg* arg) {
    CmReplayTypeDesc* tbl;
    CmReplaySel pick;
    CmReplaySel def = { -1, -1, -1 };
    s32 r;
    s32 i;

    r = grGetCurrentCourseKind();
    if (var_camReplayCourseAndSeed[0] != r) {
        var_camReplayCourseAndSeed[0] = r;
    }
    p->u.replay.fixed_player = arg->fixed_player;
    p->u.replay.shot_mask = arg->shot_mask;
    if (arg->region != NULL) {
        pick.type = 6;
        pick.a = arg->fixed_player;
        pick.region = arg->region;
    } else {
        CmReplaySel cur = def;
        pick = camReplayPickShot(p, cur);
    }
    if (pick.type == -1) {
        pick.type = 0;
        pick.a = 0;
        pick.b = 0;
    }
    p->u.replay.now = def;
    p->u.replay.next = def;
    p->u.replay.prev1 = def;
    p->u.replay.prev2 = def;
    p->u.replay.var_shot_done = 0;
    p->u.replay.var_cut_request = 0;
    p->u.replay.frame = 0;
    p->u.replay.total_frame = 0;
    p->u.replay.blend = 0;
    p->u.replay.blend_len = 0;
    p->u.replay.lost_timer = 0;
    p->u.replay.player = (arg->player == -1) ? 5 : arg->player;
    p->u.replay.next_player = 5;
    p->u.replay.zoom = 0.0f;
    p->u.replay.auto_player = 1;
    p->u.replay.mode = arg->mode;
    if (gmIsInStadium() || gmIsInCity()) {
        s32 cnum = findPlayerCamera(p, p->u.replay.player);
        if (cnum == CmNumber_None) {
            __assert("cmreplay.c", 0xADD, "cnum!=CmNumber_None");
        }
        p->u.replay.var_show_player_cam = 1;
        if (enableOnlyCamera(p, cnum) != 0) {
            camSetDisabled(p->cp->number, 1);
        }
        p->u.replay.var_auto_return = 0;
    } else {
        p->u.replay.var_show_player_cam = 0;
        disableOtherCameras(p);
        camSetDisabled(p->cp->number, 0);
        camSetInactiveCObj(p->cp->number, 0);
        p->u.replay.var_auto_return = 1;
    }
    startShot(p, pick, &i);
    if (p->cp->quake_listener != NULL) {
        p->cp->quake_listener->enabled = 0;
    }
    camSetEyeHitsEnabled(&p->cp->eye_hits, 1);
}

void camReplayDestroy(CmMainData* cam) {
}
