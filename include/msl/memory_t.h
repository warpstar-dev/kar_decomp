#ifndef _MSL_MEMORY_T_H_
#define _MSL_MEMORY_T_H_

/*
 * MSL C++ <memory> and <msl_utility>: std::allocator<T> on the main heap, and __compressed_pair, which keeps an empty first member
 * (an allocator, a compare) as a base.
 */

#include "types.h"
#include "msl/ansi_files.h"
#include "msl/new.h"
#include "msl/stdio.h"
#include "msl/stdlib.h"
#include "game/heap.h"

extern "C++" {
namespace std {

template <class T>
class allocator {
public:
    template <class U>
    struct rebind {
        typedef allocator<U> other;
    };
    allocator() {}
    template <class U>
    allocator(const allocator<U>&) {}
    void construct(T* p, const T& v) { new (p) T(v); }
    void destroy(T* p) { p->~T(); }
    T* allocate(u32 n)
    {
        T* p = (T*)::operator new(n * sizeof(T));
        if (p == 0) {
            fprintf(&__files[2], "Memory allocation failure");
            abort();
        }
        return p;
    }
    void deallocate(T* p, u32 n) { ::operator delete(p); }
};

template <class T1, class T2>
class __compressed_pair_imp : private T1 {
public:
    __compressed_pair_imp() {}
    explicit __compressed_pair_imp(T2 b) : second_(b) {}
    explicit __compressed_pair_imp(const T1& a) : T1(a) {}
    __compressed_pair_imp(const T1& a, T2 b) : T1(a), second_(b) {}
    T1& first() { return *this; }
    const T1& first() const { return *this; }
    T2& second()
    {
        T2& r = second_;                            /* one step more than game/a2d_objlist.h's: seen in TuningDB_Load */
        return r;
    }
    const T2& second() const { return second_; }
    T2 second_;
};

template <class T1, class T2>
class __compressed_pair : public __compressed_pair_imp<T1, T2> {
    typedef __compressed_pair_imp<T1, T2> base;
public:
    __compressed_pair() {}
    explicit __compressed_pair(T2 b) : base(b) {}
    explicit __compressed_pair(const T1& a) : base(a) {}
    __compressed_pair(const T1& a, T2 b) : base(a, b) {}
};

}
}

#endif
