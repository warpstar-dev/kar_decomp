#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/rdwork.h"
#include "game/wnwork.h"
#include "game/rider.h"
#include "game/hitcoll.h"

void Rider_LoadWeapons(RdWork* p) {
    T_802201E0* q = p->data->weapons;
    if (q != NULL) {
        wnRegisterKindData(q);
    }
}

s32 Rider_CheckWeaponOverlap(RdWork* p, HitCapsule* pos, void (*cb)(RdWork*)) {
    HSD_GObj* gobj;
    for (gobj = HSD_GObjPLinkHead[14]; gobj != NULL; gobj = gobj->next) {
        if (clobject_SlotOverlapsObject(pos, ((WnWork*)gobj->user_data)->coll)) {
            cb(p);
            return 1;
        }
    }
    return 0;
}

void Rider_RemoveSecondModel(RdWork* p) {
    if (p->model2_root != NULL) {
        JObj_SetupMatrixAll(p->model2_root);
        HSD_JObjRemoveAll(p->model2_root);
        p->model2_root = NULL;
        HSD_ObjFree(&rdDObjListPool, p->model2_dobjs.list);
        p->model2_dobjs.list = NULL;
    }
}

/* HSD_JObjSetupMatrix and HSD_JObjMtxIsDirty are jobj.h's inline functions, left out of line here because the recursion of
 * JObj_SetupMatrixAll calls them where it is too deep to expand them. */

void JObj_SetupMatrixAll(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        HSD_JObjSetupMatrix(jobj);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            for (jobj = jobj->child; jobj != NULL; jobj = jobj->next) {
                JObj_SetupMatrixAll(jobj);
            }
        }
    }
}
