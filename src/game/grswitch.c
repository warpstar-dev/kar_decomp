#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grswitch.h"
#include "sysdolphin/baselib/gobjtypes.h"

static inline GrSwitchAll* getSw(GrGlobal* g) { return &g->switchAll; }
void grInitSwitchZone(GrGlobal* gp)
{
    s32 i;
    GrSwitchZone* e = gp->switchAll.zone;

    for (i = 0; i < GrSwitchZone_Num; i++, e++) {
        e->cb = NULL;
        e->idx = -1;
        e->gobj = NULL;
        e->active = 0;
        e->head = 0;
        e->tail = 0;
        e->q[0].gobj = NULL;
        e->q[0].val = 0;
        e->q[1].gobj = NULL;
        e->q[1].val = 0;
        e->q[2].gobj = NULL;
        e->q[2].val = 0;
        e->q[3].gobj = NULL;
        e->q[3].val = 0;
        e->q[4].gobj = NULL;
        e->q[4].val = 0;
        e->q[5].gobj = NULL;
        e->q[5].val = 0;
    }
    gp->switchAll.zoneNum = 0;
}

static inline BOOL inRangeN(s32 x, s32 n)
{
    BOOL ok = FALSE;
    if (x >= 0 && x < n) {
        ok = TRUE;
    }
    return ok;
}

void grSetSwitchZoneFuncs(GrGlobal* gp, GrSwitchFunc* funcs, s32 funcNum)
{
    GrColl* list = &grGlobalP->coll;
    GrSwitchAll* s = getSw(gp);
    s32 i;
    GrCollZone* o;
    GrSwitchParam* param;
    s32 t;

    for (i = 0; i < list->zone_num; i++) {
        o = &list->zone[i];
        t = grGetKindCZK(o->face[0].kind);
        if (t == 0xC || t == 0xD) {
            param = o->switchParam;
            if (!inRangeN(param->refId, GrSwitchZone_Num)) {
                __assert("grswitch.c", 0x41, "0 <= param->refId && param->refId < GrSwitchZone_Num");
            }
            if (!inRangeN(param->funcId, funcNum)) {
                __assert("grswitch.c", 0x42, "0 <= param->funcId && param->funcId < funcNum");
            }
            s->zone[param->refId].cb = funcs[param->funcId];
            s->zone[param->refId].idx = i;
            s->zoneNum++;
        }
    }
}

void grSetSwitchZoneGObj(GrGlobal* gp, HSD_GObj* gobj, s32 refId)
{
    gp->switchAll.zone[refId].gobj = gobj;
}

static inline BOOL inRange(s32 x, GrSwitchAll* sw)
{
    BOOL ok = FALSE;
    if (x >= 0 && x < sw->zoneNum) {
        ok = TRUE;
    }
    return ok;
}

void grSwitchTrigger(HSD_GObj* gobj, s32 idx)
{
    GrSwitchZone* e;
    GrGlobal* g = grGetGlobalP();
    GrColl* list = &g->coll;
    GrSwitchAll* switchAll = getSw(g);
    GrSwitchParam* param = list->zone[idx].switchParam;
    s32 tail;
    s32 head;
    s32 j;

    if (!inRange(param->refId, switchAll)) {
        __assert("grswitch.c", 0x6F, "0 <= param->refId && param->refId < switchAll->zoneNum");
    }
    e = &switchAll->zone[param->refId];
    head = e->head;
    tail = e->tail;
    for (j = head; j != tail; j = (j + 1) % 6) {
        if (e->q[j].gobj == gobj) {
            break;
        }
    }
    if (j == tail) {
        if ((tail + 1) % 6 != head) {
            e->q[tail].gobj = gobj;
            e->q[e->tail].val = param->val;
            e->tail++;
            e->tail %= 6;
        }
        if (e->active == 0) {
            e->cb(gobj, param->refId);
            if (param != NULL && param->anim >= 0) {
                graudio_PlayZoneFgm(g, idx, param->anim, 0, 0);
            }
            e->active = 1;
        }
    }
}

void grUpdateSwitchZones(GrGlobal* gp)
{
    GrSwitchAll* sw = &gp->switchAll;
    GrSwitchZone* e = sw->zone;
    s32 i;
    s32 j;

    for (i = 0; i < sw->zoneNum; i++, e++) {
        for (j = e->head; j != e->tail; j = (j + 1) % 6) {
            if (e->q[j].gobj != NULL) {
                if (e->q[j].val > 0) {
                    e->q[j].val--;
                }
                if (e->q[j].val <= 0) {
                    e->q[j].gobj = NULL;
                    e->q[j].val = 0;
                    e->head++;
                    e->head %= 6;
                }
            }
        }
        e->active = 0;
    }
}
