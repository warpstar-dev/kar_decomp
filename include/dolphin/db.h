#ifndef _DOLPHIN_DB_H_
#define _DOLPHIN_DB_H_

/* Dolphin SDK DB (debugger interface: db.c, DBInterface). */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void DBClose(void);
void DBInitComm(int* inputFlagPtr, int* mtrCallback);
void DBInitInterrupts(void);
BOOL DBIsDebuggerPresent(void);
void DBInit(void);
void DBOpen(void);
void DBPrintf(char* str, ...);
int DBQueryData(void);
int DBRead(void* data, u32 param2);
int DBWrite(const void* data, u32 size);
void __DBExceptionDestination(void);
BOOL __DBIsExceptionMarked(u8 exception);

#ifdef __cplusplus
}
#endif

/* the debugger interface block (__DBInterface; DB units). */
typedef struct DBInterface {
    u32 bPresent;
    u32 exceptionMask;
    void (*ExceptionDestination)(void);
    void* exceptionReturn;
} DBInterface;


#endif
