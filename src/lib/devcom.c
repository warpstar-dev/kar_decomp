/* HSD device command queue (sysdolphin baselib devcom.c), ported from the
   Melee decomp. KAR differences: HSD_DevComUnlink is always inlined,
   DVD callbacks stop on read error, DVDWakeUp consults the DVD scheduler
   (dvdsche_DispatchStreamSchedulerCallbacks) and a new callback setter (dvdsche_ConfigureStreamScheduler). */
#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os.h"
#include "sysdolphin/baselib/synth.h"
#include "sysdolphin/baselib/devcom.h"

#include "dolphin/arq.h"
#include "dolphin/dvd.h"

/* The 0xC8-byte .data assert-string pool is plain string literals: only mwcc's own literal pool gives the target's addi
 * rX,base,0x0 file-name operand (a named char[] gives mr). */

#define DEVCOMDEST_SBUF 2
#define DEVCOM_BUF_SIZE 0x4000
#define MIN(a, b) ((a) < (b) ? (a) : (b))


/* .bss is emitted in reverse declaration order */
static HSD_DevCom* devComStatus[4];
static HSD_DevCom* devcom_queue_tails[4];
static ARQRequest devComARQR[2][2];
static int devcom_staging_buffers[2][DEVCOM_BUF_SIZE / sizeof(int)];
static DVDFileInfo fileinfo;


/* .sbss is emitted in reverse declaration order */
s32 var_dvdscheMaxKey;
s32 hsd_DVDScheNStreamingMax; /* read as s32 by dvdsche.c */
static u8 devComRelayBufFlag[2];
static HSD_DevCom* aramDC;
static HSD_DevCom* dvdDC;
static HSD_DevCom* devcom_buf_requests[2]; /* the request whose last block each staging buffer holds */
static s32 devcom_dvd_error;
static u8 devcom_aram_buf_idx; /* the staging buffer going to ARAM */
static u8 devcom_dvd_buf_idx;  /* the staging buffer the DVD read fills */
static u8 devcom_dvd_busy;
static u8 aramstate;
static HSD_DevCom* devcom_free_list;

static int devcom_next_req_id = 4;

/* Stripped from the DOL: HSD_DevComUnlink is always inlined. */

static void HSD_DevComUnlink(HSD_DevCom* dc)
{
    HSD_DevCom* curr;
    int enabled = (int)OSDisableInterrupts();
    int i = dc->dcReq & 3;

    if (devComStatus[i] == dc) {
        devComStatus[i] = dc->next;
        if (devcom_queue_tails[i] == dc) {
            devcom_queue_tails[i] = 0;
        }
    } else {
        for (curr = devComStatus[i]; curr->next != NULL; curr = curr->next) {
            if (curr->next == dc) {
                curr->next = dc->next;
                if (devcom_queue_tails[i] == dc) {
                    devcom_queue_tails[i] = curr;
                }
                (int)OSRestoreInterrupts(enabled);
                return;
            }
        }
        HSD_ASSERT(0x79, 0);
    }
    (int)OSRestoreInterrupts(enabled);
}

static void HSD_DevComStdCallback(u32 request)
{
    int i;

    if (request == (u32) &devComARQR[0][0]) {
        i = 0;
    } else if (request == (u32) &devComARQR[1][0]) {
        i = 1;
    } else {
        HSD_ASSERT(0xB0, 0);
    }
    aramstate = 0;
    devComRelayBufFlag[i] = 0;
    HSD_DevComDVDWakeUp();
    HSD_DevComARAMWakeUp();
}

static inline void HSD_DevComARAMCallback_inline(HSD_DevCom* devcom)
{
    int enabled = (int)OSDisableInterrupts();
    devcom->next = devcom_free_list;
    devcom_free_list = devcom;
    (int)OSRestoreInterrupts(enabled);
}

static void HSD_DevComARAMCallback(u32 request)
{
    int i;
    void* buf;

    if (aramDC->type == 0x1A) {
        if (request == (u32) &devComARQR[0][0]) {
            i = 0;
        } else {
            i = 1;
        }
        buf = devcom_staging_buffers[i];
    } else {
        buf = NULL;
    }

    if (aramDC->callback != NULL) {
        aramDC->callback(aramDC->dcReq, aramDC->args, buf, aramDC->cancelflag);
    }

    HSD_DevComUnlink(aramDC);
    HSD_DevComARAMCallback_inline(aramDC);
    HSD_DevComStdCallback(request);
}

static inline int getRelayBufIdx(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (!devComRelayBufFlag[i]) {
            devComRelayBufFlag[i] = 1;
            return i;
        }
    }
    return -1;
}

