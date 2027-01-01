#include "game/emwork.h"
#include "types.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/plwork.h"
#include "game/gmglobal.h"
#include "game/grcoll.h"
#include "game/grlib.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grrangespline.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/os/OSError.h"
#include "game/rider.h"
#include "game/wnwork.h"
#include "game/wnlib.h"
#include "sysdolphin/baselib/objalloc.h"

static s32 inSightDist(WnGuided* p, Vec3* pos, f32* out) {
    Vec3 v;
    Vec3 dir;
    Vec3 c;
    f32 len;
    f32 dot;
    v.x = pos->x - p->pos.x;
    v.y = pos->y - p->pos.y;
    v.z = pos->z - p->pos.z;
    len = PSVECMag(&v);
    if (len < p->desc.range) {
        grGetGravity(&p->pos, &dir);
        dir.x = -dir.x;
        dir.y = -dir.y;
        dir.z = -dir.z;
        dot = dir.x * v.x + dir.y * v.y + dir.z * v.z;
        if (dot < 0.0f) {
            dot = -dot;
        }
        if (dot < p->desc.height_range) {
            lbvector_ProjectOntoPlane(&dir, &v, &c);
            if (lbvector_AngleBetween(&p->dir, &c) <= 0.017453292f * p->desc.angle) {
                *out = len;
                return 1;
            }
        }
    }
    return 0;
}

static inline s32 riderInSightDist(WnGuided* p, HSD_GObj* g, f32* out) {
    Vec3 pos;
    if (RiderGObj_IsTargetable(g) != 0) {
        Rider_GetPos(g, &pos);
        return inSightDist(p, &pos, out);
    }
    return 0;
}

static inline s32 enemyInSightDist(WnGuided* p, HSD_GObj* g, f32* out) {
    Vec3 pos;
    if (Enemy_CanBeLockedOn(g) != 0) {
        Enemy_GetCenter(g, &pos);
        return inSightDist(p, &pos, out);
    }
    return 0;
}

static HSD_GObj* wnGuidedFindTarget(WnGuided* p) {
    HSD_GObj* g;
    HSD_GObj* best = NULL;
    f32 bestd = 3.4028235e+38f;
    f32 d;
    for (g = HSD_GObjPLinkHead[10]; g != NULL; g = g->next) {
        if (g == p->owner) {
            continue;
        }
        if (riderInSightDist(p, g, &d) && d < bestd) {
            best = g;
            bestd = d;
        }
    }
    for (g = HSD_GObjPLinkHead[12]; g != NULL; g = g->next) {
        if (enemyInSightDist(p, g, &d) && d < bestd) {
            best = g;
            bestd = d;
        }
    }
    return best;
}

/* release callbacks (game/lbcblist.h cb(key), the key is the WnGuided): the target GObj is gone */
void wnGuidedOnTargetRemoved(void* key) {
    WnGuided* p = key;
    p->target_gobj = NULL;
}

void wnGuidedOnRankTargetRemoved(void* key) {
    WnGuided* p = key;
    p->rank_rider = NULL;
}

static inline s32 inSight(WnGuided* p, Vec3* pos) {
    Vec3 v;
    Vec3 dir;
    Vec3 c;
    f32 dot;
    v.x = pos->x - p->pos.x;
    v.y = pos->y - p->pos.y;
    v.z = pos->z - p->pos.z;
    if (PSVECMag(&v) < p->desc.range) {
        grGetGravity(&p->pos, &dir);
        dir.x = -dir.x;
        dir.y = -dir.y;
        dir.z = -dir.z;
        dot = dir.x * v.x + dir.y * v.y + dir.z * v.z;
        if (dot < 0.0f) {
            dot = -dot;
        }
        if (dot < p->desc.height_range) {
            lbvector_ProjectOntoPlane(&dir, &v, &c);
            if (lbvector_AngleBetween(&p->dir, &c) <= 0.017453292f * p->desc.angle) {
                return 1;
            }
        }
    }
    return 0;
}

static inline s32 riderInSight(WnGuided* p, HSD_GObj* g) {
    Vec3 pos;
    if (RiderGObj_IsTargetable(g) != 0) {
        Rider_GetPos(g, &pos);
        return inSight(p, &pos);
    }
    return 0;
}

static inline void setTarget(WnGuided* p, HSD_GObj* g) {
    if (g != NULL) {
        p->target_gobj = g;
        switch (HSD_GObjGetId(g)) {
        case 0x11:
            Rider_AddCallback(g, p, wnGuidedOnTargetRemoved);
            break;
        case 0x15:
            Enemy_AddCallback(g, p, wnGuidedOnTargetRemoved);
            break;
        }
    } else {
        switch (HSD_GObjGetId(p->target_gobj)) {
        case 0x11:
            Rider_RemoveCallback(p->target_gobj, p);
            break;
        case 0x15:
            Enemy_RemoveCallback(p->target_gobj, p);
            break;
        }
        p->target_gobj = NULL;
    }
}

