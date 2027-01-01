/* MSL C++ runtime: MWRTTI.cp (__dynamic_cast, std::bad_cast). */
#pragma exceptions on
#include "types.h"
#include "game/heap.h"

typedef struct TypeId {
    const char* name;
    struct RTTIBaseDesc* bases;
} TypeId;

typedef struct RTTIBaseDesc {
    TypeId* type;
    s32 offset;
} RTTIBaseDesc;

/* the record in front of a virtual base (its offset has the top bit set): `count` RTTIBaseDescs of that base follow it */
typedef struct RTTIVirtualBase {
    TypeId* type;
    s32 offset;
    s32 count;
} RTTIVirtualBase;

typedef struct RTTIVTableHeader {
    TypeId* type;
    s32 offset;
} RTTIVTableHeader;

typedef struct Exception {
    void* vtbl;
} Exception;

extern "C" {
extern u8 __vt__Q23std9exception[];
void* __dt__Q23std8bad_castFv(void*, s16);
const char* what__Q23std8bad_castCFv(void* this_);
void __throw(const char* throwtype, void* location, void* dtor);
}

extern "C" const char String__std_exception_std_bad_cast[] = "!std::exception!!std::bad_cast!!";
extern "C" const char String__std_exception__2[] = "std::exception";
extern "C" const char String__std_bad_cast[] = "std::bad_cast";
extern "C" const char String__bad_cast[12] = "bad_cast"; /* padded to the 8-aligned end of the file */

extern "C" void* __RTTI__Q23std9exception_805DC860[2] = { (void*)String__std_exception__2, 0 };
extern "C" void* std_bad_cast_RttiBases[3] = { __RTTI__Q23std9exception_805DC860, 0, 0 };
extern "C" void* __RTTI__Q23std8bad_cast[2] = { (void*)String__std_bad_cast, std_bad_cast_RttiBases };
extern "C" void* __vt__Q23std8bad_cast[5] = {
    __RTTI__Q23std8bad_cast, 0, (void*)__dt__Q23std8bad_castFv, (void*)what__Q23std8bad_castCFv, 0,
};

static inline int rtti_strcmp(const char* a, const char* b) {
    for (; *a == *b; a++, b++) {
        if (*a == 0) {
            return 0;
        }
    }
    return *(u8*)a - *(u8*)b;
}

extern "C" void* __dynamic_cast(void* ptr, s32 vfoffset, TypeId* desttype, TypeId* srctype, s16 isref) {
    RTTIVTableHeader* vtab;
    RTTIBaseDesc* base;
    RTTIBaseDesc* sub;
    s32 count;
    Exception exc;

    if (ptr == NULL) {
        return NULL;
    }

    vtab = *(RTTIVTableHeader**)((char*)ptr + vfoffset);
    if (vtab->type != NULL) {
        ptr = (char*)ptr + vtab->offset;
        if (desttype == NULL || rtti_strcmp(vtab->type->name, desttype->name) == 0) {
            return ptr;
        }
        if ((base = vtab->type->bases) != NULL) {
            for (; base->type != NULL; base++) {
                if (base->offset & 0x80000000) {
                    count = ((RTTIVirtualBase*)base)->count;
                    if (vtab->offset + (base->offset & 0x7FFFFFFF) == 0 && rtti_strcmp(base->type->name, desttype->name) == 0) {
                        for (sub = (RTTIBaseDesc*)((RTTIVirtualBase*)base + 1); count > 0; count--, sub++) {
                            if (vtab->offset + sub->offset == 0 && rtti_strcmp(sub->type->name, srctype->name) == 0) {
                                return (char*)ptr + sub->offset;
                            }
                        }
                        break;
                    }
                    base = (RTTIBaseDesc*)((RTTIVirtualBase*)base + 1);
                    base += count - 1;
                } else {
                    if (rtti_strcmp(base->type->name, desttype->name) == 0) {
                        return (char*)ptr + base->offset;
                    }
                }
            }
        }
    }

    if (isref) {
        exc.vtbl = __vt__Q23std9exception;
        exc.vtbl = __vt__Q23std8bad_cast;
        __throw(String__std_exception_std_bad_cast, &exc, (void*)__dt__Q23std8bad_castFv);
    }
    return NULL;
}

/* std::bad_cast::~bad_cast */
extern "C" void* __dt__Q23std8bad_castFv(void* p, s16 flag) {
    void** this_ = (void**)p;
    if (this_ != NULL) {
        *this_ = __vt__Q23std8bad_cast;
        if (this_ != NULL) {
            *this_ = __vt__Q23std9exception;
        }
        if (flag > 0) {
            operator delete(this_);
        }
    }
    return this_;
}

/* std::bad_cast::what */
extern "C" const char* what__Q23std8bad_castCFv(void* this_) {
    return String__bad_cast;
}
