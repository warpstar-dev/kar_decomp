/* Gecko_ExceptionPPC.cp: MSL's exception runtime for the PowerPC: the fragment table, the action iterator, the stack
 * unwinder and the throw. Built with deferred inlining: the text is in reverse source order. */
#include "types.h"
#include "msl/ExceptionPPC.h"
#include "msl/exception.h"

using namespace std;

static ProcessInfo fragmentinfo[1];

int __register_fragment(__eti_init_info* info, char* TOC)
{
    ProcessInfo* f;
    int i;

    for (i = 0, f = fragmentinfo; i < 1; ++i, ++f) {
        if (f->active == 0) {
            f->exception_info = info;
            f->TOC = TOC;
            f->active = 1;
            return i;
        }
    }

    return -1;
}

void __unregister_fragment(int fragmentID)
{
    ProcessInfo* f;
    if (fragmentID >= 0 && fragmentID < 1) {
        f = &fragmentinfo[fragmentID];
        f->exception_info = 0;
        f->TOC = 0;
        f->active = 0;
    }
}

static int ExPPC_FindExceptionFragment(char* returnaddr, FragmentInfo* frag)
{
    ProcessInfo* f;
    int i;
    __eti_init_info* eti_info;

    for (i = 0, f = fragmentinfo; i < 1; ++i, ++f) {
        if (f->active) {
            eti_info = f->exception_info;
            while (1) {
                if (eti_info->code_size == 0) {
                    break;
                }
                if (returnaddr >= (char*)eti_info->code_start &&
                    returnaddr < (char*)eti_info->code_start + eti_info->code_size)
                {
                    frag->exception_start = (ExceptionTableIndex*)eti_info->eti_start;
                    frag->exception_end = (ExceptionTableIndex*)eti_info->eti_end;
                    frag->code_start = 0;
                    frag->code_end = 0;
                    frag->data_start = 0;
                    frag->data_end = 0;
                    frag->TOC = f->TOC;
                    frag->active = f->active;
                    return 1;
                }
                ++eti_info;
            }
        }
    }
    return 0;
}

static void ExPPC_FindExceptionRecord(char* returnaddr, MWExceptionInfo* info)
{
    FragmentInfo fragment;
    FragmentInfo* fp = &fragment;
    ExceptionTableIndex* exceptionindex;
    ExceptionTableIndex* p;
    u32 returnoffset;
    s32 i, m, n;

    info->exception_record = 0;
    info->action_pointer = 0;

    if (ExPPC_FindExceptionFragment(returnaddr, fp) == 0) {
        return;
    }

    info->code_section = fp->code_start;
    info->data_section = fp->data_start;
    info->TOC = fp->TOC;

    returnoffset = returnaddr - fp->code_start;
    exceptionindex = fp->exception_start;
    for (i = 0, n = fp->exception_end - fp->exception_start;;) {
        if (i > n) {
            return;
        }
        p = &exceptionindex[m = (i + n) / 2];

        if (returnoffset < p->functionoffset) {
            n = m - 1;
        } else if (returnoffset > p->functionoffset + (p->eti_info & 0x7FFFFFFF)) {
            i = m + 1;
        } else {
            break;
        }
    }

    info->current_function = fragment.code_start + p->functionoffset;
    info->exception_record = (p->eti_info >> 31) ? (ExceptionTableHeader*)(&p->exceptiontable)
                                                 : (ExceptionTableHeader*)(fp->data_start + p->exceptiontable);

    returnoffset -= p->functionoffset;

    if ((info->exception_record->flags >> 3) & 1) {
        ExceptionTableLarge* etl = (ExceptionTableLarge*)info->exception_record;
        ExceptionRangeLarge* erl;
        for (erl = etl->ranges; erl->start != 0; erl++) {
            u32 range_end = erl->start + (erl->size * 4);
            if (erl->start <= returnoffset && range_end >= returnoffset) {
                info->action_pointer = (char*)etl + erl->action;
                break;
            }
        }
    } else {
        ExceptionTableSmall* ets = (ExceptionTableSmall*)info->exception_record;
        ExceptionRangeSmall* ers;
        for (ers = ets->ranges; ers->start != 0; ers++) {
            if (ers->start <= returnoffset && ers->end >= returnoffset) {
                info->action_pointer = (char*)ets + ers->action;
                break;
            }
        }
    }
}

