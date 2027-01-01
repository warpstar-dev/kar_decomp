#ifndef _DOLPHIN_OS_OSTHREAD_H_
#define _DOLPHIN_OS_OSTHREAD_H_

/* Dolphin SDK OSThread.c (src/lib/OSThread.c); the types are dolphin/os.h's (tags only here, so a unit with its own
 * view of the queue still sees one declaration). */

#include "types.h"

struct OSThread;
struct OSThreadQueue;

#ifdef __cplusplus
extern "C" {
#endif

void OSInitThreadQueue(struct OSThreadQueue* queue);
s32 OSDisableScheduler(void);
s32 OSEnableScheduler(void);
void OSExitThread(void* val);
void OSCancelThread(struct OSThread* thread);
int OSJoinThread(struct OSThread* thread, void* val);
s32 OSResumeThread(struct OSThread* thread);
s32 OSSuspendThread(struct OSThread* thread);
void OSSleepThread(struct OSThreadQueue* queue);
void OSWakeupThread(struct OSThreadQueue* queue);
s32 OSCheckActiveThreads(void);
void OSClearStack(u8 val);
int OSIsThreadSuspended(struct OSThread* thread);
int OSIsThreadTerminated(struct OSThread* thread);
struct OSThread* OSGetCurrentThread();

struct OSThread* SetEffectivePriority(struct OSThread* thread, long priority);
int OSCreateThread(struct OSThread* thread, void* (*func)(void*), void* param, void* stack,
                      unsigned long stackSize, long priority, unsigned short attr);


#ifdef __cplusplus
}
#endif

#endif
