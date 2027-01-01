#include "types.h"
#include "dolphin/exi.h"
#include "dolphin/os/OSContext.h"
#include "dolphin/os.h"
#include "dolphin/os/OSInterrupt.h"

static s32 __EXIUartChannel;
static u32 __EXIUartDevice;
static u32 __EXIUartStatus;
static u32 __EXIProbeBarnacleMagic;

#define Chan __EXIUartChannel
#define Dev __EXIUartDevice
#define Enabled __EXIUartStatus
#define BarnacleEnabled __EXIProbeBarnacleMagic

static int ProbeBarnacle(s32 chan, u32 dev, u32* revision)
{
    int err;
    u32 cmd;

    if (chan != 2 && dev == 0 && !EXIAttach(chan, NULL)) {
        return 0;
    }

    err = !EXILock(chan, dev, NULL);
    if (!err) {
        err = !EXISelect(chan, dev, 0);
        if (!err) {
            cmd = 0x20011300;
            err = 0;
            err |= !EXIImm(chan, &cmd, 4, 1, NULL);
            err |= !EXISync(chan);
            err |= !EXIImm(chan, revision, 4, 0, NULL);
            err |= !EXISync(chan);
            err |= !EXIDeselect(chan);
        }
        EXIUnlock(chan);
    }

    if (chan != 2 && dev == 0) {
        EXIDetach(chan);
    }

    if (err) {
        return 0;
    }

    return (*revision != 0xFFFFFFFF) ? 1 : 0;
}

void __OSEnableBarnacle(s32 chan, u32 dev)
{
    u32 id;

    if (EXIGetID(chan, dev, &id)) {
        switch (id) {
        case 0x01020000:
        case 0x00000004:
        case 0x80000010:
        case 0x80000008:
        case 0x80000004:
        case 0xFFFFFFFF:
        case 0x80000020:
        case 0x00000020:
        case 0x00000010:
        case 0x00000008:
        case 0x01010000:
        case 0x04040404:
        case 0x04020100:
        case 0x03010000:
        case 0x02020000:
        case 0x04020300:
        case 0x04020200:
        case 0x04130000:
        case 0x04120000:
        case 0x04060000:
        case 0x04220000:
            break;
        default:
            if (ProbeBarnacle(chan, dev, &id)) {
                Chan = chan;
                Dev = dev;
                Enabled = BarnacleEnabled = 0xA5FF005A;
            }
            break;
        }
    }
}

u32 InitializeUART(u32 baudRate)
{
    if (BarnacleEnabled == 0xA5FF005A) {
        return 0;
    }
    if (!(OSGetConsoleType() & 0x10000000)) {
        Enabled = 0;
        return 2;
    }
    Chan = 0;
    Dev = 1;
    Enabled = 0xA5FF005A;
    return 0;
}

static inline int QueueLength(void)
{
    u32 cmd;

    if (!EXISelect(Chan, Dev, 3)) {
        return -1;
    }
    cmd = 0x20010000;
    EXIImm(Chan, &cmd, 4, 1, 0);
    EXISync(Chan);
    EXIImm(Chan, &cmd, 1, 0, 0);
    EXISync(Chan);
    EXIDeselect(Chan);
    return 0x10 - (cmd >> 0x18);
}

int WriteUARTN(const void* buf, u32 len)
{
    int enabled;
    int qLen;
    u32 error;
    u32 cmd;
    int locked;
    char* ptr;
    s32 xLen;

    if (Enabled != 0xA5FF005A) {
        return 2;
    }

    enabled = OSDisableInterrupts();
    locked = EXILock(Chan, Dev, 0);
    if (!locked) {
        OSRestoreInterrupts(enabled);
        return 0;
    }

    for (ptr = (char*)buf; ptr - (char*)buf < len; ptr++) {
        if (*ptr == '\n') {
            *ptr = '\r';
        }
    }

    error = 0;
    cmd = 0xA0010000;
    while (len) {
        qLen = QueueLength();
        if (qLen < 0) {
            error = 3;
            break;
        }
        if (qLen < 12 && qLen < len) {
            continue;
        }
        if (!EXISelect(Chan, Dev, 3)) {
            error = 3;
            break;
        }
        EXIImm(Chan, &cmd, 4, 1, 0);
        EXISync(Chan);
        while (qLen && len) {
            if (qLen < 4 && qLen < len) {
                break;
            }
            xLen = (len < 4) ? (s32)len : 4;
            EXIImm(Chan, (void*)buf, xLen, 1, 0);
            buf = (u8*)buf + xLen;
            len -= xLen;
            qLen -= xLen;
            EXISync(Chan);
        }
        EXIDeselect(Chan);
    }

    EXIUnlock(Chan);
    OSRestoreInterrupts(enabled);
    return error;
}
