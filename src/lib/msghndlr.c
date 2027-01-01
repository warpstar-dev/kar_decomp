#include "types.h"

#include "dolphin/trk/msgbuf.h"

#include "msl/string.h"

#include "dolphin/trk.h"

static inline void TRKSendACK(u8 error)
{
    TRKReply reply;

    memset(&reply, 0, 0x40);
    reply.fCommand = 0x80;
    reply.fLength = 0x40;
    reply.u.fError = error;
    TRKWriteUARTN(&reply, 0x40);
}

static inline int TRKSendMsg(MessageBuffer* b)
{
    int err;
    MWTRACE(1, "SendACK : Calling MessageSend\n");
    err = TRKMessageSend(b);
    MWTRACE(1, "MessageSend err : %ld\n", err);
    return err;
}

static BOOL IsTRKConnected[2];

void OutputData(u8* data, int length)
{
    int i;

    for (i = 0; i < length; i++) {
        MWTRACE(8, "%02x ", data[i]);
        if (i % 16 == 15) {
            MWTRACE(8, "\n");
        }
    }

    MWTRACE(8, "\n");
}

BOOL GetTRKConnected(void)
{
    return IsTRKConnected[0];
}

void SetTRKConnected(BOOL connected)
{
    IsTRKConnected[0] = connected;
}

int TRKDoConnect(MessageBuffer* b)
{
    IsTRKConnected[0] = TRUE;
    TRKSendACK(0);
    return 0;
}

int TRKDoDisconnect(MessageBuffer* b)
{
    NubEvent event;

    IsTRKConnected[0] = FALSE;
    TRKSendACK(0);
    TRKConstructEvent(&event, 1);
    TRKPostEvent(&event);
    return 0;
}

int TRKDoReset(MessageBuffer* b)
{
    TRKSendACK(0);
    __TRK_reset();
    return 0;
}

int TRKDoOverride(MessageBuffer* b)
{
    TRKSendACK(0);
    __TRK_copy_vectors();
    return 0;
}

int TRKDoVersions(void* b)
{
    return 0;
}

int TRKDoSupportMask(void* b)
{
    return 0;
}

int TRKDoReadMemory(MessageBuffer* b)
{
    int error;
    u16 length;
    u32 start;
    u8 options;
    u32 tempLength;
    TRKReply reply;
    u8 buf[0x800];
    u8 ack;

    start = b->fMsg.u.memory.fStart;
    length = b->fMsg.u.memory.fLength;
    options = b->fMsg.u.memory.fOptions;
    MWTRACE(1, "ReadMemory (0x%02x) : 0x%08x 0x%08x 0x%08x\n", b->fMsg.fCommand, start, length, options);
    if (options & 2) {
        TRKSendACK(0x12);
        return 0;
    }
    tempLength = length;
    error = TRKTargetAccessMemory(buf, start, &tempLength, (options & 8) == 0, TRUE);
    TRKResetBuffer(b, 0);
    if (error == 0) {
        memset(&reply, 0, 0x40);
        reply.u.fError = error;
        reply.fLength = tempLength + 0x40;
        reply.fCommand = 0x80;
        TRKAppendBuffer(b, &reply, 0x40);
        error = TRKAppendBuffer(b, buf, tempLength);
    }
    if (error != 0) {
        switch (error) {
        case 0x702:
            error = 0x15;
            break;
        case 0x700:
            error = 0x13;
            break;
        case 0x704:
            error = 0x21;
            break;
        case 0x705:
            error = 0x22;
            break;
        case 0x706:
            error = 0x20;
            break;
        default:
            error = 0x3;
            break;
        }
        TRKSendACK(error);
        return 0;
    }
    return TRKSendMsg(b);
}

