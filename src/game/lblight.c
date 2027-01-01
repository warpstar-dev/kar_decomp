#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/lobj.h"
#include "game/lblight.h"

HSD_LObj* LObj_CreateAll(LightList** list)
{
    HSD_LObj* prev = NULL;
    HSD_LObj* lobj;
    HSD_LObj* first;

    for (; *list != NULL; list++) {
        lobj = HSD_LObjLoadDesc((*list)->desc);
        if ((*list)->anims != NULL) {
            HSD_LObjAddAnimAll(lobj, *(*list)->anims);
        }
        if (prev != NULL) {
            HSD_LObjSetNext(prev, lobj);
        } else {
            first = lobj;
        }
        prev = lobj;
    }
    return first;
}

static inline HSD_LObj* HSD_LObjGetNext(HSD_LObj* lobj)
{
    if (lobj == NULL) {
        return NULL;
    } else {
        return lobj->next;
    }
}

HSD_LObj* LObj_FindAmbient(HSD_LObj* cur)
{
    while (cur != NULL) {
        if (!(cur->flags & 3) && !(HSD_LObjGetFlags(cur) & 0x20)) {
            return cur;
        }
        cur = HSD_LObjGetNext(cur);
    }
    __assert("lblight.c", 0x2E, "0");
    return NULL;
}

HSD_LObj* LObj_FindInfinite(HSD_LObj* cur)
{
    while (cur != NULL) {
        if ((cur->flags & 3U) == 1 && !(HSD_LObjGetFlags(cur) & 0x20)) {
            return cur;
        }
        cur = HSD_LObjGetNext(cur);
    }
    __assert("lblight.c", 0x3C, "0");
    return NULL;
}

void LObj_Scale(HSD_LObj* lobj, f32 scale)
{
    Vec3 v;

    switch (lobj->flags & 3) {
    case 0:
    case 1:
        break;
    case 2:
        HSD_LObjGetPosition(lobj, &v);
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
        HSD_LObjSetPosition(lobj, &v);
        if (HSD_LObjGetFlags(lobj) & 0x40) {
            __assert("lblight.c", 0x59, "0");
        } else {
            lobj->u.point.ref_dist *= scale;
        }
        break;
    case 3:
        HSD_LObjGetPosition(lobj, &v);
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
        HSD_LObjSetPosition(lobj, &v);
        HSD_LObjGetInterest(lobj, &v);
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
        HSD_LObjSetInterest(lobj, &v);
        if (HSD_LObjGetFlags(lobj) & 0x40) {
            __assert("lblight.c", 0x6D, "0");
        } else {
            lobj->u.spot.ref_dist *= scale;
        }
        break;
    default:
        __assert("lblight.c", 0x75, "0");
    }
}
