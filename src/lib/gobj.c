/* HSD GObj core (sysdolphin baselib gobj.c), ported from the Melee decomp.
   Owns the GObj globals (.sbss/.bss are emitted in reverse declaration order). */
#include <sysdolphin/baselib/gobj.h>
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"



HSD_GObjProc** HSD_GObj_ProcList;
HSD_GObjProc** HSD_GObj_GObjProcHead;
s32 hsdGObjProc_run_phase;
HSD_GObjProc* HSD_GObj_CurrentInvokedProc;
s32 HSD_GObj_CurrentInvokedSLink;
HSD_GObjProc* HSD_GObj_NextInvokedProc;
HSD_GObj** HSD_GObjPLinkHead;
HSD_GObj** plinklow_gobjs;
HSD_GObj** HSD_GObjGXLinkHead;
HSD_GObj** hsdGObj_gx_link_tails;
HSD_GObj* HSD_GObj_CurrentInvokedProcGObj;
HSD_GObj* hsdGObj_current_gx;
HSD_GObj* hsdGObj_current_render;
GObjFunc* hsdGObj_obj_funcs;

int hsdGObj_gxlink_render_masks[] = { 1, 4, 2, 0 };

static inline void GObj_SetFlag1_inline(HSD_GObjProc* proc, u8 value)
{
    while (proc != NULL) {
        proc->flags_1 = value;
        proc = proc->child;
    }
}

static inline void GObj_SetFlag2_inline(HSD_GObjProc* proc, u8 value)
{
    while (proc != NULL) {
        proc->flags_2 = value;
        proc = proc->child;
    }
}

void HSD_GObjProcSetPauseFlagAll(HSD_GObj* gobj)
{
    GObj_SetFlag1_inline(gobj->proc, 1);
}

void HSD_GObjProcClearPauseFlagAll(HSD_GObj* gobj)
{
    GObj_SetFlag1_inline(gobj->proc, 0);
}

void HSD_GObjProcSetSkipFlagAll(HSD_GObj* gobj)
{
    GObj_SetFlag2_inline(gobj->proc, 1);
}

void HSD_GObjProcClearSkipFlagAll(HSD_GObj* gobj)
{
    GObj_SetFlag2_inline(gobj->proc, 0);
}

/// GObj_RunProcs
void HSD_GObj_RunProcs(void)
{
    s32 i;
    HSD_GObjProc* proc;
    HSD_GObj* gobj;

    u64 skip_mask =
        HSD_GObjLibInitData.plink_skip_mask != NULL ? *HSD_GObjLibInitData.plink_skip_mask : 0;
    hsdGObjProc_run_phase += 1;
    if (hsdGObjProc_run_phase > 2) {
        hsdGObjProc_run_phase = 0;
    }

    for (i = 0; i <= HSD_GObjLibInitData.gproc_pri_max; i++) {
        HSD_GObj_CurrentInvokedSLink = i;
        proc = HSD_GObj_GObjProcHead[i];
        while (proc != NULL) {
            HSD_GObj_NextInvokedProc = proc->next;
            if (proc->flags_3 != hsdGObjProc_run_phase) {
                proc->flags_3 = hsdGObjProc_run_phase;
                gobj = proc->gobj;
                if (!(skip_mask & (1LL << gobj->p_link)) && !(proc->flags_1) &&
                    !(proc->flags_2))
                {
                    HSD_GObj_CurrentInvokedProcGObj = gobj;
                    HSD_GObj_CurrentInvokedProc = proc;
                    proc->on_invoke(proc->gobj);
                    HSD_GObj_NextInvokedProc = proc->next;
                    if (HSD_GObj_DelayedProcInfo.flags != 0) {
                        HSD_GObj_DelayedProcInfo.in_delayed_proc = 1;
                        if (HSD_GObj_DelayedProcInfo.delay_remove_gobj) {
                            HSD_GObjFree(proc->gobj);
                        } else {
                            if (HSD_GObj_DelayedProcInfo.delay_change_gobj_pri)
                            {
                                HSD_GObjPLinkChange_Internal(
                                    HSD_GObj_DelayedProcInfo.type, proc->gobj,
                                    HSD_GObj_DelayedProcInfo.p_link,
                                    HSD_GObj_DelayedProcInfo.p_prio,
                                    HSD_GObj_DelayedProcInfo.gobj);
                            }
                            if (HSD_GObj_DelayedProcInfo.delay_remove_proc)
                            {
                                HSD_GObjProc_RemoveProc(proc);
                            }
                        }
                        HSD_GObj_DelayedProcInfo.flags = 0;
                    }
                    HSD_GObj_CurrentInvokedProcGObj = NULL;
                    HSD_GObj_CurrentInvokedProc = NULL;
                }
            }
            proc = HSD_GObj_NextInvokedProc;
        }
    }
}

/// GObj_GetFlagFromArray
s32 HSD_GObj_GetRenderMask(u32 i)
{
    return hsdGObj_gxlink_render_masks[i];
}

/// GObj_SetTextureCamera
void GObj_RenderGXLinks(HSD_GObj* gobj, u32 mask)
{
    u32 i;
    int j;
    HSD_GObj* saved;
    u64 prios;
    HSD_GObj* cur;

    for (i = 0; mask; i++, mask >>= 1) {
        if (mask & 1) {
            prios = gobj->gxlink_prios;
            for (j = 0; prios; j++, prios >>= 1) {
                if (prios & 1) {
                    for (cur = HSD_GObjGXLinkHead[j]; cur != NULL; cur = cur->next_gx) {
                        if (cur->render_cb != NULL) {
                            saved = hsdGObj_current_render;
                            hsdGObj_current_render = cur;
                            cur->render_cb(cur, i);
                            hsdGObj_current_render = saved;
                        }
                    }
                }
            }
        }
    }
}

void GObj_RunGXLinkMaxCallbacks(void)
{
    HSD_GObj* saved;
    HSD_GObj* cur = HSD_GObjGXLinkHead[HSD_GObjLibInitData.gx_link_max + 1];
    while (cur != NULL) {
        if (cur->render_cb != NULL) {
            saved = hsdGObj_current_gx;
            hsdGObj_current_gx = cur;
            cur->render_cb(cur, 0);
            hsdGObj_current_gx = saved;
        }
        cur = cur->next_gx;
    }
}

HSD_GObjDelayedProcInfoType HSD_GObj_DelayedProcInfo;
HSD_ObjAllocData gobjproc_alloc_data;
HSD_ObjAllocData gobj_alloc_data;
HSD_GObjLibInitDataType HSD_GObjLibInitData;
