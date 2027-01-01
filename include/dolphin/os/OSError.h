#ifndef _DOLPHIN_OS_OSERROR_H_
#define _DOLPHIN_OS_OSERROR_H_

/* Dolphin SDK OSError.c: debug report / panic (SDK os.h declares them; kept apart so a game unit does not pull the os.h
 * types). */

#include "types.h"

struct OSContext;

#ifdef __cplusplus
extern "C" {
#endif

/* OSError.c's error handler table */
typedef u16 OSError;
typedef void (*OSErrorHandler)(OSError error, struct OSContext* context, ...);
OSErrorHandler OSSetErrorHandler(OSError error, OSErrorHandler handler);
extern OSErrorHandler __OSErrorTable[17];

void OSReport(const char* msg, ...);
struct GXColor;
void OSFatal(struct GXColor fg, struct GXColor bg, const char* msg); /* OSFatal.c */
void OSPanic(const char* file, int line, const char* msg, ...);
struct OSContext;
void __OSUnhandledException(u8 exception, struct OSContext* context, u32 dsisr, u32 dar);

#ifdef __cplusplus
}
#endif

#endif