static exaction_type ExPPC_CurrentAction(ActionIterator* iter)
{
    if (iter->info.action_pointer == 0) {
        return 0;
    }
    return ((ex_destroylocal*)iter->info.action_pointer)->action & 0x7F;
}

static exaction_type ExPPC_NextAction(ActionIterator* iter)
{
    exaction_type action;

    for (;;) {
        if (iter->info.action_pointer == 0 ||
            ((action = ((ex_destroylocal*)iter->info.action_pointer)->action) & 0x80) != 0)
        {
            char* return_address;
            char* callers_SP;

            callers_SP = *((char**)iter->current_SP);
            if (iter->info.exception_record->flags >> 11) {
                iter->current_R31 =
                    *(s32*)(callers_SP - ((iter->info.exception_record->flags >> 6) & 0x1F) * 8 - 4);
            }
            return_address = *((char**)(callers_SP + 4));
            ExPPC_FindExceptionRecord(return_address, &iter->info);
            if (iter->info.exception_record == 0) {
                terminate();
            }
            iter->current_SP = callers_SP;
            iter->current_FP = ((iter->info.exception_record->flags >> 4) & 1) ? (char*)iter->current_R31
                                                                               : iter->current_SP;
            if (iter->info.action_pointer == 0) {
                continue;
            }
        } else {
            switch (action) {
            case 2:
                iter->info.action_pointer += 8;
                break;
            case 3:
                iter->info.action_pointer += 0xC;
                break;
            case 4:
                iter->info.action_pointer += 8;
                break;
            case 5:
                iter->info.action_pointer += 0xC;
                break;
            case 6:
            case 7:
                iter->info.action_pointer += 0xC;
                break;
            case 8:
                iter->info.action_pointer += 0x10;
                break;
            case 9:
                iter->info.action_pointer += 0x14;
                break;
            case 10:
                iter->info.action_pointer += 8;
                break;
            case 11:
                iter->info.action_pointer += 0xC;
                break;
            case 12:
                iter->info.action_pointer += 0xC;
                break;
            case 16:
                iter->info.action_pointer += 0x10;
                break;
            case 13:
                iter->info.action_pointer += 4;
                break;
            case 15:
                iter->info.action_pointer +=
                    sizeof(ex_specification) +
                    ((ex_specification*)iter->info.action_pointer)->specs * 4;
                break;
            default:
                terminate();
            }
        }

        action = ((ex_destroylocal*)iter->info.action_pointer)->action & 0x7F;
        if (action == 1) {
            iter->info.action_pointer =
                ((char*)iter->info.exception_record) + ((ex_branch*)iter->info.action_pointer)->target;
            action = ((ex_destroylocal*)iter->info.action_pointer)->action & 0x7F;
        }
        return action;
    }
}

