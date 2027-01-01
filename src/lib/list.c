#include "types.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/list.h"
#include "sysdolphin/baselib/debug.h"
#include "msl/string.h"

static HSD_ObjAllocData slist_alloc_data;
static HSD_ObjAllocData dlist_alloc_data;

void HSD_ListInitAllocData(void)
{
    HSD_ObjAllocInit(&slist_alloc_data, 8, 4);
    HSD_ObjAllocInit(&dlist_alloc_data, 0xC, 4);
}

HSD_ObjAllocData* HSD_SListGetAllocData(void)
{
    return &slist_alloc_data;
}

HSD_ObjAllocData* HSD_DListGetAllocData(void)
{
    return &dlist_alloc_data;
}

HSD_SList* HSD_SListAlloc(void)
{
    HSD_SList* list = HSD_ObjAlloc(&slist_alloc_data);
    HSD_ASSERT(0x4C, list);
    memset(list, 0, sizeof(HSD_SList));
    return list;
}

HSD_SList* HSD_SListAllocAndAppend(HSD_SList* list, void* data)
{
    HSD_SList* p = HSD_SListAlloc();
    p->data = data;
    return HSD_SListAppendList(list, p);
}

HSD_SList* HSD_SListAllocAndPrepend(HSD_SList* list, void* data)
{
    HSD_SList* p = HSD_SListAlloc();
    p->data = data;
    return HSD_SListPrependList(list, p);
}

HSD_SList* HSD_SListAppendList(HSD_SList* list, HSD_SList* next)
{
    HSD_ASSERT(0xB3, next);

    if (list != NULL) {
        next->next = list->next;
        list->next = next;
        return list;
    } else {
        next->next = NULL;
        return next;
    }
}

HSD_SList* HSD_SListPrependList(HSD_SList* list, HSD_SList* prev)
{
    if (prev == NULL) {
        __assert("list.c", 0xCA, "prev");
    }
    prev->next = list;
    return prev;
}

HSD_SList* HSD_SListRemove(HSD_SList* list)
{
    HSD_SList* next;

    if (list != NULL) {
        next = list->next;
        HSD_ObjFree(HSD_SListGetAllocData(), list);
        return next;
    }
    return NULL;
}
