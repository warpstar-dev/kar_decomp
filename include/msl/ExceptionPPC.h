#ifndef _MSL_EXCEPTIONPPC_H_
#define _MSL_EXCEPTIONPPC_H_

/* The PowerPC exception-handling types of the MW runtime (Gecko_ExceptionPPC.cp): the throw context, the
 * exception tables and their action records. Shared by that file's per-function units (lib/ExPPC_UnwindStack__FP12ThrowContextP15MWExceptionInfoPv,
 * ExPPC_PopStackFrame, ExPPC_NextAction, ExPPC_FindExceptionRecord). */

#include "types.h"

typedef u8 exaction_type;
typedef s8 local_cond_type;
typedef void (*DtorFunc)(void*, s16);
typedef void (*DeleteFunc)(void*);

typedef struct PSFPR {
    f64 d;
    f32 ps0;
    f32 ps1;
} PSFPR;

typedef struct ThrowContext {
    PSFPR FPR[32];
    s32 GPR[32];
    s32 CR;
    char* SP;
    char* FP;
    char* throwSP;
    char* returnaddr;
    char* throwtype;
    void* location;
    void* dtor;
    void* catchinfo;
} ThrowContext;

typedef struct ExceptionTableHeader {
    u16 flags;
} ExceptionTableHeader;

typedef struct MWExceptionInfo {
    ExceptionTableHeader* exception_record;
    char* current_function;
    char* action_pointer;
    char* code_section;
    char* data_section;
    char* TOC;
} MWExceptionInfo;

typedef struct CatchInfo {
    void* location;
    void* typeinfo;
    void* dtor;
    void* sublocation;
    s32 pointercopy;
    void* stacktop;
} CatchInfo;

typedef struct ex_branch {
    exaction_type action;
    u8 unused;
    u16 target;
} ex_branch;

typedef struct ex_destroylocal {
    exaction_type action;
    u8 unused;
    s16 local;
    void* dtor;
} ex_destroylocal;

typedef struct ex_destroylocalcond {
    exaction_type action;
    u8 flags;
    s16 cond;
    s16 local;
    void* dtor;
} ex_destroylocalcond;

typedef struct ex_destroylocalpointer {
    exaction_type action;
    u8 flags;
    s16 pointer;
    void* dtor;
} ex_destroylocalpointer;

typedef struct ex_destroylocalarray {
    exaction_type action;
    u8 unused;
    s16 localarray;
    u16 elements;
    u16 element_size;
    void* dtor;
} ex_destroylocalarray;

typedef struct ex_destroymember {
    exaction_type action;
    u8 flags;
    s16 objectptr;
    s32 offset;
    void* dtor;
} ex_destroymember;

typedef struct ex_destroymembercond {
    exaction_type action;
    u8 flags;
    s16 cond;
    s16 objectptr;
    s32 offset;
    void* dtor;
} ex_destroymembercond;

typedef struct ex_destroymemberarray {
    exaction_type action;
    u8 flags;
    s16 objectptr;
    s32 offset;
    s32 elements;
    s32 element_size;
    void* dtor;
} ex_destroymemberarray;

typedef struct ex_deletepointer {
    exaction_type action;
    u8 flags;
    s16 pointerobject;
    void* deletefunc;
} ex_deletepointer;

typedef struct ex_deletepointercond {
    exaction_type action;
    u8 flags;
    s16 cond;
    s16 pointerobject;
    void* deletefunc;
} ex_deletepointercond;

typedef struct ex_activecatchblock {
    exaction_type action;
    u8 unused;
    s16 cinfo_ref;
} ex_activecatchblock;

typedef struct ex_specification {
    exaction_type action;
    u8 unused;
    u16 specs;
    s32 pcoffset;
    s32 cinfo_ref;
    char* spec[]; /* specs exception types (char* as in the Gecko_ExceptionPPC.h of refs/pikmin, mp4) */
} ex_specification;

typedef struct ActionIterator {
    MWExceptionInfo info;
    char* current_SP;
    char* current_FP;
    s32 current_R31;
} ActionIterator;

typedef struct ex_catchblock {
    exaction_type action;
    u8 unused;
    u16 pad;
    char* catch_type;
    u16 catch_pcoffset;
    s16 cinfo_ref;
} ex_catchblock;

typedef struct ex_catchblock_32 {
    exaction_type action;
    u8 unused;
    u16 pad;
    char* catch_type;
    s32 catch_pcoffset;
    s32 cinfo_ref;
} ex_catchblock_32;

typedef struct __eti_init_info {
    void* eti_start;
    void* eti_end;
    void* code_start;
    u32 code_size;
} __eti_init_info;

/* one object in the chain of global destructors */
typedef struct DestructorChain {
    struct DestructorChain* next;
    DtorFunc destructor;
    void* object;
} DestructorChain;

typedef struct ProcessInfo {
    __eti_init_info* exception_info;
    char* TOC;
    int active;
} ProcessInfo;

typedef struct ExceptionTableIndex {
    u32 functionoffset;
    u32 eti_info;
    u32 exceptiontable;
} ExceptionTableIndex;

typedef struct FragmentInfo {
    ExceptionTableIndex* exception_start;
    ExceptionTableIndex* exception_end;
    char* code_start;
    char* code_end;
    char* data_start;
    char* data_end;
    char* TOC;
    int active;
} FragmentInfo;

typedef struct ExceptionRangeSmall {
    u16 start;
    u16 end;
    u16 action;
} ExceptionRangeSmall;

typedef struct ExceptionTableSmall {
    u16 flags;
    ExceptionRangeSmall ranges[1];
} ExceptionTableSmall;

typedef struct ExceptionRangeLarge {
    u32 start;
    u16 size;
    u16 action;
} ExceptionRangeLarge;

typedef struct ExceptionTableLarge {
    u16 flags;
    u16 unused;
    ExceptionRangeLarge ranges[1];
} ExceptionTableLarge;

#ifdef __cplusplus
extern "C" {
#endif
/* Gecko_ExceptionPPC.cp; __throw_catch_compare is NMWException.cp's */
char __throw_catch_compare(const char* throwtype, const char* catchtype, s32* offset_result);
void __throw(char* throwtype, void* location, void* dtor);
void __unexpected(CatchInfo* catchinfo);
void __end__catch(CatchInfo* catchinfo);
int __register_fragment(__eti_init_info* info, char* TOC);
void __unregister_fragment(int fragmentID);

/* global_destructor_chain.c */
extern DestructorChain* __global_destructor_chain;
void __destroy_global_chain(void);
void* __register_global_object(void* object, DtorFunc destructor, DestructorChain* regmem);

#ifdef __cplusplus
}
#endif

#endif
