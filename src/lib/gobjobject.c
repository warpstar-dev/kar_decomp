/* HSD GObj attached objects (sysdolphin baselib gobjobject.c), ported from the Melee decomp. */
#include <sysdolphin/baselib/gobj.h>
#include <sysdolphin/baselib/debug.h>

void GObj_AddObject(HSD_GObj* gobj, u8 kind, void* obj)
{
    HSD_ASSERT(42, gobj->obj_kind == HSD_GOBJ_OBJ_NONE);
    gobj->obj_kind = kind;
    gobj->hsd_obj = obj;
}

void* HSD_GObjObjectUnlink(HSD_GObj* gobj)
{
    void* obj;
    if (gobj->obj_kind != HSD_GOBJ_OBJ_NONE) {
        gobj->obj_kind = HSD_GOBJ_OBJ_NONE;
        obj = gobj->hsd_obj;
        gobj->hsd_obj = NULL;
    } else {
        obj = NULL;
    }
    return obj;
}

void HSD_GObjObjectRemove(HSD_GObj* gobj)
{
    if (gobj->obj_kind != HSD_GOBJ_OBJ_NONE) {
        hsdGObj_obj_funcs[gobj->obj_kind](gobj->hsd_obj);
        gobj->obj_kind = HSD_GOBJ_OBJ_NONE;
        gobj->hsd_obj = NULL;
    }
}
