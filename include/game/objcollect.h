#ifndef _GAME_OBJCOLLECT_H_
#define _GAME_OBJCOLLECT_H_


/*
 * ObjCollect<T>: the intrusive "collect every live T" list base of the a2d / scene C++ layer
 * (class name from the CW RTTI descriptor of each vtable; e.g. vtable
 * 804BC15C = "ObjCollect<Window>", 804BDF2C = "ObjCollect<EffectHandle>", 804BE0C4 =
 * "ObjCollect<SoundHandle>"). It sits at offset 0 of the collected class (Window, EffectHandle,
 * SoundHandle, CollSphere, ModelEffect, GameScript, KirbyHandle, ... see the RTTI base lists),
 * so its 0xC bytes are the first members of every such object.
 *
 * Each instantiation T has its own static list, three consecutive small-data words
 * (count, head, tail; e.g. ObjCollect<Window>: 805DDAA8 / 805DDAAC / 805DDAB0, the
 * selection-mode items: 805DDA9C / 805DDAA0 / 805DDAA4).
 *
 * Virtual slots (one out-of-line copy per T, isLinked__28ObjCollect<Q26Window6Handle>CFv ..):
 *   +0x08  ~ObjCollect()            sets the vtable, calls the +0x1C slot
 *   +0x0C  s32 (prev || next || head == this)   "is linked"
 *   +0x10  calls the +0x18 slot
 *   +0x14  push at head             (next = head; head->prev = this; head = this; count++)
 *   +0x18  push at tail             (prev = tail; tail->next = this; tail = this; count++)
 *   +0x1C  unlink                   (fix head/tail, prev = next = NULL, count--)
 *   +0x20  dynamic_cast<T*>(prev)
 *   +0x24  dynamic_cast<T*>(next)
 */
typedef struct ObjCollectNode {
    void* vt;
    struct ObjCollectNode* prev;
    struct ObjCollectNode* next;
} ObjCollectNode;


#include "game/singleton.h"
/* The template itself (see game/singleton.h). Its members are inline: every file that builds or destroys a T makes its own copy of
 * them and of the table, and the linker keeps the first. */
template <class T>
class ObjCollect {
public:
    ObjCollect() : prev(0), next(0) { link(); }
    virtual ~ObjCollect() { unlink(); }     /* +0x08 */
    virtual s32 isLinked() const;           /* +0x0C */
    virtual void link() { pushTail(); }     /* +0x10 */
    virtual void pushHead();                /* +0x14 */
    virtual void pushTail();                /* +0x18 */
    virtual void unlink();                  /* +0x1C */
    virtual T* prevT() const { return dynamic_cast<T*>(prev); } /* +0x20 */
    virtual T* nextT() const { return dynamic_cast<T*>(next); } /* +0x24 */

    ObjCollect<T>* prev;
    ObjCollect<T>* next;
    static u32 count;                       /* the list of the live objects */
    static ObjCollect<T>* head;
    static ObjCollect<T>* tail;
};

template <class T>
s32 ObjCollect<T>::isLinked() const
{
    s32 r = 0;
    if (prev != 0 || next != 0 || head == this)
        r = 1;
    return r;
}

template <class T>
void ObjCollect<T>::pushHead()
{
    ObjCollect<T>* h = head;
    if (h != NULL) {
        next = h;
        head->prev = this;
        head = this;
    } else {
        tail = this;
        head = this;
    }
    count++;
}

template <class T>
void ObjCollect<T>::pushTail()
{
    if (head != 0) {
        prev = tail;
        tail->next = this;
        tail = this;
    } else {
        tail = this;
        head = this;
    }
    count++;
}

template <class T>
void ObjCollect<T>::unlink()
{
    ObjCollect<T>* p;
    if ((p = prev) == 0) {
        if ((head = next) != 0)
            head->prev = 0;
    } else
        p->next = next;
    if ((p = next) == 0) {
        if ((tail = prev) != 0)
            tail->next = 0;
    } else
        p->prev = prev;
    prev = next = 0;
    count--;
}

#endif
