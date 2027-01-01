#include "types.h"
#include "dolphin/db.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os.h"
#include "dolphin/base/PPCArch.h"

static DBInterface* __DBInterface;
static BOOL DBVerbose;

void DBInit(void) {
    __DBInterface = (DBInterface*)(0x40 + 0x80000000);
    __DBInterface->ExceptionDestination = (void (*)(void))((u32)__DBExceptionDestination - 0x80000000);
    DBVerbose = TRUE;
}

BOOL DBIsDebuggerPresent(void) {
    if (__DBInterface == NULL) {
        return FALSE;
    }
    return __DBInterface->bPresent;
}

static void __DBExceptionDestinationAux(void) {
    u32* contextAddr;
    OSContext* context;

    contextAddr = (u32*)0xC0;
    context = (void*)(*contextAddr + 0x80000000);
    OSReport("DBExceptionDestination\n");
    OSDumpContext(context);
    PPCHalt();
}

asm void __DBExceptionDestination(void) {
    nofralloc
    mfmsr r3
    ori r3, r3, 0x30
    mtmsr r3
    b __DBExceptionDestinationAux
}

BOOL __DBIsExceptionMarked(u8 exception) {
    u32 mask = (1 << exception);
    return __DBInterface->exceptionMask & mask;
}

void DBPrintf(char* str, ...) {
}