static void wnGuidedUpdateTarget(WnGuided* p) {
    HSD_GObj* g;
    if (p->target_gobj != NULL) {
        return;
    }
    if (!p->flag) {
        if (p->rank_rider == NULL && p->var_rank != 5 && p->var_rank != 0) {
            p->var_rank = p->var_rank - 1;
            g = plGetRiderGObj(gmGetPlayerAtRank(p->var_rank));
            if (g != NULL) {
                p->rank_rider = g;
                Rider_AddCallback(g, p, wnGuidedOnRankTargetRemoved);
            } else {
                Rider_RemoveCallback(p->rank_rider, p);
                p->rank_rider = NULL;
            }
        }
        g = p->rank_rider;
        if (g != NULL && riderInSight(p, g)) {
            setTarget(p, p->rank_rider);
            p->var_rank = gmGetRaceRank(RiderGObj_GetPly(p->target_gobj));
            return;
        }
    } else {
        g = wnGuidedFindTarget(p);
        if (g != NULL) {
            setTarget(p, g);
            return;
        }
    }
    if (grIsFaceIdInvalid(p->id) == 0 && p->rank_rider != NULL && p->id == RiderGObj_GetRangeZoneId(p->rank_rider)) {
        setTarget(p, p->rank_rider);
        Rider_RemoveCallback(p->rank_rider, p);
        p->rank_rider = NULL;
        p->flag = 1;
    }
}

static inline s32 build(s32* path, s32* prev, s32* u) {
    s32 cnt;
    s32 j;
    s32* pp;
    path[0] = *u;
    pp = &path[1];
    cnt = 1;
    while ((j = prev[*u]) != -1) {
        *pp = j;
        cnt++;
        *u = prev[*u];
        pp++;
    }
    return cnt;
}

s32 wnGuidedFindSplinePath(s32 a, s32 b, s32* out, f32 fa, f32 fb) {
    s32 visited[500];
    s32 prev[500];
    s32 path[500];
    f32 dist[500];
    s32* pp;
    s32* o;
    s32 start;
    s32 end;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 u;
    s32 cur;
    s32 cnt;
    f32 min;
    f32 d;

    start = grSplitRangeAt(a, fa);
    end = grSplitRangeAt(b, fb);
    n = grGetRangeCtNum();
    for (i = 0; i < n; i++) {
        dist[i] = 100000000.0f;
        visited[i] = 0;
    }
    prev[start] = -1;
    dist[start] = 0.0f;
    prev[end] = -1;
    for (k = 0; k < n; k++) {
        min = 100000000.0f;
        for (j = 0; j < n; j++) {
            if (visited[j] == 0 && dist[j] < min) {
                u = j;
                min = dist[j];
            }
        }
        visited[u] = 1;
        for (j = 0; j < n; j++) {
            d = grGetRangeCtDistance(u, j);
            d += dist[u];
            if (d < dist[j]) {
                dist[j] = d;
                prev[j] = u;
            }
        }
    }
    u = end;
    cnt = build(path, prev, &u);
    pp = &path[cnt];
    o = out;
    for (i = cnt; i > 0; i--) {
        *o++ = *--pp;
    }
    return cnt;
}