void HSD_DevComARAMWakeUp(void)
{
    int enabled;
    int req_idx;
    u32 xfer_size2;
    ARQCallback arq_callback;
    ARQCallback arq_callback2;

    enabled = (int)OSDisableInterrupts();
    if (aramstate != 0) {
        (int)OSRestoreInterrupts(enabled);
        return;
    }
    aramDC = devComStatus[3];
    if (devComStatus[3] != NULL) {
        if (aramDC->cancelflag) {
            if (aramDC->callback != NULL) {
                aramDC->callback(aramDC->dcReq, aramDC->args, NULL, 1);
            }
            HSD_DevComUnlink(aramDC);
            (int)OSRestoreInterrupts(enabled);
            HSD_DevComARAMWakeUp();
            return;
        }
        req_idx = getRelayBufIdx();
        if (req_idx >= 0) {
            if (aramDC->type == 3) {
                u32 xfer_size;
                if (aramDC->size > DEVCOM_BUF_SIZE) {
                    arq_callback = HSD_DevComStdCallback;
                    xfer_size = DEVCOM_BUF_SIZE;
                } else {
                    arq_callback = HSD_DevComARAMCallback;
                    xfer_size = aramDC->size;
                }
                {
                    int* p = devcom_staging_buffers[req_idx];
                    int i;
                    for (i = 0x400; i > 0; i--) {
                        *p++ = 0;
                        *p++ = 0;
                        *p++ = 0;
                        *p++ = 0;
                    }
                }
                DCStoreRange(devcom_staging_buffers[req_idx], DEVCOM_BUF_SIZE);
                ARQPostRequest(devComARQR[req_idx], 0, 0, 1,
                                  (u32) devcom_staging_buffers[req_idx],
                                  aramDC->dest, xfer_size, arq_callback);
                aramDC->dest += xfer_size;
                aramDC->size -= xfer_size;
                aramstate = 1;
            } else if (aramDC->type == 0xB) {
                DCStoreRange((void*) aramDC->src, aramDC->size);
                ARQPostRequest(devComARQR[req_idx], 0, 0, 1, aramDC->src,
                                  aramDC->dest, aramDC->size, HSD_DevComARAMCallback);
                aramstate = 1;
            } else if (aramDC->type == 0x19) {
                DCInvalidateRange((void*) aramDC->dest, aramDC->size);
                ARQPostRequest(devComARQR[req_idx], 0, 1, 1, aramDC->src,
                                  aramDC->dest, aramDC->size, HSD_DevComARAMCallback);
                aramstate = 1;
            } else if (aramDC->type == 0x1A) {
                DCInvalidateRange(devcom_staging_buffers[req_idx], DEVCOM_BUF_SIZE);
                ARQPostRequest(devComARQR[req_idx], 0, 1, 1, aramDC->src,
                                  (u32) devcom_staging_buffers[req_idx],
                                  aramDC->size, HSD_DevComARAMCallback);
                aramstate = 1;
            } else if (aramDC->type == 0x1B) {
                DCInvalidateRange(devcom_staging_buffers[req_idx], DEVCOM_BUF_SIZE);
                if (aramDC->size > DEVCOM_BUF_SIZE) {
                    arq_callback2 = HSD_DevComStdCallback;
                    xfer_size2 = DEVCOM_BUF_SIZE;
                } else {
                    arq_callback2 = HSD_DevComARAMCallback;
                    xfer_size2 = aramDC->size;
                }
                ARQPostRequest(&devComARQR[req_idx][1], 0, 1, 1, aramDC->src,
                                  (u32) devcom_staging_buffers[req_idx],
                                  xfer_size2, NULL);
                ARQPostRequest(&devComARQR[req_idx][0], 0, 0, 1,
                                  (u32) devcom_staging_buffers[req_idx],
                                  aramDC->dest, xfer_size2, arq_callback2);
                aramDC->src += xfer_size2;
                aramDC->dest += xfer_size2;
                aramDC->size -= xfer_size2;
                aramstate = 1;
            }
        }
    }
    (int)OSRestoreInterrupts(enabled);
}

static void HSD_DevComDVDStdCallback(u32 request)
{
    int i;
    if (request == (u32) &devComARQR[0][0]) {
        i = 0;
    } else if (request == (u32) &devComARQR[1][0]) {
        i = 1;
    } else {
        HSD_ASSERT(0x163, 0);
    }
    devComRelayBufFlag[i] = 0;
    HSD_DevComDVDWakeUp();
    HSD_DevComARAMWakeUp();
}

