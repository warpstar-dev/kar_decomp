#ifndef _KAR_HSD_GOBJGXLINK_H_
#define _KAR_HSD_GOBJGXLINK_H_

/* gobjgxlink.c (Melee gobjgxlink.h, kar_wj gobj.h agree on the u8 priority). */

#include <sysdolphin/baselib/gobj.h>

#ifdef __cplusplus
extern "C" {
#endif
struct HSD_GObj;
HSD_GObj* GObj_SetupGXLinkMax(HSD_GObj* gobj, GObj_RenderFunc render_cb, u8 priority);
struct HSD_GObj* HSD_GObjGXLink_Internal(s32 where, struct HSD_GObj* gobj, GObj_RenderFunc render_cb, u8 gx_link, u8 priority, struct HSD_GObj* position);
void HSD_GObjGXLinkRemove(HSD_GObj* gobj);
void HSD_GObjGXLinkChange_Internal(s32 where, struct HSD_GObj* gobj, u8 gx_link, u8 priority, struct HSD_GObj* position);
void HSD_GObjGXLinkAfter(HSD_GObj* gobj, HSD_GObj* other);
void HSD_GObjGXLinkBefore(HSD_GObj* gobj, HSD_GObj* other);
#ifdef __cplusplus
}
#endif

#endif
