#include "types.h"
#include "msl/stdarg.h"
#include "dolphin/os/OSError.h"
#include "dolphin/ai.h"
#include "dolphin/os.h"
#include "dolphin/db.h"
#include "sysdolphin/baselib/video.h"
#include "sysdolphin/baselib/debugconsole_main.h"
#include "sysdolphin/baselib/hsd_393C.h"
#include "game/lbnet.h"
#include "game/lbdebug.h"
#include "game/lbaudio.h"
#include "game/gmmain.h"

void db_ClearFPUExceptions(void) {
}

void db_HSDPanicHandler(OSContext* ctx, ...) {
    AIStopDMA();
    AIRegisterDMACallback(NULL);
    HSD_VISetUserPreRetraceCallback(NULL);
    HSD_VISetUserPostRetraceCallback(NULL);
    PadAlarm_CancelAlarm();
    OSReport("%s\n", db_build_timestamp);
    OSReport("%s\n", gmRomInfoText);
    Exception_ReportStackTrace(ctx, 0x10);
    dcSetStartDelay(0x1388);
    Exception_StoreDebugLevel(DbLevel);
    dcStart(ctx);
}

void db_OSErrorHandler(s32 error, OSContext* ctx, ...) {
    va_list ap;
    s32 a;
    s32 b;

    va_start(ap, ctx);
    a = va_arg(ap, s32);
    b = va_arg(ap, s32);
    va_end(ap);
    AIStopDMA();
    AIRegisterDMACallback(NULL);
    HSD_VISetUserPreRetraceCallback(NULL);
    HSD_VISetUserPostRetraceCallback(NULL);
    PadAlarm_CancelAlarm();
    OSReport("%s\n", db_build_timestamp);
    OSReport("%s\n", gmRomInfoText);
    Exception_ReportStackTrace(ctx, 0x10);
    Exception_ReportCodeline(error, a, b, ctx);
    dcSetStartDelay(0x1388);
    Exception_StoreDebugLevel(DbLevel);
    dcStart(ctx);
}

void db_SetupCrashHandler(void) {
    if (DBIsDebuggerPresent() == 0) {
        ReportConsole_Init(OSAllocFromArenaLo(0x2000, 4), 0x2000);
        dcInstallHandlers(db_HSDPanicHandler, db_OSErrorHandler, 1);
    }
}
