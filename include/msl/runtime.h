#ifndef _MSL_RUNTIME_H_
#define _MSL_RUNTIME_H_

/* PowerPC EABI runtime helpers (Runtime.PPCEABI: runtime.c, __cvt_*, __ptmf_*). the register
 * save/restore entry points are reached only from asm `bl`; the forms are their definers'
 * ((void) for the asm bodies that no C code calls). */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void _savegpr_14(void);
void _savegpr_15(void);
void _savegpr_16(void);
void _savegpr_17(void);
void _savegpr_18(void);
void _savegpr_19(void);
void _savegpr_20(void);
void _savegpr_21(void);
void _savegpr_22(void);
void _savegpr_23(void);
void _savegpr_24(void);
void _savegpr_25(void);
void _savegpr_26(void);
void _savegpr_27(void);
void _savegpr_28(void);
void _savegpr_29(void);
void _savegpr_30(void);
void _savegpr_31(void);
void _restgpr_14(void);
void _restgpr_15(void);
void _restgpr_16(void);
void _restgpr_17(void);
void _restgpr_18(void);
void _restgpr_19(void);
void _restgpr_20(void);
void _restgpr_21(void);
void _restgpr_22(void);
void _restgpr_23(void);
void _restgpr_24(void);
void _restgpr_25(void);
void _restgpr_26(void);
void _restgpr_27(void);
void _restgpr_28(void);
void _restgpr_29(void);
void _restgpr_30(void);
void _restgpr_31(void);

void _savefpr_14(void);
void _savefpr_15(void);
void _savefpr_16(void);
void _savefpr_17(void);
void _savefpr_18(void);
void _savefpr_19(void);
void _savefpr_20(void);
void _savefpr_21(void);
void _savefpr_22(void);
void _savefpr_23(void);
void _savefpr_24(void);
void _savefpr_25(void);
void _savefpr_26(void);
void _savefpr_27(void);
void _savefpr_28(void);
void _savefpr_29(void);
void _savefpr_30(void);
void _savefpr_31(void);
void _restfpr_14(void);
void _restfpr_15(void);
void _restfpr_16(void);
void _restfpr_17(void);
void _restfpr_18(void);
void _restfpr_19(void);
void _restfpr_20(void);
void _restfpr_21(void);
void _restfpr_22(void);
void _restfpr_23(void);
void _restfpr_24(void);
void _restfpr_25(void);
void _restfpr_26(void);
void _restfpr_27(void);
void _restfpr_28(void);
void _restfpr_29(void);
void _restfpr_30(void);
void _restfpr_31(void);

u32 __cvt_fp2unsigned(f64 d);
void __save_fpr(void);
void __restore_fpr(void);
void __save_gpr(void);
void __restore_gpr(void);
void __div2u(void);
void __mod2u(void);
u64 __cvt_dbl_usll(f64 x);
s64 __div2i(s64 a, s64 b);
f32 __cvt_sll_flt(s64 x);
void __mod2i(void);
void __shl2i(void);
void __shr2u(void);
void __shr2i(void);
void __ptmf_scall(void);

#ifdef __cplusplus
}
#endif

#endif
