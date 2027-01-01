#include "types.h"
#include "game/cpdata.h"
#include "msl/string.h"
#include "game/gmglobal.h"
#include "game/lbdvd.h"

CpInputSampleBuffer* cpInputSampleBuffer;

void cpClearInputSampleBuffer(void)
{
    cpInputSampleBuffer = NULL;
}

void cpInitInputSampleBuffer(void) {
    if (gmIsReplay() == 0) {
        if (cpInputSampleBuffer == NULL) {
            cpInputSampleBuffer = lbDvd_GetInputSampleBuffer();
        }
        if (cpInputSampleBuffer != NULL) {
            memset(cpInputSampleBuffer, 0, 0x255C8);
        }
    } else if (cpInputSampleBuffer != NULL) {
        cpInputSampleBuffer->saved[0] = cpInputSampleBuffer->cnt[0];
        cpInputSampleBuffer->cnt[0] = 0;
        cpInputSampleBuffer->saved[1] = cpInputSampleBuffer->cnt[1];
        cpInputSampleBuffer->cnt[1] = 0;
        cpInputSampleBuffer->saved[2] = cpInputSampleBuffer->cnt[2];
        cpInputSampleBuffer->cnt[2] = 0;
        cpInputSampleBuffer->saved[3] = cpInputSampleBuffer->cnt[3];
        cpInputSampleBuffer->cnt[3] = 0;
    }
}

s32 cpIsInputSampleBufferFinished(void) {
    s32 r = 1;
    CpInputSampleBuffer* p = cpInputSampleBuffer;
    s32 i;
    if (p != NULL) {
        for (i = 0; i < 4; i++) {
            if (p->saved[i] != p->cnt[i]) {
                r = 0;
            }
        }
    }
    return r;
}

void cpRecordPlayerInputSample(s32 i, u8 flag, s8 stickX, s8 stickY)
{
    CpInputSampleBuffer* g = cpInputSampleBuffer;
    if (g != NULL && i < 4) {
        if (0x4650 > g->cnt[i]) {
            CpInputSampleRec* r = &g->rec[i][g->cnt[i] / 8];
            s32 bit = g->cnt[i] % 8;
            if (flag) r->mask |= 1 << bit;
            r->stickX[bit] = stickX;
            r->stickY[bit] = stickY;
            cpInputSampleBuffer->cnt[i]++;
        }
    }
}

/* the input sample buffer: game/cpdata.h CpInputSampleBuffer */

void cpReadPlayerInputSample(s32 i, u8* flag, s8* stickX, s8* stickY) {
    CpInputSampleRec* r;
    s32 n;
    s32 bit;
    if (cpInputSampleBuffer == NULL) {
        return;
    }
    if (i >= 4) {
        return;
    }
    n = cpInputSampleBuffer->cnt[i];
    if (n >= 0x4650 || n >= cpInputSampleBuffer->saved[i]) {
        return;
    }
    r = &cpInputSampleBuffer->rec[i][n / 8];
    bit = n % 8;
    if ((r->mask >> bit) & 1) {
        *flag = 1;
    } else {
        *flag = 0;
    }
    *stickX = r->stickX[bit];
    *stickY = r->stickY[bit];
    cpInputSampleBuffer->cnt[i]++;
}
