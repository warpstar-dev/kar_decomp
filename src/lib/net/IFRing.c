#include <dolphin/private/ip.h>

#define IFRingInEx IFRingInEx

// Range: 0x0 -> 0x10C
u8* IFRingIn(u8* buf /* r23 */, s32 size /* r24 */, u8* head /* r30 */, s32 used /* r22 */, const u8* data /* r26 */, s32 len /* r28 */) {
    // Local variables
    u8* end; // r25
    u8* tail; // r31
    s32 free; // r27

    ASSERTLINE(70, used + len <= size);
    end = buf + size;
    ASSERTLINE(72, buf <= head && head < end);
    tail = head + used;
    if (end <= tail) {
        tail -= size;
    }

    if (head <= tail) {
        free = (s32)end - (s32)tail;
        if (len <= free) {
            memmove(tail, data, len);
            return head;
        } else {
            memmove(tail, data, free);
            data += free;
            len -= free;
            memmove(buf, data, len);
            return head;
        }
    } else {
        memmove(tail, data, len);
        return head;
    }
}

// Range: 0x10C -> 0x238
u8* IFRingOut(u8* buf /* r25 */, s32 size /* r1+0xC */, u8* head /* r31 */, s32 used /* r1+0x14 */, u8* data /* r26 */, s32 len /* r29 */) {
    // Local variables
    u8* end; // r28
    s32 front; // r27

    ASSERTLINE(131, len <= used);
    end = buf + size;
    ASSERTLINE(133, buf <= head && head < end);

    if (head + len < end) {
        memmove(data, head, len);
        head += len;
    } else {
        front = (s32)end - (s32)head;
        ASSERTLINE(159, front <= len);
        memmove(data, head, front);
        data += front;
        len -= front;
        head = buf;
        memmove(data, head, len);
        head += len;
    }

    ASSERTLINE(167, buf <= head && head < end);
    return head;
}

// Range: 0x238 -> 0x328
int IFRingGet(u8* buf /* r25 */, s32 size /* r24 */, u8* head /* r31 */, s32 used /* r1+0x14 */, IFVec* vec /* r30 */, s32 len /* r27 */) {
    // Local variables
    u8* end; // r28
    s32 front; // r26

    ASSERTLINE(193, len <= used);
    end = buf + size;
    if (end <= head) {
        head -= size;
    }
    ASSERTLINE(200, buf <= head && head < end);

    if (head + len <= end) {
        vec->data = head;
        vec->len = len;
        return 1; // one entry
    } else {
        front = (s32)end - (s32)head;
        ASSERTLINE(227, front < len);
        vec->data = head;
        vec->len = front;
        vec++;
        vec->data = buf;
        vec->len = len - front;
        return 2; // two entries
    }
}

// Range: 0x328 -> 0x3FC
u8* IFRingPut(u8* buf /* r27 */, s32 size /* r1+0xC */, u8* head /* r31 */, s32 used /* r1+0x14 */, s32 len /* r28 */) {
    // Local variables
    u8* end; // r29

    ASSERTLINE(258, len <= used);
    end = buf + size;
    ASSERTLINE(260, buf <= head && head < end);
    if (head + len < end) {
        head += len;
    } else {
        head = (buf + len) - (end - head);
    }

    ASSERTLINE(285, buf <= head && head < end);
    return head;
}

/* The original DOL lays MargeBlock out *before* IFRingInEx (0x804721E8 vs
 * 0x8047241C), and mwcc emits functions in definition order, so it is defined
 * first.  The memmove sizes are written against blockTable + maxblock (no
 * hoisted 'end' local): that is what puts the block+1 temp in r3 ahead of the
 * end computation, as in the target. */

// KAR (2003 SDK): MargeBlock copies the data itself

static s32 MargeBlock(u8* ptr, const u8* data, s32 len, IFBlock* blockTable, s32 maxblock, s32 size, u8* tail) {
    IFBlock* block;
    s32 pl;
    s32 pr;
    s32 pb;

    if (len == 0) {
        return 0;
    }
    memmove(ptr, data, len);
    block = blockTable;
    if (tail == ptr) {
        pl = tail <= ptr ? (s32)ptr - (s32)tail : (s32)ptr + size - (s32)tail;
        pr = pl + len;
        while (block->ptr) {
            pb = tail <= block->ptr ? (s32)block->ptr - (s32)tail : (s32)block->ptr + size - (s32)tail;
            if (pr < pb) {
                break;
            }
            pr = pb + block->len > pr ? pb + block->len : pr;
            len = pr - pl;
            memmove(block, block + 1, (s32)(blockTable + maxblock) - (s32)(block + 1));
            (blockTable + maxblock - 1)->ptr = NULL;
            (blockTable + maxblock - 1)->len = 0;
        }
        return len;
    } else {
        if (block->ptr == NULL) {
            block->ptr = ptr;
            block->len = len;
            return 0;
        }
        pl = tail <= ptr ? (s32)ptr - (s32)tail : (s32)ptr + size - (s32)tail;
        pr = pl + len;
        pb = tail <= block->ptr ? (s32)block->ptr - (s32)tail : (s32)block->ptr + size - (s32)tail;
        if (pr < pb) {
            memmove(block + 1, block, (s32)(blockTable + maxblock) - (s32)(block + 1));
            block->ptr = ptr;
            block->len = len;
            return 0;
        }
        pr = pb + block->len > pr ? pb + block->len : pr;
        if (pl < pb) {
            block->ptr = ptr;
        } else {
            pl = pb;
        }
        block->len = pr - pl;
        while ((block + 1)->ptr) {
            pb = tail <= (block + 1)->ptr ? (s32)(block + 1)->ptr - (s32)tail : (s32)(block + 1)->ptr + size - (s32)tail;
            if (pr < pb) {
                break;
            }
            pr = pb + (block + 1)->len > pr ? pb + (block + 1)->len : pr;
            block->len = pr - pl;
            memmove(block + 1, block + 2, (s32)(blockTable + maxblock) - (s32)(block + 2));
            (blockTable + maxblock - 1)->ptr = NULL;
            (blockTable + maxblock - 1)->len = 0;
        }
        return 0;
    }
}

u8* IFRingInEx(u8* buf, s32 size, u8* head, s32 used, s32 offset, const u8* data, s32* adv, IFBlock* blockTable, s32 maxblock) {
    u8* end;
    u8* tail;
    u8* ptr;
    s32 free;
    s32 len;
    s32 n;

    len = *adv;
    if (len == 0) {
        return head;
    }

    end = buf + size;
    tail = head + used;
    if (end <= tail) {
        tail -= size;
    }
    ptr = tail + offset;
    if (end <= ptr) {
        ptr -= size;
    }

    if (head <= ptr) {
        free = (s32)end - (s32)ptr;
        if (len <= free) {
            *adv = MargeBlock(ptr, data, len, blockTable, maxblock, size, tail);
            return head;
        }
        if (0 < offset) {
            MargeBlock(ptr, data, free, blockTable, maxblock, size, tail);
            data += free;
            len -= free;
            MargeBlock(buf, data, len, blockTable, maxblock, size, tail);
            *adv = 0;
            return head;
        }
        n = MargeBlock(ptr, data, free, blockTable, maxblock, size, tail);
        len -= n;
        data += n;
        if (0 < len) {
            ptr = buf + (n - free);
            n += MargeBlock(ptr, data, len, blockTable, maxblock, size, ptr);
        }
        *adv = n;
        return head;
    }

    *adv = MargeBlock(ptr, data, len, blockTable, maxblock, size, tail);
    return head;
}
