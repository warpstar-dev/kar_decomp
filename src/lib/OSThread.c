#include "types.h"
#include "dolphin/os.h"
#include "dolphin/os/OSContext.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"

#define ASSERTLINE(line, cond) (void) 0
#define ASSERTMSGLINE(line, cond, msg) (void) 0

typedef void (*OSSwitchThreadCallback)(OSThread* from, OSThread* to);

static OSThreadQueue RunQueue[32];
static OSThread IdleThread;
static OSThread DefaultThread;
static OSContext IdleContext;

static volatile u32 RunQueueBits;
static volatile int RunQueueHint;
static long Reschedule;

static void DefaultSwitchThreadCallback(OSThread* from, OSThread* to);
static OSSwitchThreadCallback SwitchThreadCallback = DefaultSwitchThreadCallback;

extern unsigned char _stack_end[];

extern unsigned char _stack_addr[];

OSThread* __gUnkThread1 : 0x800000D8;

OSThreadQueue __OSActiveThreadQueue : 0x800000DC;

OSThread* __gCurrentThread : 0x800000E4;

#define ASSERTMSG1LINE(line, cond, msg, arg1) (void) 0

#define ENQUEUE_THREAD(thread, queue, link)                                   \
    do {                                                                      \
        struct OSThread* __prev = (queue)->tail;                              \
        if (__prev == NULL) {                                                 \
            (queue)->head = (thread);                                         \
        } else {                                                              \
            __prev->link.next = (thread);                                     \
        }                                                                     \
        (thread)->link.prev = __prev;                                         \
        (thread)->link.next = 0;                                              \
        (queue)->tail = (thread);                                             \
    } while (0);

#define DEQUEUE_THREAD(thread, queue, link)                                   \
    do {                                                                      \
        struct OSThread* __next = (thread)->link.next;                        \
        struct OSThread* __prev = (thread)->link.prev;                        \
        if (__next == NULL) {                                                 \
            (queue)->tail = __prev;                                           \
        } else {                                                              \
            __next->link.prev = __prev;                                       \
        }                                                                     \
        if (__prev == NULL) {                                                 \
            (queue)->head = __next;                                           \
        } else {                                                              \
            __prev->link.next = __next;                                       \
        }                                                                     \
    } while (0);

#define ENQUEUE_THREAD_PRIO(thread, queue, link)                              \
    do {                                                                      \
        struct OSThread* __prev;                                              \
        struct OSThread* __next;                                              \
        for (__next = (queue)->head;                                          \
             __next && (__next->priority <= (thread)->priority);              \
             __next = __next->link.next);                                     \
                                                                              \
        if (__next == NULL) {                                                 \
            ENQUEUE_THREAD(thread, queue, link);                              \
        } else {                                                              \
            (thread)->link.next = __next;                                     \
            __prev = __next->link.prev;                                       \
            __next->link.prev = (thread);                                     \
            (thread)->link.prev = __prev;                                     \
            if (__prev == NULL) {                                             \
                (queue)->head = (thread);                                     \
            } else {                                                          \
                __prev->link.next = (thread);                                 \
            }                                                                 \
        }                                                                     \
    } while (0);

#define DEQUEUE_HEAD(thread, queue, link)                                     \
    do {                                                                      \
        struct OSThread* __next = thread->link.next;                          \
        if (__next == NULL) {                                                 \
            (queue)->tail = 0;                                                \
        } else {                                                              \
            __next->link.prev = 0;                                            \
        }                                                                     \
        (queue)->head = __next;                                               \
    } while (0);

static void DefaultSwitchThreadCallback(OSThread* from, OSThread* to)
{
}

static inline void SetRun(struct OSThread* thread) {
    thread->queue = &RunQueue[thread->priority];
    ENQUEUE_THREAD(thread, thread->queue, link);
    RunQueueBits |= 1 << (0x1F - thread->priority);
    RunQueueHint = 1;
}

static inline void UpdatePriority(struct OSThread* thread) {
    long priority;

    while (1) {
        if (thread->suspend > 0) {
            break;
        }
        priority = __OSGetEffectivePriority(thread);
        if (thread->priority == priority) {
            break;
        }
        thread = SetEffectivePriority(thread, priority);
        if (thread == 0) {
            break;
        }
    }
}

static inline int __OSIsThreadActive(struct OSThread* thread) {
    struct OSThread* active;

    if (thread->state == 0) {
        return 0;
    }

    for (active = __OSActiveThreadQueue.head; active; active = active->linkActive.next) {
        if (thread == active) {
            return 1;
        }
    }
    return 0;
}

