#include "types.h"
#include "dolphin/trk.h"

typedef struct FramingState {
    int fBufferID;
    void* fBuffer;
    int fReceiveState;
    int fEscape;
    u8 fFCS;
    u8 pad[7];
} FramingState;

static FramingState gTRKFramingState;
u8* gTRKInputPendingPtr;


int TRKTestForPacket(void)
{
    int id;
    MessageBuffer* b;
    TRKReply hdr;
    u8 data[0x880];
    int ret;
    int len;

    if (TRKPollUART() <= 0) {
        return -1;
    }

    ret = TRKGetFreeBuffer(&id, &b);
    MWTRACE(4, "TestForPacket : FreeBuffer is  %ld\n", ret);
    TRKSetBufferPosition(b, 0);

    if (TRKReadUARTN(&hdr, 0x40) == 0) {
        TRKAppendBuffer_ui8(b, (u8*)&hdr, 0x40);
        ret = id;
        len = hdr.fLength - 0x40;
        if (len > 0) {
            MWTRACE(1, "Reading payload %ld bytes\n", len);
            if (TRKReadUARTN(data, hdr.fLength - 0x40) == 0) {
                TRKAppendBuffer_ui8(b, data, hdr.fLength);
            } else {
                MWTRACE(8, "TestForPacket : Invalid size of packet hdr.size\n");
                TRKReleaseBuffer(ret);
                ret = -1;
            }
        }
    } else {
        MWTRACE(8, "TestForPacket : Invalid size of packet\n");
        TRKReleaseBuffer(ret);
        ret = -1;
    }

    MWTRACE(1, "TestForPacket returning %ld\n", ret);
    return ret;
}

void TRKGetInput(void)
{
    int bufID;

    bufID = TRKTestForPacket();

    if (bufID != -1) {
        TRKGetBuffer(bufID);
        TRKProcessInput(bufID);
    }
}

void TRKProcessInput(int bufID)
{
    NubEvent event;

    TRKConstructEvent(&event, 2);
    event.fMessageBufferID = bufID;
    gTRKFramingState.fBufferID = -1;
    TRKPostEvent(&event);
}

int TRKInitializeSerialHandler(void)
{
    gTRKFramingState.fBufferID = -1;
    gTRKFramingState.fReceiveState = 0;
    gTRKFramingState.fEscape = 0;
    MWTRACE(1, "TRK_Packet_Header \x09    %ld bytes\n", 0x40);
    MWTRACE(1, "TRK_CMD_ReadMemory     %ld bytes\n", 0x40);
    MWTRACE(1, "TRK_CMD_WriteMemory    %ld bytes\n", 0x40);
    MWTRACE(1, "TRK_CMD_Connect \x09    %ld bytes\n", 0x40);
    MWTRACE(1, "TRK_CMD_ReplyAck\x09    %ld bytes\n", 0x40);
    MWTRACE(1, "TRK_CMD_ReadRegisters\x09%ld bytes\n", 0x40);
    return 0;
}

int TRKTerminateSerialHandler(void)
{
    return 0;
}
