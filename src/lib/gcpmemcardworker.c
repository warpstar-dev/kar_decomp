#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/os/OSInterrupt.h"
#include "sysdolphin/baselib/memory.h"
#include "game/gcpmemcard.h"
#include "game/hvqm4playerdx.h"

/*
 * The memory card library's worker thread and its probe alarm, the sector checksum and the payload cipher. A file of its
 * own: every call it makes to the byte helpers before it is kept, although they are small enough to be inlined.
 */

static GcpMemCardWorker gcpMemCardWorkerThread;

void gcpmemcard_SetWorkerPriority(s32 x)
{
    GcpMemCardWorker* base = &gcpMemCardWorkerThread;

    if (x < 0 || x > 0x1F) {
        x = 0x1F;
    }
    base->priority = x;
}

void gcpmemcard_SetWorkerStack(u8* stack, u32 size)
{
    gcpMemCardWorkerThread.stack = stack;
    gcpMemCardWorkerThread.stackSize = size;
}

void gcpmemcard_SetWorkerFunc(void* (*func)(void*))
{
    gcpMemCardWorkerThread.func = func;
}

void gcpmemcard_ProbeTimerCallback(OSAlarm* alarm, OSContext* context)
{
    GcpMemCardWorker* p = &gcpMemCardWorkerThread;

    if (gcpmemcard_PollCardProbeStatus() != 0) {
        OSIsThreadSuspended(&p->thread);
    }
}

s32 gcpmemcard_StartWorkerThread(void* arg)
{
    s32 r;
    GcpMemCardWorker *base = &gcpMemCardWorkerThread;

    if (OSCreateThread(&base->thread, base->func, arg, base->stack + base->stackSize,
                          base->stackSize, base->priority, base->attr) == 0) {
        return -1;
    }
    OSReport("thread start pri is %d\n", base->priority);
    r = OSResumeThread(&base->thread);
    OSCreateAlarm(&gcpMemCardWorkerThread.alarm);
    gcpMemCardWorkerThread.period = 0xA4CB8;
    OSSetPeriodicAlarm(&gcpMemCardWorkerThread.alarm, gcpMemCardWorkerThread.period, gcpMemCardWorkerThread.period,
                       gcpmemcard_ProbeTimerCallback);
    return r;
}

void gcpmemcard_SuspendWorkerThread(void)
{
    OSSuspendThread(&gcpMemCardWorkerThread.thread);
}

void gcpmemcard_ResumeWorkerThread(void)
{
    GcpMemCardWorker* p = &gcpMemCardWorkerThread;

    if (OSIsThreadSuspended(&p->thread) != 0) {
        OSResumeThread(&p->thread);
    }
}

void gcpmemcard_InitWorkerThreadDefaults(void)
{
    gcpmemcard_FillBytes(&gcpMemCardWorkerThread, 0, sizeof(gcpMemCardWorkerThread));
    gcpMemCardWorkerThread.priority = 0xF;
}

s32 gcpmemcard_VerifySectorChecksum(u8* data, s32 len) {
    u8 check[16];

    HSD_Checksum(data + 16, len - 16, check);
    return gcpmemcard_CompareBytes(check, data, 16) == 0;
}

void HSD_Checksum(u8* data, s32 len, void* out) {
    u8 key[16];
    s32 i;

    key[0] = 0x01;
    key[1] = 0x23;
    key[2] = 0x45;
    key[3] = 0x67;
    key[4] = 0x89;
    key[5] = 0xab;
    key[6] = 0xcd;
    key[7] = 0xef;
    key[8] = 0xfe;
    key[9] = 0xdc;
    key[10] = 0xba;
    key[11] = 0x98;
    key[12] = 0x76;
    key[13] = 0x54;
    key[14] = 0x32;
    key[15] = 0x10;
    for (i = 0; i < len; i++) {
        key[i % 16] += *data++;
    }
    for (i = 1; i < 16; i++) {
        if (key[i - 1] == key[i]) {
            key[i] = key[i] ^ 0xff;
        }
    }
    gcpmemcard_CopyBytes(out, key, 16);
}

s32 gcpMemCardPayloadKeys[13] = {
    0x26, 0xFF, 0xE8, 0xEF, 0x42, 0xD6, 0x01,
    0x54, 0x14, 0xA3, 0x80, 0xFD, 0x6E,
};
u8 encryptByte(u8 prev, s32 cur)
{
    u8 c;

    c = prev ^ cur;
    c ^= gcpMemCardPayloadKeys[prev % 13];

    switch (prev % 7) {
    case 6:
        c = (c & 0x1) | ((c << 3) & 0x10) | ((c >> 1) & 0x2) | ((c << 2) & 0x20) | ((c >> 2) & 0x4) | ((c << 1) & 0x40) | ((c >> 3) & 0x8) | (c & 0x80);
        break;
    case 5:
        c = ((c << 3) & 0x8) | ((c >> 1) & 0x1) | (c & 0x4) | ((c << 3) & 0x40) | ((c << 1) & 0x20) | ((c >> 1) & 0x10) | ((c << 1) & 0x80) | ((c >> 6) & 0x2);
        break;
    case 4:
        c = ((c << 6) & 0x40) | ((c << 4) & 0x20) | ((c >> 2) & 0x1) | ((c >> 2) & 0x2) | ((c >> 1) & 0x8) | ((c << 2) & 0x80) | ((c >> 4) & 0x4) | ((c >> 3) & 0x10);
        break;
    case 3:
        c = ((c << 1) & 0x2) | ((c << 2) & 0x8) | ((c << 5) & 0x80) | ((c << 1) & 0x10) | ((c >> 4) & 0x1) | ((c >> 3) & 0x4) | ((c >> 1) & 0x20) | ((c >> 1) & 0x40);
        break;
    case 2:
        c = ((c << 7) & 0x80) | ((c << 1) & 0x4) | ((c << 3) & 0x20) | ((c >> 3) & 0x1) | ((c << 2) & 0x40) | ((c >> 4) & 0x2) | ((c >> 2) & 0x10) | ((c >> 4) & 0x8);
        break;
    case 1:
        c = ((c & 1) << 5) | ((c << 5) & 0x40) | ((c << 2) & 0x10) | (c & 0x8) | ((c << 3) & 0x80) | ((c >> 5) & 0x1) | ((c >> 5) & 0x2) | ((c >> 5) & 0x4);
        break;
    case 0:
        c = ((c << 2) & 0x4) | (c & 0x2) | ((c << 4) & 0x40) | ((c << 4) & 0x80) | (c & 0x10) | ((c >> 2) & 0x8) | ((c >> 6) & 0x1) | ((c >> 2) & 0x20);
        break;
    }
    return c;
}