static char* ExPPC_PopStackFrame(ThrowContext* context, MWExceptionInfo* info)
{
    char* SP;
    char* callers_SP;
    f64* FPR_save_area;
    PSFPR* PSR_save_area;
    s32* GPR_save_area;
    s32 has_ps;
    s32 saved_FPRs;
    s32 saved_GPRs;
    s32 i;
    s32 j;

    SP = context->SP;
    callers_SP = *(char**)SP;
    has_ps = (info->exception_record->flags >> 1) & 1;
    saved_FPRs = (info->exception_record->flags >> 6) & 0x1F;
    if (has_ps) {
        PSR_save_area = (PSFPR*)(callers_SP - saved_FPRs * 16);
        FPR_save_area = (f64*)PSR_save_area;
    } else {
        FPR_save_area = (f64*)(callers_SP - saved_FPRs * 8);
    }

    if (has_ps) {
        for (i = 32 - saved_FPRs, j = 0; i < 32; ++i, ++j) {
            context->FPR[i].ps0 = PSR_save_area[j].ps0;
            context->FPR[i].ps1 = PSR_save_area[j].ps1;
            context->FPR[i].d = PSR_save_area[j].d;
        }
    } else {
        for (i = 32 - saved_FPRs, j = 0; i < 32; ++i, ++j) {
            context->FPR[i].d = FPR_save_area[j];
        }
    }

    saved_GPRs = info->exception_record->flags >> 11;
    GPR_save_area = (s32*)FPR_save_area;
    GPR_save_area -= saved_GPRs;
    for (i = 32 - saved_GPRs, j = 0; i < 32; ++i, ++j) {
        context->GPR[i] = GPR_save_area[j];
    }

    context->SP = callers_SP;
    return *(char**)(callers_SP + 4);
}

