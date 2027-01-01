/* __mem.c: MSL memset and memcpy, in .init because the start code copies the sections with them */
#include "types.h"
#include "msl/string.h"

__declspec(section ".init") static void __fill_mem(void* dst, int val, u32 n);

__declspec(section ".init") void* memset(void* dst, int val, u32 n)
{
    __fill_mem(dst, val, n);
    return dst;
}

__declspec(section ".init") static void __fill_mem(void* dst, int val, u32 n)
{
    u8* cp;
    u32* wp;
    u32 v = (u8)val;
    u32 i;

    cp = (u8*)dst - 1;

    if (n >= 32) {
        i = ~(u32)cp & 3;
        if (i) {
            n -= i;
            do {
                *++cp = v;
            } while (--i);
        }

        if (v) {
            v |= v << 24 | v << 16 | v << 8;
        }

        wp = (u32*)(cp + 1) - 1;

        i = n >> 5;
        if (i) {
            do {
                *++wp = v;
                *++wp = v;
                *++wp = v;
                *++wp = v;
                *++wp = v;
                *++wp = v;
                *++wp = v;
                *++wp = v;
            } while (--i);
        }

        i = (n & 31) >> 2;
        if (i) {
            do {
                *++wp = v;
            } while (--i);
        }

        cp = (u8*)(wp + 1) - 1;
        n &= 3;
    }

    if (n) {
        do {
            *++cp = v;
        } while (--n);
    }
}

__declspec(section ".init") void* memcpy(void* dst, const void* src, u32 n)
{
    const u8* s;
    u8* d;

    if ((u32)src >= (u32)dst) {
        s = (const u8*)src - 1;
        d = (u8*)dst - 1;
        n++;
        while (--n != 0) {
            *++d = *++s;
        }
    } else {
        s = (const u8*)src + n;
        d = (u8*)dst + n;
        n++;
        while (--n != 0) {
            *--d = *--s;
        }
    }
    return dst;
}
