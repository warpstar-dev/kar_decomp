/* __init_cpp_exceptions.cpp: registers the exception tables with the runtime */
extern "C" {
#include "msl/ExceptionPPC.h"

extern __eti_init_info _eti_init_info[];
}

static int fragmentID = -2;

static asm char* GetR2()
{
    nofralloc
    mr r3, r2
    blr
}

extern "C" void __fini_cpp_exceptions()
{
    if (fragmentID != -2) {
        __unregister_fragment(fragmentID);
        fragmentID = -2;
    }
}

extern "C" void __init_cpp_exceptions()
{
    if (fragmentID == -2) {
        char* toc = GetR2();
        fragmentID = __register_fragment(_eti_init_info, toc);
    }
}

__declspec(section ".ctors") extern void* const __init_cpp_exceptions_reference = __init_cpp_exceptions;
__declspec(section ".dtors") extern void* const __destroy_global_chain_reference = __destroy_global_chain;
__declspec(section ".dtors") extern void* const __fini_cpp_exceptions_reference = __fini_cpp_exceptions;
