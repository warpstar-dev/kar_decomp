/* global_destructor_chain.c: the chain of destructors for the global objects */
#include "msl/ExceptionPPC.h"

DestructorChain* __global_destructor_chain;

void __destroy_global_chain(void)
{
    DestructorChain* iter;

    while ((iter = __global_destructor_chain) != 0) {
        __global_destructor_chain = iter->next;
        iter->destructor(iter->object, -1);
    }
}

void* __register_global_object(void* object, DtorFunc destructor, DestructorChain* regmem)
{
    regmem->next = __global_destructor_chain;
    regmem->destructor = destructor;
    regmem->object = object;
    __global_destructor_chain = regmem;
    return object;
}

__declspec(section ".dtors") static void* const __destroy_global_chain_reference = __destroy_global_chain;
