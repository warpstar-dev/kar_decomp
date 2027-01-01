#ifndef _GAME_A2D_NODEPOOL_H_
#define _GAME_A2D_NODEPOOL_H_

/*
 * The node pools behind the object managers' lists (game/a2d_mgrobjlist.h MgrObjList::buf8) and the courses' bomb lists: N slots
 * the size of a kar::list_node<T>. The free slots form a chain by index: a free slot's first word is the next free slot's index
 * (-1 ends the chain). Each pool's ctor threads the chain and publishes the pool in its instance word,
 * deleting the pool clears that word again; X_NodeAlloc takes the head of the chain, X_NodeFree puts a slot back. No vtable, no
 * RTTI.
 *
 *   NODE_POOL(MineMgr_Pool, MineMgr::Mine, 32)       declares the pool struct MineMgr_Pool, its instance word and its ctor; the
 *                                                    pools are declared with their node classes (a2d_effector.h, ..)
 *   newNodePool<ChickMgr_Pool, ChickMgr_Pool_ctor>() the list ctors' `new ChickMgr_Pool`
 */

#include "types.h"

#include "game/heap.h"
#include "game/kar_cpp.h"
#include "game/a2d_mgrobjlist.h"

template <class T, int N>
struct OldNodePool {
    struct Slot {
        s32 next;                                   /* free: the next free slot's index */
        u8 pad4[sizeof(kar::list_node<T>) - 4];
    };
    Slot slots[N];
    s32 free;                                       /* the first free slot's index */
    s32 count;                                      /* free slots */

    Slot* alloc()
    {
        Slot* e = &slots[free];
        free = e->next;
        count--;
        return e;
    }
    /* a list node goes back to the pool: its storage is a slot again */
    void release(ListNode* n)
    {
        Slot* e = (Slot*)n;
        e->next = free;
        free = ((u32)e - (u32)this) / sizeof(Slot);
        count++;
    }
    /* a slot in use holds a list node */
    static kar::list_node<T>* node(Slot* s) { return (kar::list_node<T>*)s; }
};

/* the pool of the lists of T */
template <class T> struct NodePoolOf;

#define NODE_POOL(P, T, N)                          \
    struct P;                                       \
    extern "C" P* P##_instance;                     \
    struct P : OldNodePool<T, N> {                     \
        ~P() { P##_instance = 0; }                  \
        static P*& instance() { return P##_instance; } \
    };                                              \
    template <> struct NodePoolOf<T> {              \
        typedef P type;                             \
    };                                              \
    extern "C" P* P##_ctor(P* self);

template <class P, P* (*ctor)(P*)>
inline P* newNodePool()
{
    P* p = (P*)::operator new(sizeof(P));
    if (p != NULL) {
        p = ctor(p);
    }
    return p;
}

/* a node pool's ctor (threads the free chain through all slots and publishes the pool), alloc and free */
template <class P> P* initPool(P* p);
template <class P> typename P::Slot* allocNode(P* p);
template <class P> void freeNode(P* p, ListNode* n);

/* the pooled lists' insert(): the guard over the new node, {&the list's pool (MgrObjList::buf8), node}; it gives the node back
 * unless the insert linked it in (n = 0) */
struct NodePoolGuard {
    void* pool;
    ListNode* n;
};

/* The insert of a manager's list over its pool class P. A file that has the instances gives each P its overloads of nodePool (the
 * pool) and freeNode, and the body of allocNode (game/tu_802FE890.cpp). */

/* insert's guard over the new node: gives it back to the pool unless the insert linked it in */
template <class P>
struct NodeHolder : NodePoolGuard {
    ~NodeHolder()
    {
        if (n != 0) {
            freeNode((P*)0);
        }
    }
};

/* std::list's members for a manager's MgrObjList of T in the pool P */
template <class T, class P>
struct PoolList {
    static ListIt insert(MgrObjList* l, ListIt pos, const T& v);
    static void push_back(MgrObjList* l, const T& v) { insert(l, ListIt(&l->head), v); }
};

template <class T, class P>
ListIt PoolList<T, P>::insert(MgrObjList* l, ListIt pos, const T& v)
{
    kar::list_node<T>* n = P::node(allocNode(nodePool((P*)0)));
    NodeHolder<P> g;
    g.pool = &l->buf8;
    g.n = n;
    new (&n->data) T(v);
    ListNode* q = pos.n;
    ListNode* r = g.n;
    g.n = 0;
    q->prev->next = r;
    r->prev = q->prev;
    q->prev = r;
    r->next = q;
    l->count++;
    return ListIt(r);
}

/* the same guard with its dtor, one class per pool: NODE_POOL_HOLDER(ChickHolder, ChickMgr_Pool, ChickMgr_NodeFree) */
#define NODE_POOL_HOLDER(H, P, FREE)                \
    struct H {                                      \
        void* pool;                                 \
        ListNode* n;                                \
        ~H()                                        \
        {                                           \
            if (n != 0) {                           \
                FREE(P##_instance, n);              \
            }                                       \
        }                                           \
    };

#endif
