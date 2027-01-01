#ifndef _MSL_MWRTTI_H_
#define _MSL_MWRTTI_H_

/*
 * CodeWarrior C++ runtime RTTI (MWRTTI.cp). `dynamic_cast<T*>(p)` compiles to
 * `__dynamic_cast(p, 0, &__RTTI__T, &__RTTI__Static, 0)` (0x803AD760): `vtbl`
 * is the vtable offset inside the object, `to` / `from` the RTTI descriptors of
 * the target and the static type, `isref` nonzero for a reference cast (throws
 * bad_cast instead of returning NULL). The symbol keeps its fn_ spelling.
 */

#include "types.h"

extern "C" {

void* __dynamic_cast(void* ptr, s32 vfoffset, void* desttype, void* srctype, s32 isref);

}

#endif
