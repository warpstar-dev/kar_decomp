#ifndef _GAME_PADALARM_H_
#define _GAME_PADALARM_H_

/*
 * the pad-read alarm (0x800625CC..0x80062C9C: PadAlarm_Callback, PadAlarm_SendMessage / _ReceiveMessage).
 * One 0xB0 state (padAlarm): a periodic OSAlarm that runs PadAlarm_Callback, the SI sampling rate
 * derived from its period (PadAlarm_ApplyReqPeriod), one frame timer, and two one-message queues the callback posts to. Layout from PadAlarm_Init's init (the queues at 0x34 + i * 0x24, their
 * message at 0x54 + i * 0x24, two of them).
 */

#include "types.h"
#include "dolphin/os.h"

void PadAlarm_Callback(OSAlarm* alarm, OSContext* context);   /* the periodic alarm's handler */

typedef struct PadAlarmTimer {
    /* 0x00 */ s64 period;
    /* 0x08 */ s64 accum;   /* += PadAlarm.period each tick (PadAlarm_RenewCopyStatus) */
    /* 0x10 */ s32 flag;    /* the tick wrapped (PadAlarm_IsTimerElapsed) */
    /* 0x14 */ s32 pad14;
} PadAlarmTimer;

typedef struct PadAlarmQueue {
    OSMessageQueue q;
    void* msg;
} PadAlarmQueue;

typedef struct PadAlarm {
    /* 0x00 */ PadAlarmTimer timer[1];
    /* 0x18 */ u32 sampling_rate;   /* PADSetSamplingRate's argument (<= 11) */
    /* 0x1C */ u8 pad1C[4];
    /* 0x20 */ s64 req_period;      /* PadAlarm_SetReqPeriod */
    /* 0x28 */ s64 period;          /* the alarm's period */
    /* 0x30 */ s32 alarm_set;
    /* 0x34 */ PadAlarmQueue queue[2];
    /* 0x80 */ OSAlarm alarm;
    /* 0xA8 */ void (*cb)(void);    /* run at the end of PadAlarm_Callback (PadAlarm_SetCallback) */
} PadAlarm;

extern PadAlarm padAlarm;

void PadAlarm_Init(void (*cb)(void));
void PadAlarm_SetCallback(void (*cb)(void));
u8 PadAlarm_GetPadQueueNum(void);

#endif
