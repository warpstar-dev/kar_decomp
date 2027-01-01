#include "types.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/synth.h"
#include "sysdolphin/baselib/dvdsche.h"
#include "sysdolphin/baselib/devcom.h"
/* dvdsche.c (HSD) */

DvdScheSlot dvdsche_stream_scheduler_slots[4];
static s32 var_dvdscheCurrent;
static u32 hsd_DVDScheStreamingFlag;
static s32 var_dvdscheState;
static s32 var_dvdscheRemaining;
static s32 hsd_DVDScheNStreaming;
static s32 dvdsche_stream_scheduler_order[4];

/* last literal of the pool carries the 7-byte tail pad of .data */
#define DVDSCHE_ID_ASSERT "id >= 0 && id < hsd_DVDScheNStreamingMax\0\0\0\0\0\0\0"

/* The linker strips this unreferenced weak function; it only fixes the order of the strings
   ("orderix != -1" precedes dvdsche_FreeStream's own asserts). */
__declspec(weak) void dvdsche_strpool(void) {
    OSReport("assertion %s failed.\n", "newid != -1");
    OSPanic("dvdsche.c", 0, "");
    OSReport("orderix != -1", "hsd_DVDScheStreamingFlag & (1 << id)");
    OSReport("hsd_DVDScheNStreaming", DVDSCHE_ID_ASSERT);
}

s32 dvdsche_AllocStream(void (*callback)(s32 param), s32 param)
{
    s32 id;
    s32 intr;
    DvdScheSlot* e;
    s32 i;

    id = -1;

    if (hsd_DVDScheNStreaming >= hsd_DVDScheNStreamingMax) {
        return -1;
    }
    intr = (s32)OSDisableInterrupts();
    hsd_DVDScheNStreaming++;
    for (i = 0; i < hsd_DVDScheNStreamingMax; i++) {
        if (!(hsd_DVDScheStreamingFlag & (1 << i))) {
            hsd_DVDScheStreamingFlag |= (1 << i);
            id = i;
            e = &dvdsche_stream_scheduler_slots[i];
            break;
        }
    }
    if (id == -1) {
        OSReport("assertion %s failed.\n", "newid != -1");
        OSPanic("dvdsche.c", 0x43, "");
    }
    e->key = 0;
    e->callback = callback;
    e->param = param;
    if (var_dvdscheState == 1) {
        for (i = hsd_DVDScheNStreaming; i > var_dvdscheCurrent; i--) {
            dvdsche_stream_scheduler_order[i] = dvdsche_stream_scheduler_order[i - 1];
        }
        dvdsche_stream_scheduler_order[i] = id;
        var_dvdscheCurrent++;
    } else {
        for (i = hsd_DVDScheNStreaming; i > 0; i--) {
            dvdsche_stream_scheduler_order[i] = dvdsche_stream_scheduler_order[i - 1];
        }
        dvdsche_stream_scheduler_order[0] = id;
        dvdsche_DispatchStreamSchedulerCallbacks();
    }
    OSRestoreInterrupts(intr);
    return id;
}

static s32 remove_order(s32 id)
{
    s32 i;
    s32 orderix;
    s32 n;

    orderix = -1;
    n = hsd_DVDScheNStreaming - 1;
    hsd_DVDScheNStreaming = n;
    for (i = 0; i <= n; i++) {
        if (dvdsche_stream_scheduler_order[i] == id) {
            orderix = i;
            for (; i < n; i++) {
                dvdsche_stream_scheduler_order[i] = dvdsche_stream_scheduler_order[i + 1];
            }
            break;
        }
    }
    if (orderix == -1) {
        OSReport("assertion %s failed.\n", "orderix != -1");
        OSPanic("dvdsche.c", 0x6B, "");
    }
    return orderix;
}

