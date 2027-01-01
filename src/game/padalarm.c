#include "types.h"
#include "dolphin/os.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/pad.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/spline.h"
#include "game/padalarm.h"
#include "game/lbnet.h"
#include "game/lbdvd.h"
#include "game/lbaudio.h"

void PadAlarm_Callback(OSAlarm* alarm, OSContext* context) {
    HSD_PadData now;
    s32 i;

    for (i = 0; i < 2; i++) {
        PadAlarm_SendMessage(i);
    }
    lbDvdPollDiskError();
    HSD_PadPollResetSwitch();
    HSD_PadRumbleInterpret();
    if (lbNetGetLinkMode() == 0) {
        HSD_PadReadStatus(&now);
        HSD_PadResetRawErrorChannels(&now);
        HSD_PadPushPrimaryRawQueue(&now, 0);
        PadAlarm_SendMessage(0);
    }
    if (padAlarm.cb != NULL) {
        padAlarm.cb();
    }
}

PadAlarm padAlarm;

/* the pad alarm */

#define S padAlarm
#define TIMER_CLOCK (*(u32*)0x800000F8 / 4)

void PadAlarm_ApplyReqPeriod(void)
{
    u32 clk;
    s64 t;
    s64 u;
    s32 i;
    u32 n;

    if (S.req_period == S.timer[0].period) {
        return;
    }
    S.timer[0].period = S.req_period;
    if (S.timer[0].accum >= S.timer[0].period) {
        S.timer[0].accum = 0;
    }
    clk = TIMER_CLOCK;
    t = (u64)(f32)clk;
    for (i = 0; i < 1; i++) {
        if (S.timer[i].period < t) {
            t = S.timer[i].period;
        }
    }
    u = (u64)((1.0f / 60.0f) * (f32)clk);
    if (t >= u) {
        t = u;
    }
    if (S.period == t) {
        return;
    }
    S.period = t;
    n = t / (clk / 1000);
    if (n > 11) {
        n = 11;
    }
    if (S.sampling_rate != n) {
        PADSetSamplingRate(n);
        S.sampling_rate = n;
    }
    if (S.alarm_set != 0) {
        OSCancelAlarm(&S.alarm);
    }
    OSCreateAlarm(&S.alarm);
    OSSetPeriodicAlarm(&S.alarm, S.period, S.period, PadAlarm_Callback);
    S.alarm_set = 1;
}

void PadAlarm_SetReqPeriod(u64 req_period) {
    padAlarm.req_period = req_period;
}

void PadAlarm_ResetTimer(void) {
    padAlarm.timer[0].accum = 0;
}

u8 PadAlarm_GetPadQueueNum(void) {
    s32 intr;
    u8 n;

    intr = (s32)OSDisableInterrupts();
    if (lbNetGetLinkMode() == 0) {
        n = HSD_PadGetRawQueueCount();
    } else {
        n = HSD_PadGetMappedRawQueueCount();
    }
    (s32)OSRestoreInterrupts(intr);
    return n;
}

void PadAlarm_SendMessage(s32 i) {
    OSSendMessage(&padAlarm.queue[i].q, (void*)1, 0);
}

void PadAlarm_ReceiveMessage(s32 i) {
    void* msg;

    OSReceiveMessage(&padAlarm.queue[i].q, &msg, 1);
}

void PadAlarm_RenewMasterStatus(void) {
    if (lbNetGetLinkMode() == 0) {
        HSD_PadRenewMasterStatus();
    } else {
        HSD_PadRenewMappedMasterStatus();
    }
}

void PadAlarm_RenewCopyStatus(void) {
    s32 i;
    PadAlarmTimer* t;
    for (i = 0; i < 1; i++) {
        t = &padAlarm.timer[i];
        t->accum += padAlarm.period;
        if (t->accum >= t->period) {
            t->accum -= t->period;
            t->flag = 1;
        } else {
            t->flag = 0;
        }
    }
    if (PadAlarm_IsTimerElapsed(0) != 0) {
        if (lbNetGetLinkMode() == 0) {
            HSD_PadRenewCopyStatus();
        } else {
            HSD_PadRenewMappedCopyStatus();
        }
    }
}

s32 PadAlarm_IsTimerElapsed(s32 i) {
    return padAlarm.timer[i].flag;
}

void PadAlarm_CancelAlarm(void) {
    s32 intr = (s32)OSDisableInterrupts();
    PadAlarm* s = &padAlarm;
    if (s->alarm_set != 0) {
        OSCancelAlarm(&s->alarm);
        s->alarm_set = 0;
    }
    (s32)OSRestoreInterrupts(intr);
}

void PadAlarm_SetCallback(void (*cb)(void)) {
    s32 intr = (s32)OSDisableInterrupts();
    padAlarm.cb = cb;
    (s32)OSRestoreInterrupts(intr);
}

static inline void initTimer(PadAlarm* s)
{
    s->timer[0].period = (1.0f / 60.0f) * (f32)TIMER_CLOCK;
    s->timer[0].accum = 0;
    s->timer[0].flag = 0;
}
/* s first holds the callback, then &padAlarm: that reuse gives the original's registers, as does the assignment inside
 * the call's argument. PadAlarm_ApplyReqPeriod is called through a cast so that it stays a call. */
void PadAlarm_Init(void (*cb)(void))
{
    s32 i;
    PadAlarm* s;
    s = (PadAlarm*)cb;
    ((void (*)(void))s)();
    initTimer(s = &padAlarm);
    padAlarm.sampling_rate = 0;
    padAlarm.alarm_set = 0;
    padAlarm.cb = 0;
    for (i = 0; i < 2; i++) {
        OSInitMessageQueue(&s->queue[i].q, &s->queue[i].msg, 1);
    }
    lbNetClearState();
    padAlarm.timer[0].period = 0;
    padAlarm.period = 0;
    padAlarm.req_period = (1.0f / 60.0f) * (f32)TIMER_CLOCK;
    PadAlarm_ApplyReqPeriod();
}