void __OSThreadInit() {
    struct OSThread* thread = &DefaultThread;
    int prio;

    thread->state = 2;
    thread->attr = 1;
    thread->priority = thread->base = 0x10;
    thread->suspend = 0;
    thread->val = (void*)-1;
    thread->mutex = 0;

    OSInitThreadQueue(&thread->queueJoin);
    DefaultThread.queueMutex.head = DefaultThread.queueMutex.tail = 0;

    __gUnkThread1 = thread;
    OSClearContext(&thread->context);
    OSSetCurrentContext(&thread->context);
    DefaultThread.stackBase = (unsigned char*)&_stack_addr;
    DefaultThread.stackEnd = (unsigned long*)&_stack_end;
    *(u32*)DefaultThread.stackEnd = 0xDEADBABE;
    SwitchThreadCallback(__gCurrentThread, thread);
    __gCurrentThread = thread;
    OSClearStack(0);
    RunQueueBits = 0;
    RunQueueHint = 0;

    for (prio = 0; prio <= 31; prio++) {
        OSInitThreadQueue(&RunQueue[prio]);
    }
    OSInitThreadQueue(&__OSActiveThreadQueue);

    ENQUEUE_THREAD(thread, &__OSActiveThreadQueue, linkActive);

    OSClearContext(&IdleContext);
    Reschedule = 0;
}

void OSInitThreadQueue(struct OSThreadQueue* queue)
{
    queue->head = queue->tail = 0;
}

struct OSThread* OSGetCurrentThread()
{
    return __gCurrentThread;
}

int OSIsThreadSuspended(struct OSThread* thread)
{
    if (thread->suspend > 0) {
        return 1;
    }
    return 0;
}

int OSIsThreadTerminated(struct OSThread* thread)
{
    return (thread->state == 8 || thread->state == 0) ? 1 : 0;
}

s32 OSDisableScheduler(void)
{
    register int enabled;
    long count;

    enabled = OSDisableInterrupts();
    count = Reschedule;
    Reschedule = count + 1;
    OSRestoreInterrupts(enabled);
    return count;
}

s32 OSEnableScheduler(void)
{
    register int enabled;
    long count;

    enabled = OSDisableInterrupts();
    count = Reschedule;
    Reschedule = count - 1;
    OSRestoreInterrupts(enabled);
    return count;
}

static void UnsetRun(struct OSThread* thread)
{
    struct OSThreadQueue* queue;

    ASSERTLINE(0x1ED, thread->state == OS_THREAD_STATE_READY);

    ASSERTLINE(0x1EF, OS_PRIORITY_MIN <= thread->priority &&
                          thread->priority <= OS_PRIORITY_MAX);
    ASSERTLINE(0x1F0, thread->queue == &RunQueue[thread->priority]);

    queue = thread->queue;

    DEQUEUE_THREAD(thread, queue, link);

    if (!queue->head) {
        RunQueueBits &= ~(1 << (0x1F - thread->priority));
    }
    thread->queue = NULL;
}

long __OSGetEffectivePriority(struct OSThread* thread)
{
    long priority = thread->base;
    struct OSMutex* mutex;

    for (mutex = thread->queueMutex.head; mutex; mutex = mutex->link.next) {
        struct OSThread* blocked = mutex->queue.head;
        if (blocked && blocked->priority < priority) {
            priority = blocked->priority;
        }
    }
    return priority;
}

struct OSThread* SetEffectivePriority(struct OSThread* thread,
                                             long priority)
{
    ASSERTLINE(547, !IsSuspended(thread->suspend));

    switch (thread->state) {
    case 1:
        UnsetRun(thread);
        thread->priority = priority;
        SetRun(thread);
        break;
    case 4:
        DEQUEUE_THREAD(thread, thread->queue, link);
        thread->priority = priority;

        ENQUEUE_THREAD_PRIO(thread, thread->queue, link);

        if (thread->mutex) {
            ASSERTLINE(0x232, thread->mutex->thread);
            return thread->mutex->thread;
        }
        break;
    case 2:
        RunQueueHint = 1;
        thread->priority = priority;
        break;
    }
    return 0;
}

void __OSPromoteThread(struct OSThread* thread, long priority)
{
    while (1) {
        if (thread->suspend > 0 || thread->priority <= priority) {
            break;
        }
        thread = SetEffectivePriority(thread, priority);
        if (thread == 0) {
            break;
        }
    }
}

