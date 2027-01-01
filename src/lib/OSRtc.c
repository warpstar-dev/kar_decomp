#include "types.h"
#include "dolphin/os.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSSram.h"
#include "dolphin/exi.h"
#include "dolphin/os.h"

struct SramControl {
    unsigned char sram[64];
    u32 offset;
    int enabled;
    int locked;
    int sync;
    void (*callback)(void);
};

static struct SramControl Scb_8056D900;

#define Scb Scb_8056D900

#define ASSERTLINE(...)

inline void* LockSram(unsigned long offset) {
    struct SramControl* scb = &Scb;
    int enabled;
    int* locked;

    enabled = OSDisableInterrupts();
    locked = &scb->locked;
    if (*locked) {
        OSRestoreInterrupts(enabled);
        return NULL;
    }
    scb->enabled = enabled;
    *locked = 1;
    return &scb->sram[offset];
}

inline int ReadSram(void* buffer) {
    int err;
    unsigned long cmd;

    DCInvalidateRange(buffer, 0x40);
    if (!EXILock(0, 1, NULL)) {
        return 0;
    }
    if (!EXISelect(0, 1, 3)) {
        EXIUnlock(0);
        return 0;
    }
    cmd = 0x20000100;
    err = 0;
    err |= !EXIImm(0, &cmd, 4, 1, 0);
    err |= !EXISync(0);
    err |= !EXIDma(0, buffer, 0x40, 0, NULL);
    err |= !EXISync(0);
    err |= !EXIDeselect(0);
    EXIUnlock(0);
    return !err;
}

static int WriteSram(void* buffer, unsigned long offset, unsigned long size);

static void WriteSramCallback()
{
    int unused;
    ASSERTLINE(0xF0, !Scb.locked);
    Scb.sync = WriteSram(&Scb.sram[Scb.offset], Scb.offset, 0x40 - Scb.offset);
    if (Scb.sync != 0) {
        Scb.offset = 0x40;
    }
    ASSERTLINE(0xF6, Scb.sync);
}

static int WriteSram(void* buffer, unsigned long offset, unsigned long size)
{
    int err;
    unsigned long cmd;

    if (!EXILock(0, 1, WriteSramCallback)) {
        return 0;
    }
    if (!EXISelect(0, 1, 3)) {
        EXIUnlock(0);
        return 0;
    }
    offset <<= 6;
    cmd = ((offset + 0x100) | 0xA0000000);
    err = 0;
    err |= !EXIImm(0, &cmd, 4, 1, 0);
    err |= !EXISync(0);
    err |= !EXIImmEx(0, buffer, size, 1);
    err |= !EXIDeselect(0);
    EXIUnlock(0);
    return !err;
}

void __OSInitSram() {
    Scb.locked = Scb.enabled = 0;
    Scb.sync = ReadSram(&Scb);
    Scb.offset = 0x40;
}

struct OSSram* __OSLockSram()
{
    return (struct OSSram*) LockSram(0);
}

struct OSSramEx* __OSLockSramEx(void)
{
    return (struct OSSramEx*) LockSram(0x14);
}

static int UnlockSram(int commit, unsigned long offset) {
    struct SramControl* scb = &Scb;
    unsigned short* p;
    u32* poffset;

    if (commit != 0) {
        if (offset == 0) {
            OSSram* sram = (OSSram*)scb->sram;

            if ((sram->flags & 3) > 2U) {
                sram->flags &= ~3;
            }

            {
                struct OSSram* sram = (struct OSSram*)&scb->sram[0];
                sram->checkSum = sram->checkSumInv = 0;
                for (p = (unsigned short*)&sram->counterBias;
                     p < ((u16*)&scb->sram[sizeof(struct OSSram)]); p++)
                {
                    sram->checkSum += *p;
                    sram->checkSumInv += ~(*p);
                }
            }
        }
        if (offset < *(poffset = &scb->offset)) {
            *poffset = offset;
        }
        scb->sync = WriteSram(&scb->sram[*poffset], *poffset, 0x40 - *poffset);
        if (scb->sync != 0) {
            *poffset = 0x40;
        }
    }
    scb->locked = 0;
    OSRestoreInterrupts(scb->enabled);
    return scb->sync;
}

int __OSUnlockSram(int commit)
{
    UnlockSram(commit, 0);
}

int __OSUnlockSramEx(int commit)
{
    UnlockSram(commit, 0x14);
}

int __OSSyncSram()
{
    return Scb.sync;
}

int __OSReadROM(void* buffer, long length, long offset)
{
    int err;
    unsigned long cmd;

    ASSERTLINE(0x1C8, length <= 1024);
    DCInvalidateRange(buffer, length);
    if (EXILock(0, 1, NULL) == 0) {
        return 0;
    }
    if (EXISelect(0, 1, 3) == 0) {
        EXIUnlock(0);
        return 0;
    }
    cmd = offset << 6;
    err = 0;
    err |= !EXIImm(0, &cmd, 4, 1, 0);
    err |= !EXISync(0);
    err |= !EXIDma(0, buffer, length, 0, NULL);
    err |= !EXISync(0);
    err |= !EXIDeselect(0);
    EXIUnlock(0);
    return !err;
}

u32 OSGetSoundMode()
{
    struct OSSram* sram = LockSram(0);
    unsigned long mode = (sram->flags & 4) ? 1 : 0;
    u8 _[8];

    UnlockSram(0, 0);
    return mode;
}

void OSSetSoundMode(u32 mode)
{
    struct OSSram* sram;
    int unused;

    ASSERTLINE(0x22A,
               mode == OS_SOUND_MODE_MONO || mode == OS_SOUND_MODE_STEREO);
    mode *= 4;
    mode &= 4;
    sram = LockSram(0);
    if (mode == (sram->flags & 4)) {
        UnlockSram(0, 0);
        return;
    }
    sram->flags &= 0xFFFFFFFB;
    sram->flags |= mode;
    UnlockSram(1, 0);
}

u32 OSGetProgressiveMode(void)
{
    OSSram* sram;
    u32 mode;

    sram = LockSram(0);
    mode = (sram->flags >> 7) & 1;
    UnlockSram(0, 0);
    return mode;
}

void OSSetProgressiveMode(u32 mode)
{
    u32 progressive;
    OSSram* sram;
    u8 flags;

    progressive = (mode << 7) & 0x80;
    sram = LockSram(0);
    flags = sram->flags;

    if (progressive == (flags & 0x80)) {
        UnlockSram(0, 0);
    } else {
        sram->flags &= ~0x80;
        sram->flags |= progressive;
        UnlockSram(1, 0);
    }
}

u16 OSGetWirelessID(s32 chan)
{
    u16* sram;
    u16 id;
    u8 _[4];

    sram = LockSram(0x14);
    id = sram[chan + 0xE];
    UnlockSram(0, 0x14);
    return id;
}

#include "types.h"

void OSSetWirelessID(long chan, u16 id)
{
    struct OSSramEx* sram = LockSram(0x14);

    if (sram->wirelessPadID[chan] != id) {
        sram->wirelessPadID[chan] = id;
        UnlockSram(1, 0x14);
        return;
    }
    UnlockSram(0, 0x14);
}