static void ExPPC_UnwindStack(ThrowContext* context, MWExceptionInfo* info, void* catcher)
{
    exaction_type action;

#pragma exception_terminate

    for (;;) {
        if (info->action_pointer == 0) {
            char* return_addr;

            return_addr = ExPPC_PopStackFrame(context, info);
            ExPPC_FindExceptionRecord(return_addr, info);

            if (info->exception_record == 0) {
                terminate();
            }

            context->FP = ((info->exception_record->flags >> 4) & 1) ? (char*)context->GPR[31] : context->SP;
            continue;
        }

        action = ((ex_destroylocal*)info->action_pointer)->action;

        switch (action & 0x7F) {
        case 1:
            info->action_pointer = ((char*)info->exception_record) + ((ex_branch*)info->action_pointer)->target;
            break;

        case 2: {
            ex_destroylocal* p = (ex_destroylocal*)info->action_pointer;
            ((DtorFunc)p->dtor)(context->FP + p->local, -1);
            info->action_pointer += sizeof(ex_destroylocal);
        } break;

        case 3: {
            ex_destroylocalcond* p = (ex_destroylocalcond*)info->action_pointer;
            local_cond_type cond;
            if (p->flags >> 7) {
                cond = (local_cond_type)context->GPR[p->cond];
            } else {
                cond = *(local_cond_type*)(context->FP + p->cond);
            }
            if (cond) {
                ((DtorFunc)p->dtor)(context->FP + p->local, -1);
            }
            info->action_pointer += sizeof(ex_destroylocalcond);
        } break;

        case 4: {
            ex_destroylocalpointer* p = (ex_destroylocalpointer*)info->action_pointer;
            void* pointer;
            if (p->flags >> 7) {
                pointer = (void*)context->GPR[p->pointer];
            } else {
                pointer = *(void**)(context->FP + p->pointer);
            }
            ((DtorFunc)p->dtor)(pointer, -1);
            info->action_pointer += sizeof(ex_destroylocalpointer);
        } break;

        case 5: {
            ex_destroylocalarray* p = (ex_destroylocalarray*)info->action_pointer;
            s32 size;
            s32 n;
            char* ptr;
            n = p->elements;
            size = p->element_size;
            ptr = context->FP + p->localarray;
            ptr += size * n;
            while (n > 0) {
                ptr -= size;
                ((DtorFunc)p->dtor)(ptr, -1);
                n--;
            }
            info->action_pointer += sizeof(ex_destroylocalarray);
        } break;

        case 6: {
            ex_destroymember* p = (ex_destroymember*)info->action_pointer;
            char* objptr;
            if (p->flags >> 7) {
                objptr = (char*)context->GPR[p->objectptr];
            } else {
                objptr = *(char**)(context->FP + p->objectptr);
            }
            ((DtorFunc)p->dtor)(objptr + p->offset, 0);
            info->action_pointer += sizeof(ex_destroymember);
        } break;

        case 7: {
            ex_destroymember* p = (ex_destroymember*)info->action_pointer;
            char* objptr;
            if (p->flags >> 7) {
                objptr = (char*)context->GPR[p->objectptr];
            } else {
                objptr = *(char**)(context->FP + p->objectptr);
            }
            ((DtorFunc)p->dtor)(objptr + p->offset, -1);
            info->action_pointer += sizeof(ex_destroymember);
        } break;

        case 8: {
            ex_destroymembercond* p = (ex_destroymembercond*)info->action_pointer;
            char* objptr;
            s16 cond;
            if ((p->flags >> 6) & 1) {
                objptr = (char*)context->GPR[p->objectptr];
            } else {
                objptr = *(char**)(context->FP + p->objectptr);
            }
            if (p->flags >> 7) {
                cond = (s16)context->GPR[p->cond];
            } else {
                cond = *(s16*)(context->FP + p->cond);
            }
            if (cond) {
                ((DtorFunc)p->dtor)(objptr + p->offset, 0);
            }
            info->action_pointer += sizeof(ex_destroymembercond);
        } break;

        case 9: {
            ex_destroymemberarray* p = (ex_destroymemberarray*)info->action_pointer;
            s32 size;
            s32 n;
            char* ptr;
            if (p->flags >> 7) {
                ptr = (char*)context->GPR[p->objectptr];
            } else {
                ptr = *(char**)(context->FP + p->objectptr);
            }
            n = p->elements;
            size = p->element_size;
            ptr += p->offset;
            ptr += size * n;
            while (n > 0) {
                ptr -= size;
                ((DtorFunc)p->dtor)(ptr, -1);
                n--;
            }
            info->action_pointer += sizeof(ex_destroymemberarray);
        } break;

        case 10: {
            ex_deletepointer* p = (ex_deletepointer*)info->action_pointer;
            void* pointer;
            if (p->flags >> 7) {
                pointer = (void*)context->GPR[p->pointerobject];
            } else {
                pointer = *(void**)(context->FP + p->pointerobject);
            }
            ((DeleteFunc)p->deletefunc)(pointer);
            info->action_pointer += sizeof(ex_deletepointer);
        } break;

        case 11: {
            ex_deletepointercond* p = (ex_deletepointercond*)info->action_pointer;
            void* pointer;
            local_cond_type cond;
            if ((p->flags >> 6) & 1) {
                pointer = (void*)context->GPR[p->pointerobject];
            } else {
                pointer = *(void**)(context->FP + p->pointerobject);
            }
            if (p->flags >> 7) {
                cond = (local_cond_type)context->GPR[p->cond];
            } else {
                cond = *(local_cond_type*)(context->FP + p->cond);
            }
            if (cond) {
                ((DeleteFunc)p->deletefunc)(pointer);
            }
            info->action_pointer += sizeof(ex_deletepointercond);
        } break;

        case 12:
            if (catcher == (void*)info->action_pointer) {
                return;
            }
            info->action_pointer += 0xC;
            break;

        case 16:
            if (catcher == (void*)info->action_pointer) {
                return;
            }
            info->action_pointer += 0x10;
            break;

        case 13: {
            CatchInfo* catchinfo;
            catchinfo = (CatchInfo*)(context->FP + ((ex_activecatchblock*)info->action_pointer)->cinfo_ref);
            if (catchinfo->dtor) {
                if (context->location == catchinfo->location) {
                    context->dtor = catchinfo->dtor;
                } else {
                    ((DtorFunc)catchinfo->dtor)(catchinfo->location, -1);
                }
            }
            info->action_pointer += sizeof(ex_activecatchblock);
        } break;

        case 15:
            if (catcher == (void*)info->action_pointer) {
                return;
            }
            info->action_pointer += 0xC + ((ex_specification*)info->action_pointer)->specs * 4;
            break;

        default:
            terminate();
        }

        if (action & 0x80) {
            info->action_pointer = 0;
        }
    }
}

