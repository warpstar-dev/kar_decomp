#include "types.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/wnlib.h"
#include "game/wnwork.h"

void wnAllocJoints(WnWork* p) {
    p->joints = HSD_ObjAlloc(&wnJointPool);
}

void wnCollectWeaponParts(WnWork* p) {
    HSD_JObj* jobj;
    s32 n;
    s32 i;

    n = 0;
    jobj = p->gobj->hsd_obj;
    if (p->parts_num > 10) {
        OSReport("weapon parts num over! %d\n", p->kind);
        __assert("wnparts.c", 0x23, "0");
    }
    i = 0;
    while (jobj != NULL) {
        n++;
        p->joints[i] = jobj;
        i++;
        if (!(HSD_JObjGetFlags(jobj) & 0x1000) && HSD_JObjGetChild(jobj) != NULL) {
            jobj = HSD_JObjGetChild(jobj);
        } else if (HSD_JObjGetNext(jobj) != NULL) {
            jobj = HSD_JObjGetNext(jobj);
        } else {
            while (1) {
                if (HSD_JObjGetParent(jobj) == NULL) {
                    jobj = NULL;
                    break;
                }
                if (HSD_JObjGetNext(HSD_JObjGetParent(jobj)) != NULL) {
                    jobj = HSD_JObjGetNext(HSD_JObjGetParent(jobj));
                    break;
                }
                jobj = HSD_JObjGetParent(jobj);
            }
        }
    }
    if (n != p->parts_num) {
        OSReport("weapon parts num not match! %d\n", p->kind);
        __assert("wnparts.c", 0x45, "0");
    }
}
