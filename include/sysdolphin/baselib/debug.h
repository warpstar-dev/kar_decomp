#ifndef _KAR_HSD_DEBUG_H_
#define _KAR_HSD_DEBUG_H_

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void __assert(const char* file, int line, const char* cond);
void HSD_Panic(const char* file, int line, const char* msg);
typedef void (*ReportCallback)(const unsigned char*, u32);
typedef void (*PanicCallback)(void*, ...);
ReportCallback HSD_SetReportCallback(ReportCallback cb);
PanicCallback HSD_SetPanicCallback(PanicCallback cb);
void fn_OSReport(char* fmt, ...);

#ifdef __cplusplus
}
#endif

/*
 * MWCC expands __FILE__ to the bare file name ("fobj.c", "object.h"), which
 * is exactly what KAR's assert strings contain. Name ported files like the
 * original TU (lib/fobj.c) and this macro reproduces the pooled strings.
 * Line numbers must be taken from the target asm (KAR != Melee).
 */
#define HSD_ASSERT(line, cond) \
    ((cond) ? ((void) 0) : __assert(__FILE__, line, #cond))
#define HSD_ASSERTMSG(line, cond, msg) \
    ((cond) ? ((void) 0) : __assert(__FILE__, line, msg))
#define HSD_PANIC(line, msg) HSD_Panic(__FILE__, line, msg)

/*
 * The same assert in a split unit: the file name and condition text are pooled
 * strings that live in another unit's data, so the caller names the string
 * symbols (HSD_ASSERTSTR(file_c, line, cond, cond_str)). Expands exactly like
 * HSD_ASSERT.
 */
#define HSD_ASSERTSTR(file, line, cond, str) \
    ((cond) ? ((void) 0) : __assert(file, line, str))

/* debug.c: the return address `level` frames up (lbaudio.c's heap reports) */
u32 HSD_GetStackFrameReturnAddress(int level);

#endif
