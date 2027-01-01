#include "types.h"
#include "dolphin/trk/msgbuf.h"
#include "dolphin/trk.h"

int TRKInitializeDispatcher(void)
{
    return 0;
}

int TRKDispatchMessage(MessageBuffer* buffer)
{
    int error = 0x500;

    TRKSetBufferPosition(buffer, 0);
    MWTRACE(1, "Dispatch command 0x%08x\n", buffer->fMsg.fCommand);

    switch (buffer->fMsg.fCommand) {
    case 1:
        error = TRKDoConnect(buffer);
        break;
    case 2:
        error = TRKDoDisconnect(buffer);
        break;
    case 3:
        error = TRKDoReset(buffer);
        break;
    case 7:
        error = TRKDoOverride(buffer);
        break;
    case 4:
        error = TRKDoVersions(buffer);
        break;
    case 5:
        error = TRKDoSupportMask(buffer);
        break;
    case 0x10:
        error = TRKDoReadMemory(buffer);
        break;
    case 0x11:
        error = TRKDoWriteMemory(buffer);
        break;
    case 0x12:
        error = TRKDoReadRegisters(buffer);
        break;
    case 0x13:
        error = TRKDoWriteRegisters(buffer);
        break;
    case 0x18:
        error = TRKDoContinue(buffer);
        break;
    case 0x19:
        error = TRKDoStep(buffer);
        break;
    case 0x1A:
        error = TRKDoStop(buffer);
        break;
    case 0x17:
        error = TRKDoSetOption(buffer);
        break;
    }

    MWTRACE(1, "Dispatch complete err = %ld\n", error);
    return error;
}
