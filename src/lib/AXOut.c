#include "types.h"
#include "dolphin/os.h"
#include "dolphin/dsp.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/ax.h"
#include "dolphin/ai.h"


static s16 __AXOutBuffer[2][320] __attribute__((aligned(32)));
static s32 __AXOutSBuffer[160] __attribute__((aligned(32)));
static DSPTaskInfo task;
static u16 __AXDramImage[8192];
static AXPROFILE __AXLocalProfile;

static volatile u32 __AXOutFrame;
static volatile u32 __AXOutDspReady;
static volatile s64 __AXOsTime;
static void (*__AXUserFrameCallback)(void);
static volatile int __AXDSPInitFlag;
static int __AXDSPDoneFlag;
static volatile u32 __AXDebugSteppingMode;
static OSThreadQueue __AXOutThreadQueue;



void __AXOutNewFrame(u32 lessDspCycles)
{
    u32 cl;
    AXPROFILE* profile;
    u8* src;
    u8* dest;
    u32 i;

    __AXLocalProfile.axFrameStart = OSGetTime();
    __AXSyncPBs(lessDspCycles);
    __AXPrintStudio();
    cl = __AXGetCommandListAddress();

    DSPSendMailToDSP(0xBABE0180);
    do {
    } while (DSPCheckMailToDSP() != 0U);

    DSPSendMailToDSP(cl);
    do {
    } while (DSPCheckMailToDSP() != 0U);

    __AXServiceCallbackStack();
    __AXLocalProfile.auxProcessingStart = OSGetTime();
    __AXProcessAux();
    __AXLocalProfile.auxProcessingEnd = OSGetTime();
    __AXLocalProfile.userCallbackStart = OSGetTime();

    if (__AXUserFrameCallback) {
        __AXUserFrameCallback();
    }

    __AXLocalProfile.userCallbackEnd = OSGetTime();
    __AXNextFrame(__AXOutSBuffer, &__AXOutBuffer[__AXOutFrame][0]);
    __AXOutFrame += 1;
    __AXOutFrame &= 1;

    AIInitDMA((u32)&__AXOutBuffer[__AXOutFrame][0], 0x280);

    __AXLocalProfile.axFrameEnd = OSGetTime();
    __AXLocalProfile.axNumVoices = __AXGetNumVoices();
    profile = __AXGetCurrentProfile();

    if (profile) {
        i = 56;
        dest = (u8*)profile;
        src = (u8*)&__AXLocalProfile;

        while (i != 0) {
            *dest = *src;
            dest++;
            src++;
            i--;
        }
    }
}

void __AXOutAiCallback(void)
{
    if (__AXOutDspReady == 0) {
        __AXOsTime = OSGetTime();
    }

    if (__AXOutDspReady == 1) {
        __AXOutDspReady = 0;
        __AXOutNewFrame(0);
        return;
    }

    __AXOutDspReady = 2;
    DSPAssertTask(&task);
}

static void __AXDSPInitCallback(void* task)
{
    __AXDSPInitFlag = 1;
}

static void __AXDSPResumeCallback(void* task)
{
    if (__AXOutDspReady == 2) {
        __AXOutDspReady = 0;
        __AXOutNewFrame((u32)(OSGetTime() - __AXOsTime) / 4);
        return;
    }
    __AXOutDspReady = 1;
}

static void __AXDSPDoneCallback(void* task)
{
    __AXDSPDoneFlag = 1;
    OSWakeupThread(&__AXOutThreadQueue);
}

void __AXOutInitDSP(void)
{
    task.iram_mmem_addr = axDspSlave;
    task.iram_length = axDspSlaveLength;
    task.iram_addr = 0;
    task.dram_mmem_addr = __AXDramImage;
    task.dram_length = 0x2000;
    task.dram_addr = 0;
    task.dsp_init_vector = 0x10;
    task.dsp_resume_vector = 0x30;
    task.init_cb = __AXDSPInitCallback;
    task.res_cb = __AXDSPResumeCallback;
    task.done_cb = __AXDSPDoneCallback;
    task.req_cb = NULL;
    task.priority = 0;
    __AXDSPInitFlag = 0;
    __AXDSPDoneFlag = 0;
    OSInitThreadQueue(&__AXOutThreadQueue);
    if (DSPCheckInit() == 0) {
        DSPInit();
    }
    DSPAddTask(&task);
    do {
    } while (__AXDSPInitFlag == 0);
}

#define BUFFER_MEMSET(buffer, size)                                               {                                                                                 u32* p = (u32*)&buffer;                                                       int i;                                                                        for (i = 0; i < size; i++) {                                                      *p = 0;                                                                       p++;                                                                      }                                                                         }

void __AXOutInit(void)
{
    __AXOutFrame = 0;
    __AXDebugSteppingMode = 0;

    BUFFER_MEMSET(__AXOutBuffer, 0x140);
    DCFlushRange(__AXOutBuffer, sizeof(__AXOutBuffer));

    BUFFER_MEMSET(__AXOutSBuffer, 0xA0);
    DCFlushRange(__AXOutSBuffer, sizeof(__AXOutSBuffer));

    __AXOutInitDSP();
    AIRegisterDMACallback(__AXOutAiCallback);
    __AXNextFrame(__AXOutSBuffer, &__AXOutBuffer[1][0]);
    __AXOutDspReady = 1;
    __AXUserFrameCallback = NULL;
    AIInitDMA((u32)&__AXOutBuffer[__AXOutFrame][0], sizeof(__AXOutBuffer[0]));
    AIStartDMA();
}

void AXRegisterCallback(void (*callback)(void))
{
    __AXUserFrameCallback = callback;
}