static struct OSThread* SelectThread(int yield) {
    struct OSContext* currentContext;
    struct OSThread* currentThread;
    struct OSThread* nextThread;
    long priority;
    struct OSThreadQueue* queue;

    if (Reschedule > 0) {
        return NULL;
    }

    currentContext = OSGetCurrentContext();
    currentThread = OSGetCurrentThread();

    if (currentContext != &currentThread->context) {
        return NULL;
    }

    if (currentThread) {
        if (currentThread->state == 2) {
            if (yield == 0) {
                priority = __cntlzw(RunQueueBits);
                if (currentThread->priority <= priority) {
                    return NULL;
                }
            }
            currentThread->state = 1;
            currentThread->queue = &RunQueue[currentThread->priority];
            ENQUEUE_THREAD(currentThread, currentThread->queue, link);
            RunQueueBits |= 1 << (0x1F - currentThread->priority);
            RunQueueHint = 1;
        }
        if (!(currentThread->context.state & 2) && (OSSaveContext(&currentThread->context) != 0)) {
            return NULL;
        }
    }

    if (RunQueueBits == 0) {
        SwitchThreadCallback(__gCurrentThread, NULL);
        __gCurrentThread = NULL;
        OSSetCurrentContext(&IdleContext);
        do {
            OSEnableInterrupts();
            while (RunQueueBits == 0)
                ;
            OSDisableInterrupts();
        } while (RunQueueBits == 0);
        OSClearContext(&IdleContext);
    }

    RunQueueHint = 0;
    priority = __cntlzw(RunQueueBits);
    queue = &RunQueue[priority];
    nextThread = queue->head;
    DEQUEUE_HEAD(nextThread, queue, link);
    if (!queue->head) {
        RunQueueBits &= ~(1 << (0x1F - priority));
    }
    nextThread->queue = 0;
    nextThread->state = 2;
    SwitchThreadCallback(__gCurrentThread, nextThread);
    __gCurrentThread = nextThread;
    OSSetCurrentContext(&nextThread->context);
    OSLoadContext(&nextThread->context);
    return nextThread;
}

void __OSReschedule(void)
{
    if (RunQueueHint != 0) {
        SelectThread(0);
    }
}

static inline void InitThreadQueue(struct OSThreadQueue* queue) {
    queue->head = queue->tail = 0;
}

static inline void OSInitMutexQueue(struct OSMutexQueue* queue) {
    queue->head = queue->tail = 0;
}

int OSCreateThread(struct OSThread* thread, void* (*func)(void*), void* param, void* stack,
                      unsigned long stackSize, long priority, unsigned short attr) {
    int enabled;
    unsigned long sp;
    int i;
    u8 _[8];

    if (priority < 0 || priority > 31) {
        return 0;
    }

    thread->state = 1;
    thread->attr = attr & 1U;
    thread->base = priority;
    thread->priority = priority;
    thread->suspend = 1;
    thread->val = (void*)-1;
    thread->mutex = 0;
    InitThreadQueue(&thread->queueJoin);
    OSInitMutexQueue(&thread->queueMutex);
    sp = (u32)stack;
    sp &= ~7;
    sp -= 8;
    ((u32*)sp)[0] = 0;
    ((u32*)sp)[1] = 0;
    OSInitContext(&thread->context, (u32)func, sp);
    thread->context.lr = (unsigned long)&OSExitThread;
    thread->context.gpr[3] = (unsigned long)param;
    thread->stackBase = stack;
    thread->stackEnd = (void*)((unsigned int)stack - stackSize);
    *thread->stackEnd = 0xDEADBABE;
    thread->error = 0;
    thread->specific[0] = 0;
    thread->specific[1] = 0;
    enabled = OSDisableInterrupts();

    if (__OSErrorTable[16] != NULL) {
        thread->context.srr1 |= 0x900;
        thread->context.state |= 1;
        thread->context.fpscr = (__OSFpscrEnableBits & 0xF8) | 4;
        for (i = 0; i < 32; ++i) {
            *(u64*)&thread->context.fpr[i] = (u64)0xFFFFFFFFFFFFFFFFLL;
            *(u64*)&thread->context.psf[i] = (u64)0xFFFFFFFFFFFFFFFFLL;
        }
    }

    ENQUEUE_THREAD(thread, &__OSActiveThreadQueue, linkActive);

    OSRestoreInterrupts(enabled);
    return 1;
}