static int ExPPC_IsInSpecification(char* extype, ex_specification* spec)
{
    s32 offset;
    int i;

    for (i = 0; i < spec->specs; i++) {
        if (__throw_catch_compare(extype, spec->spec[i], &offset)) {
            return 1;
        }
    }
    return 0;
}

void __unexpected(CatchInfo* catchinfo)
{
    ex_specification* unexp = (ex_specification*)catchinfo->stacktop;

#pragma exception_magic
    try {
        unexpected();
    } catch (...) {
        if (ExPPC_IsInSpecification((char*)((CatchInfo*)&__exception_magic)->typeinfo, unexp)) {
            throw;
        }
        if (ExPPC_IsInSpecification("!bad_exception!!", unexp)) {
            throw bad_exception();
        }
        if (ExPPC_IsInSpecification("!std::bad_exception!!", unexp)) {
            throw bad_exception();
        }
    }
    terminate();
}

static asm void ExPPC_LongJump(ThrowContext* context, void* newRTOC, void* newPC) {
    nofralloc
    mr r8, r5
    mr r2, r4
    lwz r0, 0x280(r3)
    mtcrf 255, r0
    lmw r13, 0x234(r3)
    addi r7, r3, 0xe8
    psq_lx f14, 0, r7, 0, 0
    lfd f14, 0xe0(r3)
    addi r7, r3, 0xf8
    psq_lx f15, 0, r7, 0, 0
    lfd f15, 0xf0(r3)
    addi r7, r3, 0x108
    psq_lx f16, 0, r7, 0, 0
    lfd f16, 0x100(r3)
    addi r7, r3, 0x118
    psq_lx f17, 0, r7, 0, 0
    lfd f17, 0x110(r3)
    addi r7, r3, 0x128
    psq_lx f18, 0, r7, 0, 0
    lfd f18, 0x120(r3)
    addi r7, r3, 0x138
    psq_lx f19, 0, r7, 0, 0
    lfd f19, 0x130(r3)
    addi r7, r3, 0x148
    psq_lx f20, 0, r7, 0, 0
    lfd f20, 0x140(r3)
    addi r7, r3, 0x158
    psq_lx f21, 0, r7, 0, 0
    lfd f21, 0x150(r3)
    addi r7, r3, 0x168
    psq_lx f22, 0, r7, 0, 0
    lfd f22, 0x160(r3)
    addi r7, r3, 0x178
    psq_lx f23, 0, r7, 0, 0
    lfd f23, 0x170(r3)
    addi r7, r3, 0x188
    psq_lx f24, 0, r7, 0, 0
    lfd f24, 0x180(r3)
    addi r7, r3, 0x198
    psq_lx f25, 0, r7, 0, 0
    lfd f25, 0x190(r3)
    addi r7, r3, 0x1a8
    psq_lx f26, 0, r7, 0, 0
    lfd f26, 0x1a0(r3)
    addi r7, r3, 0x1b8
    psq_lx f27, 0, r7, 0, 0
    lfd f27, 0x1b0(r3)
    addi r7, r3, 0x1c8
    psq_lx f28, 0, r7, 0, 0
    lfd f28, 0x1c0(r3)
    addi r7, r3, 0x1d8
    psq_lx f29, 0, r7, 0, 0
    lfd f29, 0x1d0(r3)
    addi r7, r3, 0x1e8
    psq_lx f30, 0, r7, 0, 0
    lfd f30, 0x1e0(r3)
    addi r7, r3, 0x1f8
    psq_lx f31, 0, r7, 0, 0
    lfd f31, 0x1f0(r3)
    mtlr r8
    lwz r1, 0x28c(r3)
    lwz r3, 0x284(r3)
    lwz r3, 0x0(r3)
    stw r3, 0x0(r1)
    blr
}

