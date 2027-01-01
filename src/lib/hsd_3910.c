/* HSD GObj standard object callbacks (Melee sysdolphin baselib hsd_3910.c), ported from the Melee decomp. */
#include <sysdolphin/baselib/gobj.h>
#include <sysdolphin/baselib/object.h>
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/gobj.h"


/* .sbss is emitted in reverse declaration order */
u8 HSD_GObj_CameraKind; /* camera kind */
u8 HSD_GObj_LightKind; /* light kind */
u8 HSD_GObj_JObjKind; /* jobj kind */
u8 HSD_GObj_FogKind; /* fog kind */

static GObjFunc var_gobjDefaultObjRemoveFuncs[] = {
    (GObjFunc) HSD_GObjDefaultObjectRemove,
    (GObjFunc) HSD_LObjRemoveAll,
    (GObjFunc) HSD_JObjRemoveAll,
    (GObjFunc) HSD_GObjDefaultObjectRemoveAlt,
};

static GObjFuncs var_gobjDefaultFuncs = {
    0,
    4,
    var_gobjDefaultObjRemoveFuncs,
};

void HSD_GObj_LObjCallback(HSD_GObj* gobj, u32 unused)
{
    HSD_LObjSetCurrentAll(gobj->hsd_obj);
    HSD_LObjSetupInit(HSD_CObjGetCurrent());
}

void HSD_GObj_JObjCallback(HSD_GObj* gobj, u32 pass)
{
    HSD_JObj* jobj = gobj->hsd_obj;
    HSD_JObjDispAll(jobj, NULL, HSD_GObj_GetRenderMask(pass),
                0);
}

void GObj_RenderCamera(HSD_GObj* gobj, u32 renderpass)
{
    if ((int)HSD_CObjSetCurrent(gobj->hsd_obj)) {
        GObj_RenderGXLinks(gobj, 7);
        HSD_CObjEndCurrent();
    }
}

void HSD_GObjDefaultObjectRemove(HSD_Obj* obj)
{
    if (obj != NULL && ref_DEC(obj)) {
        hsdDelete(obj);
    }
}

void HSD_GObjDefaultObjectRemoveAlt(HSD_Obj* obj)
{
    HSD_GObjDefaultObjectRemove(obj);
}

void GObj_RegisterDefaultFuncs(HSD_GObjLibInitDataType* data)
{
    u8 count = GObj_AddFuncTable(data, &var_gobjDefaultFuncs);
    HSD_GObj_CameraKind = count++;
    HSD_GObj_LightKind = count++;
    HSD_GObj_JObjKind = count++;
    HSD_GObj_FogKind = count;
}

u8 GObj_AddFuncTable(HSD_GObjLibInitDataType* data, GObjFuncs* funcs)
{
    GObjFuncs* cur;
    GObjFuncs** pcur = &data->funcs;
    u8 nfuncs = 0;
    while ((cur = *pcur) != NULL) {
        pcur = &cur->next;
        nfuncs += cur->size;
    }
    *pcur = funcs;
    (*pcur)->next = NULL;
    return nfuncs;
}
