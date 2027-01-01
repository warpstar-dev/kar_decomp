#ifndef _MSL_NEW_H_
#define _MSL_NEW_H_

/*
 * MSL C++ <new>: the placement form the containers build their elements with.
 */

#include "types.h"

extern "C++" inline void* operator new(unsigned long, void* p) { return p; }

#endif
