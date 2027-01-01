#include "types.h"

#include "dolphin/trk.h"

#include "msl/string.h"

ProcessorRestoreFlags_PPC gTRKRestoreFlags = { 0 };
static TRKExceptionStatus gTRKExceptionStatus = { 0, 0, 0, { 0, 0 }, 1, 0 };
static TRKStepStatus gTRKStepStatus = { 0 };

static const memRange gTRKMemMap[1] = { { (u8*)0x00000000, (u8*)0xFFFFFFFF, TRUE, TRUE } };

static u16 TRK_saved_exceptionID = 0;
TRKState gTRKState;
ProcessorState gTRKCPUState;
static u8 gTRKSaveState[0x94];





static inline void TRKTargetEnableTrace(BOOL enable)
{
    if (enable) {
        gTRKCPUState.MSR |= 0x400;
    } else {
        gTRKCPUState.MSR &= ~0x400;
    }
}

static inline int TRKTargetDoStep(void)
{
    int err = 0;
    gTRKStepStatus.active = 1;
    MWTRACE(1, "TargetDoStep()\n");
    TRKTargetEnableTrace(TRUE);

    if (gTRKStepStatus.type == 0 || gTRKStepStatus.type == 0x10) {
        gTRKStepStatus.count--;
    }

    TRKTargetSetStopped(FALSE);
    return err;
}

static inline BOOL TRKTargetStepDone(void)
{
    BOOL result = TRUE;

    if (gTRKStepStatus.active && ((u16)gTRKCPUState.exceptionID) == 0xD00) {
        switch (gTRKStepStatus.type) {
        case 0:
            if (gTRKStepStatus.count > 0) {
                result = FALSE;
            }
            break;
        case 1:
            if (gTRKCPUState.PC >= gTRKStepStatus.rangeStart && gTRKCPUState.PC <= gTRKStepStatus.rangeEnd) {
                result = FALSE;
            }
            break;
        }
    }

    return result;
}

static inline BOOL TRKTargetCheckStep(void)
{
    if (gTRKStepStatus.active) {
        TRKTargetEnableTrace(FALSE);

        if (TRKTargetStepDone()) {
            gTRKStepStatus.active = FALSE;
        } else {
            TRKTargetDoStep();
        }
    }

    return gTRKStepStatus.active;
}

typedef void (*RegAccessFunc)(void* srcDestPtr, void* val);

static u8 TRKvalue128_temp[0x14];

#define INSTR_BLR 0x4E800020

#define INSTR_PSQ_ST(psr, offset, rDest, w, gqr) \
    (0xF0000000 | (psr << 21) | (rDest << 16) | (w << 15) | (gqr << 12) | offset)

#define INSTR_PSQ_L(psr, offset, rSrc, w, gqr) \
    (0xE0000000 | (psr << 21) | (rSrc << 16) | (w << 15) | (gqr << 12) | offset)

#define INSTR_STW(rSrc, offset, rDest) (0x90000000 | (rSrc << 21) | (rDest << 16) | offset)

#define INSTR_LWZ(rDest, offset, rSrc) (0x80000000 | (rDest << 21) | (rSrc << 16) | offset)

#define INSTR_MFSPR(rDest, spr) (0x7C000000 | (rDest << 21) | ((spr & 0xFE0) << 6) | ((spr & 0x1F) << 16) | 0x2A6)

#define INSTR_MTSPR(spr, rSrc) (0x7C000000 | (rSrc << 21) | ((spr & 0xFE0) << 6) | ((spr & 0x1F) << 16) | 0x3A6)

static inline int TRKPPCAccessSpecialReg(void* srcDestPtr, u32* instructionData, BOOL read)
{
    instructionData[9] = INSTR_BLR;
    TRK_flush_cache((u32)instructionData, 0x28);
    ((RegAccessFunc)instructionData)(srcDestPtr, TRKvalue128_temp);
    return 0;
}

static inline int TRKPPCAccessSPR(void* srcDestPtr, u32 spr, BOOL read)
{
    u32 instructionData[10] = {
    0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000
};

    if (read) {
        instructionData[0] = INSTR_MFSPR(4, spr);
        instructionData[1] = INSTR_STW(4, 0, 3);
    } else {
        instructionData[0] = INSTR_LWZ(4, 0, 3);
        instructionData[1] = INSTR_MTSPR(spr, 4);
    }

    return TRKPPCAccessSpecialReg(srcDestPtr, instructionData, read);
}

