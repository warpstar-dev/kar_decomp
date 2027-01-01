#include "msl/stddef.h"
#include "msl/stdlib.h"

typedef int (*_compare_function)(const void*, const void*);

void* bsearch(const void* key, const void* base, size_t num, size_t size, _compare_function compare) {
    size_t l, r, m;
    const char* p;
    int cmp;

    if (!key || !base || !num || !size || !compare)
        return 0;
    p = base;
    cmp = compare(key, p);
    if (cmp == 0)
        return (void*)p;
    if (cmp < 0)
        return 0;
    l = 1;
    r = num - 1;
    while (l <= r) {
        m = (l + r) / 2;
        p = (const char*)base + size * m;
        cmp = compare(key, p);
        if (cmp == 0)
            return (void*)p;
        if (cmp < 0)
            r = m - 1;
        else
            l = m + 1;
    }
    return 0;
}
