#include "types.h"
#include "dolphin/exi.h"
#include "dolphin/os/OSContext.h"
#include "dolphin/os.h"
#include "dolphin/os/OSInterrupt.h"
#include "msl/string.h"

static EXIControl Ecb[3];

volatile u32 __EXIRegs[0x40] : 0xCC006800;

#define EXIREG(chan, idx) (__EXIRegs[((chan) * 5) + (idx)])

int __EXIProbeStartTime[2] : 0x800030C0;

#define STATE_LOCKED 0x10

static void SetExiInterruptMask(s32 chan, EXIControl* exi)
{
    EXIControl* exi2;

    exi2 = &Ecb[2];
    switch (chan) {
    case 0:
        if ((exi->exiCallback == 0 && exi2->exiCallback == 0) || (exi->state & STATE_LOCKED)) {
            __OSMaskInterrupts(0x00400000 | 0x00010000);
        } else {
            __OSUnmaskInterrupts(0x00400000 | 0x00010000);
        }
        break;
    case 1:
        if (exi->exiCallback == 0 || (exi->state & STATE_LOCKED)) {
            __OSMaskInterrupts(0x00080000);
        } else {
            __OSUnmaskInterrupts(0x00080000);
        }
        break;
    case 2:
        if (__OSGetInterruptHandler(25) == 0 || (exi->state & STATE_LOCKED)) {
            __OSMaskInterrupts(0x40);
        } else {
            __OSUnmaskInterrupts(0x40);
        }
        break;
    }
}

int EXIImm(s32 chan, void* buf, s32 len, u32 type, EXICallback callback)
{
    EXIControl* exi;
    int enabled;
    u32 data;
    int i;

    exi = &Ecb[chan];
    enabled = OSDisableInterrupts();
    if ((exi->state & 3) || !(exi->state & 4)) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    exi->tcCallback = callback;
    if (exi->tcCallback) {
        EXIClearInterrupts(chan, 0, 1, 0);
        __OSUnmaskInterrupts(0x200000U >> (chan * 3));
    }
    exi->state |= 2;
    if (type != 0) {
        data = 0;
        for (i = 0; i < len; i++) {
            data |= ((u8*)buf)[i] << ((3 - i) * 8);
        }
        __EXIRegs[(chan * 5) + 4] = data;
    }
    exi->immBuf = buf;
    exi->immLen = (type != 1) ? len : 0;
    __EXIRegs[(chan * 5) + 3] = (type << 2) | 1 | ((len - 1) << 4);
    OSRestoreInterrupts(enabled);
    return 1;
}

int EXIImmEx(s32 chan, void* buf, s32 len, u32 mode)
{
    s32 xLen;

    while (len) {
        xLen = (len < 4) ? len : 4;
        if (EXIImm(chan, buf, xLen, mode, 0) == 0) {
            return 0;
        }
        if (EXISync(chan) == 0) {
            return 0;
        }
        ((u8*)buf) += xLen;
        len -= xLen;
    }
    return 1;
}

int EXIDma(s32 chan, void* buf, s32 len, u32 type, EXICallback callback)
{
    EXIControl* exi;
    int enabled;

    exi = &Ecb[chan];
    enabled = OSDisableInterrupts();
    if ((exi->state & 3) || !(exi->state & 4)) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    exi->tcCallback = callback;
    if ((u32)exi->tcCallback) {
        EXIClearInterrupts(chan, 0, 1, 0);
        __OSUnmaskInterrupts(0x200000U >> (chan * 3));
    }
    exi->state |= 1;
    __EXIRegs[(chan * 5) + 1] = (u32)buf & 0x03FFFFE0;
    __EXIRegs[(chan * 5) + 2] = len;
    __EXIRegs[(chan * 5) + 3] = (type * 4) | 3;
    OSRestoreInterrupts(enabled);
    return 1;
}

