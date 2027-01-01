/* MetroTRK MWCriticalSection_gc (Pikmin 2: same three functions in this order, 0x58 bytes) */
#include "types.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/trk.h"

void MWExitCriticalSection(s32* cs) {
    OSRestoreInterrupts(*cs);
}

void MWEnterCriticalSection(s32* cs) {
    *cs = (s32)OSDisableInterrupts();
}

void MWInitializeCriticalSection(s32* cs) {
}