static void ExPPC_HandleUnexpected(ThrowContext* context, MWExceptionInfo* info, ex_specification* spec)
{
    CatchInfo* catchinfo;

#pragma exception_terminate
    ExPPC_UnwindStack(context, info, spec);
    catchinfo = (CatchInfo*)(context->FP + spec->cinfo_ref);
    catchinfo->location = context->location;
    catchinfo->typeinfo = context->throwtype;
    catchinfo->dtor = context->dtor;
    catchinfo->stacktop = spec;
    ExPPC_LongJump(context, info->TOC, info->current_function + spec->pcoffset);
}

static void ExPPC_ThrowHandler(ThrowContext* context)
{
    ActionIterator iter;
    MWExceptionInfo info;
    exaction_type action;
    CatchInfo* catchinfo;
    s32 offset;

    ExPPC_FindExceptionRecord(context->returnaddr, &info);
    if (info.exception_record == 0) {
        terminate();
    }

    context->FP = ((info.exception_record->flags >> 4) & 1) ? (char*)context->GPR[31] : context->SP;

    if (context->throwtype == 0) {
        iter.info = info;
        iter.current_SP = context->SP;
        iter.current_FP = context->FP;
        iter.current_R31 = context->GPR[31];
        for (action = ExPPC_CurrentAction(&iter);; action = ExPPC_NextAction(&iter)) {
            switch (action) {
            case 13:
                break;
            case 0:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 15:
            case 16:
                continue;
            case 1:
            case 14:
            default:
                terminate();
            }
            break;
        }
        catchinfo = (CatchInfo*)(iter.current_FP + ((ex_activecatchblock*)iter.info.action_pointer)->cinfo_ref);
        context->throwtype = (char*)catchinfo->typeinfo;
        context->location = catchinfo->location;
        context->dtor = 0;
        context->catchinfo = catchinfo;
    } else {
        context->catchinfo = 0;
    }

    iter.info = info;
    iter.current_SP = context->SP;
    iter.current_FP = context->FP;
    iter.current_R31 = context->GPR[31];

    for (action = ExPPC_CurrentAction(&iter);; action = ExPPC_NextAction(&iter)) {
        switch (action) {
        case 16:
            if (__throw_catch_compare(context->throwtype, ((ex_catchblock_32*)iter.info.action_pointer)->catch_type, &offset)) {
                break;
            }
            continue;
        case 12:
            if (__throw_catch_compare(context->throwtype, ((ex_catchblock*)iter.info.action_pointer)->catch_type, &offset)) {
                break;
            }
            continue;
        case 15:
            if (!ExPPC_IsInSpecification(context->throwtype, (ex_specification*)iter.info.action_pointer)) {
                ExPPC_HandleUnexpected(context, &info, (ex_specification*)iter.info.action_pointer);
            }
            continue;
        case 0:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 13:
            continue;
        case 1:
        case 14:
        default:
            terminate();
        }
        break;
    }

    if (action == 16) {
        ex_catchblock_32* catchblock_32 = (ex_catchblock_32*)iter.info.action_pointer;
        ExPPC_UnwindStack(context, &info, catchblock_32);
        catchinfo = (CatchInfo*)(context->FP + catchblock_32->cinfo_ref);
        catchinfo->location = context->location;
        catchinfo->typeinfo = context->throwtype;
        catchinfo->dtor = context->dtor;
        if (*context->throwtype == '*') {
            catchinfo->sublocation = &catchinfo->pointercopy;
            catchinfo->pointercopy = *(s32*)context->location + offset;
        } else {
            catchinfo->sublocation = (char*)context->location + offset;
        }
        ExPPC_LongJump(context, info.TOC, info.current_function + catchblock_32->catch_pcoffset);
    } else {
        ex_catchblock* catchblock = (ex_catchblock*)iter.info.action_pointer;
        ExPPC_UnwindStack(context, &info, catchblock);
        catchinfo = (CatchInfo*)(context->FP + catchblock->cinfo_ref);
        catchinfo->location = context->location;
        catchinfo->typeinfo = context->throwtype;
        catchinfo->dtor = context->dtor;
        if (*context->throwtype == '*') {
            catchinfo->sublocation = &catchinfo->pointercopy;
            catchinfo->pointercopy = *(s32*)context->location + offset;
        } else {
            catchinfo->sublocation = (char*)context->location + offset;
        }
        ExPPC_LongJump(context, info.TOC, info.current_function + catchblock->catch_pcoffset);
    }
}

