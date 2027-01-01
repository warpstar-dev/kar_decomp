#ifndef _GAME_A2D_MGROBJLIST_H_
#define _GAME_A2D_MGROBJLIST_H_

/* The object managers' pooled list, split out of game/a2d_base.h (which includes it) so that game/a2d_itemmgr.h,
 * which a2d_base.h includes before it, can hold ItemMgr's list too. */

#include "types.h"

/*
 * The object managers: X : Singleton<X> (RTTI; one virtual slot, the dtor) that keep their live objects
 * (X::Item / X::Chick / X::Mine ...) in a list member at +0x4 (ItemMgr: +0x10). The list is a per-T instantiation: its two
 * buffers come from per-T pools whose .sbss "in use" words the list's dtor clears (e.g. ChickMgr's
 * list dtor: erase the nodes, then free buf8 and buf0). ChickMgr's ctor
 * (ChickMgr::ChickMgr) also loads a 0x14-byte archive object and keeps its root at +0x18.
 * The courses with bombs or pieces (BG0000, BG4000, BGA000) have the real list, game/a2d_objlist.h.
 */
#include "game/kar_list.h"
#include "msl/list_t.h"
typedef std::__list_node_base MgrObjListNode;

typedef struct MgrObjList {
    void* buf0;
    u32 count;              /* live entries (0 from the list ctor; the push paths test capacity - count:
                               EmberMgr_AddEmber 0x40, CpuObstacleHandle_SetPos 32) */
    void* buf8;
    MgrObjListNode head;    /* sentinel: the list is head.next .. &head */
} MgrObjList;

#include "game/kar_cpp.h"
extern "C++" {
/* the list with its members: MSL's std::list of T over a pool allocator (its name is not known), the nodes from T's node pool in buf8
 * (game/a2d_nodepool.h). The files with the instances have the bodies: game/a2d_bga000.cpp, game/a2d_gameobjdtors.h. */
template <class T>
struct PooledList : MgrObjList {
    void remove_if(kar::mem_fun_ref_t<bool, T> pred);
    ListIt erase(ListIt first, ListIt last);
    ListIt insert(ListIt pos, const T& v);
    PooledList();
    ~PooledList();
    void clear()
    {
        ListNode* h = &head;
        erase(ListIt(h->next), ListIt(h));
    }
    void push_back(const T& v) { insert(ListIt(&head), v); }
};
}

/* the managers' list dtors, called with -1 from the manager's dtor (flag > 0 would also free the list) */
extern "C" {
/* the bomb lists' ctors (the node pool into buf8) */
}
/* MineMgr's list erase(first, last), for its dtor and its remove_if */

#endif
