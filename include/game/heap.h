#ifndef GAME_HEAP_H
#define GAME_HEAP_H

/*
 * The main heap of the a2d framework (0x8038C47C..0x8038CCAC): a ring of blocks in address order, with the global operator new,
 * new[] and delete on it. The class names are ours: the game keeps no name of them. Read from the ctor, Alloc and Dump ("TOP = ",
 * "FREE BACK = ", "SIZE = .. ID = .. %s" Forward / Backward) and the flag guards of the DVD loader (__ct__7DVDDataFPcPv: align on,
 * forward off while it loads) and of SharedCollDObjDesc / RomFont (forward or align on around their allocations).
 */

#include "types.h"
#include "msl/new.h"

/* the 8-byte header ahead of every block: the pointers to its neighbours (30 bits each: they are word-aligned), the id (0 = free)
 * and the side it was allocated from. The second pointer lies across the two words. */
struct HeapBlock {
    u32 w0;                 /* prev (bits 31..2) | next bits 31..30 (bits 1..0) */
    u32 w1;                 /* next bits 29..2 (bits 31..4) | id (bits 3..1) | forward (bit 0) */

    HeapBlock(HeapBlock* prev, HeapBlock* next, u32 id, u8 forward); /* links itself between prev and next (either may be 0) */
    ~HeapBlock();           /* free: merges with free neighbours (Heap::Free) */

    HeapBlock* prev() { return (HeapBlock*)(w0 & ~3); }
    HeapBlock* next() { return (HeapBlock*)(w0 << 30 | (w1 >> 2 & 0x3FFFFFFC)); }
    u32 id() const { return w1 >> 1 & 7; }
    u32 isForward() const { return w1 & 1; }
    bool isFree() const { return id() == 0; }
    u8* data() { return (u8*)(this + 1); }
    void setPrev(HeapBlock* b) { w0 = ((u32)b & ~3) | (w0 & 3); }
    void setNext(HeapBlock* b)
    {
        w0 = ((u32)b >> 30) | (w0 & ~3);
        w1 = ((u32)b << 2 & ~0xF) | (w1 & 0xF);
    }
    void setId(u32 id) { w1 = (id << 1 & 0xE) | (w1 & ~0xE); }
    void setForward(bool forward) { w1 = (w1 & ~1) | forward; }

    /* size bytes of this block, if it is free and large enough: from its start (the rest becomes a free block behind) or from its end */
    void* AllocForward(u32 size, u8 align, u32 id);
    void* AllocBackward(u32 size, u8 align, u32 id);
};

struct Heap {
    HeapBlock* top;         /* 0x00 the ring's sentinel */
    HeapBlock* back;        /* 0x04 the free block backward allocations split */
    u8 align;               /* 0x08 32-byte aligned blocks */
    u8 forward;             /* 0x09 first fit from the front (else from `back`) */
    u8 fill;                /* 0x0A fill new blocks with fillValue */
    u32 fillValue;          /* 0x0C */
    s32 count;              /* 0x10 live blocks */
    s32 id;                 /* 0x14 the id new blocks get */
    u32 x18;                /* 0x18 the ctor clears both, nothing else uses them */
    u32 x1C;

    Heap(u32 start, u32 end);   /* over [start, end]; becomes mainHeap */
    ~Heap();
    void* Alloc(u32 size);
    void Dump() const;
    void Free(void* p);
};                          /* 0x20 */

extern "C" Heap* mainHeap;

/* reports the heap when blocks are left */
inline Heap::~Heap()
{
    mainHeap = 0;
    if (top->next()->next()->next() != top) {
        Dump();
    }
}

#endif
