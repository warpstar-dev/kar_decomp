#include "types.h"

#include "dolphin/trk/msgbuf.h"

#include "dolphin/trk.h"

extern int gTRKBigEndian;

static inline int TRKReadBuffer1_ui32(MessageBuffer* buffer, u32* data) {
    int err;
    u8* bigEndianData;
    u8* byteData;
    u8 swapBuffer[sizeof(data)];

    if (gTRKBigEndian) {
        bigEndianData = (u8*)data;
    } else {
        bigEndianData = swapBuffer;
    }

    err = TRKReadBuffer(buffer, (void*)bigEndianData, sizeof(*data));

    if (!gTRKBigEndian && err == 0) {
        byteData = (u8*)data;

        byteData[0] = bigEndianData[3];
        byteData[1] = bigEndianData[2];
        byteData[2] = bigEndianData[1];
        byteData[3] = bigEndianData[0];
    }

    return err;
}

static inline int TRKReadBuffer1_ui8(MessageBuffer* buffer, u8* data) {
    return TRKReadBuffer(buffer, (void*)data, 1);
}

static inline int TRKAppendBuffer1_ui32(MessageBuffer* buffer, const u32 data) {
    u8* bigEndianData;
    u8* byteData;
    u8 swapBuffer[sizeof(data)];

    if (gTRKBigEndian) {
        bigEndianData = (u8*)&data;
    } else {
        byteData = (u8*)&data;
        bigEndianData = swapBuffer;

        bigEndianData[0] = byteData[3];
        bigEndianData[1] = byteData[2];
        bigEndianData[2] = byteData[1];
        bigEndianData[3] = byteData[0];
    }

    return TRKAppendBuffer(buffer, (const void*)bigEndianData, sizeof(data));
}

static inline int TRKAppendBuffer1_ui8(MessageBuffer* buffer, const u8 data) {
    if (buffer->fPosition >= 0x880) {
        return 0x301;
    }

    buffer->fData[buffer->fPosition++] = data;
    buffer->fLength++;
    return 0;
}

static MessageBuffer gTRKMsgBufs[3];

int TRKInitializeMessageBuffers(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        TRKInitializeMutex(&gTRKMsgBufs[i].fMutex);
        TRKAcquireMutex(&gTRKMsgBufs[i].fMutex);
        gTRKMsgBufs[i].fInUse = 0;
        TRKReleaseMutex(&gTRKMsgBufs[i].fMutex);
    }

    return 0;
}

int TRKGetFreeBuffer(int* bufferIndexPtr, MessageBuffer** destBufPtr)
{
    int error = 0x300;
    int i;
    *destBufPtr = NULL;

    for (i = 0; i < 3; i++) {
        MessageBuffer* buf = TRKGetBuffer(i);

        TRKAcquireMutex(&buf->fMutex);

        if (!buf->fInUse) {
            TRKResetBuffer(buf, 1);
            buf->fInUse = 1;
            *destBufPtr = buf;
            *bufferIndexPtr = i;
            error = 0;
            i = 3;
        }

        TRKReleaseMutex(&buf->fMutex);
    }

    if (error == 0x300) {
        usr_puts_serial("ERROR : No buffer available\n");
    }

    return error;
}

MessageBuffer* TRKGetBuffer(int index)
{
    MessageBuffer* buf = NULL;

    if (index >= 0 && index < 3) {
        buf = &gTRKMsgBufs[index];
    }

    return buf;
}

void TRKReleaseBuffer(int index)
{
    MessageBuffer* b;

    if (index == -1) {
        return;
    }

    if (index >= 0 && index < 3) {
        b = &gTRKMsgBufs[index];
        TRKAcquireMutex(&b->fMutex);
        b->fInUse = 0;
        TRKReleaseMutex(&b->fMutex);
    }
}

void TRKResetBuffer(MessageBuffer* buf, int keepData) {
    buf->fLength = 0;
    buf->fPosition = 0;

    if (!keepData) {
        TRK_memset(buf->fData, 0, 0x880);
    }
}