void OSExitThread(void* val)
{
    int enabled = OSDisableInterrupts();
    struct OSThread* currentThread = OSGetCurrentThread();

    ASSERTMSGLINE(0x354, currentThread,
                  "OSExitThread(): current thread does not exist.");
    ASSERTMSGLINE(0x356, currentThread->state == 2,
                  "OSExitThread(): current thread is not running.");
    ASSERTMSGLINE(0x358, __OSIsThreadActive(currentThread) != 0,
                  "OSExitThread(): current thread is not active.");

    OSClearContext(&currentThread->context);
    if (currentThread->attr & 1) {
        DEQUEUE_THREAD(currentThread, &__OSActiveThreadQueue, linkActive);
        currentThread->state = 0;
    } else {
        currentThread->state = 8;
        currentThread->val = val;
    }
    __OSUnlockAllMutex(currentThread);
    OSWakeupThread(&currentThread->queueJoin);
    RunQueueHint = 1;
#ifdef DEBUG
    __OSReschedule();
#else
    if (RunQueueHint != 0) {
        SelectThread(0);
    }
#endif
    OSRestoreInterrupts(enabled);
}

void OSCancelThread(struct OSThread* thread)
{
    int enabled = OSDisableInterrupts();

    ASSERTMSG1LINE(0x37E, __OSIsThreadActive(thread) != 0,
                   "OSExitThread(): thread %p is not active.", thread);

    switch (thread->state) {
    case 1:
        if (thread->suspend <= 0) {
            UnsetRun(thread);
        }
        break;
    case 2:
        RunQueueHint = 1;
        break;
    case 4:
        DEQUEUE_THREAD(thread, thread->queue, link);
        thread->queue = 0;
        if ((thread->suspend <= 0) && (thread->mutex)) {
            ASSERTLINE(0x391, thread->mutex->thread);
            UpdatePriority(thread->mutex->thread);
        }
        break;
    default:
        OSRestoreInterrupts(enabled);
        return;
    }
    OSClearContext(&thread->context);
    if (thread->attr & 1) {
        DEQUEUE_THREAD(thread, &__OSActiveThreadQueue, linkActive);
        thread->state = 0;
    } else {
        thread->state = 8;
    }
    __OSUnlockAllMutex(thread);
    OSWakeupThread(&thread->queueJoin);
    if (RunQueueHint != 0) {
        SelectThread(0);
    }
    OSRestoreInterrupts(enabled);
}

int OSJoinThread(struct OSThread* thread, void* val)
{
    int enabled = OSDisableInterrupts();

    ASSERTMSG1LINE(0x3CA, __OSIsThreadActive(thread) != 0,
                   "OSJoinThread(): thread %p is not active.", thread);

    if (!(thread->attr & 1) && (thread->state != 8) &&
        (thread->queueJoin.head == NULL))
    {
        OSSleepThread(&thread->queueJoin);
        if (__OSIsThreadActive(thread) == 0) {
            OSRestoreInterrupts(enabled);
            return 0;
        }
    }
    if (thread->state == 8) {
        if (val) {
            *(s32*) val = (s32) thread->val;
        }
        DEQUEUE_THREAD(thread, &__OSActiveThreadQueue, linkActive);
        thread->state = 0;
        OSRestoreInterrupts(enabled);
        return 1;
    }
    OSRestoreInterrupts(enabled);
    return 0;
}

static inline void __OSReschedule_inl(void) {
    if (RunQueueHint != 0) {
        SelectThread(0);
    }
}

long OSResumeThread(struct OSThread* thread)
{
    int enabled = OSDisableInterrupts();
    long suspendCount;

    ASSERTMSG1LINE(0x419, __OSIsThreadActive(thread) != 0,
                   "OSResumeThread(): thread %p is not active.", thread);
    ASSERTMSG1LINE(0x41B, thread->state != 8,
                   "OSResumeThread(): thread %p is terminated.", thread);

    suspendCount = thread->suspend--;
    if (thread->suspend < 0) {
        thread->suspend = 0;
    } else if (thread->suspend == 0) {
        switch (thread->state) {
        case 1:
            thread->priority = __OSGetEffectivePriority(thread);
            SetRun(thread);
            break;
        case 4:
            ASSERTLINE(0x42A, thread->queue);
            DEQUEUE_THREAD(thread, thread->queue, link);
            thread->priority = __OSGetEffectivePriority(thread);
            ENQUEUE_THREAD_PRIO(thread, thread->queue, link);
            if (thread->mutex) {
                UpdatePriority(thread->mutex->thread);
            }
        }
        __OSReschedule_inl();
    }
    OSRestoreInterrupts(enabled);
    return suspendCount;
}

