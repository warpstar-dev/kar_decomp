#include "types.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/wnlib.h"
#include "game/wnwork.h"

void wnAllocParams(WnWork* p) {
    p->params.raw = HSD_ObjAlloc(&wnParamsPool);
}

void wnCopyAttr(WnWork* p) {
    p->common = *p->data->common;
    if (wnKindDescTable[p->kind]->copy_attr != NULL) {
        wnKindDescTable[p->kind]->copy_attr(p);
    }
}

void wnReloadParam(WnWork* p) {
    wnCopyAttr(p);
    if (wnKindDescTable[p->kind]->params10 != NULL) {
        wnKindDescTable[p->kind]->params10(p);
    }
}

s32 wnParamsSizeTable[] = { 36, 40, 4, 8, 132, 4, 4, 8, 8, 36, 120, 4, 4, 4, 8, 148, 48, 0 };

void wnInitParamsPool(void) {
    s32 max = 0;
    s32 i;
    for (i = 0; i < 0x11; i++) {
        if (max < wnParamsSizeTable[i]) {
            max = wnParamsSizeTable[i];
        }
    }
    HSD_ObjAllocInit(&wnParamsPool, max, 4);
}
