#ifndef _MSL_NMWEXCEPTION_H_
#define _MSL_NMWEXCEPTION_H_

/* MSL C++ runtime, NMWException.cp: the array helpers the compiler calls for `new T[n]`, `T a[n]` members and their
 * destructors. ctor and dtor are passed as plain addresses (the runtime calls them as void (*)(void*, short)). */

#include "types.h"

extern "C" {
void __construct_array(void* block, void* ctor, void* dtor, u32 size, u32 n);
}

#endif
