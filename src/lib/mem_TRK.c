#include "types.h"
#include "dolphin/trk.h"

union TRK_fill_mem_dstu {
    u8* cpd;
    u32* lpd;
};

static void TRK_fill_mem(void* dest, int val, u32 count)
{
    u32 v = (u8)val;
    u32 i;
    union TRK_fill_mem_dstu dstu;

    dstu.cpd = (u8*)dest - 1;

    if (count >= 32) {
        i = ~(u32)dstu.cpd & 3;

        if (i) {
            count -= i;

            do {
                *++(dstu.cpd) = (u8)v;
            } while (--i);
        }

        if (v) {
            v |= ((v << 24) | (v << 16) | (v << 8));
        }

        dstu.lpd = (((u32*)(dstu.cpd + 1)) - 1);
        i = (count >> 5);

        if (i) {
            do {
                *++(dstu.lpd) = v;
                *++(dstu.lpd) = v;
                *++(dstu.lpd) = v;
                *++(dstu.lpd) = v;
                *++(dstu.lpd) = v;
                *++(dstu.lpd) = v;
                *++(dstu.lpd) = v;
                *++(dstu.lpd) = v;
            } while (--i);
        }

        i = ((count & 31) >> 2);

        if (i) {
            do {
                *++(dstu.lpd) = v;
            } while (--i);
        }

        dstu.cpd = (((u8*)(dstu.lpd + 1)) - 1);
        count &= 3;
    }

    if (count) {
        do {
            *++(dstu.cpd) = (u8)v;
        } while (--count);
    }
}

__declspec(section ".init") void* TRK_memcpy(void* dst, const void* src, u32 n)
{
    const u8* s = (const u8*)src - 1;
    u8* d = (u8*)dst - 1;

    n++;
    while (--n != 0) {
        *++d = *++s;
    }
    return dst;
}

__declspec(section ".init") void* TRK_memset(void* dst, int val, u32 n)
{
    TRK_fill_mem(dst, val, n);
    return dst;
}
