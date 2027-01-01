#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/itdata.h"

void Item_AllocKindWork(HSD_GObj* g) { ItWork* p = g->user_data; p->kind_work = HSD_ObjAlloc(&item_kind_work_alloc_data); }

void Item_InitParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    ItKindDesc* t;
    p->attr = *p->data->attr;
    t = itKindDescTable[p->kind];
    if (t->copy_attr != NULL) {
        t->copy_attr(g);
    }
}

void Item_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    ItKindDesc* t;
    Item_InitParam(g);
    t = itKindDescTable[p->kind];
    if (t->reload_param != NULL) {
        t->reload_param(g);
    }
}

s32 itKindWorkSizeTable[] = {
    56, 56, 56, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0,
};

void Item_InitKindWorkPool(void) {
    s32 i;
    s32 max = 0;
    for (i = 0; i < 69; i++) {
        if (max < itKindWorkSizeTable[i]) {
            max = itKindWorkSizeTable[i];
        }
    }
    HSD_ObjAllocInit(&item_kind_work_alloc_data, max, 4);
}