static inline int TRKPPCAccessPairedSingleRegister(void* srcDestPtr, u32 psr, BOOL read)
{
    u32 instructionData[10] = {
    0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000
};

    if (read) {
        instructionData[0] = INSTR_PSQ_ST(psr, 0, 3, 0, 0);
    } else {
        instructionData[0] = INSTR_PSQ_L(psr, 0, 3, 0, 0);
    }

    return TRKPPCAccessSpecialReg(srcDestPtr, instructionData, read);
}

#define INSTR_STFD(fprSrc, offset, rDest) (0xD8000000 | (fprSrc << 21) | (rDest << 16) | offset)

#define INSTR_LFD(fprDest, offset, rSrc) (0xC8000000 | (fprDest << 21) | (rSrc << 16) | offset)

static inline int TRKPPCAccessFPRegister(void* srcDestPtr, u32 fpr, BOOL read)
{
    int error = 0;
    u32 instructionData1[10] = {
    0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000, 0x60000000
};

    if (fpr < 32) {
        if (read) {
            instructionData1[0] = INSTR_STFD(fpr, 0, 3);
        } else {
            instructionData1[0] = INSTR_LFD(fpr, 0, 3);
        }

        error = TRKPPCAccessSpecialReg(srcDestPtr, instructionData1, read);
    } else if (fpr == 32) {
        *(u64*)srcDestPtr &= 0xFFFFFFFF;
    } else if (fpr == 33) {
        if (!read) {
            *(u32*)srcDestPtr = *(u32*)((u32)srcDestPtr + 4);
        }

        error = TRKPPCAccessSPR(srcDestPtr, 1022, read);

        if (read) {
            *(u64*)srcDestPtr = *(u32*)srcDestPtr & 0xFFFFFFFFLL;
        }
    }

    return error;
}



static int TRKValidMemory32(const void* addr, u32 length, int readWriteable)
{
    int err = 0x700;
    const u8* start;
    const u8* end;
    int i;

    start = (const u8*)addr;
    end = ((const u8*)addr + (length - 1));

    if (end < start) {
        return 0x700;
    }

    for (i = 0; i < 1; i++) {
        if (start <= (const u8*)gTRKMemMap[i].end && end >= (const u8*)gTRKMemMap[i].start) {
            if ((readWriteable == 0 && !gTRKMemMap[i].readable) ||
                (readWriteable == 1 && !gTRKMemMap[i].writeable))
            {
                err = 0x700;
            } else {
                err = 0;

                if (start < (const u8*)gTRKMemMap[i].start) {
                    err = TRKValidMemory32(start, (u32)((const u8*)gTRKMemMap[i].start - start),
                                              readWriteable);
                }

                if (err == 0 && end > (const u8*)gTRKMemMap[i].end) {
                    err = TRKValidMemory32((const u8*)gTRKMemMap[i].end,
                                              (u32)(end - (const u8*)gTRKMemMap[i].end), readWriteable);
                }
            }

            break;
        }
    }

    return err;
}

static asm void TRK_ppc_memcpy(void* dest, const void* src, int n, u32 param_4, u32 param_5);
int TRKTargetAccessMemory(void* data, u32 start, u32* length, int accessOptions, BOOL read)
{
    int error;
    u32 uVar5;
    u32 addr;
    u32 param4;
    TRKExceptionStatus tempExceptionStatus;

    tempExceptionStatus = gTRKExceptionStatus;
    gTRKExceptionStatus.exceptionDetected = FALSE;

    addr = TRKTargetTranslate(start);
    error = TRKValidMemory32((void*)addr, *length, read ? 0 : 1);

    if (error != 0) {
        *length = 0;
    } else {
        uVar5 = __TRK_get_MSR();
        param4 = uVar5 | (gTRKCPUState.MSR & 0x10);

        if (read) {
            TRK_ppc_memcpy(data, (void*)addr, *length, uVar5, param4);
        } else {
            TRK_ppc_memcpy((void*)addr, data, *length, param4, uVar5);
            TRK_flush_cache(addr, *length);
            if (start != addr) {
                TRK_flush_cache(start, *length);
            }
        }
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        *length = 0;
        error = 0x702;
    }

    gTRKExceptionStatus = tempExceptionStatus;
    return error;
}

