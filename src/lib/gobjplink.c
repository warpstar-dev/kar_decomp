/* HSD GObj priority links (sysdolphin baselib gobjplink.c), ported from the Melee decomp. */
#include <sysdolphin/baselib/gobj.h>
#include <sysdolphin/baselib/debug.h>
#include "sysdolphin/baselib/gobjgxlink.h"


static inline void GObj_PReorder(HSD_GObj* gobj, HSD_GObj* hiprio_gobj)
{
    int link = gobj->p_link;
    gobj->prev = hiprio_gobj;
    if (hiprio_gobj != NULL) {
        gobj->next = hiprio_gobj->next;
        hiprio_gobj->next = gobj;
    } else {
        gobj->next = HSD_GObjPLinkHead[link];
        HSD_GObjPLinkHead[link] = gobj;
    }
    if (gobj->next != NULL) {
        gobj->next->prev = gobj;
    } else {
        plinklow_gobjs[link] = gobj;
    }
}

static inline HSD_GObj* gobj_allocate(void)
{
    return HSD_ObjAlloc(&gobj_alloc_data);
}

static inline void gobj_first_lower_prio(HSD_GObj* gobj)
{
    HSD_GObj* cur = plinklow_gobjs[gobj->p_link];
    while (cur != NULL && cur->p_priority > gobj->p_priority) {
        cur = cur->prev;
    }
    GObj_PReorder(gobj, cur);
}

static inline void gobj_first_higher_prio(HSD_GObj* gobj)
{
    HSD_GObj* cur = HSD_GObjPLinkHead[gobj->p_link];
    while (cur != NULL && cur->p_priority < gobj->p_priority) {
        cur = cur->next;
    }
    GObj_PReorder(gobj, cur != NULL ? cur->prev
                                       : plinklow_gobjs[gobj->p_link]);
}

HSD_GObj* CreateGObj(s32 where, u16 classifier, u8 p_link, u8 priority,
                     HSD_GObj* position)
{
    HSD_GObj* gobj;

    HSD_ASSERT(0xA8, p_link <= HSD_GObjLibInitData.p_link_max);
    if ((gobj = gobj_allocate()) == NULL) {
        return NULL;
    }
    gobj->classifier = classifier;
    gobj->p_link = p_link;
    gobj->gx_link = HSD_GOBJ_GXLINK_NONE;
    gobj->p_priority = priority;
    gobj->render_priority = 0;
    gobj->obj_kind = HSD_GOBJ_OBJ_NONE;
    gobj->user_data_kind = 0xFF;
    gobj->prev_gx = NULL;
    gobj->next_gx = NULL;
    gobj->proc = NULL;
    gobj->render_cb = NULL;
    gobj->gxlink_prios = 0;
    gobj->hsd_obj = NULL;
    gobj->user_data = NULL;
    gobj->user_data_remove_func = NULL;
    switch (where) {
    case 0:
        gobj_first_lower_prio(gobj);
        break;
    case 1:
        gobj_first_higher_prio(gobj);
        break;
    case 2: // insert after position
        GObj_PReorder(gobj, position);
        break;
    case 3: // insert before position
        GObj_PReorder(gobj, position->prev);
        break;
    }
    return gobj;
}

HSD_GObj* GObj_Create(u16 classifier, u8 p_link, u8 priority)
{
    return CreateGObj(0, classifier, p_link, priority, NULL);
}

void HSD_GObjFree(HSD_GObj* gobj)
{
    if (!HSD_GObj_DelayedProcInfo.in_delayed_proc &&
        gobj == HSD_GObj_CurrentInvokedProcGObj)
    {
        HSD_GObj_DelayedProcInfo.delay_remove_gobj = 1;
        return;
    }
    GObj_RemoveUserData(gobj);
    HSD_GObjObjectRemove(gobj);
    HSD_GObjProc_RemoveAllProcs(gobj);
    if (gobj->gx_link != HSD_GOBJ_GXLINK_NONE) {
        HSD_GObjGXLinkRemove(gobj);
    }
    if (gobj->prev != NULL) {
        gobj->prev->next = gobj->next;
    } else {
        HSD_GObjPLinkHead[gobj->p_link] = gobj->next;
    }
    if (gobj->next != NULL) {
        gobj->next->prev = gobj->prev;
    } else {
        plinklow_gobjs[gobj->p_link] = gobj->prev;
    }
    HSD_ObjFree(&gobj_alloc_data, gobj);
}

void HSD_GObjPLinkChange_Internal(u32 type, HSD_GObj* gobj, u8 p_link,
                                     u8 priority, HSD_GObj* position)
{
    HSD_GObjProc* proc_cur;
    HSD_GObjProc* child;
    HSD_GObjProc* cur;
    s32 flags_cur;
    s32 flags_new;

    u8 _[8];

    HSD_ASSERT(0x19F, p_link <= HSD_GObjLibInitData.p_link_max);
    if (!HSD_GObj_DelayedProcInfo.in_delayed_proc &&
        gobj == HSD_GObj_CurrentInvokedProcGObj)
    {
        HSD_GObj_DelayedProcInfo.delay_change_gobj_pri = 1;
        HSD_GObj_DelayedProcInfo.type = type;
        HSD_GObj_DelayedProcInfo.p_link = p_link;
        HSD_GObj_DelayedProcInfo.p_prio = priority;
        HSD_GObj_DelayedProcInfo.gobj = position;
        return;
    }
    cur = gobj->proc;
    proc_cur = NULL;
    while (cur != NULL) {
        HSD_GObjProc_UnqueueProc(cur);
        child = cur->child;
        cur->child = proc_cur;
        proc_cur = cur;
        cur = child;
    }
    gobj->proc = NULL;
    if (gobj->prev != NULL) {
        gobj->prev->next = gobj->next;
    } else {
        HSD_GObjPLinkHead[gobj->p_link] = gobj->next;
    }
    if (gobj->next != NULL) {
        gobj->next->prev = gobj->prev;
    } else {
        plinklow_gobjs[gobj->p_link] = gobj->prev;
    }
    gobj->p_link = p_link;
    gobj->p_priority = priority;
    switch (type) {
    case 0:
        gobj_first_lower_prio(gobj);
        break;
    case 1:
        gobj_first_higher_prio(gobj);
        break;
    case 2:
        GObj_PReorder(gobj, position);
        break;
    case 3:
        GObj_PReorder(gobj, position->prev);
        break;
    }
    flags_new = hsdGObjProc_run_phase;
    flags_new = flags_new == 0 ? 2 : flags_new - 1;
    flags_cur = flags_new == 0 ? 2 : flags_new - 1;
    cur = proc_cur;
    while (cur != NULL) {
        child = cur->child;
        HSD_GObjProc_QueueProc(cur);
        if (cur->flags_3 == flags_cur) {
            cur->flags_3 = flags_new;
        }
        cur = child;
    }
}

void HSD_GObjPLinkChange(HSD_GObj* gobj, u8 p_link, u8 priority)
{
    HSD_GObjPLinkChange_Internal(0, gobj, p_link, priority, NULL);
}

void HSD_GObjPLinkChangeAfter(HSD_GObj* gobj, HSD_GObj* position)
{
    HSD_GObjPLinkChange_Internal(3, gobj, position->p_link, position->p_priority, position);
}