static inline void CompleteTransfer(s32 chan)
{
    EXIControl* exi;
    u8* buf;
    u32 data;
    int i;
    int len;

    exi = &Ecb[chan];
    if (exi->state & 3) {
        if (exi->state & 2) {
            if ((len = exi->immLen) != 0) {
                buf = exi->immBuf;
                data = __EXIRegs[(chan * 5) + 4];
                for (i = 0; i < len; i++) {
                    *buf++ = data >> ((3 - i) * 8);
                }
            }
        }
        exi->state &= ~3;
    }
}

u16 __OSDeviceCode : 0x800030E6;

int EXISync(s32 chan)
{
    EXIControl* exi;
    int rc;
    int enabled;

    exi = &Ecb[chan];
    rc = 0;
    while (exi->state & 4) {
        if (!(__EXIRegs[(chan * 5) + 3] & 1)) {
            enabled = OSDisableInterrupts();
            if (exi->state & 4) {
                CompleteTransfer(chan);
                if (__OSGetDIConfig() != 0xff ||
                    (OSGetConsoleType() & 0xF0000000) == 0x20000000 ||
                    exi->immLen != 4 || (EXIREG(chan, 0) & 0x70) ||
                    (EXIREG(chan, 4) != 0x01010000 && EXIREG(chan, 4) != 0x05070000 &&
                     EXIREG(chan, 4) != 0x04220001) ||
                    __OSDeviceCode == 0x8200)
                {
                    rc = 1;
                }
            }
            OSRestoreInterrupts(enabled);
            break;
        }
    }
    return rc;
}

u32 EXIClearInterrupts(s32 chan, int exi, int tc, int ext)
{
    u32 cpr;
    u32 prev;

    cpr = prev = __EXIRegs[(chan * 5)];
    prev &= 0x7F5;
    if (exi != 0) {
        prev |= 2;
    }
    if (tc != 0) {
        prev |= 8;
    }
    if (ext != 0) {
        prev |= 0x800;
    }
    __EXIRegs[(chan * 5)] = prev;
    return cpr;
}

EXICallback EXISetExiCallback(s32 chan, EXICallback exiCallback)
{
    EXIControl* exi;
    EXICallback prev;
    int enabled;

    exi = &Ecb[chan];
    enabled = OSDisableInterrupts();
    prev = exi->exiCallback;
    exi->exiCallback = exiCallback;
    if (chan != 2) {
        SetExiInterruptMask(chan, exi);
    } else {
        SetExiInterruptMask(0, &Ecb[0]);
    }
    OSRestoreInterrupts(enabled);
    return prev;
}

u32 __OSBusClock : 0x800000F8;

#define OS_TIMER_CLOCK (__OSBusClock / 4)
#define OSTicksToMilliseconds(ticks) ((ticks) / (OS_TIMER_CLOCK / 1000))

static int __EXIProbe(s32 chan)
{
    EXIControl* exi;
    int enabled;
    int rc;
    u32 cpr;
    s32 t;

    exi = &Ecb[chan];
    if (chan == 2) {
        return 1;
    }
    rc = 1;
    enabled = OSDisableInterrupts();
    cpr = __EXIRegs[(chan * 5)];
    if (!(exi->state & 8)) {
        if (cpr & 0x800) {
            EXIClearInterrupts(chan, 0, 0, 1);
            exi->idTime = 0;
            __EXIProbeStartTime[chan] = 0;
        }
        if (cpr & 0x1000) {
            t = (s32)(OSTicksToMilliseconds(OSGetTime()) / 100) + 1;
            if (__EXIProbeStartTime[chan] == 0) {
                __EXIProbeStartTime[chan] = t;
            }
            if (t - (s32)__EXIProbeStartTime[chan] < 3) {
                rc = 0;
            }
        } else {
            exi->idTime = 0;
            __EXIProbeStartTime[chan] = 0;
            rc = 0;
        }
    } else if (!(cpr & 0x1000) || (cpr & 0x800)) {
        exi->idTime = 0;
        __EXIProbeStartTime[chan] = 0;
        rc = 0;
    }
    OSRestoreInterrupts(enabled);
    return rc;
}