void dvdsche_FreeStream(s32 id)
{
    s32 enabled;
    s32 orderix;

    if (!(hsd_DVDScheStreamingFlag & (1 << id))) {
        char* fmt = "assertion %s failed.\n";
        fmt = (char*)(u32)fmt;
        OSReport(fmt, "hsd_DVDScheStreamingFlag & (1 << id)");
        OSPanic("dvdsche.c", 0x7B, "");
    }
    enabled = OSDisableInterrupts();
    hsd_DVDScheStreamingFlag &= ~(u32)(1 << id);
    if (hsd_DVDScheNStreaming == 0) {
        OSReport("assertion %s failed.\n", "hsd_DVDScheNStreaming");
        OSPanic("dvdsche.c", 0x81, "");
    }
    orderix = remove_order(id);
    if (var_dvdscheCurrent == orderix) {
        dvdsche_DispatchStreamSchedulerCallbacks();
    } else if (var_dvdscheCurrent > orderix) {
        var_dvdscheCurrent -= 1;
    }
    OSRestoreInterrupts(enabled);
}

void dvdsche_SetStreamKey(s32 id, s32 key)
{
    s32 intr;

    if (id < 0 || id >= hsd_DVDScheNStreamingMax) {
        OSReport("assertion %s failed.\n", DVDSCHE_ID_ASSERT);
        OSPanic("dvdsche.c", 0x8F, "");
    }
    if (!(hsd_DVDScheStreamingFlag & (1 << id))) {
        OSReport("assertion %s failed.\n", "hsd_DVDScheStreamingFlag & (1 << id)");
        OSPanic("dvdsche.c", 0x91, "");
    }
    intr = (s32)OSDisableInterrupts();
    dvdsche_stream_scheduler_slots[id].key = key;
    if (var_dvdscheState == -1) {
        dvdsche_DispatchStreamSchedulerCallbacks();
    }
    OSRestoreInterrupts(intr);
}

void dvdsche_SetStreamCallback(s32 id, void (*callback)(s32 param))
{
    s32 enabled;

    if (id < 0 || id >= hsd_DVDScheNStreamingMax) {
        OSReport("assertion %s failed.\n", DVDSCHE_ID_ASSERT);
        OSPanic("dvdsche.c", 0xA0, "");
    }
    if (!(hsd_DVDScheStreamingFlag & (1 << id))) {
        OSReport("assertion %s failed.\n", "hsd_DVDScheStreamingFlag & (1 << id)");
        OSPanic("dvdsche.c", 0xA2, "");
    }
    enabled = (s32)OSDisableInterrupts();
    dvdsche_stream_scheduler_slots[id].callback = callback;
    OSRestoreInterrupts(enabled);
}

void dvdsche_DispatchStreamSchedulerCallbacks(void)
{
    s32 i;
    s32 found;
    DvdScheSlot* slot;
    s32 n;

    if (var_dvdscheCurrent < (n = hsd_DVDScheNStreaming) &&
        var_dvdscheRemaining)
    {
        slot = &dvdsche_stream_scheduler_slots[dvdsche_stream_scheduler_order[var_dvdscheCurrent]];
        if (slot->key <= var_dvdscheMaxKey) {
            var_dvdscheState = 1;
            slot->callback(slot->param);
            var_dvdscheRemaining -= 1;
            return;
        }
    }

    var_dvdscheRemaining = var_dvdscheMaxKey;
    var_dvdscheCurrent += 1;
    if (var_dvdscheCurrent < n) {
        dvdsche_DispatchStreamSchedulerCallbacks();
        return;
    }

    var_dvdscheCurrent = 0;
    if (n == 0) {
        var_dvdscheState = 0;
        return;
    }

    found = 0;
    for (i = 0; i < n; i++) {
        if (dvdsche_stream_scheduler_slots[dvdsche_stream_scheduler_order[i]].key <= var_dvdscheMaxKey) {
            found = 1;
        }
    }
    if (found) {
        dvdsche_DispatchStreamSchedulerCallbacks();
        return;
    }
    var_dvdscheState = -1;
}
