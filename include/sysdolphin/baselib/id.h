#ifndef _KAR_HSD_ID_H_
#define _KAR_HSD_ID_H_

/* HSD id.c hash table (HSD_IDTable: 101 IDEntry chains, Melee sysdolphin/baselib/id.h). */

#include "types.h"
#include "sysdolphin/baselib/objalloctypes.h"

typedef struct IDEntry {
    struct IDEntry* next;
    u32 id;
    void* data;
} IDEntry;

typedef struct HSD_IDTable {
    struct IDEntry* table[101];
} HSD_IDTable;

/* id.c's prototypes (Melee sysdolphin/baselib/id.h) */
#ifdef __cplusplus
extern "C" {
#endif
HSD_ObjAllocData* HSD_IDGetAllocData(void);
void HSD_IDSetup(void);
void HSD_IDInsertToTable(HSD_IDTable* table, u32 id, void* data);
void HSD_IDRemoveByIDFromTable(HSD_IDTable* table, u32 id);
void* HSD_IDGetDataFromTable(HSD_IDTable* table, u32 id, s32* success);
void _HSD_IDForgetMemory(void);

void HSD_IDInitAllocData(void);
#ifdef __cplusplus
}
#endif

static inline void* HSD_IDGetData(u32 id, s32* success)
{
    return HSD_IDGetDataFromTable(0, id, success);
}

#endif
