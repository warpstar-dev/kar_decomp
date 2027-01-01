#include "types.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include "dolphin/dvd.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/synth.h"
#include "sysdolphin/baselib/controller.h"
#include "game/lbmemcard.h"
#include "game/padalarm.h"
#include "msl/string.h"
#include "game/lbdvd.h"
#include "game/gmglobal.h"
#include "game/lbnet.h"
#include "game/axdriver.h"
#include "game/lbhvqm.h"
#include "game/lbaudio.h"

s32 gmResetSystem(s32 arg0) {
    if (arg0 == 4) {
        return 0;
    }
    lbMemCardWaitIdle();
    HSD_PadReset();
    VISetPreRetraceCallback(0);
    VISetPostRetraceCallback(0);
    VISetBlack(1);
    VIFlush();
    VIWaitForRetrace();
    VIWaitForRetrace();
    OSResetSystem(1, 0, 0);
    return 0;
}

static LbDvdDiskError lbDvdDiskError; /* 0x80552338 */

void lbDvdInitDiskError(void) {
    memset(&lbDvdDiskError, 0, 0x10);
    lbDvdDiskError.step = -1;
    lbDvdDiskError.prev = -1;
    lbDvdDiskError.cur = -1;
    lbDvdDiskError.next = -1;
}

BOOL fn_lbDvd_HasDiskError(void) {
    return gmGetDiskError() != 0;
}

static inline s32 getDiskState(void) {
    switch (DVDGetDriveStatus()) {
    case 5:
        return 0;
    case 4:
        return 1;
    case 6:
        return 2;
    case 11:
        return 3;
    case -1:
        return 4;
    case 1:
        return 5;
    default:
        return -1;
    }
}

static inline void pollReset(void) {
    LbDvdDiskError* p = &lbDvdDiskError;
    s32 i;
    s32 n;

    n = PadAlarm_GetPadQueueNum();
    if (n) {
        for (i = 0; i < n; i++) {
            PadAlarm_RenewMasterStatus();
            PadAlarm_RenewCopyStatus();
            if (PadAlarm_IsTimerElapsed(0) && HSD_PadGetResetSwitch()) {
                gmResetSystem(p->cur);
            }
        }
    }
}

s32 lbDvdHandleDiskError(void) {
    LbDvdDiskError* s = &lbDvdDiskError;
    s32 disk;
    s32 st;

    st = disk = getDiskState();
    if (disk != -1 && disk != 5) {
        gmSetDiskError(1);
        HSD_SynthStreamPause();
        axdriver_PauseAllSlots();
        axdriver_PauseAllVoices();
        lbhvqm_PauseAllMovies(disk);
        if ((s32)lbNetIsLinked()) {
            lbNetUnlink();
            lbNetSetError(11);
            lbNetStartDisconnect();
        }
        lbErrorText_Create(st);
        do {
            PadAlarm_ReceiveMessage(0);
            pollReset();
            lbDvdUpdateDiskError();
            if (s->cur != s->prev) {
                lbErrorText_Set(s->prev, s->cur);
            }
            lbErrorText_Draw(s->cur);
            st = s->cur;
        } while (st != -1);
        HSD_SynthStreamResume();
        axdriver_ResumeAllSlots();
        axdriver_ResumeAllVoices();
        lbErrorText_Destroy(st);
        lbDvdDiskError.prev = -1;
        lbDvdDiskError.cur = -1;
    } else {
        gmSetDiskError(0);
    }
    return s->cur;
}

s32 lbDvdPollDiskError(void) {
    LbDvdDiskError* s = &lbDvdDiskError;
    return s->next = getDiskState();
}

s32 lbDvdGetNextDiskError(void) {
    return lbDvdDiskError.next;
}

void lbDvdUpdateDiskError(void) {
    BOOL intr = OSDisableInterrupts();
    lbDvdDiskError.prev = lbDvdDiskError.cur;
    lbDvdDiskError.cur = lbDvdDiskError.next;
    OSRestoreInterrupts(intr);
}

BOOL lbDvdStepDiskError(void) {
    BOOL intr = OSDisableInterrupts();
    lbDvdDiskError.prev = lbDvdDiskError.cur;
    lbDvdDiskError.cur = lbDvdDiskError.next;
    OSRestoreInterrupts(intr);
    lbDvdSetDiskErrorStep();
    return lbDvdGetDiskErrorStep() != -1;
}

s32 lbDvdSetDiskErrorStep(void) {
    LbDvdDiskError* s = &lbDvdDiskError;
    s32 a;
    s32 b;

    if (s->step == -1) {
        a = s->prev;
        if (a == 5) {
            a = -1;
        }
        b = s->cur;
        if (b == 5) {
            b = -1;
        }
        if (a == -1 && b == -1) {
            s->step = -1;
            return -1;
        }
        s->step = 0;
        return 0;
    }
    if (s->cur == -1) {
        s->step = 2;
        return 2;
    }
    s->step = 1;
    return 1;
}

s32 lbDvdGetDiskErrorStep(void) {
    return lbDvdDiskError.step;
}

s32 lbDvdDiskErrorThink(void) {
    LbDvdDiskError* s = &lbDvdDiskError;
    LbDvdDiskError* t;
    s32 i;
    s32 n;
    s32 st;

    n = PadAlarm_GetPadQueueNum();
    if (n) {
        for (i = 0; i < n; i++) {
            PadAlarm_RenewMasterStatus();
            PadAlarm_RenewCopyStatus();
            if (PadAlarm_IsTimerElapsed(0) && HSD_PadGetResetSwitch()) {
                gmResetSystem(s->cur);
            }
        }
    }
    t = &lbDvdDiskError;
    switch (t->step) {
    case 0:
        gmSetDiskError(1);
        st = lbDvdDiskError.cur;
        HSD_SynthStreamPause();
        axdriver_PauseAllSlots();
        axdriver_PauseAllVoices();
        lbhvqm_PauseAllMovies(st);
        if ((s32)lbNetIsLinked()) {
            lbNetUnlink();
            lbNetSetError(11);
            lbNetStartDisconnect();
        }
        lbErrorText_Create(st);
        lbErrorText_Draw(t->cur);
        return 0;
    case 1:
        if (t->cur != t->prev) {
            lbErrorText_Set(t->prev, t->cur);
        }
        lbErrorText_Draw(t->cur);
        return 0;
    case 2:
        st = t->cur;
        HSD_SynthStreamResume();
        axdriver_ResumeAllSlots();
        axdriver_ResumeAllVoices();
        lbErrorText_Destroy(st);
        t->cur = -1;
        lbDvdDiskError.prev = -1;
        s->step = -1;
        return 0;
    case -1:
        OSReport("[LbDvdError] No Error. Why do LOOP continue ?\n");
        return 0;
    }
    return 0;
}
