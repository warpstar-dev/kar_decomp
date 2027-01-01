#include "types.h"
#include "dolphin/exi.h"
#include "dolphin/trk.h"


static CircleBuffer gRecvCB;
static u8 gRecvBuf[0x800];
static BOOL gIsInitialized;


int ddh_cc_initialize(volatile u8** inputPendingPtrRef, EXICallback monitorCallback) {
    MWTRACE(1, "CALLING EXI2_Init\n");
    EXI2_Init(inputPendingPtrRef, monitorCallback);
    MWTRACE(1, "DONE CALLING EXI2_Init\n");
    CircleBufferInitialize(&gRecvCB, gRecvBuf, 0x800);
    return 0;
}

int ddh_cc_shutdown(void) {
    return 0;
}

int ddh_cc_open(void) {
    if (gIsInitialized) {
        return -0x2715;
    }
    gIsInitialized = 1;
    return 0;
}

int ddh_cc_close(void) {
    return 0;
}

int ddh_cc_read(u8* buf, int length) {
    u8 tmp[0x800];
    u32 err;
    int n;

    err = 0;
    if (gIsInitialized == 0) {
        return -0x2711;
    }
    MWTRACE(1, "Expected packet size : 0x%08x (%ld)\n", length, length);
    while (CBGetBytesAvailableForRead(&gRecvCB) < length) {
        err = 0;
        n = EXI2_Poll();
        if (n != 0) {
            err = EXI2_ReadN(tmp, n);
            if (err == 0) {
                CircleBufferWriteBytes(&gRecvCB, tmp, n);
            }
        }
    }
    if (err == 0) {
        CircleBufferReadBytes(&gRecvCB, buf, length);
    } else {
        MWTRACE(8, "cc_read : error reading bytes from EXI2 %ld\n", err);
    }
    return err;
}

int ddh_cc_write(const void* data, u32 length)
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
        written = EXI2_WriteN(ptr, remaining);

        if (written == 0) {
            break;
        }

        ptr += written;
        remaining -= written;
    }

    return 0;
}

int ddh_cc_pre_continue(void) {
    EXI2_Unreserve();
    return 0;
}

int ddh_cc_post_stop(void) {
    EXI2_Reserve();
    return 0;
}

int ddh_cc_peek(void) {
    u8 tmp[0x800];
    int n;

    n = EXI2_Poll();
    if (n <= 0) {
        return 0;
    }
    if (EXI2_ReadN(tmp, n) == 0) {
        CircleBufferWriteBytes(&gRecvCB, tmp, n);
    } else {
        return -0x2719;
    }
    return n;
}

int ddh_cc_initinterrupts(void) {
    EXI2_EnableInterrupts();
    return 0;
}
