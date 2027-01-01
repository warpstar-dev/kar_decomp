/* HSD class system (sysdolphin baselib class.c), ported from the Melee decomp. */
#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "sysdolphin/baselib/class.h"

#include "sysdolphin/baselib/hash.h"
#include "sysdolphin/baselib/memory.h"

static inline void* HSD_MemAlloc(u32 size) { return _HSD_MemAlloc(size, 4, 1); }

#define OSRoundUp32B(x) (((u32) (x) + 32 - 1) & ~(32 - 1))
#define OSRoundDown32B(x) (((u32) (x)) & ~(32 - 1))

void _hsdClassInfoInit(void);
HSD_ClassInfo hsdClass = { _hsdClassInfoInit };

/* .sbss is emitted in reverse declaration order */
static HSD_Hash* current_hash;
static s32 nb_memory_list;
static HSD_MemoryEntry** memory_list;

void hsdInitClassInfo(HSD_ClassInfo* class_info, HSD_ClassInfo* parent_info,
                         char* base_class_library, char* type, s32 info_size,
                         s32 class_size)
{
    class_info->head.flags = 1;
    class_info->head.library_name = base_class_library;
    class_info->head.class_name = type;
    class_info->head.obj_size = (s16) class_size;
    class_info->head.info_size = (s16) info_size;
    class_info->head.parent = parent_info;
    class_info->head.child = NULL;
    class_info->head.next = NULL;
    class_info->head.nb_exist = 0;
    class_info->head.nb_peak = 0;

    if (parent_info != NULL) {
        if ((parent_info->head.flags & 1) == 0) {
            (*parent_info->head.info_init)();
        }
        HSD_ASSERT(95, class_info->head.obj_size >= parent_info->head.obj_size);
        HSD_ASSERT(96, class_info->head.info_size >= parent_info->head.info_size);
        memcpy(&class_info->alloc, &parent_info->alloc,
               parent_info->head.info_size - sizeof(HSD_ClassInfoHead));
        class_info->head.next = parent_info->head.child;
        parent_info->head.child = class_info;
    }
}

void OSReport_PrintSpaces(s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        OSReport(" ");
    }
}

static char unused1[] = "entry %d <null>\n";
static char unused2[] = "entry %d - %d <null>\n";
static char unused3[] = "entry %d(%d)";
static char unused4[] = "  nb_alloc %d nb_free %d\n";

HSD_MemoryEntry* GetMemoryEntry(s32 idx)
{
    HSD_ASSERT(174, idx >= 0);

    if (idx >= nb_memory_list) {
        if (nb_memory_list == 0) {
            s32 new_nb;

            for (new_nb = 32; idx >= new_nb; new_nb *= 2) {
            }
            memory_list = HSD_MemAlloc(new_nb * sizeof(*memory_list));
            if (memory_list == NULL) {
                return NULL;
            }
            memset(memory_list, 0, new_nb * sizeof(*memory_list));
            nb_memory_list = new_nb;
        } else {
            HSD_MemoryEntry** old_list;
            HSD_MemoryEntry** new_list;
            s32 new_nb, old_nb;

            new_nb = nb_memory_list * 2;
            while (idx >= new_nb) {
                new_nb *= 2;
            }

            new_list = HSD_MemAlloc(sizeof(*memory_list) * new_nb);
            if (new_list == NULL) {
                return NULL;
            }

            memcpy(new_list, memory_list, sizeof(*memory_list) * nb_memory_list);
            memset(&new_list[nb_memory_list], 0, 4 * (new_nb - nb_memory_list));

            old_list = memory_list;
            old_nb = OSRoundDown32B(nb_memory_list * sizeof(*memory_list));
            memory_list = new_list;
            nb_memory_list = new_nb;

            hsdFreeMemPiece(old_list, old_nb);
            memory_list[OSRoundUp32B(old_nb) / 32 - 1]->nb_alloc += 1;
        }
    }

    {
        s32 i;
        int found;
        HSD_MemoryEntry* entry;
        u32 size = idx * 4;
        if (memory_list[idx] == NULL) {
            entry = HSD_MemAlloc(sizeof(HSD_MemoryEntry));
            if (entry == NULL) {
                return NULL;
            }
            memset(entry, 0, sizeof(HSD_MemoryEntry));
            entry->size = (idx + 1) * 32;
            memory_list[idx] = entry;

            found = 0;
            for (i = idx - 1; i >= 0; --i) {
                if (memory_list[i] != NULL) {
                    found = 1;
                    entry->next = memory_list[i]->next;
                    memory_list[i]->next = entry;
                    break;
                }
            }
            if (found == 0) {
                for (i = idx + 1; i < nb_memory_list; i++) {
                    if (memory_list[i] != NULL) {
                        entry->next = memory_list[i];
                        break;
                    }
                }
            }
        }
        return memory_list[idx];
    }
}