long OSSuspendThread(struct OSThread* thread)
{
    int enabled = OSDisableInterrupts();
    long suspendCount;

    ASSERTMSG1LINE(0x44C, __OSIsThreadActive(thread) != 0,
                   "OSSuspendThread(): thread %p is not active.", thread);
    ASSERTMSG1LINE(0x44E, thread->state != 8,
                   "OSSuspendThread(): thread %p is terminated.", thread);

    suspendCount = thread->suspend++;
    if (suspendCount == 0) {
        switch (thread->state) {
        case 2:
            RunQueueHint = 1;
            thread->state = 1;
            break;
        case 1:
            UnsetRun(thread);
            break;
        case 4:
            DEQUEUE_THREAD(thread, thread->queue, link);
            thread->priority = 0x20;
            ENQUEUE_THREAD(thread, thread->queue, link);
            if (thread->mutex) {
                ASSERTLINE(0x463, thread->mutex->thread);
                UpdatePriority(thread->mutex->thread);
            }
            break;
        }
        __OSReschedule_inl();
    }
    OSRestoreInterrupts(enabled);
    return suspendCount;
}

void OSSleepThread(struct OSThreadQueue* queue)
{
    int enabled = OSDisableInterrupts();
    struct OSThread* currentThread = OSGetCurrentThread();

    ASSERTMSGLINE(0x484, currentThread,
                  "OSSleepThread(): current thread does not exist.");
    ASSERTMSG1LINE(0x486, __OSIsThreadActive(currentThread) != 0,
                   "OSSleepThread(): current thread %p is not active.",
                   currentThread);
    ASSERTMSG1LINE(0x488, currentThread->state == 2,
                   "OSSleepThread(): current thread %p is not running.",
                   currentThread);
    ASSERTMSG1LINE(0x48A, currentThread->suspend <= 0,
                   "OSSleepThread(): current thread %p is suspended.",
                   currentThread);

    currentThread->state = 4;
    currentThread->queue = queue;
    ENQUEUE_THREAD_PRIO(currentThread, queue, link);
    RunQueueHint = 1;
    __OSReschedule_inl();
    OSRestoreInterrupts(enabled);
}

void OSWakeupThread(struct OSThreadQueue* queue)
{
    int enabled = OSDisableInterrupts();

    while (queue->head) {
        struct OSThread* thread = queue->head;

        DEQUEUE_HEAD(thread, queue, link);

        ASSERTLINE(0x4A7, __OSIsThreadActive(thread));
        ASSERTLINE(0x4A8, thread->state != OS_THREAD_STATE_MORIBUND);
        ASSERTLINE(0x4A9, thread->queue == queue);
        thread->state = 1;
        if (thread->suspend <= 0) {
            SetRun(thread);
        }
    }
    __OSReschedule_inl();
    OSRestoreInterrupts(enabled);
}

static int CheckThreadQueue(struct OSThreadQueue* queue)
{
    struct OSThread* thread;

    if ((queue->head != NULL) && (queue->head->link.prev != NULL)) {
        return 0;
    }
    if ((queue->tail != NULL) && (queue->tail->link.next != NULL)) {
        return 0;
    }
    thread = queue->head;
    while (thread) {
        if ((thread->link.next != NULL) &&
            (thread != thread->link.next->link.prev))
        {
            return 0;
        }
        if ((thread->link.prev != NULL) &&
            (thread != thread->link.prev->link.next))
        {
            return 0;
        }
        thread = thread->link.next;
    }
    return 1;
}

static inline int IsMember(struct OSThreadQueue* queue, struct OSThread* thread)
{
    struct OSThread* member = queue->head;

    while (member) {
        if (thread == member) {
            return 1;
        }
        member = member->link.next;
    }
    return 0;
}

#define OS_THREAD_STACK_MAGIC 0xDEADBABE

#define OS_PRIORITY_MIN 0

#define OS_PRIORITY_MAX 31

#define IsSuspended(s) (s > 0)

