#include "types.h"
#include "dolphin/trk.h"

BOOL usr_puts_serial(const char* msg)
{
    BOOL connect_ = FALSE;
    char c;
    char buf[2];

    while (!connect_ && (c = *msg++) != '\0') {
        BOOL connect = GetTRKConnected();
        buf[0] = c;
        buf[1] = '\0';

        SetTRKConnected(FALSE);
        OSReport(buf); /* no prototype in scope: with OSError.h's variadic one the call has a crclr that the DOL does not have */

        SetTRKConnected(connect);
        connect_ = FALSE;
    }
    return connect_;
}

void usr_put_initialize(void) {
}
