#ifndef _MSL_BITSET_T_H_
#define _MSL_BITSET_T_H_

/* MSL C++ <bitset>: std::bitset<N> of up to 32 bits, with the range checks of set, test and flip. Include msl/stdio.h, msl/stdlib.h
 * and msl/ansi_files.h first. */

#include "types.h"

extern "C++" {
namespace std {

template <u32 N>
class bitset {
public:
    bitset() : bits(0) {}
    bitset& set()
    {
        bits = (1 << N) - 1;
        return *this;
    }
    bitset& reset()
    {
        bits = 0;
        return *this;
    }
    bitset& reset(u32 pos) { return set(pos, false); }
    bitset& set(u32 pos, u8 v = true)
    {
        if (pos >= N) {
            fprintf(&__files[2], "index out of range of bitset::set");
            abort();
        }
        u32 b = 1 << pos;
        if (v)
            bits |= b;
        else
            bits &= ~b;
        return *this;
    }
    bool test(u32 pos) const
    {
        if (pos >= N) {
            fprintf(&__files[2], "index out of range of bitset::test");
            abort();
        }
        return bits & (1 << pos);
    }
    bitset& flip(u32 pos)
    {
        if (pos >= N) {
            fprintf(&__files[2], "index out of range of bitset::flip");
            abort();
        }
        u32 b = 1 << pos;
        if (bits & b)
            bits &= ~b;
        else
            bits |= b;
        return *this;
    }

    u32 bits;
};

}
}

#endif
