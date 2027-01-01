#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/cmwork.h"
#include "game/hitcoll.h"
#include "game/rdwork.h"
#include "game/wnwork.h"
#include "game/emwork.h"
#include "game/efdata.h"
#include "game/efrequest.h"
#include "game/plwork.h"

static inline BOOL addHit(CmEyeHits* t, s32 id, void* obj)
{
    s32 n = t->count;
    s32 i;
    if (n >= 4) {
        return FALSE;
    }
    for (i = 0; i < n; i++) {
        if (t->hits[i].kind == id && t->hits[i].obj == obj) {
            return TRUE;
        }
    }
    t->hits[t->count].kind = id;
    t->hits[t->count].obj = obj;
    t->count++;
    if (t->count < 4) {
        return TRUE;
    }
    return FALSE;
}

void camUpdateEyeHits(HSD_GObj* gobj) {
    CmCamera* d;
    CmEyeHits* t;
    HSD_GObj* cur;
    WnWork* dd;
    s32 id;
    Vec3 eye;

    d = gobj->user_data;
    d->eye_hits.count = 0;
    t = &d->eye_hits;
    t->prev = t->state;
    if (t->enabled) {
        HSD_CObjGetEyePosition(d->cobj, &eye);
        for (cur = HSD_GObjPLinkHead[10]; cur != NULL; cur = cur->next) {
            if (clobject_FindCameraHitAtPoint(((RdWork*)cur->user_data)->coll, &eye, &id) && !addHit(t, id, cur)) {
                goto full;
            }
        }
        for (cur = HSD_GObjPLinkHead[14]; cur != NULL; cur = cur->next) {
            dd = cur->user_data;
            if (clobject_FindCameraHitAtPoint(dd->coll, &eye, &id) && !addHit(t, id, dd->owner)) {
                goto full;
            }
        }
        for (cur = HSD_GObjPLinkHead[12]; cur != NULL; cur = cur->next) {
            if (clobject_FindCameraHitAtPoint(((EmWork*)cur->user_data)->coll, &eye, &id) && !addHit(t, id, cur)) {
                goto full;
            }
        }
        if (t->count > 0) {
        full:
            t->state = 2;
            return;
        }
    }
    t->state = 1;
}

void camClearEyeHits(CmEyeHits* p) {
    p->state = 0;
    p->prev = 0;
    p->count = 0;
    p->enabled = 0;
    p->effect1 = 0;
    p->effect7 = 0;
}

void camSetEyeHitsEnabled(CmEyeHits* p, s32 enabled) {
    if (p->enabled != enabled) {
        p->state = 0;
        p->prev = 0;
        p->count = 0;
        p->enabled = enabled;
    }
}

static inline void* findOn(CmEyeHits* st)
{
    s32 i;

    for (i = 0; i < st->count; i++) {
        if (st->hits[i].kind == 1 && st->hits[i].obj != 0) {
            return st->hits[i].obj;
        }
    }
    return 0;
}

static inline void* findOther(CmEyeHits* st, void* id)
{
    s32 i;

    for (i = 0; i < st->count; i++) {
        if (st->hits[i].kind == 7 && st->hits[i].obj != id) {
            return st->hits[i].obj;
        }
    }
    return 0;
}

static inline void upd1(CmMainData* o)
{
    CmCamera* p = o->cp;
    CmEyeHits* st = &p->eye_hits;

    if (st->state == 2 && findOn(st) != 0) {
        if (st->effect1 == 0) {
            st->effect1 = efRequest(0, EfKind_CopybombCam, 3, 0x12C, p->cobj);
            st->effect1_fade = 0.0f;
        }
        if (st->prev == 0) {
            st->effect1_fade = 0.5f;
        } else {
            st->effect1_fade += 0.05f;
            if (st->effect1_fade > 0.5f) {
                st->effect1_fade = 0.5f;
            }

        }
    } else if (st->effect1 != 0) {
        st->effect1_fade -= 0.05f;
        if (st->effect1_fade < 0.0f) {
            efDestroyByKey(st->effect1);
            st->effect1 = 0;
        }
    }
    if (st->effect1 != 0) {
        efSetCopybombCamAlpha(st->effect1, st->effect1_fade);
    }
}

static inline void upd2(CmMainData* o)
{
    CmCam* r = o->node;
    CmCamera* p = o->cp;
    CmEyeHits* st = &p->eye_hits;
    HSD_GObj* id;

    if (r != NULL) {
        id = plGetRiderGObj(r->player);
    } else {
        id = 0;
    }
    if (st->state == 2 && findOther(st, id) != 0) {
        if (st->effect7 == 0) {
            st->effect7 = efRequest(0, EfKind_Onpucam, 3, 0x12C, p->cobj);
            st->effect7_fade = 0.0f;
        }
        if (st->prev == 0) {
            st->effect7_fade = 0.6f;
        } else {
            st->effect7_fade += 0.060000002f;
            if (st->effect7_fade > 0.6f) {
                st->effect7_fade = 0.6f;
            }
        }
    } else if (st->effect7 != 0) {
        st->effect7_fade -= 0.060000002f;
        if (st->effect7_fade < 0.0f) {
            efDestroyByKey(st->effect7);
            st->effect7 = 0;
        }
    }
    if (st->effect7 != 0) {
        efSetOnpucamAlpha(st->effect7, st->effect7_fade);
    }
}

void camUpdateEyeHitEffects(HSD_GObj* g)
{
    CmCamera* ud = g->user_data;
    CmMainData* o = ud->maindata;

    if (ud->eye_hits.enabled) {
        upd1(o);
        upd2(o);
    }
}
