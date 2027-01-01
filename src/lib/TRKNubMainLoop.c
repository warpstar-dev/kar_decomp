#include "types.h"
#include "dolphin/trk.h"

static inline void TRKHandleRequestEvent(NubEvent* ev) {
    TRKDispatchMessage((void*)TRKGetBuffer(ev->fMessageBufferID));
}

static inline void TRKHandleSupportEvent(NubEvent* ev) {
    TRKTargetSupportRequest();
}

static inline void TRKIdle(void) {
    if (!TRKTargetStopped()) {
        TRKTargetContinue();
    }
}

void TRKNubMainLoop(void) {
    NubEvent event;
    BOOL done = FALSE;
    BOOL input_polled = FALSE;

    while (!done) {
        if (TRKGetNextEvent(&event) != FALSE) {
            input_polled = FALSE;
            switch (event.fType) {
            case 0:
                break;
            case 2:
                TRKHandleRequestEvent(&event);
                break;
            case 1:
                done = TRUE;
                break;
            case 3:
            case 4:
                TRKTargetInterrupt(&event);
                break;
            case 5:
                TRKHandleSupportEvent(&event);
                break;
            }
            TRKDestructEvent(&event);
        } else if (!input_polled || *gTRKInputPendingPtr != 0) {
            input_polled = TRUE;
            TRKGetInput();
        } else {
            TRKIdle();
            input_polled = FALSE;
        }
    }
}
