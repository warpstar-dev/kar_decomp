#ifndef _MSL_STDARG_H_
#define _MSL_STDARG_H_

/* MSL_C <stdarg.h> for PowerPC EABI (va_list = the 12-byte register-save cursor; __va_arg is src/game/__va_arg.c). */

typedef struct __va_list_t {
    char gpr;
    char fpr;
    char reserved[2];
    char* input_arg_area;
    char* reg_save_area;
} __va_list[1];
typedef __va_list va_list;

#ifdef __cplusplus
extern "C" {
#endif

extern void __builtin_va_info(void*);
void* __va_arg(va_list v_list, int type); /* the definer's int (MSL __va_arg.c) */

#ifdef __cplusplus
}
#endif

#define va_start(ap, fmt) ((void)fmt, __builtin_va_info(&ap))
#define va_arg(ap, t) (*((t*)__va_arg(ap, _var_arg_typeof(t))))
#define va_end(ap) (void)0

#endif