int TRKDoWriteMemory(MessageBuffer* b)
{
    int error;
    u16 length;
    u32 start;
    u8 options;
    u32 tempLength;
    TRKReply reply;
    u8 buf[0x800];
    u8 ack;

    start = b->fMsg.u.memory.fStart;
    length = b->fMsg.u.memory.fLength;
    options = b->fMsg.u.memory.fOptions;
    MWTRACE(1, "WriteMemory (0x%02x) : 0x%08x 0x%08x 0x%08x\n", b->fMsg.fCommand, start, length, options);
    if (options & 2) {
        TRKSendACK(0x12);
        return 0;
    }
    tempLength = length;
    TRKSetBufferPosition(b, 0x40);
    TRKReadBuffer(b, buf, tempLength);
    error = TRKTargetAccessMemory(buf, start, &tempLength, (options & 8) == 0, FALSE);
    TRKResetBuffer(b, 0);
    if (error == 0) {
        memset(&reply, 0, 0x40);
        reply.fLength = 0x40;
        reply.fCommand = 0x80;
        reply.u.fError = error;
        error = TRKAppendBuffer(b, &reply, 0x40);
    }
    if (error != 0) {
        switch (error) {
        case 0x702:
            error = 0x15;
            break;
        case 0x700:
            error = 0x13;
            break;
        case 0x704:
            error = 0x21;
            break;
        case 0x705:
            error = 0x22;
            break;
        case 0x706:
            error = 0x20;
            break;
        default:
            error = 0x3;
            break;
        }
        TRKSendACK(error);
        return 0;
    }
    return TRKSendMsg(b);
}

int TRKDoReadRegisters(MessageBuffer* b)
{
    u32 registersLength;
    int error;
    u8 ack;
    TRKReply reply;

    if (b->fMsg.u.registers.fFirst > b->fMsg.u.registers.fLast) {
        TRKSendACK(0x14);
        return 0;
    }

    reply.fCommand = 0x80;
    reply.fLength = 0x468;
    TRKResetBuffer(b, 0);
    MWTRACE(4, "DoReadRegisters : Buffer length 0x%08x\n", b->fLength);
    TRKAppendBuffer_ui8(b, (u8*)&reply, 0x40);
    MWTRACE(4, "DoReadRegisters : Buffer length 0x%08x\n", b->fLength);

    error = TRKTargetAccessDefault(0, 0x24, b, &registersLength, TRUE);
    MWTRACE(4, "DoReadRegisters : Error reading  default regs 0x%08x\n", error);
    MWTRACE(4, "DoReadRegisters : Buffer length 0x%08x\n", b->fLength);

    if (error == 0) {
        error = TRKTargetAccessFP(0, 0x21, b, &registersLength, TRUE);
    }
    MWTRACE(4, "DoReadRegisters : Error FP regs 0x%08x\n", error);
    MWTRACE(4, "DoReadRegisters : Buffer length 0x%08x\n", b->fLength);

    if (error == 0) {
        error = TRKTargetAccessExtended1(0, 0x60, b, &registersLength, TRUE);
    }
    MWTRACE(4, "DoReadRegisters : Error extended1 regs 0x%08x\n", error);
    MWTRACE(4, "DoReadRegisters : Buffer length 0x%08x\n", b->fLength);

    if (error == 0) {
        error = TRKTargetAccessExtended2(0, 0x1F, b, &registersLength, TRUE);
    }
    MWTRACE(4, "DoReadRegisters : Error extended2 regs 0x%08x\n", error);
    MWTRACE(4, "DoReadRegisters : Buffer length 0x%08x\n", b->fLength);

    if (error != 0) {
        switch (error) {
        case 0x703:
            ack = 0x12;
            break;
        case 0x701:
            ack = 0x14;
            break;
        case 0x702:
            ack = 0x15;
            break;
        case 0x704:
            ack = 0x21;
            break;
        case 0x705:
            ack = 0x22;
            break;
        case 0x706:
            ack = 0x20;
            break;
        default:
            ack = 0x3;
            break;
        }
        TRKSendACK(ack);
        return 0;
    }

    MWTRACE(1, "SendACK : Calling MessageSend\n");
    error = TRKMessageSend(b);
    MWTRACE(1, "MessageSend err : %ld\n", error);
    return error;
}