s32 HSD_Encrypt(u8* data, s32 len) {
    s32 i;

    if (data == NULL) {
        return -1;
    }
    for (i = 16; i < len; i++) {
        data[i] = encryptByte(data[i - 1], data[i]);
    }
    return 0;
}

u8 decryptByte(u8 prev, u8 cur) {
    u8 c = cur;

    switch (prev % 7) {
    case 6:
        c = (c & 1) | ((c << 1) & 4) | ((c << 2) & 0x10) | ((c << 3) & 0x40) | ((c >> 3) & 2) |
            ((c >> 2) & 8) | ((c >> 1) & 0x20) | (c & 0x80);
        break;
    case 5:
        c = ((c << 1) & 2) | ((c << 6) & 0x80) | (c & 4) | ((c >> 3) & 1) | ((c << 1) & 0x20) |
            ((c >> 1) & 0x10) | ((c >> 3) & 8) | ((c >> 1) & 0x40);
        break;
    case 4:
        c = ((c & 1) << 2) | ((c << 2) & 8) | ((c << 4) & 0x40) | ((c << 1) & 0x10) |
            ((c << 3) & 0x80) | ((c >> 4) & 2) | ((c >> 6) & 1) | ((c >> 2) & 0x20);
        break;
    case 3:
        c = ((c << 4) & 0x10) | ((c >> 1) & 1) | ((c << 3) & 0x20) | ((c >> 2) & 2) |
            ((c >> 1) & 8) | ((c << 1) & 0x40) | ((c << 1) & 0x80) | ((c >> 5) & 4);
        break;
    case 2:
        c = ((c << 3) & 8) | ((c << 4) & 0x20) | ((c >> 1) & 2) | ((c << 4) & 0x80) |
            ((c << 2) & 0x40) | ((c >> 3) & 4) | ((c >> 2) & 0x10) | ((c >> 7) & 1);
        break;
    case 1:
        c = ((c & 1) << 5) | ((c << 5) & 0x40) | ((c & 4) << 5) | (c & 8) | ((c >> 2) & 4) |
            ((c >> 5) & 1) | ((c >> 5) & 2) | ((c >> 3) & 0x10);
        break;
    case 0:
        c = ((c << 6) & 0x40) | (c & 2) | ((c >> 2) & 1) | ((c << 2) & 0x20) | (c & 0x10) |
            ((c << 2) & 0x80) | ((c >> 4) & 4) | ((c >> 4) & 8);
        break;
    }

    c ^= gcpMemCardPayloadKeys[prev % 13];
    c ^= prev;
    return c;
}

s32 HSD_Decrypt(u8* data, s32 len) {
    s32 i;
    u8 prev;
    u8 cur;

    if (data == NULL) {
        return -1;
    }

    prev = data[15];
    for (i = 16; i < len; i++) {
        cur = data[i];
        data[i] = decryptByte(prev, data[i]);
        prev = cur;
    }

    return 0;
}

s32 gcpmemcard_CalcIconDataSize(McIcon* icon) {
    u32 v;
    u32 b;
    s32 has_c8;
    u32 i;

    switch (icon->bannerFormat) {
    case 2:
        v = 0x1800;
        break;
    case 1:
        v = 0xE00;
        break;
    default:
        v = 0;
        break;
    }

    has_c8 = 0;
    b = 0;
    for (i = 0; (s32)i < 8 && icon->iconSpeed[i] != 0; i++) {
        switch (icon->iconFormat[i]) {
        case 2:
            b += 0x800;
            break;
        case 1:
            has_c8 = 1;
            b += 0x400;
            break;
        }
    }
    if (has_c8 != 0) {
        b += 0x200;
    }
    icon->bannerSize = v;
    icon->iconSize = b;
return 0x70 + v + b;
}

/* gcpmemcard_UpdateIconDataSectorCount(icon, ss): store the save descriptor's block count; the size calc is the
   inlined gcpmemcard_CalcIconDataSize. */
void gcpmemcard_UpdateIconDataSectorCount(McIcon* icon, s32 ss) {
    icon->regionCount = CeilDiv(gcpmemcard_CalcIconDataSize(icon), ss);
}
