#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/emwork.h"
#include "game/lbairride.h"
#include "game/hitcoll.h"

void Rider_TryStartInhale(RdWork* r) {
    HSD_GObj* gobj;
    EmWork* ud;
    if (Rider_CanStartInhale(r)) {
        for (gobj = HSD_GObjPLinkHead[12]; gobj != NULL; gobj = gobj->next) {
            if (EventActor_IsInhalable(gobj)) {
                ud = gobj->user_data;
                if (collision_ResolveTwoObjectSegments(&ud->trigger, &r->motion_capsule, ud->coll_scale, r->base_scale)) {
                    rdKirbyDrawStart_Enter(r);
                    return;
                }
            }
        }
    }
}

/* base = list through a two-level identity inline */

static inline HSD_GObj** getHeadPtr(HSD_GObj** v) { return v; }
static inline HSD_GObj** getHead(HSD_GObj** v) { return getHeadPtr(v); }
void Rider_InhaleCaptureScan(RdWork* p) {
    HSD_GObj* list[10];
    HSD_GObj** pp;
    f32 dist;
    HSD_GObj** base;
    Vec3 b;
    HSD_GObj* got;
    Vec3 a;
    HSD_GObj* it;
    f32 bestD;
    s32 k;
    s32 i;
    s32 best;
    s32 n;
    Vec3 d;

    it = HSD_GObjPLinkHead[12];
    list[0] = NULL;
    list[1] = NULL;
    list[2] = NULL;
    list[3] = NULL;
    list[4] = NULL;
    list[5] = NULL;
    list[6] = NULL;
    list[7] = NULL;
    list[8] = NULL;
    list[9] = NULL;
    base = getHead(list);
    n = 0;
    while (it != NULL) {
        if (EventActor_IsInhalable(it) != 0) {
            EmWork* q = it->user_data;
            if (collision_ResolveTwoObjectSegments(&q->trigger, &p->motion_capsule, q->coll_scale, p->base_scale) != 0 && n < 10) {
                list[n] = it;
                n++;
            }
        }
        it = it->next;
    }
    if (n != 0) {
        for (k = 0; k < 3; k++) {
            bestD = 3.4028235e38f;
            best = -1;
            for (i = 0; i < 10; i++) {
                if (base[i] != NULL) {
                    Enemy_GetCenter(base[i], &a);
                    JObj_GetWorldPosition(p->parts[18].jobj, 0, &b);
                    d.x = a.x - b.x;
                    d.y = a.y - b.y;
                    d.z = a.z - b.z;
                    dist = PSVECMag(&d);
                    if (dist < bestD) {
                        bestD = dist;
                        best = i;
                    }
                }
            }
            if (best != -1) {
                got = Enemy_OnInhale(p->gobj, list[best]);
                if (got != NULL) {
                    s32 v = rdKirbyDraw_AddInhaled(p, got);
                    EventActor_OnCapture(got->user_data, p->gobj, v);
                }
                list[best] = NULL;
            }
        }
    }
}

s32 Rider_CheckEnemyOverlap(RdWork* p, HitCapsule* pos, void (*cb)(RdWork*)) {
    HSD_GObj* gobj;
    for (gobj = HSD_GObjPLinkHead[12]; gobj != NULL; gobj = gobj->next) {
        if (clobject_SlotOverlapsObject(pos, ((EmWork*)gobj->user_data)->coll)) {
            cb(p);
            return 1;
        }
    }
    return 0;
}
