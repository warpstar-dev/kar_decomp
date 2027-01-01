#ifndef _KAR_HSD_CLASS_H_
#define _KAR_HSD_CLASS_H_

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/hsdtypes.h>

#define HSD_CLASS_INFO(o) ((HSD_ClassInfo*) (o))
#define HSD_CLASS_METHOD(o) (((HSD_Class*) (o))->class_info)
#define HSD_PARENT_INFO(o) ((o)->parent.head.parent)

/* struct HSD_Class: sysdolphin/baselib/hsdtypes.h */

/* Same as Melee: 0x28 bytes, methods from 0x28 (docs/idioms/hsd-kar-layouts.md §1). */
typedef struct HSD_ClassInfoHead {
    void (*info_init)(void);
    u32 flags;
    char* library_name;
    char* class_name;
    s16 obj_size;
    s16 info_size;
    struct HSD_ClassInfo* parent;
    struct HSD_ClassInfo* next;
    struct HSD_ClassInfo* child;
    u32 nb_exist;
    u32 nb_peak;
} HSD_ClassInfoHead;

typedef struct HSD_ClassInfo {
    HSD_ClassInfoHead head;
    HSD_Class* (*alloc)(struct HSD_ClassInfo* c);   /* 0x28 */
    int (*init)(HSD_Class* c);                       /* 0x2C */
    void (*release)(HSD_Class* c);                   /* 0x30 */
    void (*destroy)(HSD_Class* c);                   /* 0x34 */
    void (*amnesia)(struct HSD_ClassInfo* c);        /* 0x38 */
} HSD_ClassInfo;

/* class.c's free-list allocator records (Melee class.h) */
typedef struct HSD_FreeList {
    struct HSD_FreeList* next;
} HSD_FreeList;

typedef struct HSD_MemoryEntry {
    u32 size;
    u32 nb_alloc;
    u32 nb_free;
    HSD_FreeList* free_list;
    struct HSD_MemoryEntry* next;
} HSD_MemoryEntry;

#ifdef __cplusplus
extern "C" {
#endif

void hsdInitClassInfo(HSD_ClassInfo* class_info, HSD_ClassInfo* parent_info,
                         char* base_class_library, char* type, s32 info_size,
                         s32 class_size);
void OSReport_PrintSpaces(s32 count);
HSD_MemoryEntry* GetMemoryEntry(s32 idx);
void* hsdAllocMemPiece(s32 size);
void hsdFreeMemPiece(void* mem, s32 size);
void* hsdNew(HSD_ClassInfo* class_info);
HSD_ClassInfo* hsdSearchClassInfo(const char* class_name);
void DumpClassStat(HSD_ClassInfo* info, s32 level);
int hsdChangeClass(void* object, void* class_info);
extern HSD_ClassInfo hsdClass; /* class.c: the root class info */

HSD_Class* _hsdClassAlloc(HSD_ClassInfo* info);
int _hsdClassInit(HSD_Class* c);
void _hsdClassRelease(HSD_Class* cls);
void _hsdClassDestroy(HSD_Class* cls);
void _hsdClassAmnesia(HSD_ClassInfo* info);

#ifdef __cplusplus
}
#endif

static inline void hsdDelete(void* object)
{
    if (object == NULL) {
        return;
    }
    HSD_CLASS_METHOD(object)->release((HSD_Class*) object);
    HSD_CLASS_METHOD(object)->destroy((HSD_Class*) object);
}

struct HSD_ClassInfo;
void hsdForgetClassLibrary(const char* library_name);
void hsdDumpClassStat(struct HSD_ClassInfo* info, int recursive, s32 level);

struct HSD_Class;
struct HSD_ClassInfo;
int hsdIsDescendantOf(void* info, void* p);
int hsdObjIsDescendantOf(struct HSD_Class* o, struct HSD_ClassInfo* p);
void class_set_flags(HSD_ClassInfo* class_info, s32 set, s32 reset);
void ForgetClassLibraryReal(HSD_ClassInfo* class_info);
void ForgetClassLibraryChild(const char* library_name, HSD_ClassInfo* class_info);

#endif
