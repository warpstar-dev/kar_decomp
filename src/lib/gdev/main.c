#include "types.h"
#include "dolphin/db.h"
#include "dolphin/trk.h"

static CircleBuffer gRecvCB;
static u8 gRecvBuf[0x500];
static BOOL gIsInitialized;

int gdev_cc_initialize(void* inputPendingPtrRef, void* cb) {
    MWTRACE(1, "CALLING EXI2_Init\n");
    DBInitComm(inputPendingPtrRef, cb);
    MWTRACE(1, "DONE CALLING EXI2_Init\n");
    CircleBufferInitialize(&gRecvCB, gRecvBuf, 0x500);
    return 0;
}

int gdev_cc_shutdown(void) {
    return 0;
}

int gdev_cc_open(void) {
    if (gIsInitialized) {
        return -0x2715;
    }
    gIsInitialized = 1;
    return 0;
}

int gdev_cc_close(void) {
    return 0;
}

int gdev_cc_read(u8* buf, int length) {
    u8 tmp[0x500];
    int want;
    u32 err;

    err = 0;
    if (gIsInitialized == 0) {
        return -0x2711;
    }
    MWTRACE(1, "Expected packet size : 0x%08x (%ld)\n", length, length);
    want = length;
    while (CBGetBytesAvailableForRead(&gRecvCB) < want) {
        err = 0;
        length = DBQueryData();
        if (length != 0) {
            err = DBRead(tmp, want);
            if (err == 0) {
                CircleBufferWriteBytes(&gRecvCB, tmp, length);
            }
        }
    }
    if (err == 0) {
        CircleBufferReadBytes(&gRecvCB, buf, want);
    } else {
        MWTRACE(8, "cc_read : error reading bytes from EXI2 %ld\n", err);
    }
    return err;
}

int gdev_cc_write(const void* data, u32 length)
{
    s32 remaining = length;
    const u8* ptr = (const u8*)data;

    if (!gIsInitialized) {
        MWTRACE(8, "cc not initialized\n");
        return -0x2711;
    }

    MWTRACE(8, "cc_write : Output data 0x%08x %ld bytes\n", data, length);

    while (remaining > 0) {
        int written;

        MWTRACE(1, "cc_write sending %ld bytes\n", remaining);
        written = DBWrite(ptr, remaining);

        if (written == 0) {
            break;
        }

        ptr += written;
        remaining -= written;
    }

    return 0;
}

int gdev_cc_pre_continue(void) {
    DBClose();
    return 0;
}

int gdev_cc_post_stop(void) {
    DBOpen();
    return 0;
}

int gdev_cc_peek(void) {
    u8 tmp[0x500];
    int n;

    n = DBQueryData();
    if (n <= 0) {
        return 0;
    }
    if (DBRead(tmp, n) == 0) {
        CircleBufferWriteBytes(&gRecvCB, tmp, n);
    } else {
        return -0x2719;
    }
    return n;
}

int gdev_cc_initinterrupts(void) {
    DBInitInterrupts();
    return 0;
}
