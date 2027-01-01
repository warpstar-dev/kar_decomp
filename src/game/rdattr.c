#include "types.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/rdwork.h"
#include "game/rider.h"

void Rider_AllocAttr(RdWork* d) {
    d->attr.data = HSD_ObjAlloc(&rdAttrPool);
}

void Rider_InitParam(RdWork* d) {
    *(Params*)&d->model_scale = *d->data->param;
    if (rdKindDescTable[d->kind]->copy_attr != NULL) {
        rdKindDescTable[d->kind]->copy_attr(d);
    }
}

/* Rider_InitParam plus the kind's reload_param hook */
void Rider_ReloadParam(RdWork* d) {
    Rider_InitParam(d);
    if (rdKindDescTable[d->kind]->reload_param != NULL) {
        rdKindDescTable[d->kind]->reload_param(d);
    }
}

/* the sizes of the per-kind attribute blocks, indexed by RdWork.kind */
s32 rdAttrSizeTable[] = {
    sizeof(RdKirbyAttr),
    sizeof(RdDededeAttr),
    sizeof(RdMetaKnightAttr),
};

void Rider_InitAttrPool(void) {
    s32 max = 0;
    s32 i;
    for (i = 0; i < 3; i++) {
        if (max < rdAttrSizeTable[i]) {
            max = rdAttrSizeTable[i];
        }
    }
    HSD_ObjAllocInit(&rdAttrPool, max, 4);
}
