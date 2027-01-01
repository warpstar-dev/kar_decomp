#include "types.h"
#include "msl/stdarg.h"
#include "dolphin/db.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debugconsole_main.h"
#include "sysdolphin/baselib/debug.h"

/* the default HSD_SetPanicCallback callback: HSD_Panic calls it with the saved context */
void dcPanicCallback(OSContext* ctx, ...) {
    Exception_ReportStackTrace(ctx, 0x10);
    dcStart(ctx);
}

/* the default OS error handler installed with OSSetErrorHandler: error, context, then dsisr and dar */
void dcErrorHandler(s32 error, OSContext* ctx, ...)
{
    va_list ap;
    s32 a;
    s32 b;

    va_start(ap, ctx);
    a = va_arg(ap, s32);
    b = va_arg(ap, s32);
    va_end(ap);
    Exception_ReportStackTrace(ctx, 0x10);
    Exception_ReportCodeline(error, a, b, ctx);
    dcStart(ctx);
}

void dcInstallHandlers(void* console_cb, void* handler, u32 invert_mask) {
    u16 i;
    s32 enable;

    if (console_cb == 0) {
        console_cb = dcPanicCallback;
    }
    if (handler == 0) {
        handler = dcErrorHandler;
    }

    if (!DBIsDebuggerPresent()) {
        HSD_SetPanicCallback(console_cb);
    }

    for (i = 0; i < 17; i++) {
        switch (i) {
        case 4:
        case 7:
        case 8:
        case 9:
        case 16:
            enable = 0;
            break;
        case 6:
        case 10:
        case 12:
            if (DBIsDebuggerPresent()) {
                continue;
            }
            enable = 1;
            break;
        default:
            enable = 1;
            break;
        }

        if ((1 << i) & invert_mask) {
            enable = !enable;
        }

        if (enable) {
            OSSetErrorHandler(i, handler);
        }
    }
}
