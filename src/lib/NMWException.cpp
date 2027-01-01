/* MSL C++ runtime: NMWException.cp (std::exception, array new/delete
 * helpers, terminate/unexpected handlers). */
#pragma exceptions on
#pragma defer_codegen on
#include "types.h"
#include "game/heap.h"
#include "msl/stdlib.h"

typedef void (*ConstructorDestructor)(void*, short);
typedef void (*handler_t)(void);

extern "C" {
void** __dt__Q23std9exceptionFv(void** this_, s16 flag);
const char* what__Q23std9exceptionCFv(void* this_);
void duhandler__3stdFv(void);
void terminate__3stdFv(void);
}

extern "C" const char String__std_exception[] = "std::exception";
extern "C" const char String__exception[16] = "exception"; /* padded: the next file's rodata is 8-aligned */

extern "C" void* __RTTI__Q23std9exception_805DC850[2] = { (void*)String__std_exception, 0 };
extern "C" void* __vt__Q23std9exception[4] = {
    __RTTI__Q23std9exception_805DC850, 0, (void*)__dt__Q23std9exceptionFv, (void*)what__Q23std9exceptionCFv,
};
extern "C" void dthandler__3stdFv(void) {
    abort();
}

extern "C" handler_t thandler__3std = dthandler__3stdFv;
extern "C" handler_t uhandler__3std = duhandler__3stdFv;

inline void my_delete(void* p) throw() {
    if (p) {
        free(p);
    }
}

class __partial_array_destructor {
private:
    void* p;
    u32 size;
    u32 n;
    ConstructorDestructor dtor;

public:
    u32 i;
    __partial_array_destructor(void* array, u32 elementsize, u32 nelements, ConstructorDestructor destructor) {
        p = array;
        size = elementsize;
        n = nelements;
        dtor = destructor;
        i = nelements;
    }
    ~__partial_array_destructor() {
        char* ptr;
        if (i < n && dtor) {
            for (ptr = (char*)p + size * i; i > 0; i--) {
                ptr -= size;
                dtor(ptr, -1);
            }
        }
    }
};

/* dthandler */

extern "C" void duhandler__3stdFv(void) {
    terminate__3stdFv();
}

/* duhandler */

extern "C" void terminate__3stdFv(void) {
    thandler__3std();
}

/* std::terminate */

extern "C" void unexpected__3stdFv(void) {
    uhandler__3std();
}

/* std::unexpected */

extern "C" int __throw_catch_compare(const char* throwtype, const char* catchtype, long* offset_result) {
    const char *cptr1, *cptr2;

    *offset_result = 0;
    if ((cptr2 = catchtype) == 0) {
        return 1;
    }
    cptr1 = throwtype;

    if (*cptr2 == 'P') {
        cptr2++;
        if (*cptr2 == 'C')
            cptr2++;
        if (*cptr2 == 'V')
            cptr2++;
        if (*cptr2 == 'v') {
            if (*cptr1 == 'P' || *cptr1 == '*') {
                return 1;
            }
        }
        cptr2 = catchtype;
    }

    switch (*cptr1) {
    case '*':
    case '!':
        if (*cptr1++ != *cptr2++)
            return 0;
        for (;;) {
            if (*cptr1 == *cptr2++) {
                if (*cptr1++ == '!') {
                    long offset;

                    for (offset = 0; *cptr1 != '!';) {
                        offset = offset * 10 + *cptr1++ - '0';
                    }
                    *offset_result = offset;
                    return 1;
                }
            } else {
                while (*cptr1++ != '!') {}
                while (*cptr1++ != '!') {}
                if (*cptr1 == 0)
                    return 0;

                cptr2 = catchtype + 1;
            }
        }
        return 0;
    }

    while ((*cptr1 == 'P' || *cptr1 == 'R') && *cptr1 == *cptr2) {
        cptr1++;
        cptr2++;

        if (*cptr2 == 'C') {
            if (*cptr1 == 'C')
                cptr1++;
            cptr2++;
        }
        if (*cptr1 == 'C')
            return 0;

        if (*cptr2 == 'V') {
            if (*cptr1 == 'V')
                cptr1++;
            cptr2++;
        }
        if (*cptr1 == 'V')
            return 0;
    }

    for (; *cptr1 == *cptr2; cptr1++, cptr2++) {
        if (*cptr1 == 0)
            return 1;
    }

    return 0;
}

extern "C" void __construct_array(void* block, ConstructorDestructor ctor, ConstructorDestructor dtor, u32 size, u32 n) {
    __partial_array_destructor pad(block, size, n, dtor);
    char* p;
    for (pad.i = 0, p = (char*)block; pad.i < n; pad.i++, p += size) {
        ctor(p, 1);
    }
}

extern "C" void __destroy_arr(void* block, ConstructorDestructor dtor, u32 size, u32 n) {
    char* p;
    for (p = (char*)block + size * n; n > 0; n--) {
        p -= size;
        dtor(p, -1);
    }
}

extern "C" const char* what__Q23std9exceptionCFv(void* this_) {
    return String__exception;
}

/* std::exception::what */

extern "C" void** __dt__Q23std9exceptionFv(void** this_, s16 flag) {
    if (this_ != NULL) {
        *this_ = __vt__Q23std9exception;
        if (flag > 0) {
            my_delete(this_);
        }
    }
    return this_;
}

/* std::exception::~exception */