static void HSD_DevComDVDARAMEndCallback(u32 request)
{
    int i;
    ARQRequest* arq = &devComARQR[0][0];

    HSD_DevComDVDStdCallback(request);

    if (request == (u32) arq) {
        i = 0;
    } else {
        i = 1;
    }

    if (devcom_buf_requests[i]->callback != NULL && devcom_dvd_error == 0) {
        devcom_buf_requests[i]->callback(devcom_buf_requests[i]->dcReq,
                                         devcom_buf_requests[i]->args, NULL,
                                         devcom_buf_requests[i]->cancelflag);
    }
    HSD_DevComUnlink(dvdDC);
    HSD_DevComARAMCallback_inline(devcom_buf_requests[i]);
    devcom_dvd_busy = 0;
    devcom_buf_requests[i] = NULL;
    HSD_DevComDVDWakeUp();
}

static void HSD_DevComDVDMemCallback(s32 result, DVDFileInfo* unused)
{
    HSD_DevCom* dc;
    int enabled;

    if (result == -1) {
        devcom_dvd_error = 1;
        return;
    }
    if (dvdDC->size > 0x80000) {
        dvdDC->src += 0x80000;
        dvdDC->dest += 0x80000;
        dvdDC->size -= 0x80000;
        devcom_dvd_busy = 0;
        HSD_DevComDVDWakeUp();
        return;
    }
    if (dvdDC->callback != NULL && devcom_dvd_error == 0) {
        dvdDC->callback(dvdDC->dcReq, dvdDC->args, NULL, dvdDC->cancelflag);
    }
    HSD_DevComUnlink(dvdDC);
    dc = dvdDC;
    enabled = (int)OSDisableInterrupts();
    dc->next = devcom_free_list;
    devcom_free_list = dc;
    (int)OSRestoreInterrupts(enabled);
    devcom_dvd_busy = 0;
    HSD_DevComDVDWakeUp();
}


static void HSD_DevComDVDCallback(s32 result, DVDFileInfo* unused)
{
    HSD_DevCom* dc;
    int enabled;
    u16 type;

    if (result == -1) {
        devcom_dvd_error = 1;
        return;
    }
    type = dvdDC->type;
    if (type == 0x22) {
        HSD_ASSERT(0x19E, dvdDC->size <= DEVCOM_BUF_SIZE);
        HSD_ASSERT(0x19F, dvdDC->callback);
        if (devcom_dvd_error == 0) {
            dvdDC->callback(dvdDC->dcReq, dvdDC->args,
                            devcom_staging_buffers[devcom_dvd_buf_idx],
                            dvdDC->cancelflag);
        }
        HSD_DevComUnlink(dvdDC);
        dc = dvdDC;
        enabled = (int)OSDisableInterrupts();
        dc->next = devcom_free_list;
        devcom_free_list = dc;
        (int)OSRestoreInterrupts(enabled);
        devcom_dvd_busy = 0;
        devComRelayBufFlag[devcom_dvd_buf_idx] = 0;
        HSD_DevComDVDWakeUp();
        HSD_DevComARAMWakeUp();
    } else if (type == 0x23) {
        devcom_aram_buf_idx = devcom_dvd_buf_idx;
        if (dvdDC->size > DEVCOM_BUF_SIZE) {
            ARQPostRequest(devComARQR[devcom_aram_buf_idx], 0, 0, 1,
                              (u32) devcom_staging_buffers[devcom_aram_buf_idx],
                              dvdDC->dest, DEVCOM_BUF_SIZE, HSD_DevComDVDStdCallback);
            dvdDC->src += DEVCOM_BUF_SIZE;
            dvdDC->dest += DEVCOM_BUF_SIZE;
            dvdDC->size -= DEVCOM_BUF_SIZE;
            devcom_dvd_busy = 0;
            HSD_DevComDVDWakeUp();
            return;
        }
        devcom_buf_requests[devcom_aram_buf_idx] = dvdDC;
        ARQPostRequest(devComARQR[devcom_aram_buf_idx], 0, 0, 1,
                          (u32) devcom_staging_buffers[devcom_aram_buf_idx],
                          dvdDC->dest, dvdDC->size, HSD_DevComDVDARAMEndCallback);
    }
}