int EXIProbe(s32 chan)
{
    int ret;
    EXIControl* exi = &Ecb[chan];

    if ((ret = __EXIProbe(chan))) {
        u32 id;
        if (exi->idTime == 0) {
            if (EXIGetID(chan, 0, &id) != 0) {
                ret = 1;
            } else {
                ret = 0;
            }
        }
    }
    return ret;
}

int EXIProbeEx(s32 chan)
{
    if (EXIProbe(chan)) {
        return 1;
    }
    if (__EXIProbeStartTime[chan]) {
        return 0;
    }
    return -1;
}

static inline int __EXIAttach(s32 chan, EXICallback extCallback)
{
    EXIControl* exi = &Ecb[chan];
    int enabled = OSDisableInterrupts();
    int result;

    if (exi->state & 8 || __EXIProbe(chan) == 0) {
        OSRestoreInterrupts(enabled);
        result = 0;
    } else {
        EXIClearInterrupts(chan, 1, 0, 0);
        exi->extCallback = extCallback;
        __OSUnmaskInterrupts(0x100000U >> (chan * 3));
        exi->state |= 8;
        OSRestoreInterrupts(enabled);
        result = 1;
    }
    return result;
}

int EXIAttach(s32 chan, EXICallback extCallback)
{
    EXIControl* exi;
    int enabled;
    int result;

    exi = &Ecb[chan];
    EXIProbe(chan);

    enabled = OSDisableInterrupts();
    if (exi->idTime == 0) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    result = __EXIAttach(chan, extCallback);

    OSRestoreInterrupts(enabled);
    return result;
}

int EXIDetach(s32 chan)
{
    EXIControl* exi;
    int enabled;

    exi = &Ecb[chan];
    enabled = OSDisableInterrupts();
    if (!(exi->state & 8)) {
        OSRestoreInterrupts(enabled);
        return 1;
    }
    if ((exi->state & 0x10) && (exi->dev == 0)) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    exi->state &= ~8;
    __OSMaskInterrupts(0x500000U >> (chan * 3));
    OSRestoreInterrupts(enabled);
    return 1;
}