static int TRKTargetReadInstruction(void* data, u32 start)
{
    int error = 0;
    u32 registersLength = 4;

    error = TRKTargetAccessMemory(data, start, &registersLength, 0, TRUE);

    if (error == 0 && registersLength != 4) {
        error = 0x700;
    }

    return error;
}

int TRKTargetAccessDefault(u32 firstRegister, u32 lastRegister, MessageBuffer* b, u32* registersLengthPtr,
                              BOOL read)
{
    int error;
    u32 count;
    u32* data;
    TRKExceptionStatus tempExceptionStatus;

    if (lastRegister > 0x24) {
        return 0x701;
    }

    tempExceptionStatus = gTRKExceptionStatus;
    gTRKExceptionStatus.exceptionDetected = FALSE;

    data = gTRKCPUState.GPR + firstRegister;
    count = (lastRegister - firstRegister) + 1;
    *registersLengthPtr = count * sizeof(u32);

    if (read) {
        error = TRKAppendBuffer_ui32(b, data, count);
    } else {
        error = TRKReadBuffer_ui32(b, data, count);
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        *registersLengthPtr = 0;
        error = 0x702;
    }

    gTRKExceptionStatus = tempExceptionStatus;
    return error;
}

int TRKTargetAccessFP(u32 firstRegister, u32 lastRegister, MessageBuffer* b, u32* registerStorageSize, BOOL read)
{
    int err;
    u32 current;
    u64 value;
    TRKExceptionStatus savedException;

    if (lastRegister > 33) {
        return 0x701;
    }

    savedException = gTRKExceptionStatus;
    gTRKExceptionStatus.exceptionDetected = 0;

    __TRK_set_MSR(__TRK_get_MSR() | 0x2000);

    current = firstRegister;
    *registerStorageSize = 0;
    err = 0;

    while (current <= lastRegister && err == 0) {
        if (read) {
            err = TRKPPCAccessFPRegister((void*)&value, current, read);
            err = TRKAppendBuffer1_ui64(b, value);
        } else {
            err = TRKReadBuffer1_ui64(b, &value);
            err = TRKPPCAccessFPRegister((void*)&value, current, read);
        }

        *registerStorageSize += sizeof(u64);
        current++;
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        err = 0x702;
        *registerStorageSize = 0;
    }

    gTRKExceptionStatus = savedException;

    return err;
}

int TRKTargetAccessExtended1(u32 firstRegister, u32 lastRegister, MessageBuffer* b, u32* registerStorageSize,
                                int read)
{
    TRKExceptionStatus tempExceptionStatus;
    int error;
    u32* data;
    int count;

    if (lastRegister > 0x60) {
        return 0x701;
    }

    tempExceptionStatus = gTRKExceptionStatus;
    gTRKExceptionStatus.exceptionDetected = FALSE;

    *registerStorageSize = 0;

    if (firstRegister <= lastRegister) {
        data = (u32*)&gTRKCPUState.Extended1 + firstRegister;
        count = lastRegister - firstRegister + 1;
        *registerStorageSize += count * sizeof(u32);

        if (read) {
            error = TRKAppendBuffer_ui32(b, data, count);
        } else {
            if (data <= &gTRKCPUState.Extended1.TBU && (data + count - 1) >= &gTRKCPUState.Extended1.TBL) {
                gTRKRestoreFlags.TBR = 1;
            }

            if (data <= &gTRKCPUState.Extended1.DEC && (data + count - 1) >= &gTRKCPUState.Extended1.DEC) {
                gTRKRestoreFlags.DEC = 1;
            }
            error = TRKReadBuffer_ui32(b, data, count);
        }
    }
    if (gTRKExceptionStatus.exceptionDetected) {
        *registerStorageSize = 0;
        error = 0x702;
    }

    gTRKExceptionStatus = tempExceptionStatus;
    return error;
}