static void wnGuidedUpdateTargetPos(WnGuided* p) {
    s32 path[500];
    s32 buf[10];
    s32 buf2[10];
    Vec3 A;
    Vec3 B;
    Vec3 dir;
    Vec3 pos;
    Vec3 c;
    Vec3 tmp;
    Vec3 o;
    s32 node2;
    f32 t2;
    s32* pp;
    s32 reset;
    s32 n;
    f32 s;
    s32 follow;
    s32 idx;
    s32 cnt;
    s32 ok;
    f32 r;
    f32 len;
    GrRangeSpline* seg;
    f32 t;
    s32 node;

    if (p->target_gobj == NULL) {
        grGetGravity(&p->pos, &dir);
        ok = 0;
        if ((!p->flag || p->rank_rider != NULL) && grFindNearestRangePosition(&p->pos, &p->node, &p->t) != 0) {
            follow = 0;
            reset = 0;
            seg = grGetRangeSpline(p->node);
            t = seg->spline.totalLength * p->t + p->desc.spline_offset;
            if (t >= seg->spline.totalLength) {
                if (p->rank_rider != NULL) {
                    Rider_GetPos(p->rank_rider, &pos);
                    if (grFindNearestRangePosition(&pos, &node2, &t2) != 0 && p->node != node2) {
                        cnt = wnGuidedFindSplinePath(p->node, node2, path, p->t, t2);
                        if (cnt > 1 && grIsCtStepForward(path[0], path[1])) {
                            idx = grFindRangeBetweenCts(path[0], path[1]) == p->node;
                            follow = 1;
                        }
                        reset = 1;
                    }
                }
                pp = &path[idx];
                node = p->node;
                while (t >= seg->spline.totalLength) {
                    t -= seg->spline.totalLength;
                    if (follow && idx + 1 < cnt) {
                        node = grFindRangeBetweenCts(pp[0], pp[1]);
                        pp++;
                        idx++;
                    } else {
                        if ((n = grGetConnectedRanges(node, 1, buf, buf2)) == 0) {
                            break;
                        }
                        node = buf[HSD_Randi(n)];
                    }
                    if (node < 0 || node > 1000) {
                        OSReport("Illegal spline no!");
                        __assert("wnguided.c", 0x1C3, "0");
                    }
                    seg = grGetRangeSpline(node);
                }
                if (reset) {
                    grRemoveAddedRangeCts();
                }
            }
            splArcLengthPoint(&A, &seg->spline, t / seg->spline.totalLength);
            ok = 1;
            B = A;
        }
        if (!ok) {
            lbvector_ProjectOntoPlane(&dir, &p->dir, &c);
            len = PSVECMag(&c);
            r = p->desc.spline_offset;
            if (len > 0.00001f) {
                s = r / len;
                c.x *= s;
                c.y *= s;
                c.z *= s;
            } else {
                lbvector_GetNonParallel(&dir, &c);
                c.x *= r;
                c.y *= r;
                c.z *= r;
            }
            A.x = p->pos.x + c.x;
            A.y = p->pos.y + c.y;
            A.z = p->pos.z + c.z;
            B = p->pos;
        }
        {
            f32 k = 20.0f;
            tmp.x = dir.x * k;
            tmp.y = dir.y * k;
            tmp.z = dir.z * k;
        }
        tmp.x = tmp.x + A.x;
        tmp.y = tmp.y + A.y;
        tmp.z = tmp.z + A.z;
        if (grIsFaceIdInvalid(EnvColl_Raycast(&B, &tmp, &o)) == 0) {
            s = -(p->desc.wall_margin + p->radius);
            p->target.x = dir.x * s;
            p->target.y = dir.y * s;
            p->target.z = dir.z * s;
            p->target.x = p->target.x + o.x;
            p->target.y = p->target.y + o.y;
            p->target.z = p->target.z + o.z;
        } else {
            p->target = A;
        }
    } else {
        switch (HSD_GObjGetId(p->target_gobj)) {
        case 0x11:
            Rider_GetPos(p->target_gobj, &p->target);
            break;
        case 0x15:
            Enemy_GetCenter(p->target_gobj, &p->target);
            break;
        }
    }
}

void wnGuidedUpdate(WnGuided* p, Vec3* pos, Vec3* dir, f32 radius, s32 id) {
    Vec3 t;
    p->pos = *pos;
    p->dir = *dir;
    p->radius = radius;
    p->id = id;
    if (p->target_gobj != NULL) {
        switch (HSD_GObjGetId(p->target_gobj)) {
        case 0x11:
            Rider_GetPos(p->target_gobj, &t);
            break;
        case 0x15:
            Enemy_GetCenter(p->target_gobj, &t);
            break;
        }
        if (p->dir.x * (t.x - p->pos.x) + p->dir.y * (t.y - p->pos.y) + p->dir.z * (t.z - p->pos.z) < 0.0f) {
            switch (HSD_GObjGetId(p->target_gobj)) {
            case 0x11:
                Rider_RemoveCallback(p->target_gobj, p);
                break;
            case 0x15:
                Enemy_RemoveCallback(p->target_gobj, p);
                break;
            }
            p->target_gobj = NULL;
        }
    }
    wnGuidedUpdateTarget(p);
    wnGuidedUpdateTargetPos(p);
}

WnGuided* wnAllocGuided(struct HSD_GObj* owner, WnGuidedDesc* desc) {
    WnGuided* o = HSD_ObjAlloc(&wnGuidedPool);
    o->desc = *desc;
    o->target_gobj = NULL;
    o->rank_rider = NULL;
    o->owner = owner;
    o->var_rank = gmGetRaceRank(RiderGObj_GetPly(o->owner));
    o->flag = 1;
    return o;
}

void wnFreeGuided(WnGuided* p) {
    if (p->target_gobj != NULL) {
        switch (HSD_GObjGetId(p->target_gobj)) {
        case 0x11:
            Rider_RemoveCallback(p->target_gobj, p);
            break;
        case 0x15:
            Enemy_RemoveCallback(p->target_gobj, p);
            break;
        }
    }
    if (p->rank_rider != NULL) {
        Rider_RemoveCallback(p->rank_rider, p);
    }
    HSD_ObjFree(&wnGuidedPool, p);
}
