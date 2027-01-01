#ifndef _DOLPHIN_ARQ_H_
#define _DOLPHIN_ARQ_H_

/* Dolphin SDK ARQ (ARAM request queue: arq.c). */

#include "types.h"

/* the ARAM request (arq.c pieces). */
typedef struct ARQRequest ARQRequest;
typedef void (*ARQCallback)(u32 pointerToARQRequest);
struct ARQRequest {
    ARQRequest* next;
    u32 owner;
    u32 type;
    u32 priority;
    u32 source;
    u32 dest;
    u32 length;
    ARQCallback callback;
};

#ifdef __cplusplus
extern "C" {
#endif

void ARQInit(void);
void __ARQCallbackHack(u32 pointerToARQRequest);
void __ARQInterruptServiceRoutine(void);
void __ARQServiceQueueLo(void);
void ARQPostRequest(ARQRequest* request, u32 owner, u32 type, u32 priority, u32 source, u32 dest, u32 length, ARQCallback callback);

#ifdef __cplusplus
}
#endif

#endif