void HSD_DevComDVDWakeUp(void)
{
    int enabled;
    int i;
    int buf_idx;

    if (devcom_dvd_error != 0) {
        return;
    }
    enabled = (int)OSDisableInterrupts();
    if (devcom_dvd_busy != 0) {
        (int)OSRestoreInterrupts(enabled);
        return;
    }
    devcom_dvd_busy = 1;
    if (devComStatus[0] == NULL) {
        dvdsche_DispatchStreamSchedulerCallbacks();
    }
    devcom_dvd_busy = 0;
    for (i = 0; i < 3; i++) {
        if ((dvdDC = devComStatus[i])) {
            if (dvdDC->cancelflag) {
                if (dvdDC->callback != NULL) {
                    dvdDC->callback(dvdDC->dcReq, dvdDC->args, NULL, 1);
                }
                HSD_DevComUnlink(dvdDC);
                (int)OSRestoreInterrupts(enabled);
                HSD_DevComDVDWakeUp();
                return;
            }
            DVDFastOpen(dvdDC->file, &fileinfo);
            if (dvdDC->type == 0x21) {
                DVDReadAsyncPrio(&fileinfo, (void*) dvdDC->dest,
                                    MIN(dvdDC->size, 0x80000), (s32) dvdDC->src,
                                    HSD_DevComDVDMemCallback, 2);
                devcom_dvd_busy = 1;
                (int)OSRestoreInterrupts(enabled);
                return;
            }
            buf_idx = getRelayBufIdx();
            if (buf_idx >= 0) {
                devcom_dvd_buf_idx = buf_idx;
                DVDReadAsyncPrio(&fileinfo, devcom_staging_buffers[buf_idx],
                                    MIN(dvdDC->size, DEVCOM_BUF_SIZE), dvdDC->src,
                                    HSD_DevComDVDCallback, 2);
                devcom_dvd_busy = 1;
                (int)OSRestoreInterrupts(enabled);
                return;
            }
        }
    }
    (int)OSRestoreInterrupts(enabled);
}

static inline int HSD_DevComGetDestType(int type)
{
    return type & 7;
}

#define INIT_N_DEVCOMS 16

static inline void DevComLinkNext(HSD_DevCom* dc)
{
    int i;
    for (i = 1; i < INIT_N_DEVCOMS - 1; i++) {
        dc[i].next = &dc[i] + 1;
    }
    dc[i].next = NULL;
}


int HSD_DevComRequest(int file, u32 src, u32 dest, u32 size, int type, int pri, HSD_DevComCallback cb, u32 args)
{
    int enabled;
    HSD_DevCom* dc;
    int en2;
    int result;

    enabled = (int)OSDisableInterrupts();
    if ((dc = devcom_free_list)) {
        devcom_free_list = dc->next;
        (int)OSRestoreInterrupts(enabled);
    } else {
        dc = HSD_AudioMalloc(sizeof(HSD_DevCom) * INIT_N_DEVCOMS);
        DevComLinkNext(dc);
        devcom_free_list = &dc[1];
        (int)OSRestoreInterrupts(enabled);
    }

    HSD_ASSERT(0x22B, dc);
    (!(HSD_DevComGetDestType(type) == DEVCOMDEST_SBUF && size > DEVCOM_BUF_SIZE))
        ? ((void) 0) : __assert("devcom.c", 0x22C, "!(HSD_DevComGetDestType(type) == DEVCOMDEST_SBUF && size > DEVCOM_BUF_SIZE)");
    HSD_ASSERT(0x22D, src % 32 == 0);
    HSD_ASSERT(0x22E, dest % 32 == 0);
    HSD_ASSERT(0x22F, size % 32 == 0);
    HSD_ASSERT(0x230, size != 0);

    pri = (type & 0x38) == 0x20 ? pri : 3;

    dc->file = file;
    dc->src = src;
    dc->dest = dest;
    dc->size = size;
    dc->type = type;
    dc->cancelflag = 0;
    dc->callback = cb;
    dc->args = args;

    en2 = (int)OSDisableInterrupts();
    result = dc->dcReq = devcom_next_req_id + pri;
    devcom_next_req_id += 4;
    if (devcom_queue_tails[pri] != NULL) {
        devcom_queue_tails[pri]->next = dc;
    }
    devcom_queue_tails[pri] = dc;
    dc->next = NULL;
    if (devComStatus[pri] == NULL) {
        devComStatus[pri] = dc;
        HSD_DevComDVDWakeUp();
        HSD_DevComARAMWakeUp();
    }
    (int)OSRestoreInterrupts(en2);

    return result;
}

void dvdsche_ConfigureStreamScheduler(s32 a, s32 b)
{
    int enabled = (int)OSDisableInterrupts();
    hsd_DVDScheNStreamingMax = a;
    var_dvdscheMaxKey = b;
    (int)OSRestoreInterrupts(enabled);
}

