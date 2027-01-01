#ifndef _SYSDOLPHIN_BASELIB_HASH_H_
#define _SYSDOLPHIN_BASELIB_HASH_H_

/* HSD hash table (sysdolphin baselib hash.c, src/lib/hash.c; Melee src/sysdolphin/baselib/hash.h names). The class
 * info's parent is HSD_ClassInfo (0x3C). */

#include "types.h"

typedef struct HSD_Hash HSD_Hash;

typedef struct HSD_HashEntry {
    struct HSD_HashEntry* next;
    void* key;
    void* value;
} HSD_HashEntry;

typedef struct HSD_HashClassInfo {
    u8 parent[0x3C]; /* HSD_ClassInfo */
    u32 (*getidx)(HSD_Hash* hash, void* key);
    int (*keycheck)(HSD_Hash* hash, void* table_key, void* key);
} HSD_HashClassInfo;

struct HSD_Hash {
    HSD_HashClassInfo* class_info;
    HSD_HashEntry** table;
    u32 table_size;
};

void* HSD_HashSearch(HSD_Hash* hash, void* key, int* success);

#endif
