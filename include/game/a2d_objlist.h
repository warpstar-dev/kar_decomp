#ifndef _GAME_A2D_OBJLIST_H_
#define _GAME_A2D_OBJLIST_H_

/*
 * The list of an object manager (X::Item, X::Mine, .. of KirbyMgr's managers, the courses' bombs and blade shards, the Stardust
 * particles): ObjList<T, N>, MSL's std::list (msl/list_t.h) over PoolAllocator<T, N>. Its N nodes come from a pool that the list's
 * node allocator makes and owns.
 *
 *   NodePool<U, N>       N slots of the size of U. The free ones form a chain by index: a free slot's first word is the next free
 *                        slot's index (-1 ends the chain). `instance` is the one pool of its kind, where the allocators take their
 *                        slots (game/a2d_race2d.cpp has the instance words of all pools).
 *   PoolAllocator<T, N>  a default one has no pool; the one converted from the allocator of another type (the list makes its node
 *                        allocator from the value allocator) has a new pool. So the value allocator's word stays 0.
 *
 * The class names are not known; the members and their nesting come from the code.
 */

#include "types.h"
#include "game/heap.h"
#include "game/kar_cpp.h"
#include "msl/list_t.h"
#include "msl/new.h"

extern "C++" {
template <class U, int N>
class NodePool {
public:
    union Slot {
        s32 next;                                   /* free: the next free slot's index */
        u8 object[sizeof(U)];                       /* in use */
    };
    NodePool();
    ~NodePool() { instance = 0; }
    void* alloc();
    void free(void* p);

    Slot slots[N];
    s32 firstFree;                                  /* the first free slot's index */
    s32 count;                                      /* free slots */

    static NodePool* instance;
};

template <class U, int N>
NodePool<U, N>::NodePool()
{
    u32 i;
    firstFree = 0;
    instance = this;
    for (i = 0; i < N - 1; i++) {
        slots[i].next = i + 1;
    }
    slots[i].next = -1;
    count = N;
}

template <class U, int N>
void* NodePool<U, N>::alloc()
{
    Slot* e = &slots[firstFree];
    firstFree = e->next;
    count--;
    return e;
}

template <class U, int N>
void NodePool<U, N>::free(void* p)
{
    Slot* e = (Slot*)p;
    e->next = firstFree;
    firstFree = ((u32)e - (u32)this) / sizeof(Slot);
    count++;
}

template <class T, int N>
class PoolAllocator {
public:
    typedef NodePool<T, N> Pool;
    template <class U>
    struct rebind {
        typedef PoolAllocator<U, N> other;
    };
    PoolAllocator() {}
    PoolAllocator(const PoolAllocator& o) : pool(o.pool.release()) {}
    template <class U>
    PoolAllocator(const PoolAllocator<U, N>&) { pool = kar::auto_ptr<Pool>(new Pool); }
    void construct(T* p, const T& v) { new (p) T(v); }
    void destroy(T* p) { p->~T(); }
    T* allocate(u32) { return (T*)Pool::instance->alloc(); }
    void deallocate(T* p, u32) { Pool::instance->free(p); }

    mutable kar::auto_ptr<Pool> pool;               /* a copy takes the pool over */
};

namespace std {
/* PoolAllocator has a member, so the pair holds it as one (msl/memory_t.h's form derives from an empty allocator) */
template <class T, int N, class T2>
class __compressed_pair_imp<PoolAllocator<T, N>, T2> {
public:
    __compressed_pair_imp() {}
    explicit __compressed_pair_imp(T2 b) : second_(b) {}
    explicit __compressed_pair_imp(const PoolAllocator<T, N>& a) : first_(a) {}
    __compressed_pair_imp(const PoolAllocator<T, N>& a, T2 b) : first_(a), second_(b) {}
    PoolAllocator<T, N>& first() { return first_; }
    const PoolAllocator<T, N>& first() const { return first_; }
    T2& second() { return second_; }
    const T2& second() const { return second_; }

    PoolAllocator<T, N> first_;
    T2 second_;
};
}

/* a manager's list: one class level over std::list (its dtor tests `this` once more) */
template <class T, int N>
class ObjList : public std::list<T, PoolAllocator<T, N> > {
};
}

#endif
