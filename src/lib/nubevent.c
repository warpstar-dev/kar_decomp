#include "types.h"
#include "dolphin/trk.h"

static EventQueue gTRKEventQueue;

static inline void* TRKCopyEvent(void* dst, void* src) {
    return TRK_memcpy(dst, src, sizeof(NubEvent));
}

int TRKInitializeEventQueue(void) {
    TRKInitializeMutex(&gTRKEventQueue);
    TRKAcquireMutex(&gTRKEventQueue);
    gTRKEventQueue.fCount = 0;
    gTRKEventQueue.fFirst = 0;
    gTRKEventQueue.fEventID = 0x100;
    TRKReleaseMutex(&gTRKEventQueue);
    return 0;
}

BOOL TRKGetNextEvent(NubEvent* ev) {
    BOOL ret = FALSE;

    TRKAcquireMutex(&gTRKEventQueue);

    if (gTRKEventQueue.fCount > 0) {
        TRKCopyEvent(ev, &gTRKEventQueue.fEventList[gTRKEventQueue.fFirst]);
        gTRKEventQueue.fCount--;
        gTRKEventQueue.fFirst++;

        if (gTRKEventQueue.fFirst == 2) {
            gTRKEventQueue.fFirst = 0;
        }

        ret = TRUE;
    }

    TRKReleaseMutex(&gTRKEventQueue);
    return ret;
}

int TRKPostEvent(NubEvent* ev) {
    int ret = 0;
    int evID;

    TRKAcquireMutex(&gTRKEventQueue);

    if (gTRKEventQueue.fCount == 2) {
        ret = 0x100;
    } else {
        evID = (gTRKEventQueue.fFirst + gTRKEventQueue.fCount) % 2;
        TRKCopyEvent(&gTRKEventQueue.fEventList[evID], ev);
        gTRKEventQueue.fEventList[evID].fID = gTRKEventQueue.fEventID;
        gTRKEventQueue.fEventID++;

        if ((u32)gTRKEventQueue.fEventID < 256) {
            gTRKEventQueue.fEventID = 256;
        }

        gTRKEventQueue.fCount++;
    }

    TRKReleaseMutex(&gTRKEventQueue);
    return ret;
}

void TRKConstructEvent(NubEvent* event, int eventType) {
    event->fType = eventType;
    event->fID = 0;
    event->fMessageBufferID = -1;
}

void TRKDestructEvent(NubEvent* event) {
    TRKReleaseBuffer(event->fMessageBufferID);
}