int TRKDoWriteRegisters(MessageBuffer* b)
{
    u8 options;
    u32 registersLength;
    int error;
    u16 firstRegister;
    u16 lastRegister;
    TRKReply reply;

    options = b->fMsg.u.registers.fOptions;
    firstRegister = b->fMsg.u.registers.fFirst;
    lastRegister = b->fMsg.u.registers.fLast;
    TRKSetBufferPosition(b, 0);

    if (firstRegister > lastRegister) {
        TRKSendACK(0x14);
        return 0;
    }

    TRKSetBufferPosition(b, 0x40);

    switch (options) {
    case 0:
        error = TRKTargetAccessDefault(firstRegister, lastRegister, b, &registersLength, FALSE);
        break;
    case 1:
        error = TRKTargetAccessFP(firstRegister, lastRegister, b, &registersLength, FALSE);
        break;
    case 2:
        error = TRKTargetAccessExtended1(firstRegister, lastRegister, b, &registersLength, FALSE);
        break;
    case 3:
        error = TRKTargetAccessExtended2(firstRegister, lastRegister, b, &registersLength, FALSE);
        break;
    default:
        error = 0x703;
        break;
    }

    TRKResetBuffer(b, 0);

    if (error == 0) {
        memset(&reply, 0, 0x40);
        reply.fLength = 0x40;
        reply.fCommand = 0x80;
        reply.u.fError = error;
        error = TRKAppendBuffer(b, &reply, 0x40);
    }

    if (error != 0) {
        switch (error) {
        case 0x703:
            error = 0x12;
            break;
        case 0x701:
            error = 0x14;
            break;
        case 0x302:
            error = 0x2;
            break;
        case 0x702:
            error = 0x15;
            break;
        case 0x704:
            error = 0x21;
            break;
        case 0x705:
            error = 0x22;
            break;
        case 0x706:
            error = 0x20;
            break;
        default:
            error = 0x3;
            break;
        }
        TRKSendACK(error);
        return 0;
    }

    MWTRACE(1, "SendACK : Calling MessageSend\n");
    error = TRKMessageSend(b);
    MWTRACE(1, "MessageSend err : %ld\n", error);
    return error;
}

void TRKDoFlushCache(void)
{
    MWTRACE(1, "DoFlushCache unimplemented!!!\n");
}

int TRKDoContinue(MessageBuffer* b)
{
    MWTRACE(1, "DoContinue\n");

    if (!TRKTargetStopped()) {
        TRKSendACK(0x16);
        return 0;
    }

    TRKSendACK(0);
    return TRKTargetContinue();
}

int TRKDoStep(MessageBuffer* b)
{
    u8 mode;
    u8 count;
    u32 start;
    u32 end;
    u32 pc;
    int result;

    TRKSetBufferPosition(b, 0);
    mode = b->fMsg.u.step.fMode;
    start = b->fMsg.u.step.fStart;
    end = b->fMsg.u.step.fEnd;

    switch (mode) {
    case 0:
    case 0x10:
        count = b->fMsg.u.step.fCount;
        if (count < 1) {
            TRKSendACK(0x11);
            return 0;
        }
        break;
    case 1:
    case 0x11:
        pc = TRKTargetGetPC();
        if (pc < start || pc > end) {
            TRKSendACK(0x11);
            return 0;
        }
        break;
    default:
        TRKSendACK(0x12);
        return 0;
    }

    if (!TRKTargetStopped()) {
        TRKSendACK(0x16);
        return 0;
    }

    TRKSendACK(0);
    result = 0;
    switch (mode) {
    case 0:
    case 0x10:
        result = TRKTargetSingleStep(count, mode == 0x10);
        break;
    case 1:
    case 0x11:
        result = TRKTargetStepOutOfRange(start, end, mode == 0x11);
        break;
    }
    return result;
}

int TRKDoStop(MessageBuffer* b)
{
    TRKReply reply;
    u8 error;

    switch (TRKTargetStop()) {
    case 0:
        error = 0;
        break;
    case 0x704:
        error = 0x21;
        break;
    case 0x705:
        error = 0x22;
        break;
    case 0x706:
        error = 0x20;
        break;
    default:
        error = 1;
        break;
    }

    memset(&reply, 0, 0x40);
    reply.fCommand = 0x80;
    reply.fLength = 0x40;
    reply.u.fError = error;
    TRKWriteUARTN(&reply, 0x40);
    return 0;
}

int TRKDoSetOption(MessageBuffer* b)
{
    u8 spec = b->fMsg.u.option.fKind;
    u8 val = b->fMsg.u.option.fEnable;
    if (spec == 1) {
        usr_puts_serial("\nMetroTRK Option : SerialIO - ");
        if (val) {
            usr_puts_serial("Enable\n");
        } else {
            usr_puts_serial("Disable\n");
        }
        SetUseSerialIO(val);
    }
    TRKSendACK(0);
    return 0;
}
