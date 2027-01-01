#ifndef _SYSDOLPHIN_BASELIB_DVDSCHE_H_
#define _SYSDOLPHIN_BASELIB_DVDSCHE_H_

#include "types.h"

/* One stream-scheduler slot of HSD's dvdsche.c (dvdsche_stream_scheduler_slots[4], indexed by stream id):
 * dvdsche_SetStreamKey sets key, dvdsche_SetStreamCallback the callback; dvdsche_DispatchStreamSchedulerCallbacks calls
 * callback(param) for the slots whose key is due, in dvdsche_stream_scheduler_order. */
typedef struct DvdScheSlot {
    s32 key;
    void (*callback)(s32 param);
    s32 param;
} DvdScheSlot;

extern DvdScheSlot dvdsche_stream_scheduler_slots[4];

#endif
