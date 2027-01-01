#ifndef SYSDOLPHIN_BASELIB_LIST_H
#define SYSDOLPHIN_BASELIB_LIST_H

/*
 * list.c (HSD singly / doubly linked list nodes): prototypes (src/lib/list.c),
 * names as in Melee's sysdolphin/baselib/list.h. HSD_SList itself is in hsdtypes.h.
 */

#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

void HSD_ListInitAllocData(void);
struct HSD_ObjAllocData* HSD_SListGetAllocData(void);
struct HSD_ObjAllocData* HSD_DListGetAllocData(void);
HSD_SList* HSD_SListAlloc(void);
HSD_SList* HSD_SListAllocAndAppend(HSD_SList* list, void* data);
HSD_SList* HSD_SListAllocAndPrepend(HSD_SList* list, void* data);
HSD_SList* HSD_SListAppendList(HSD_SList* list, HSD_SList* next);
HSD_SList* HSD_SListPrependList(HSD_SList* list, HSD_SList* prev);
HSD_SList* HSD_SListRemove(HSD_SList* list);

#ifdef __cplusplus
}
#endif

#endif
