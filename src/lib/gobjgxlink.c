/* HSD GObj render (GX) links (sysdolphin baselib gobjgxlink.c), ported from the Melee decomp. */
#include <sysdolphin/baselib/gobj.h>
#include <sysdolphin/baselib/debug.h>
#include "sysdolphin/baselib/gobjgxlink.h"

static inline void GObj_GXReorder(HSD_GObj* gobj, HSD_GObj* hiprio_gobj)
{
    u32 link = gobj->gx_link;

    gobj->prev_gx = hiprio_gobj;
    if (hiprio_gobj != NULL) {
        gobj->next_gx = hiprio_gobj->next_gx;
        hiprio_gobj->next_gx = gobj;
    } else {
        gobj->next_gx = HSD_GObjGXLinkHead[link];
        HSD_GObjGXLinkHead[link] = gobj;
    }

    if (gobj->next_gx != NULL) {
        gobj->next_gx->prev_gx = gobj;
    } else {
        hsdGObj_gx_link_tails[gobj->gx_link] = gobj;
    }
}

static inline void GObj_GXInsertFromTail(HSD_GObj* gobj)
{
    HSD_GObj* i = hsdGObj_gx_link_tails[(u8) gobj->gx_link];
    while (i != NULL && i->render_priority > gobj->render_priority) {
        i = i->prev_gx;
    }
    GObj_GXReorder(gobj, i);
}

static inline void GObj_GXInsertFromHead(HSD_GObj* gobj)
{
    u8 link = gobj->gx_link;
    HSD_GObj* i = HSD_GObjGXLinkHead[link];
    while (i != NULL && i->render_priority < gobj->render_priority) {
        i = i->next_gx;
    }
    GObj_GXReorder(gobj, i != NULL ? i->prev_gx : hsdGObj_gx_link_tails[link]);
}

HSD_GObj* HSD_GObjGXLink_Internal(s32 where, HSD_GObj* gobj, GObj_RenderFunc render_cb, u8 gx_link,
                      u8 priority, HSD_GObj* position)
{
    gobj->render_cb = render_cb;
    gobj->gx_link = gx_link;
    gobj->render_priority = priority;
    switch (where) {
    case 0:
        GObj_GXInsertFromTail(gobj);
        break;
    case 1:
        GObj_GXInsertFromHead(gobj);
        break;
    case 2:
        GObj_GXReorder(gobj, position);
        break;
    case 3:
        GObj_GXReorder(gobj, position->prev_gx);
        break;
    }
    return gobj;
}

HSD_GObj* GObj_SetupGXLink(HSD_GObj* gobj, GObj_RenderFunc render_cb, u8 gx_link,
                            u8 priority)
{
    HSD_ASSERT(167, gx_link <= HSD_GObjLibInitData.gx_link_max);
    return HSD_GObjGXLink_Internal(0, gobj, render_cb, gx_link, priority, NULL);
}

HSD_GObj* GObj_SetupGXLinkMax(HSD_GObj* gobj, GObj_RenderFunc render_cb, u8 priority)
{
    return HSD_GObjGXLink_Internal(0, gobj, render_cb, HSD_GObjLibInitData.gx_link_max + 1, priority,
                       NULL);
}

void HSD_GObjGXLinkRemove(HSD_GObj* gobj)
{
    HSD_GObj* prev;
    HSD_GObj* next;

    HSD_ASSERT(415, gobj->gx_link != HSD_GOBJ_GXLINK_NONE);

    prev = gobj->prev_gx;
    if (prev != NULL) {
        prev->next_gx = gobj->next_gx;
    } else {
        HSD_GObjGXLinkHead[gobj->gx_link] = gobj->next_gx;
    }
    next = gobj->next_gx;
    if (next != NULL) {
        next->prev_gx = gobj->prev_gx;
    } else {
        hsdGObj_gx_link_tails[gobj->gx_link] = gobj->prev_gx;
    }
    gobj->gx_link = HSD_GOBJ_GXLINK_NONE;
    gobj->render_priority = 0;
    gobj->prev_gx = NULL;
    gobj->next_gx = NULL;
}

void HSD_GObjGXLinkChange_Internal(s32 where, HSD_GObj* gobj, u8 gx_link, u8 priority, HSD_GObj* position)
{
    HSD_GObjGXLinkRemove(gobj);
    gobj->gx_link = gx_link;
    gobj->render_priority = priority;
    switch (where) {
    case 0:
        GObj_GXInsertFromTail(gobj);
        break;
    case 1:
        GObj_GXInsertFromHead(gobj);
        break;
    case 2:
        GObj_GXReorder(gobj, position);
        break;
    case 3:
        GObj_GXReorder(gobj, position->prev_gx);
        break;
    }
}

void HSD_GObjGXLinkChange(HSD_GObj* gobj, u8 gx_link, u8 priority)
{
    HSD_ASSERT(503, gx_link <= HSD_GObjLibInitData.gx_link_max);
    HSD_GObjGXLinkChange_Internal(0, gobj, gx_link, priority, NULL);
}

void HSD_GObjGXLinkBefore(HSD_GObj* gobj, HSD_GObj* other)
{
    HSD_GObjGXLinkChange_Internal(2, gobj, other->gx_link, other->render_priority, other);
}

void HSD_GObjGXLinkAfter(HSD_GObj* gobj, HSD_GObj* other)
{
    HSD_GObjGXLinkChange_Internal(3, gobj, other->gx_link, other->render_priority, other);
}