#define ASSERTREPORT(line, off, cond)                                         \
    if (!(cond)) {                                                            \
        OSReport("OSCheckActiveThreads: Failed " #cond " in %d\n", line);     \
        OSPanic("OSThread.c", line, "");                   \
    }

long OSCheckActiveThreads(void)
{
    struct OSThread* thread;
    long prio;
    long cThread;
    int enabled;

    cThread = 0;
    enabled = OSDisableInterrupts();

    for (prio = 0; prio <= 0x1F; prio++) {
        if (RunQueueBits & (1 << (0x1F - prio))) {
            ASSERTREPORT(0x5C4, 0x0, RunQueue[prio].head != NULL && RunQueue[prio].tail != NULL);
        } else {
            ASSERTREPORT(0x5C9, 0x6C, RunQueue[prio].head == NULL && RunQueue[prio].tail == NULL);
        }
        ASSERTREPORT(0x5CB, 0xCC, CheckThreadQueue(&RunQueue[prio]));
    }

    ASSERTREPORT(0x5D0, 0x114, __OSActiveThreadQueue.head == NULL || __OSActiveThreadQueue.head->linkActive.prev == NULL);
    ASSERTREPORT(0x5D2, 0x194, __OSActiveThreadQueue.tail == NULL || __OSActiveThreadQueue.tail->linkActive.next == NULL);

    thread = __OSActiveThreadQueue.head;
    while (thread) {
        cThread++;
        ASSERTREPORT(0x5DA, 0x214, thread->linkActive.next == NULL || thread == thread->linkActive.next->linkActive.prev);
        ASSERTREPORT(0x5DC, 0x290, thread->linkActive.prev == NULL || thread == thread->linkActive.prev->linkActive.next);
        ASSERTREPORT(0x5DF, 0x30C, *(thread->stackEnd) == OS_THREAD_STACK_MAGIC);
        ASSERTREPORT(0x5E2, 0x360, OS_PRIORITY_MIN <= thread->priority && thread->priority <= OS_PRIORITY_MAX+1);
        ASSERTREPORT(0x5E3, 0x3D4, 0 <= thread->suspend);
        ASSERTREPORT(0x5E4, 0x410, CheckThreadQueue(&thread->queueJoin));

        switch (thread->state) {
        case 1:
            if (thread->suspend <= 0) {
                ASSERTREPORT(0x5EA, 0x45C, thread->queue == &RunQueue[thread->priority]);
                ASSERTREPORT(0x5EB, 0x4B0, IsMember(&RunQueue[thread->priority], thread));
                ASSERTREPORT(0x5EC, 0x504, thread->priority == __OSGetEffectivePriority(thread));
            }
            break;
        case 2:
            ASSERTREPORT(0x5F0, 0x560, !IsSuspended(thread->suspend));
            ASSERTREPORT(0x5F1, 0x5A4, thread->queue == NULL);
            ASSERTREPORT(0x5F2, 0x504, thread->priority == __OSGetEffectivePriority(thread));
            break;
        case 4:
            ASSERTREPORT(0x5F5, 0x5E0, thread->queue != NULL);
            ASSERTREPORT(0x5F6, 0x61C, CheckThreadQueue(thread->queue));
            ASSERTREPORT(0x5F7, 0x660, IsMember(thread->queue, thread));
            if (thread->suspend <= 0) {
                ASSERTREPORT(0x5FA, 0x504, thread->priority == __OSGetEffectivePriority(thread));
            } else {
                ASSERTREPORT(0x5FE, 0x6A4, thread->priority == 32);
            }
            ASSERTREPORT(0x600, 0x6E0, !__OSCheckDeadLock(thread));
            break;
        case 8:
            ASSERTREPORT(0x604, 0x720, thread->queueMutex.head == NULL && thread->queueMutex.tail == NULL);
            break;
        default:
            OSReport("OSCheckActiveThreads: Failed. unkown thread state (%d) of thread %p\n", thread->state, thread);
            OSPanic("OSThread.c", 0x60A, "");
        }
        ASSERTREPORT(0x60F, 0x7D0, __OSCheckMutexes(thread));
        thread = thread->linkActive.next;
    }
    OSRestoreInterrupts(enabled);
    return cThread;
}

void OSClearStack(u8 val)
{
    register u32 sp;
    register u32* p;
    register u32 pattern;

    pattern = ((u32)val << 24) | ((u32)val << 16) | ((u32)val << 8) | (u32)val;
    sp = OSGetStackPointer();
    for (p = __gCurrentThread->stackEnd + 1; p < (u32*)sp; ++p) {
        *p = pattern;
    }
}
