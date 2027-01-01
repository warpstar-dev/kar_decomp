/* HSD sprite object library (sysdolphin baselib sobjlib.c), ported from the
   Melee decomp. KAR keeps only the init and list-free functions. */
#include <sysdolphin/baselib/gobj.h>
#include <sysdolphin/baselib/objalloc.h>
#include "sysdolphin/baselib/gobj.h"

#include "sysdolphin/baselib/sobjlib.h"


GObjFunc var_sobjGObjFuncList[2] = { (GObjFunc) HSD_SObjLib_FreeAll, NULL };

GObjFuncs var_sobjGObjFuncs = {
    NULL,
    1,
    var_sobjGObjFuncList,
};

/* .bss/.sbss are emitted in reverse declaration order. */
u8 var_sobjGObjKind;

static HSD_ObjAllocData sobj_alloc_data;

void HSD_SObjLib_Init(void)
{
    HSD_ObjAllocInit(&sobj_alloc_data, sizeof(HSD_SObj), 4);
}

static inline void freeSObj(HSD_SObj* sobj)
{
    if (sobj == NULL) {
        return;
    }

    if (sobj->prev != NULL || sobj->next != NULL) {
        if (sobj->prev != NULL) {
            sobj->prev->next = sobj->next;
        } else {
            HSD_GObjObjectUnlink(sobj->gobj);
            GObj_AddObject(sobj->gobj, var_sobjGObjKind, sobj->next);
            sobj->next->prev = NULL;
        }

        if (sobj->next != NULL) {
            sobj->next->prev = sobj->prev;
        } else {
            sobj->prev->next = NULL;
        }

        sobj->next = NULL;
        sobj->prev = NULL;
    } else {
        if (sobj->gobj->hsd_obj == sobj) {
            HSD_GObjObjectUnlink(sobj->gobj);
        }
    }

    HSD_ObjFree(&sobj_alloc_data, sobj);
}

void HSD_SObjLib_FreeAll(HSD_SObj* sobj)
{
    HSD_SObj* next;

    while (sobj != NULL) {
        next = sobj->next;
        freeSObj(sobj);
        sobj = next;
    }
}