void __end__catch(CatchInfo* catchinfo)
{
    if (catchinfo->location != NULL && catchinfo->dtor != NULL) {
        ((DtorFunc)catchinfo->dtor)(catchinfo->location, -1);
    }
}

asm void __throw(char* throwtype, void* location, void* dtor) {
    nofralloc
    stwu r1, -0x2c0(r1)
    mflr r0
    stw r0, 0x2c4(r1)
    stw r3, 0x8(r1)
    stw r4, 0xc(r1)
    stw r5, 0x10(r1)
    stmw r13, 0x24c(r1)
    stfd f14, 0xf8(r1)
    addi r3, r1, 0x100
    psq_stx f14, 0, r3, 0, 0
    stfd f15, 0x108(r1)
    addi r3, r1, 0x110
    psq_stx f15, 0, r3, 0, 0
    stfd f16, 0x118(r1)
    addi r3, r1, 0x120
    psq_stx f16, 0, r3, 0, 0
    stfd f17, 0x128(r1)
    addi r3, r1, 0x130
    psq_stx f17, 0, r3, 0, 0
    stfd f18, 0x138(r1)
    addi r3, r1, 0x140
    psq_stx f18, 0, r3, 0, 0
    stfd f19, 0x148(r1)
    addi r3, r1, 0x150
    psq_stx f19, 0, r3, 0, 0
    stfd f20, 0x158(r1)
    addi r3, r1, 0x160
    psq_stx f20, 0, r3, 0, 0
    stfd f21, 0x168(r1)
    addi r3, r1, 0x170
    psq_stx f21, 0, r3, 0, 0
    stfd f22, 0x178(r1)
    addi r3, r1, 0x180
    psq_stx f22, 0, r3, 0, 0
    stfd f23, 0x188(r1)
    addi r3, r1, 0x190
    psq_stx f23, 0, r3, 0, 0
    stfd f24, 0x198(r1)
    addi r3, r1, 0x1a0
    psq_stx f24, 0, r3, 0, 0
    stfd f25, 0x1a8(r1)
    addi r3, r1, 0x1b0
    psq_stx f25, 0, r3, 0, 0
    stfd f26, 0x1b8(r1)
    addi r3, r1, 0x1c0
    psq_stx f26, 0, r3, 0, 0
    stfd f27, 0x1c8(r1)
    addi r3, r1, 0x1d0
    psq_stx f27, 0, r3, 0, 0
    stfd f28, 0x1d8(r1)
    addi r3, r1, 0x1e0
    psq_stx f28, 0, r3, 0, 0
    stfd f29, 0x1e8(r1)
    addi r3, r1, 0x1f0
    psq_stx f29, 0, r3, 0, 0
    stfd f30, 0x1f8(r1)
    addi r3, r1, 0x200
    psq_stx f30, 0, r3, 0, 0
    stfd f31, 0x208(r1)
    addi r3, r1, 0x210
    psq_stx f31, 0, r3, 0, 0
    mfcr r3
    stw r3, 0x298(r1)
    lwz r3, 0x0(r1)
    lwz r4, 0x4(r3)
    stw r3, 0x29c(r1)
    stw r3, 0x2a4(r1)
    stw r4, 0x2a8(r1)
    lwz r3, 0x8(r1)
    stw r3, 0x2ac(r1)
    lwz r3, 0xc(r1)
    stw r3, 0x2b0(r1)
    lwz r3, 0x10(r1)
    stw r3, 0x2b4(r1)
    addi r3, r1, 0x18
    bl ExPPC_ThrowHandler
    nop
    lwz r0, 0x2c4(r1)
    mtlr r0
    addi r1, r1, 0x2c0
    blr
}

