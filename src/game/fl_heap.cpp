/* Heap (game/heap.h): the ring of HeapBlocks: constructor, allocation, dump */
#include "types.h"
#include "game/heap.h"
#include "dolphin/os/OSError.h"

Heap::Heap(u32 start, u32 end) : align(0), forward(0), fill(0), fillValue(0), count(0), id(1), x18(0), x1C(0)
{
    mainHeap = this;
    count = 0;
    x18 = 0;
    x1C = 0;
    start = (start + 0x1F) & ~0x1F;
    end = (end + 0x1F) & ~0x1F;
    HeapBlock* p = (HeapBlock*)start;
    top = new ((void*)start) HeapBlock(0, p + 1, 1, 1);
    back = new (top + 1) HeapBlock(top, (HeapBlock*)(end - 8), 0, 0);
    new (back->next()) HeapBlock(back, top, 1, 1);
}

void* Heap::Alloc(u32 size)
{
    if (size == 0) return (void*)-1;
    size = (size + 3) & ~3;
    u32* p = 0;
    if (forward) {
        for (HeapBlock* b = top->next(); b->next() != top;) {
            if (!b->isFree() && b->isForward() != 1) break;
            p = (u32*)b->AllocForward(size, align, id);
            HeapBlock* n = b->prev()->next();
            if (p != 0) {
                if (n == back) back = n->next();
                break;
            }
            b = n->next();
        }
    } else {
        p = (u32*)back->AllocBackward(size, align, id);
    }
    if (p == 0) Dump();
    count++;
    if (fill) {
        u32 n = size >> 2;
        for (u32 i = 0; i < n; i++) p[i] = fillValue;
    }
    return p;
}

void Heap::Dump() const
{
    OSReport("TOP = %08x\n", top);
    HeapBlock* t = top;
    for (HeapBlock* b = t->next(); b->next() != t; b = b->next()) {
        if (!b->isFree()) {
            OSReport("%08x : SIZE = %08x : ID = %2d : %s\n", b, (u8*)b->next() - (u8*)b, b->id(), b->isForward() == 1 ? "Forward" : "Backward");
        } else {
            OSReport("--- FREE BLOCK(%08x) ---\n", (u8*)b->next() - (u8*)b);
        }
    }
    OSReport("FREE BACK = %08x\n", back);
}

HeapBlock::HeapBlock(HeapBlock* prev, HeapBlock* next, u32 id, u8 forward)
{
    setPrev(prev);
    setNext(next);
    setId(id);
    setForward(forward);
    if (prev) prev->setNext(this);
    if (next) next->setPrev(this);
}

void* HeapBlock::AllocForward(u32 size, u8 align, u32 id)
{
    if (isFree()) {
        u8* d = data();
        if (align) d = (u8*)(((u32)d + 0x1F) & ~0x1F);
        HeapBlock* n = next();
        if (size <= (u32)((u8*)n - d)) {
            HeapBlock* h = new (d - 8) HeapBlock(prev(), n, id, 1);
            n = h->next();
            if ((u32)((u8*)n - d) - size >= 0x20) new (d + size) HeapBlock(h, n, 0, 0);
            return d;
        }
    }
    return 0;
}

void* HeapBlock::AllocBackward(u32 size, u8 align, u32 id)
{
    if (isFree()) {
        u8* end = (u8*)next();
        u8* p = end - size;
        if (align) p = (u8*)((u32)p & ~0x1F);
        if (data() <= p) {
            if ((u32)(p - data()) >= 0x20) {
                new (p - 8) HeapBlock(this, (HeapBlock*)end, id, 0);
            } else {
                setId(id);
                setForward(0);
            }
            return p;
        }
    }
    return 0;
}

void* operator new(u32 size) { return mainHeap->Alloc(size); }

void* operator new[](u32 size) { return mainHeap->Alloc(size); }

inline HeapBlock::~HeapBlock()
{
    setId(0);
    if (next()->isFree()) {
        next()->next()->setPrev(this);
        setNext(next()->next());
    }
    if (prev()->isFree()) {
        prev()->setNext(next());
        next()->setPrev(prev());
    }
}

inline void Heap::Free(void* p)
{
    if (p == (void*)-1) {
        return;
    }
    HeapBlock* b = (HeapBlock*)p - 1;
    if (b->next() == back) {
        back = b->prev()->isFree() ? b->prev() : b;
    }
    b->~HeapBlock();
    count--;
}

void operator delete(void* p) { mainHeap->Free(p); }
