#include "types.h"
#include "dolphin/os.h"
#include "dolphin/ax.h"
#include "dolphin/axfx.h"


static s32 __AXBufferAuxA[3][480] __attribute__((aligned(32)));
static s32 __AXBufferAuxB[3][480] __attribute__((aligned(32)));

static AXAuxCallback __AXCallbackAuxA;
static AXAuxCallback __AXCallbackAuxB;
static void* __AXContextAuxA;
static void* __AXContextAuxB;
static s32* __AXAuxADspWrite;
static s32* __AXAuxADspRead;
static s32* __AXAuxBDspWrite;
static s32* __AXAuxBDspRead;
static u32 __AXAuxDspWritePosition;
static u32 __AXAuxDspReadPosition;
static u32 __AXAuxDspWritePositionDpl2;
static u32 __AXAuxDspReadPositionDpl2;
static u32 __AXAuxCpuReadWritePosition;


void __AXAuxInit(void)
{
    int i;
    s32* pA;
    s32* pB;

    __AXCallbackAuxA = NULL;
    __AXCallbackAuxB = NULL;
    __AXContextAuxA = 0;
    __AXContextAuxB = 0;
    __AXAuxDspWritePosition = 0;
    __AXAuxDspReadPosition = 1;
    __AXAuxDspWritePositionDpl2 = 0;
    __AXAuxDspReadPositionDpl2 = 1;
    __AXAuxCpuReadWritePosition = 2;
    pA = (s32*)&__AXBufferAuxA;
    pB = (s32*)&__AXBufferAuxB;
    for (i = 0; i < 0x1E0; i++) {
        *(pA) = 0;
        pA += 1;
        *(pB) = 0;
        pB += 1;
    }
}

void __AXGetAuxAInput(u32* p)
{
    if (__AXCallbackAuxA != NULL) {
        *p = (u32)&__AXBufferAuxA[__AXAuxDspWritePosition][0];
    } else {
        *p = 0;
    }
}

void __AXGetAuxAInputDpl2(u32* p)
{
    *p = (u32)&__AXBufferAuxB[__AXAuxDspWritePosition][320];
}

void __AXGetAuxAOutput(u32* p)
{
    *p = (u32)&__AXBufferAuxA[__AXAuxDspReadPosition][0];
}

void __AXGetAuxAOutputDpl2R(u32* p)
{
    *p = (u32)&__AXBufferAuxA[__AXAuxDspReadPosition][160];
}

void __AXGetAuxAOutputDpl2Ls(u32* p)
{
    *p = (u32)&__AXBufferAuxA[__AXAuxDspReadPosition][320];
}

void __AXGetAuxAOutputDpl2Rs(u32* p)
{
    *p = (u32)&__AXBufferAuxB[__AXAuxDspReadPosition][320];
}

void __AXGetAuxBInput(u32* p)
{
    if (__AXCallbackAuxB != NULL) {
        *p = (u32)&__AXBufferAuxB[__AXAuxDspWritePosition][0];
    } else {
        *p = 0;
    }
}

void __AXGetAuxBOutput(u32* p)
{
    *p = (u32)&__AXBufferAuxB[__AXAuxDspReadPosition][0];
}

void __AXGetAuxBForDPL2(u32* p)
{
    *p = (u32)&__AXBufferAuxB[__AXAuxDspWritePositionDpl2][0];
}

void __AXGetAuxBOutputDPL2(u32* p)
{
    *p = (u32)&__AXBufferAuxB[__AXAuxDspReadPositionDpl2][0];
}


void __AXProcessAux(void)
{
    struct AXFX_BUFFERUPDATE_DPL2 auxDpl2;
    struct AXFX_BUFFERUPDATE auxA;
    struct AXFX_BUFFERUPDATE auxB;

    __AXAuxADspWrite = &__AXBufferAuxA[__AXAuxDspWritePosition][0];
    __AXAuxADspRead = &__AXBufferAuxA[__AXAuxDspReadPosition][0];
    __AXAuxBDspWrite = &__AXBufferAuxB[__AXAuxDspWritePosition][0];
    __AXAuxBDspRead = &__AXBufferAuxB[__AXAuxDspReadPosition][0];

    if (__AXCallbackAuxA) {
        if (__AXClMode == 2) {
            auxDpl2.left = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][0];
            auxDpl2.right = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][160];
            auxDpl2.leftSurround = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][320];
            auxDpl2.rightSurround = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][320];
            DCInvalidateRange(auxDpl2.left, 0x780);
            DCInvalidateRange(auxDpl2.rightSurround, 0x280);
            __AXCallbackAuxA(&auxDpl2.left, __AXContextAuxA);
            DCFlushRangeNoSync(auxDpl2.left, 0x780);
            DCFlushRangeNoSync(auxDpl2.rightSurround, 0x280);
        } else {
            auxA.left = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][0];
            auxA.right = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][160];
            auxA.surround = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][320];
            DCInvalidateRange(auxA.left, 0x780);
            __AXCallbackAuxA(&auxA.left, __AXContextAuxA);
            DCFlushRangeNoSync(auxA.left, 0x780);
        }
    }

    if (__AXCallbackAuxB && __AXClMode != 2) {
        auxB.left = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][0];
        auxB.right = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][160];
        auxB.surround = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][320];
        DCInvalidateRange(auxB.left, 0x780);
        __AXCallbackAuxB(&auxB.left, __AXContextAuxB);
        DCFlushRangeNoSync(auxB.left, 0x780);
    }

    __AXAuxDspWritePosition += 1; __AXAuxDspWritePosition %= 3;
    __AXAuxDspReadPosition += 1; __AXAuxDspReadPosition %= 3;
    __AXAuxDspWritePositionDpl2 += 1; __AXAuxDspWritePositionDpl2 &= 1;
    __AXAuxDspReadPositionDpl2 += 1; __AXAuxDspReadPositionDpl2 &= 1;
    __AXAuxCpuReadWritePosition += 1; __AXAuxCpuReadWritePosition %= 3;
}

void AXRegisterAuxACallback(AXAuxCallback callback, void* context)
{
    __AXCallbackAuxA = callback;
    __AXContextAuxA = context;
}

void AXRegisterAuxBCallback(AXAuxCallback callback, void* context)
{
    __AXCallbackAuxB = callback;
    __AXContextAuxB = context;
}