int EXISelect(s32 chan, u32 dev, u32 freq)
{
    EXIControl* exi;
    u32 cpr;
    int enabled;

    exi = &Ecb[chan];
    enabled = OSDisableInterrupts();
    if ((exi->state & 4) ||
        ((chan != 2) &&
         (((dev == 0) && !(exi->state & 8) && (__EXIProbe(chan) == 0)) ||
          !(exi->state & 0x10) || (exi->dev != dev))))
    {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    exi->state |= 4;
    cpr = __EXIRegs[(chan * 5)];
    cpr &= 0x405;
    cpr |= (((1 << dev) << 7) | (freq * 0x10));
    __EXIRegs[(chan * 5)] = cpr;
    if (exi->state & 8) {
        switch (chan) {
        case 0:
            __OSMaskInterrupts(0x100000U);
            break;
        case 1:
            __OSMaskInterrupts(0x20000U);
            break;
        }
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

int EXIDeselect(s32 chan)
{
    EXIControl* exi;
    u32 cpr;
    int enabled;

    exi = &Ecb[chan];
    enabled = OSDisableInterrupts();
    if (!(exi->state & 4)) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    exi->state &= ~4;
    cpr = __EXIRegs[(chan * 5)];
    __EXIRegs[(chan * 5)] = cpr & 0x405;
    if (exi->state & 8) {
        switch (chan) {
        case 0:
            __OSUnmaskInterrupts(0x100000U);
            break;
        case 1:
            __OSUnmaskInterrupts(0x20000U);
            break;
        }
    }
    OSRestoreInterrupts(enabled);
    if ((chan != 2) && (cpr & 0x80)) {
        if (__EXIProbe(chan) != 0) {
            return 1;
        }
        return 0;
    }
    return 1;
}

static void EXIIntrruptHandler(s16 interrupt, OSContext* context)
{
    s32 chan;
    EXIControl* exi;
    EXICallback callback;
    OSContext old;
    u32 unused;

    chan = (interrupt - 9) / 3;
    exi = &Ecb[chan];
    EXIClearInterrupts(chan, 1, 0, 0);
    callback = exi->exiCallback;
    if (callback) {
        OSClearContext(&old);
        OSSetCurrentContext(&old);
        callback(chan, context);
        OSClearContext(&old);
        OSSetCurrentContext(context);
    }
}

static void TCIntrruptHandler(s16 interrupt, OSContext* context)
{
    s32 chan;
    EXIControl* exi;
    EXICallback callback;
    OSContext old;
    u32 unused;

    chan = (interrupt - 10) / 3;
    exi = &Ecb[chan];
    __OSMaskInterrupts(0x80000000U >> interrupt);
    EXIClearInterrupts(chan, 0, 1, 0);
    callback = exi->tcCallback;
    if (callback) {
        exi->tcCallback = NULL;
        CompleteTransfer(chan);
        OSClearContext(&old);
        OSSetCurrentContext(&old);
        callback(chan, context);
        OSClearContext(&old);
        OSSetCurrentContext(context);
    }
}

static void EXTIntrruptHandler(s16 interrupt, OSContext* context)
{
    s32 chan;
    EXIControl* exi;
    EXICallback callback;
    OSContext old;

    chan = (interrupt - 11) / 3;
    __OSMaskInterrupts(0x500000U >> (chan * 3));
    exi = &Ecb[chan];
    callback = exi->extCallback;
    exi->state &= ~8;
    if (callback) {
        OSClearContext(&old);
        OSSetCurrentContext(&old);
        exi->extCallback = 0;
        callback(chan, context);
        OSClearContext(&old);
        OSSetCurrentContext(context);
    }
}

static u32 IDSerialPort1;
const char* __EXIVersion = "<< Dolphin SDK - EXI\trelease build: Mar 11 2003 11:19:00 (0x2301) >>";

static inline void EXIProbeReset(void)
{
    __EXIProbeStartTime[0] = __EXIProbeStartTime[1] = 0;
    Ecb[0].idTime = Ecb[1].idTime = 0;
    __EXIProbe(0);
    __EXIProbe(1);
}

void EXIInit(void)
{
    u32 id;

    while (((EXIREG(0, 3) & 1) == 1) || ((EXIREG(1, 3) & 1) == 1) ||
           ((EXIREG(2, 3) & 1) == 1))
    {
    }

    __OSMaskInterrupts(0x7F8000U);
    __EXIRegs[0] = 0;
    __EXIRegs[5] = 0;
    __EXIRegs[10] = 0;
    __EXIRegs[0] = 0x2000;
    __OSSetInterruptHandler(9, EXIIntrruptHandler);
    __OSSetInterruptHandler(10, TCIntrruptHandler);
    __OSSetInterruptHandler(11, EXTIntrruptHandler);
    __OSSetInterruptHandler(12, EXIIntrruptHandler);
    __OSSetInterruptHandler(13, TCIntrruptHandler);
    __OSSetInterruptHandler(14, EXTIntrruptHandler);
    __OSSetInterruptHandler(15, EXIIntrruptHandler);
    __OSSetInterruptHandler(16, TCIntrruptHandler);

    EXIGetID(0, 2, &IDSerialPort1);

    if (__OSInIPL) {
        EXIProbeReset();
    } else if (EXIGetID(0, 0, &id) && id == 0x07010000) {
        __OSEnableBarnacle(1, 0);
    } else if (EXIGetID(1, 0, &id) && id == 0x07010000) {
        __OSEnableBarnacle(0, 2);
    }

    OSRegisterVersion(__EXIVersion);
}

int EXILock(s32 chan, u32 dev, EXICallback unlockedCallback)
{
    EXIControl* exi;
    int enabled;
    int i;

    exi = &Ecb[chan];
    enabled = OSDisableInterrupts();

    if (exi->state & 0x10) {
        if (unlockedCallback) {
            for (i = 0; i < exi->items; i++) {
                if (exi->queue[i].dev == dev) {
                    OSRestoreInterrupts(enabled);
                    return 0;
                }
            }
            exi->queue[exi->items].callback = unlockedCallback;
            exi->queue[exi->items].dev = dev;
            exi->items++;
        }
        OSRestoreInterrupts(enabled);
        return 0;
    }
    exi->state |= 0x10;
    exi->dev = dev;
    SetExiInterruptMask(chan, exi);
    OSRestoreInterrupts(enabled);
    return 1;
}

int EXIUnlock(s32 chan)
{
    EXIControl* exi;
    int enabled;
    EXICallback unlockedCallback;

    exi = &Ecb[chan];
    enabled = OSDisableInterrupts();
    if (!(exi->state & 0x10)) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    exi->state &= ~0x10;
    SetExiInterruptMask(chan, exi);
    if (exi->items > 0) {
        unlockedCallback = exi->queue[0].callback;
        if (--exi->items > 0) {
            memmove(&exi->queue[0], &exi->queue[1], exi->items * 8);
        }
        unlockedCallback(chan, 0);
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

u32 EXIGetState(s32 chan)
{
    EXIControl* exi;

    exi = &Ecb[chan];
    return exi->state;
}

static void UnlockedHandler(s32 chan, OSContext* context)
{
    u32 id;
    EXIGetID(chan, 0, &id);
}

s32 EXIGetID(s32 chan, u32 dev, u32* id)
{
    EXIControl* exi = &Ecb[chan];
    int err;
    u32 cmd;
    s32 startTime;
    int enabled;

    if (chan == 0 && dev == 2 && IDSerialPort1 != 0) {
        *id = IDSerialPort1;
        return 1;
    }

    if (chan < 2 && dev == 0) {
        if (!__EXIProbe(chan)) {
            return 0;
        }
        if (exi->idTime == __EXIProbeStartTime[chan]) {
            *id = exi->id;
            return exi->idTime;
        }
        if (!__EXIAttach(chan, NULL)) {
            return 0;
        }
        startTime = __EXIProbeStartTime[chan];
    }

    enabled = OSDisableInterrupts();
    err = !EXILock(chan, dev, (chan < 2 && dev == 0) ? UnlockedHandler : NULL);
    if (!err) {
        err = !EXISelect(chan, dev, 0);
        if (!err) {
            cmd = 0;
            err |= !EXIImm(chan, &cmd, 2, 1, NULL);
            err |= !EXISync(chan);
            err |= !EXIImm(chan, id, 4, 0, NULL);
            err |= !EXISync(chan);
            err |= !EXIDeselect(chan);
        }
        EXIUnlock(chan);
    }
    OSRestoreInterrupts(enabled);

    if (chan < 2 && dev == 0) {
        EXIDetach(chan);
        enabled = OSDisableInterrupts();
        err |= (startTime != __EXIProbeStartTime[chan]);
        if (!err) {
            exi->id = *id;
            exi->idTime = startTime;
        }
        OSRestoreInterrupts(enabled);
        return err ? 0 : exi->idTime;
    }
    return err ? 0 : 1;
}

s32 EXIGetType(s32 chan, u32 dev, u32* type)
{
    u32 _type;
    s32 probe;

    probe = EXIGetID(chan, dev, &_type);
    if (!probe) {
        return probe;
    }

    switch (_type & ~0xFF) {
    case 0x04020300:
    case 0x04020200:
    case 0x04020100:
    case 0x04060000:
        *type = _type & ~0xFF;
        return probe;
    }

    switch (_type & ~0xFFFF) {
    case 0:
        if (!(_type & 0x3803)) {
            switch (_type & 0xFC) {
            case 0x04:
            case 0x08:
            case 0x10:
            case 0x20:
            case 0x40:
            case 0x80:
                *type = _type & 0xFC;
                return probe;
            }
        }
        break;
    case 0x05070000:
        *type = 0x05070000;
        return probe;
    }

    *type = _type;
    return probe;
}
