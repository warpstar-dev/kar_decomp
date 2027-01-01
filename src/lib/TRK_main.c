#include "types.h"
#include "dolphin/trk.h"

static int TRK_mainError;

int TRK_main(void)
{
    MWTRACE(1, "TRK_Main \n");

    TRK_mainError = TRKInitializeNub();

    if (!TRK_mainError) {
        TRKNubWelcome();
        TRKNubMainLoop();
    }

    return TRK_mainError = TRKTerminateNub();
}