int TRKTargetAccessExtended2(u32 firstRegister, u32 lastRegister, MessageBuffer* b, u32* registersLengthPtr,
                                BOOL read)
{
    u32 value_buf0[1];
    u32 value_buf[2];
    TRKExceptionStatus savedException;
    u32 i;
    int err;

    if (lastRegister > 31) {
        return 0x701;
    }

    savedException = gTRKExceptionStatus;
    gTRKExceptionStatus.exceptionDetected = FALSE;

    TRKPPCAccessSPR(value_buf0, 920, TRUE);

    value_buf0[0] |= 0xA0000000;
    TRKPPCAccessSPR(value_buf0, 920, FALSE);

    value_buf0[0] = 0;
    TRKPPCAccessSPR(value_buf0, 912, FALSE);

    *registersLengthPtr = 0;
    err = 0;

    for (i = firstRegister; (i <= lastRegister) && (err == 0); i++) {
        if (read) {
            err = TRKPPCAccessPairedSingleRegister((u64*)value_buf, i, read);
            err = TRKAppendBuffer1_ui64(b, *(u64*)value_buf);
        } else {
            err = TRKReadBuffer1_ui64(b, (u64*)value_buf);
            err = TRKPPCAccessPairedSingleRegister((u64*)value_buf, i, read);
        }

        *registersLengthPtr += sizeof(u64);
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        *registersLengthPtr = 0;
        err = 0x702;
    }

    gTRKExceptionStatus = savedException;

    return err;
}

void TRKPostInterruptEvent(void)
{
    int eventType;
    u32 inst;
    NubEvent event;

    if (gTRKState.inputActivated) {
        gTRKState.inputActivated = FALSE;
        return;
    }

    switch ((u16)(gTRKCPUState.exceptionID & 0xFFFF)) {
    case 0x700:
    case 0xD00:
        TRKTargetReadInstruction(&inst, gTRKCPUState.PC);

        if (inst == 0x0FE00000) {
            eventType = 5;
        } else {
            eventType = 3;
        }
        break;
    default:
        eventType = 4;
        break;
    }

    TRKConstructEvent(&event, eventType);
    TRKPostEvent(&event);
}

int TRKTargetInterrupt(NubEvent* event)
{
    int error = 0;

    switch (event->fType) {
    case 3:
    case 4:
        if (TRKTargetCheckStep() == FALSE) {
            TRKTargetSetStopped(TRUE);
            error = TRKDoNotifyStopped(0x90);
        }
        break;
    }

    return error;
}

int TRKTargetAddStopInfo(MessageBuffer* b)
{
    u32 inst;
    TRKReply pkt;

    memset(&pkt, 0, 0x40);
    pkt.fLength = 0x40;
    pkt.fCommand = 0x90;
    pkt.u.stop.fPC = gTRKCPUState.PC;
    TRKTargetReadInstruction(&inst, gTRKCPUState.PC);
    pkt.u.stop.fInstruction = inst;
    pkt.u.stop.fExceptionID = gTRKCPUState.exceptionID & 0xFFFF;
    return TRKAppendBuffer_ui8(b, (u8*)&pkt, 0x40);
}

int TRKTargetAddExceptionInfo(MessageBuffer* b)
{
    u32 inst;
    TRKReply pkt;

    memset(&pkt, 0, 0x40);
    pkt.fLength = 0x40;
    pkt.fCommand = 0x91;
    pkt.u.stop.fPC = gTRKExceptionStatus.PC;
    TRKTargetReadInstruction(&inst, gTRKExceptionStatus.PC);
    pkt.u.stop.fInstruction = inst;
    pkt.u.stop.fExceptionID = gTRKExceptionStatus.exceptionID;
    return TRKAppendBuffer_ui8(b, (u8*)&pkt, 0x40);
}

int TRKTargetSingleStep(u32 count, BOOL stepOver)
{
    int err = 0;

    if (stepOver) {
        err = 0x703;
    } else {
        gTRKStepStatus.type = 0;
        gTRKStepStatus.count = count;
        err = TRKTargetDoStep();
    }

    return err;
}

int TRKTargetStepOutOfRange(u32 rangeStart, u32 rangeEnd, BOOL stepOver)
{
    int err = 0;

    if (stepOver) {
        err = 0x703;
    } else {
        gTRKStepStatus.type = 1;
        gTRKStepStatus.rangeStart = rangeStart;
        gTRKStepStatus.rangeEnd = rangeEnd;
        err = TRKTargetDoStep();
    }

    return err;
}

u32 TRKTargetGetPC(void)
{
    return gTRKCPUState.PC;
}

