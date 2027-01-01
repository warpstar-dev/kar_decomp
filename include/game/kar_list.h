#ifndef _GAME_KAR_LIST_H_
#define _GAME_KAR_LIST_H_

/*
 * MSL-style circular doubly linked list pieces of the a2d object managers (0x8028E000-0x80390000: the Manager dtors and
 * their outlined erase(list, first, last) helpers). Include AFTER "types.h" and `#pragma cplusplus on`.
 *
 *   ListNode   {prev, next}: the list's own sentinel node (`hdr`) and every element's link
 *   ListIt     iterator passed and returned by value: the erase helpers take (list, first, last)
 *              as `ListIt(hdr.next), ListIt(&hdr)` (14 per-file Node/It copies folded in; the
 *              uninitialised default ctor of the out-parameter copies)
 *   ListCIt    its const form
 */
struct ListNode {
    ListNode* prev;
    ListNode* next;
};

struct ListIt {
    ListNode* n;
    ListIt() {}
    ListIt(ListNode* p) : n(p) {}
    ListIt(const ListIt& o) : n(o.n) {}
    ListIt& operator++()
    {
        n = n->next;
        return *this;
    }
};

/* the const iterator (a const list's begin / end, the range insert's two arguments): no copy ctor of its own */
struct ListCIt {
    ListNode* n;
    ListCIt() {}
    ListCIt(ListNode* p) : n(p) {}
};


/*
 * MSL std::list<T> as the KAR game code instantiates it in the files whose instances are still written out
 * by hand (the real templates are msl/list_t.h).  Every copy has the
 * same layout, so the per-file Node / It / List / Holder views fold into these:
 *   kar::list_node<T>   ListNode {prev, next} + the payload at 0x8 (MSL's __node)
 *   kar::list<T>        {0x0 size, 0x4 hdr}: the sentinel is held in the object; the init helper sets
 *                       size = 0 and links hdr to itself, erase / insert keep size up to date
 *   kar::list_holder    insert's guard over the new node ({list hdr, node}): frees the node unless the
 *                       insert released it (n = 0) after linking it in
 */
namespace kar {

template <class T> struct list_node : ListNode {
    T data;
};

template <class T> struct list {
    u32 size;
    ListNode hdr;
    ListIt begin() { return ListIt(hdr.next); }
    ListIt end() { return ListIt(&hdr); }
};

struct list_holder {
    ListNode* hdr;
    ListNode* n;
    ~list_holder()
    {
        if (n != 0) {
            ::operator delete(n);
        }
    }
};

} /* namespace kar */

#endif