void* hsdAllocMemPiece(s32 size)
{
    HSD_FreeList* head;
    HSD_FreeList* tail;
    HSD_FreeList* rest;
    HSD_FreeList* piece;
    HSD_MemoryEntry* entry;
    HSD_MemoryEntry* rest_entry;
    HSD_MemoryEntry* larger;
    HSD_MemoryEntry* tail_entry;
    s32 tail_idx;
    s32 idx;
    void* mem;

    idx = (size + 0x1F) / 32 - 1;
    entry = GetMemoryEntry((size + 0x1F) / 32 - 1);
    if (entry == NULL) {
        return NULL;
    }
    if ((head = entry->free_list)) {
        entry->free_list = head->next;
        entry->nb_free -= 1;
        return head;
    }
    larger = entry->next;
    while (larger != NULL) {
        if (larger->free_list != NULL) {
            rest_entry = GetMemoryEntry(
                (s32) (larger->size - entry->size + 0x1F) / 32 - 1);
            if (rest_entry == NULL) {
                return NULL;
            }
            piece = larger->free_list;
            larger->free_list = larger->free_list->next;
            larger->nb_free -= 1;
            larger->nb_alloc -= 1;
            rest = (void*) ((char*) piece + entry->size);
            rest->next = rest_entry->free_list;
            rest_entry->free_list = rest;
            rest_entry->nb_alloc += 1;
            rest_entry->nb_free += 1;
            entry->nb_alloc += 1;
            return piece;
        }
        larger = larger->next;
    }
    tail_idx = (nb_memory_list - idx) - 2;
    idx = tail_idx;
    if (idx >= 0) {
        tail_entry = GetMemoryEntry(idx);
        if (tail_entry == NULL) {
            return NULL;
        }
    }
    mem = HSD_MemAlloc(nb_memory_list * 32);
    if (mem == NULL) {
        return NULL;
    }
    if (tail_idx >= 0) {
        tail = (void*) ((char*) mem + entry->size);
        tail->next = tail_entry->free_list;
        tail_entry->free_list = tail;
        tail_entry->nb_alloc += 1;
        tail_entry->nb_free += 1;
    }
    entry->nb_alloc += 1;
    return mem;
}

void hsdFreeMemPiece(void* mem, s32 size)
{
    HSD_MemoryEntry* entry;
    HSD_FreeList* piece = (HSD_FreeList*) mem;

    if (mem != NULL) {
        entry = GetMemoryEntry((size + 31) / 32 - 1);
        piece->next = entry->free_list;
        entry->free_list = piece;
        entry->nb_free += 1;
    }
}

HSD_Class* _hsdClassAlloc(HSD_ClassInfo* info)
{
    HSD_Class* mem_piece = hsdAllocMemPiece(info->head.obj_size);
    if (mem_piece != NULL) {
        info->head.nb_exist += 1;
        if (info->head.nb_exist > info->head.nb_peak) {
            info->head.nb_peak = info->head.nb_exist;
        }
    }
    return mem_piece;
}

int _hsdClassInit(HSD_Class* c)
{
    return 0;
}

void _hsdClassRelease(HSD_Class* cls) {}

void _hsdClassDestroy(HSD_Class* cls)
{
    HSD_ClassInfo* info = cls->class_info;
    info->head.nb_exist -= 1;
    hsdFreeMemPiece(cls, info->head.obj_size);
}

void _hsdClassAmnesia(HSD_ClassInfo* info)
{
    info->head.nb_exist = 0;
    info->head.nb_peak = 0;
    if (info == &hsdClass) {
        nb_memory_list = 0;
        memory_list = NULL;
        current_hash = NULL;
    }
}

void _hsdClassInfoInit(void)
{
    hsdInitClassInfo(&hsdClass, NULL, "sysdolphin_base_library", "hsd_class",
                        sizeof(HSD_ClassInfo), sizeof(HSD_Class));
    hsdClass.alloc = _hsdClassAlloc;
    hsdClass.init = _hsdClassInit;
    hsdClass.release = _hsdClassRelease;
    hsdClass.destroy = _hsdClassDestroy;
    hsdClass.amnesia = _hsdClassAmnesia;
}

static inline void ClassInfoInit(HSD_ClassInfo* info)
{
    if ((info->head.flags & 1) == 0) {
        (*info->head.info_init)();
    }
}

void* hsdNew(HSD_ClassInfo* class_info)
{
    HSD_ClassInfo* info = class_info;
    HSD_ClassInfo* info2 = info;
    HSD_Class* cls;
    if (!(info2->head.flags & 1)) {
        info2->head.info_init();
    }
    cls = info->alloc(info2);
    if (cls == NULL) {
        return NULL;
    }
    ClassInfoInit(info);
    memset(cls, 0, info->head.obj_size);
    cls->class_info = info;
    if (info->init(cls) < 0) {
        info->destroy(cls);
        return NULL;
    }
    return cls;
}

