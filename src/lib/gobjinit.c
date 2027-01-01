/* HSD GObj library init (sysdolphin baselib gobjinit.c), ported from the Melee decomp. */
#include <sysdolphin/baselib/gobj.h>
#include "sysdolphin/baselib/memory.h"

HSD_GObjLibInitDataType gobj_default_init_data = {
    63, 63, 2, NULL, NULL,
};

void HSD_GObjSetInitDefaults(HSD_GObjLibInitDataType* data)
{
    *data = gobj_default_init_data;
}

void HSD_GObjInit(HSD_GObjLibInitDataType* data)
{
    GObjFuncs* cur;
    int i;
    int nfuncs;
    struct GObjFuncs* funcs;

    GObj_RegisterDefaultFuncs(data);

    HSD_GObjLibInitData = *data;

    HSD_GObjPLinkHead =
        HSD_Alloc(sizeof(HSD_GObj*) * (data->p_link_max + 1));
    plinklow_gobjs = HSD_Alloc(sizeof(HSD_GObj*) * (data->p_link_max + 1));
    for (i = 0; i < data->p_link_max + 1; i++) {
        HSD_GObjPLinkHead[i] = plinklow_gobjs[i] = NULL;
    }

    HSD_GObjGXLinkHead =
        HSD_Alloc(sizeof(HSD_GObj*) * (data->gx_link_max + 2));
    hsdGObj_gx_link_tails =
        HSD_Alloc(sizeof(HSD_GObj*) * (data->gx_link_max + 2));

    for (i = 0; i < data->gx_link_max + 2; i++) {
        HSD_GObjGXLinkHead[i] = hsdGObj_gx_link_tails[i] = 0;
    }

    HSD_GObj_GObjProcHead =
        HSD_Alloc(sizeof(HSD_GObjProc*) * (data->gproc_pri_max + 1));

    for (i = 0; i < data->gproc_pri_max + 1; i++) {
        HSD_GObj_GObjProcHead[i] = 0;
    }

    HSD_GObj_ProcList =
        HSD_Alloc(sizeof(HSD_GObjProc*) * (data->gproc_pri_max + 1) *
                     (data->p_link_max + 1));

    for (i = 0; i < (data->gproc_pri_max + 1) * (data->p_link_max + 1); i++) {
        HSD_GObj_ProcList[i] = 0;
    }

    HSD_ObjAllocInit(&gobj_alloc_data, sizeof(HSD_GObj), 4);
    HSD_ObjAllocInit(&gobjproc_alloc_data, sizeof(HSD_GObjProc), 4);

    funcs = data->funcs;
    nfuncs = 0;
    while (funcs != NULL) {
        nfuncs += funcs->size;
        funcs = funcs->next;
    }

    if (nfuncs != 0) {
        hsdGObj_obj_funcs = HSD_Alloc(sizeof(GObjFunc) * nfuncs);
        nfuncs = 0;
        for (cur = data->funcs; cur != NULL; cur = cur->next) {
            for (i = 0; i < cur->size; i++, nfuncs++) {
                hsdGObj_obj_funcs[nfuncs] = cur->funcs[i];
            }
        }
    } else {
        hsdGObj_obj_funcs = NULL;
    }

    hsdGObjProc_run_phase = 0;
    HSD_GObj_CurrentInvokedProcGObj = NULL;
    HSD_GObj_CurrentInvokedProc = NULL;
    HSD_GObj_DelayedProcInfo.flags = 0;
    hsdGObj_current_gx = NULL;
    hsdGObj_current_render = NULL;
}