int TRKSetBufferPosition(MessageBuffer* buf, u32 pos) {
    int error = 0;

    if (pos > 0x880) {
        error = 0x301;
    } else {
        buf->fPosition = pos;
        if (pos > buf->fLength) {
            buf->fLength = pos;
        }
    }

    return error;
}

int TRKAppendBuffer(MessageBuffer* buf, const void* data, u32 length) {
    int error = 0;
    u32 bytesLeft;

    if (length == 0) {
        return 0;
    }

    bytesLeft = 0x880 - buf->fPosition;

    if (bytesLeft < length) {
        error = 0x301;
        length = bytesLeft;
    }

    if (length == 1) {
        buf->fData[buf->fPosition] = ((u8*)data)[0];
    } else {
        TRK_memcpy(buf->fData + buf->fPosition, data, length);
    }

    buf->fPosition += length;
    buf->fLength = buf->fPosition;

    return error;
}

int TRKReadBuffer(MessageBuffer* buf, void* data, u32 length) {
    int error = 0;
    unsigned int bytesLeft;

    if (length == 0) {
        return 0;
    }

    bytesLeft = buf->fLength - buf->fPosition;

    if (length > bytesLeft) {
        error = 0x302;
        length = bytesLeft;
    }

    TRK_memcpy(data, buf->fData + buf->fPosition, length);
    buf->fPosition += length;
    return error;
}

int TRKAppendBuffer1_ui64(MessageBuffer* buffer, const u64 data) {
    u8* bigEndianData;
    u8* byteData;
    u8 swapBuffer[sizeof(data)];

    if (gTRKBigEndian) {
        bigEndianData = (u8*)&data;
    } else {
        byteData = (u8*)&data;
        bigEndianData = swapBuffer;

        bigEndianData[0] = byteData[7];
        bigEndianData[1] = byteData[6];
        bigEndianData[2] = byteData[5];
        bigEndianData[3] = byteData[4];
        bigEndianData[4] = byteData[3];
        bigEndianData[5] = byteData[2];
        bigEndianData[6] = byteData[1];
        bigEndianData[7] = byteData[0];
    }

    return TRKAppendBuffer(buffer, (const void*)bigEndianData, sizeof(data));
}

int TRKAppendBuffer_ui8(MessageBuffer* buffer, const u8* data, int count) {
    int err;
    int i;

    for (i = 0, err = 0; err == 0 && i < count; i++) {
        err = TRKAppendBuffer1_ui8(buffer, data[i]);
    }

    return err;
}

int TRKAppendBuffer_ui32(MessageBuffer* buffer, const u32* data, int count) {
    int err;
    int i;

    for (i = 0, err = 0; err == 0 && i < count; i++) {
        err = TRKAppendBuffer1_ui32(buffer, data[i]);
    }

    return err;
}

int TRKReadBuffer1_ui64(MessageBuffer* buffer, u64* data) {
    int err;
    u8* bigEndianData;
    u8* byteData;
    u8 swapBuffer[sizeof(data)];

    if (gTRKBigEndian) {
        bigEndianData = (u8*)data;
    } else {
        bigEndianData = swapBuffer;
    }

    err = TRKReadBuffer(buffer, (void*)bigEndianData, sizeof(*data));

    if (!gTRKBigEndian && err == 0) {
        byteData = (u8*)data;

        byteData[0] = bigEndianData[7];
        byteData[1] = bigEndianData[6];
        byteData[2] = bigEndianData[5];
        byteData[3] = bigEndianData[4];
        byteData[4] = bigEndianData[3];
        byteData[5] = bigEndianData[2];
        byteData[6] = bigEndianData[1];
        byteData[7] = bigEndianData[0];
    }

    return err;
}

int TRKReadBuffer_ui8(MessageBuffer* buffer, u8* data, int count) {
    int err;
    int i;

    for (i = 0, err = 0; err == 0 && i < count; i++) {
        err = TRKReadBuffer1_ui8(buffer, &(data[i]));
    }

    return err;
}

int TRKReadBuffer_ui32(MessageBuffer* buffer, u32* data, int count) {
    int err;
    int i;

    for (i = 0, err = 0; err == 0 && i < count; i++) {
        err = TRKReadBuffer1_ui32(buffer, &(data[i]));
    }

    return err;
}
