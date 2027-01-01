#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grparts.h"
#include "game/grglobal.h"
#include "game/lbairride.h"

static inline HSD_PObj* DObjGetPObj(HSD_DObj* d)
{
    HSD_PObj* r;
    if (d) {
        r = d->pobj;
    } else {
        r = NULL;
    }
    return r;
}

static inline HSD_PObj* PObjGetNext(HSD_PObj* p)
{
    HSD_PObj* r;
    if (p) {
        r = p->next;
    } else {
        r = NULL;
    }
    return r;
}

void grCollectParts(HSD_JObj* jobj, GrPartsWalk* walk)
{
    GrPartsAll* t = walk->partsAll;
    s32* a = walk->parts_n;
    s32* b = walk->dobj_n;
    s32* c = walk->pobj_n;
    HSD_DObj* d;
    HSD_PObj* p;

    if (jobj != NULL) {
        d = HSD_JObjGetDObj(jobj);
        t->parts[*a].jobj = jobj;
        (*a)++;
        while (1) {
            if (d == NULL) {
                break;
            }
            t->dobjs[*b] = d;
            p = DObjGetPObj(d);
            while (1) {
                if (p == NULL) {
                    break;
                }
                t->pobjs[*c] = p;
                p = PObjGetNext(p);
                (*c)++;
            }
            d = HSD_DObjGetNext(d);
            (*b)++;
        }
    }
}

void grCollectPartJoints(GrPartsAll* partsAll, HSD_Joint* joint, s32* n)
{
    HSD_Joint* c;
    if (joint != NULL) {
        partsAll->parts[*n].joint = joint;
        (*n)++;
        for (c = joint->child; c != NULL; c = c->next) {
            grCollectPartJoints(partsAll, c, n);
        }
    }
}

void grClearParts(GrPartsAll* partsAll)
{
    partsAll->parts = NULL;
    partsAll->dobjs = NULL;
    partsAll->pobjs = NULL;
}

void HSD_JObjWalkTree(HSD_JObj* jobj, void (*cb)(HSD_JObj*, GrPartsWalk*), GrPartsWalk* cb_args);

void grAllocParts(GrPartsAll* partsAll, HSD_JObj* jobj, HSD_Joint* joint, s32 parts_num, s32 dobj_num, s32 pobj_num)
{
    GrPartsWalk walk;
    s32 out;
    s32 c;
    s32 b;
    s32 a;

    partsAll->parts = HSD_Alloc(parts_num * sizeof(GrPart));
    partsAll->dobjs = HSD_Alloc(dobj_num * sizeof(HSD_DObj*));
    partsAll->pobjs = HSD_Alloc(pobj_num * sizeof(HSD_PObj*));
    if (partsAll->parts == NULL) {
        __assert((char*)"grparts.c", 0x82, (char*)"partsAll->parts");
    }
    c = 0;
    b = 0;
    a = 0;
    walk.partsAll = partsAll;
    walk.parts_n = &a;
    walk.dobj_n = &b;
    walk.pobj_n = &c;
    HSD_JObjWalkTree(jobj, grCollectParts, &walk);
    out = 0;
    grCollectPartJoints(partsAll, joint, &out);
}

void grFreeParts(GrPartsAll* partsAll)
{
    if (partsAll->parts != NULL) {
        HSD_Free(partsAll->parts);
    }
    if (partsAll->dobjs != NULL) {
        HSD_Free(partsAll->dobjs);
    }
    if (partsAll->pobjs != NULL) {
        HSD_Free(partsAll->pobjs);
    }
}

void grInitGroundParts(GrGlobal* gp)
{
    GrDataC* c = gp->data->root_model;
    if (c != NULL) {
        GrDataCEnt* m = c->disp;
        grAllocParts(&gp->partsAll, gp->main->hsd_obj, m->joint, m->joint_num, m->dobj_num, m->pobj_num);
    } else {
        HSD_GObj* gobj = gp->main;
        HSD_JObj* jobj = gobj->hsd_obj;
        grAllocParts(&gp->partsAll, jobj, lbGetDummyJoint(), 1, 0, 0);
    }
}

void grFreeGroundParts(GrGlobal* gp)
{
    if (gp->partsAll.parts != NULL) {
        HSD_Free(gp->partsAll.parts);
    }
    if (gp->partsAll.dobjs != NULL) {
        HSD_Free(gp->partsAll.dobjs);
    }
    if (gp->partsAll.pobjs != NULL) {
        HSD_Free(gp->partsAll.pobjs);
    }
}