int TRKTargetSupportRequest(void)
{
    int err;
    u32* length;
    NubEvent event;
    int io_result;
    u32 position;
    int command;

    command = gTRKCPUState.GPR[3];

    if (command != 0xD1 && command != 0xD0 && command != 0xD2 && command != 0xD3 && command != 0xD4) {
        TRKConstructEvent(&event, 4);
        TRKPostEvent(&event);
        return 0;
    }

    if (command == 0xD2) {
        err = HandleOpenFileSupportRequest((const char*)gTRKCPUState.GPR[4], (u8)gTRKCPUState.GPR[5],
                                              (u32*)gTRKCPUState.GPR[6], &io_result);
        if (io_result == 0 && err != 0) {
            io_result = 1;
        }
        gTRKCPUState.GPR[3] = io_result;
    } else if (command == 0xD3) {
        err = HandleCloseFileSupportRequest(gTRKCPUState.GPR[4], &io_result);
        if (io_result == 0 && err != 0) {
            io_result = 1;
        }
        gTRKCPUState.GPR[3] = io_result;
    } else if (command == 0xD4) {
        position = *(u32*)gTRKCPUState.GPR[5];
        err = HandlePositionFileSupportRequest(gTRKCPUState.GPR[4], &position, (u8)gTRKCPUState.GPR[6],
                                                  &io_result);
        if (io_result == 0 && err != 0) {
            io_result = 1;
        }
        gTRKCPUState.GPR[3] = io_result;
        *(u32*)gTRKCPUState.GPR[5] = position;
    } else {
        length = (u32*)gTRKCPUState.GPR[5];
        err = TRKSuppAccessFile(gTRKCPUState.GPR[4], (u8*)gTRKCPUState.GPR[6], length, &io_result, TRUE,
                          command == 0xD1);
        if (io_result == 0 && err != 0) {
            io_result = 1;
        }
        gTRKCPUState.GPR[3] = io_result;
        if (command == 0xD1) {
            TRK_flush_cache(gTRKCPUState.GPR[6], *length);
        }
    }

    gTRKCPUState.PC += 4;
    return err;
}

BOOL TRKTargetStopped(void)
{
    return gTRKState.stopped;
}

void TRKTargetSetStopped(BOOL stopped)
{
    gTRKState.stopped = stopped;
}

int TRKTargetStop(void)
{
    gTRKState.stopped = TRUE;
    return 0;
}

void TRKTargetSetInputPendingPtr(void* ptr)
{
    gTRKState.inputPendingPtr = ptr;
}

asm u32 __TRK_get_MSR(void)
{
    nofralloc
    mfmsr r3
    blr
}

asm void __TRK_set_MSR(register u32 val)
{
    nofralloc
    mtmsr val
    blr
}

static asm void TRK_ppc_memcpy(void* dest, const void* src, int n, u32 param_4, u32 param_5)
{
    nofralloc

    mfmsr    r8
    li       r10, 0

loop:
    cmpw     r10, r5
    beq      end
    mtmsr    r7
    sync
    lbzx     r9, r10, r4
    mtmsr    r6
    sync
    stbx     r9, r10, r3
    addi     r10, r10, 1
    b        loop

end:
    mtmsr    r8
    sync
    blr
}

asm void TRKInterruptHandler(register u16 val)
{
    nofralloc
    mtsrr0 r2
    mtsrr1 r4
    mfsprg r4, 3
    mfcr r2
    mtsprg 3, r2
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r2, 0x8c(r2)
    ori r2, r2, 0x8002
    xori r2, r2, 0x8002
    sync
    mtmsr r2
    sync
    lis r2, TRK_saved_exceptionID@h
    ori r2, r2, TRK_saved_exceptionID@l
    sth r3, 0(r2)
    cmpwi r3, 0x500
    bne L_save
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    mflr r3
    stw r3, 0x42c(r2)
    bl TRKUARTInterruptHandler
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    lwz r3, 0x42c(r2)
    mtlr r3
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r2, 0xa0(r2)
    lbz r2, 0(r2)
    cmpwi r2, 0
    beq L_restore
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    lbz r2, 0xc(r2)
    cmpwi r2, 1
    beq L_restore
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    li r3, 1
    stb r3, 0x9c(r2)
    b L_save
L_restore:
    lis r2, gTRKSaveState@h
    ori r2, r2, gTRKSaveState@l
    lwz r3, 0x88(r2)
    mtcrf 0xFF, r3
    lwz r3, 0xc(r2)
    lwz r2, 0x8(r2)
    rfi
L_save:
    lis r2, TRK_saved_exceptionID@h
    ori r2, r2, TRK_saved_exceptionID@l
    lhz r3, 0(r2)
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    lbz r2, 0xc(r2)
    cmpwi r2, 0
    bne TRKExceptionHandler
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    stw r0, 0x0(r2)
    stw r1, 0x4(r2)
    mfsprg r0, 1
    stw r0, 0x8(r2)
    sth r3, 0x2f8(r2)
    sth r3, 0x2fa(r2)
    mfsprg r0, 2
    stw r0, 0xc(r2)
    stmw r4, 0x10(r2)
    mfsrr0 r27
    mflr r28
    mfsprg r29, 3
    mfctr r30
    mfxer r31
    stmw r27, 0x80(r2)
    bl TRKSaveExtended1Block
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    li r3, 1
    stb r3, 0xc(r2)
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r0, 0x8c(r2)
    sync
    mtmsr r0
    sync
    lwz r0, 0x80(r2)
    mtlr r0
    lwz r0, 0x84(r2)
    mtctr r0
    lwz r0, 0x88(r2)
    mtxer r0
    lwz r0, 0x94(r2)
    mtdsisr r0
    lwz r0, 0x90(r2)
    mtdar r0
    lmw r3, 0xc(r2)
    lwz r0, 0x0(r2)
    lwz r1, 0x4(r2)
    lwz r2, 0x8(r2)
    b TRKPostInterruptEvent
}