static inline int hsdChangeClass_inline(HSD_Class* object, HSD_ClassInfo* class_info)
{
    HSD_ClassInfo* to_info;
    HSD_ClassInfo* from_info;

    HSD_ASSERT(0x24A, object);
    HSD_ASSERT(0x24B, class_info);
    from_info = object->class_info;
    to_info = class_info;
    if (!(to_info->head.flags & 1)) {
        to_info->head.info_init();
    }
    if (from_info->head.obj_size != to_info->head.obj_size) {
        return 0;
    }
    while (from_info->head.parent != NULL &&
           from_info->head.parent->head.obj_size == from_info->head.obj_size)
    {
        from_info = from_info->head.parent;
    }
    while (to_info->head.parent != NULL &&
           to_info->head.parent->head.obj_size == to_info->head.obj_size)
    {
        to_info = to_info->head.parent;
    }
    if (from_info == to_info) {
        from_info->head.nb_exist--;
        class_info->head.nb_exist++;
        if (class_info->head.nb_exist > class_info->head.nb_peak) {
            class_info->head.nb_peak = class_info->head.nb_exist;
        }
        object->class_info = class_info;
        return 1;
    }
    return 0;
}

int hsdChangeClass(void* object, void* class_info)
{
    return hsdChangeClass_inline(object, class_info);
}

int hsdIsDescendantOf(void* info, void* p)
{
    HSD_ClassInfo* cur;
    HSD_ClassInfo* cls = (HSD_ClassInfo*) p;

    if (info == NULL || p == NULL) {
        return 0;
    }

    cur = cur = info;

    if (!(((HSD_ClassInfo*) info)->head.flags & 1)) {
        cur->head.info_init();
    }
    if (!(cls->head.flags & 1)) {
        cls->head.info_init();
    }
    while (cur != NULL) {
        if (cur == cls) {
            return 1;
        }
        cur = cur->head.parent;
    }
    return 0;
}

int hsdObjIsDescendantOf(HSD_Class* o, HSD_ClassInfo* p)
{
    HSD_ClassInfo* info;

    if (o == NULL || p == NULL) {
        return 0;
    }
    info = o->class_info;
    if (!(p->head.flags & 1)) {
        p->head.info_init();
    }
    while (info != NULL) {
        if (info == p) {
            return 1;
        }
        info = info->head.parent;
    }
    return 0;
}

void class_set_flags(HSD_ClassInfo* class_info, s32 set, s32 reset)
{
    class_info->head.flags = (class_info->head.flags & ~reset) | set;
}

void ForgetClassLibraryReal(HSD_ClassInfo* class_info)
{
    HSD_ClassInfo* cur = class_info->head.child;
    HSD_ClassInfo* next;
    while (cur != NULL) {
        next = cur->head.next;
        cur->head.next = NULL;
        ForgetClassLibraryReal(cur);
        cur = next;
    }
    class_info->amnesia(class_info);
    class_info->head.child = NULL;
    class_info->head.parent = NULL;
    class_set_flags(class_info, 0, 1);
}

void ForgetClassLibraryChild(const char* library_name, HSD_ClassInfo* class_info)
{
    HSD_ClassInfo** cur = &class_info->head.child;
    while (*cur != NULL) {
        if (strcmp(library_name, (*cur)->head.library_name) == 0) {
            ForgetClassLibraryReal(*cur);
            *cur = (*cur)->head.next;
        } else {
            cur = &(*cur)->head.next;
        }
    }
}

void hsdForgetClassLibrary(const char* library_name)
{
    if (library_name == NULL) {
        library_name = "sysdolphin_base_library";
    }
    if (!(hsdClass.head.flags & 1)) {
        return;
    }
    if (strcmp(library_name, hsdClass.head.library_name) == 0) {
        current_hash = NULL;
        ForgetClassLibraryReal(&hsdClass);
    } else {
        ForgetClassLibraryChild(library_name, &hsdClass);
    }
}

HSD_ClassInfo* hsdSearchClassInfo(const char* class_name)
{
    if (current_hash != NULL) {
        return HSD_HashSearch(current_hash, (void*) class_name, 0);
    }
    return NULL;
}

static char unused5[] = "info_hash";

void DumpClassStat(HSD_ClassInfo* info, s32 level)
{
    OSReport_PrintSpaces(level);
    OSReport("<class %s>\n", info->head.class_name);
    OSReport_PrintSpaces(level);
    OSReport("    info %d object %d nb_exist %d nb_peak %d\n",
             info->head.info_size, info->head.obj_size, info->head.nb_exist,
             info->head.nb_peak);
}

void hsdDumpClassStat(HSD_ClassInfo* info, int recursive, s32 level)
{
    if (info == NULL) {
        hsdDumpClassStat(&hsdClass, 1, level);
    } else if (info->head.flags & 1) {
        DumpClassStat(info, level);
        if (recursive) {
            level += 2;
            info = info->head.child;
            while (info != NULL) {
                hsdDumpClassStat(info, 1, level);
                info = info->head.next;
            }
        }
    }
}
