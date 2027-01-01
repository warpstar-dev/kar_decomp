#ifndef _GAME_KAR_VECTOR_H_
#define _GAME_KAR_VECTOR_H_

/*
 * The heap-guard / vector kit of the KAR geometry and collision builders
 * (0x80310000-0x80390000: Course_Update, RouteEM_BuildTree, CollDObjDesc's ctor, ...).
 * Include AFTER "types.h", "game/heap.h" and `#pragma cplusplus on`.
 *
 *   operator new         heap new: `new T` gives the null-checked inline ctor
 *                        (bl __nw__FUl; mr. rX,r3; beq)
 *   HeapGuard            RAII save/set/restore of the main heap's `forward` byte (0x9)
 *   HeapAlignGuard       the same for its `align` byte (32-byte alignment)
 *                        (lbz r3,9(heap); stb r3,SLOT(r1); stb 1,9(heap) ...
 *                        lbz r0,SLOT(r1); stb r0,9(heap)) around a build
 *   HeapFillGuard        the same for its `fill` byte (new blocks get the fill pattern)
 *   Vector<T>            MSL-style vector {cap, size, data}; the default ctor
 *                        zeroes all three words (stw 0 x3)
 */

struct HeapGuard {
    u8 v;
    HeapGuard() { v = mainHeap->forward; mainHeap->forward = 1; }
    HeapGuard(u8 nv) { v = mainHeap->forward; mainHeap->forward = nv; }
    ~HeapGuard() { mainHeap->forward = v; }
};
struct HeapFillGuard {
    u8 v;
    HeapFillGuard() { v = mainHeap->fill; mainHeap->fill = 1; }
    ~HeapFillGuard() { mainHeap->fill = v; }
};
struct HeapAlignGuard {
    u8 v;
    HeapAlignGuard() { v = mainHeap->align; mainHeap->align = 1; }
    ~HeapAlignGuard() { mainHeap->align = v; }
};

#include "msl/vector_t.h"


#endif