asm void TRKExceptionHandler(register u16 id)
{
    nofralloc
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    sth r3, 0x8(r2)
    mfsrr0 r3
    stw r3, 0x0(r2)
    lhz r3, 0x8(r2)
    cmpwi r3, 0x200
    beq skip_instr
    cmpwi r3, 0x300
    beq skip_instr
    cmpwi r3, 0x400
    beq skip_instr
    cmpwi r3, 0x600
    beq skip_instr
    cmpwi r3, 0x700
    beq skip_instr
    cmpwi r3, 0x800
    beq skip_instr
    cmpwi r3, 0x1000
    beq skip_instr
    cmpwi r3, 0x1100
    beq skip_instr
    cmpwi r3, 0x1200
    beq skip_instr
    cmpwi r3, 0x1300
    beq skip_instr
    b set
skip_instr:
    mfsrr0 r3
    addi r3, r3, 4
    mtsrr0 r3
set:
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    li r3, 1
    stb r3, 0xd(r2)
    mfsprg r3, 3
    mtcrf 0xFF, r3
    mfsprg r2, 1
    mfsprg r3, 2
    rfi
}

asm void TRKSwapAndGo(void)
{
    nofralloc
    lis r3, gTRKState@h
    ori r3, r3, gTRKState@l
    stmw r0, 0x0(r3)
    mfmsr r0
    stw r0, 0x8c(r3)
    mflr r0
    stw r0, 0x80(r3)
    mfctr r0
    stw r0, 0x84(r3)
    mfxer r0
    stw r0, 0x88(r3)
    mfdsisr r0
    stw r0, 0x94(r3)
    mfdar r0
    stw r0, 0x90(r3)
    li r1, -0x7ffe
    nor r1, r1, r1
    mfmsr r3
    and r3, r3, r1
    mtmsr r3
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r2, 0xa0(r2)
    lbz r2, 0(r2)
    cmpwi r2, 0
    beq NoOutgoingInput
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    li r3, 1
    stb r3, 0x9c(r2)
    b TRKInterruptHandlerEnableInterrupts
NoOutgoingInput:
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    li r3, 0
    stb r3, 0xc(r2)
    bl TRKRestoreExtended1Block
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    lmw r27, 0x80(r2)
    mtsrr0 r27
    mtlr r28
    mtcrf 0xFF, r29
    mtctr r30
    mtxer r31
    lmw r3, 0xc(r2)
    lwz r0, 0x0(r2)
    lwz r1, 0x4(r2)
    lwz r2, 0x8(r2)
    rfi
}

asm void TRKInterruptHandlerEnableInterrupts(void)
{
    nofralloc
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r0, 0x8c(r2)
    sync
    mtmsr r0
    sync
    lwz r0, 0x80(r2)
    mtlr r0
    lwz r0, 0x84(r2)
    mtctr r0
    lwz r0, 0x88(r2)
    mtxer r0
    lwz r0, 0x94(r2)
    mtdsisr r0
    lwz r0, 0x90(r2)
    mtdar r0
    lmw r3, 0xc(r2)
    lwz r0, 0x0(r2)
    lwz r1, 0x4(r2)
    lwz r2, 0x8(r2)
    b TRKPostInterruptEvent
}
