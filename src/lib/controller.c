#include "types.h"
#include "msl/math_ppc.h"

#include "sysdolphin/baselib/controller.h"

#include "dolphin/os/OSInterrupt.h"

#include "msl/math.h"

#include "dolphin/os.h"

#include "dolphin/pad.h"
#include "sysdolphin/baselib/spline.h"

static HSD_PadStatus HSD_DefaultPadStatus = {
    0, 0, 0, 0, 0, 0,                               /* button .. repeat_count */
    0, 0, 0, 0, 0, 0, 0, 0,                         /* sticks and analog inputs */
    0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, /* the same, normalised */
    1, 0, -1, -1,
};

static PadLibData HSD_DefaultPadLibData = {
    { { 0, 0, 0, 0, NULL }, { 0, 0, 0, 0, NULL } }, /* q */
    HSD_PAD_FLUSH_QUEUE_MERGE, 0,
    { { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 } },     /* port */
    { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },     /* reset */
    45, 8, 0, 30, 0.0F,                             /* repeat_start .. adc_angle */
    0, 0, 127, 0, 0, 255, 0, 0, 255, 0,             /* clamp_* */
    127, 255, 255,                                  /* scale_* */
    0, 0, 0, { 0, 0, NULL },
};

u8 HSD_PadGetRawQueueCount(void)
{
    BOOL intr = OSDisableInterrupts();
    u8 qcount = HSD_PadState.q[0].qcount;
    OSRestoreInterrupts(intr);
    return qcount;
}

u8 HSD_PadGetMappedRawQueueCount(void)
{
    BOOL intr = OSDisableInterrupts();
    u8 qcount = HSD_PadState.q[1].qcount;
    OSRestoreInterrupts(intr);
    return qcount;
}

BOOL HSD_PadGetResetSwitch(void)
{
    return HSD_PadState.reset_switch != 0 ? TRUE : FALSE;
}

const u32 pad_bit[4] = { 0x80000000, 0x40000000, 0x20000000, 0x10000000 }; /* PAD_CHAN0_BIT .. PAD_CHAN3_BIT */

void HSD_PadReadStatus(HSD_PadData* now)
{
    PadLibData* p = &HSD_PadState;
    s32 i;

    now->connect_mask = PADRead(now->stat);
    for (i = 0; i < 4; i++) {
        if (now->stat[i].err == 0) {
        if (now->stat[i].button == 0x1600) {
            switch (HSD_PadState.reset[i].state) {
            case 2:
                break;
            case 0:
                HSD_PadState.reset[i].state = 1;
                HSD_PadState.reset[i].tick = OSGetTick();
                break;
            case 1:
                if ((f32)(OSGetTick() - HSD_PadState.reset[i].tick) >=
                    0.5f * (f32)(*(u32*)0x800000F8 / 4)) {
                    p->reset_switch = 1;
                    HSD_PadState.reset[i].state = 2;
                }
                break;
            }
        } else {
            HSD_PadState.reset[i].state = 0;
        }
        }
    }
}

static inline void HSD_PadRawMerge(PADStatus* src1, PADStatus* src2, PADStatus* dst)
{
    int i;
    for (i = 0; i < 4; i++) {
        dst[i].button = src1[i].button | src2[i].button;
    }
}

static inline void HSD_PadRawQueueShift(u8 qnum, u8* qptr)
{
    *qptr = (*qptr + 1) % qnum;
}

void HSD_PadPushRawQueue(int n, HSD_PadQueue* q, HSD_PadData* queue, HSD_PadData* now, int err_check)
{
    PadLibData* p = &HSD_PadState;
    HSD_PadData* qwrite;
    HSD_PadData* qread;
    int i;
    int j;

    if (err_check) {
        for (j = 0; j < n; j++) {
            for (i = 0; i < 4; i++) {
                if (!now[j].stat[i].err) {
                    break;
                }
            }
            if (i == 4) {
                return;
            }
        }
    }

    qwrite = &queue[q->qwrite * n];
    if (q->qcount == q->qnum) {
        switch (p->qtype) {
        case 0:
            HSD_PadRawQueueShift(q->qnum, &q->qread);
            qread = &queue[q->qread * n];
            if (q->qnum != 1) {
                for (j = 0; j < n; j++) {
                    HSD_PadRawMerge(qwrite[j].stat, qread[j].stat, qread[j].stat);
                }
            } else {
                for (j = 0; j < n; j++) {
                    HSD_PadRawMerge(now[j].stat, qread[j].stat, now[j].stat);
                }
            }
            break;
        case 1:
            HSD_PadRawQueueShift(q->qnum, &q->qread);
            break;
        case 2:
            goto skip;
        }
    } else {
        q->qcount += 1;
    }

    for (j = 0; j < n; j++) {
        qwrite[j] = now[j];
    }
    HSD_PadRawQueueShift(q->qnum, &q->qwrite);
skip:;
}

void HSD_PadPushPrimaryRawQueue(HSD_PadData* now, int err_check)
{
    PadLibData* p = &HSD_PadState;
    HSD_PadPushRawQueue(1, &p->q[0], p->q[0].queue, now, err_check);
}

void HSD_PadPushMappedRawQueue(HSD_PadData* now, int err_check)
{
    PadLibData* p = &HSD_PadState;
    HSD_PadPushRawQueue(4, &p->q[1], p->q[1].queue, now, err_check);
}

void HSD_PadResetRawErrorChannels(HSD_PadData* now)
{
    int i;
    u32 mask = 0;

    for (i = 0; i < 4; i++) {
        if (now->stat[i].err == -1) {
            mask |= pad_bit[i];
        }
    }
    if (mask != 0) {
        PADReset(mask);
    }
}

void HSD_PadPollResetSwitch(void)
{
    PadLibData* p = &HSD_PadState;

    if (OSGetResetSwitchState()) {
        p->reset_switch_status = 1;
    } else {
        if (p->reset_switch_status != 0) {
            p->reset_switch = 1;
        }
        p->reset_switch_status = 0;
    }
}

void HSD_PadFlushQueue(int ftype)
{
    PadLibData* p = &HSD_PadState;
    HSD_PadData* queue = p->q[0].queue;
    BOOL intr = OSDisableInterrupts();
    PADStatus* src;
    PADStatus* dst;
    int i;

    switch (ftype) {
    case 0:
        for (; p->q[0].qcount > 1; p->q[0].qcount--) {
            src = queue[p->q[0].qread].stat;
            p->q[0].qread = (p->q[0].qread + 1) % p->q[0].qnum;
            dst = queue[p->q[0].qread].stat;
            for (i = 0; i < 4; i++) {
                dst[i].button = src[i].button | dst[i].button;
            }
        }
        break;
    case 1:
        p->q[0].qread = p->q[0].qwrite;
        p->q[0].qcount = 0;
        break;
    case 2:
        if (p->q[0].qcount > 1) {
            p->q[0].qread = p->q[0].qwrite != 0 ? p->q[0].qwrite - 1 : p->q[0].qnum - 1;
            p->q[0].qcount = 1;
        }
        break;
    }
    OSRestoreInterrupts(intr);
}

static inline HSD_PadData* getQueueEntry(HSD_PadData* queue, s32 i)
{
    return &queue[i * 4];
}

void HSD_PadFlushMappedQueue(s32 ftype)
{
    PadLibData* p = &HSD_PadState;
    HSD_PadData* queue2 = p->q[1].queue;
    u32 intr;
    int i, c;

    intr = OSDisableInterrupts();
    switch (ftype) {
    case 0:
        for (; p->q[1].qcount > 1; p->q[1].qcount -= 1) {
            HSD_PadData* qread = getQueueEntry(queue2, p->q[1].qread);
            HSD_PadData* qdst;

            p->q[1].qread = (p->q[1].qread + 1) % p->q[1].qnum;
            qdst = getQueueEntry(queue2, p->q[1].qread);
            for (i = 0; i < 4; i++) {
                for (c = 0; c < 4; c++) {
                    { u16 b = qread[i].stat[c].button; qdst[i].stat[c].button = b | qdst[i].stat[c].button; }
                }
            }
        }
        break;
    case 1:
        p->q[1].qread = p->q[1].qwrite;
        p->q[1].qcount = 0;
        break;
    case 2:
        if (p->q[1].qcount > 1) {
            p->q[1].qread = p->q[1].qwrite != 0 ? p->q[1].qwrite - 1 : p->q[1].qnum - 1;
            p->q[1].qcount = 1;
        }
        break;
    }
    OSRestoreInterrupts(intr);
}

static inline void HSD_PadClampCheck1(u8* val, u8 shift, u8 min, u8 max)
{
    if (*val < min) {
        *val = 0;
        return;
    }
    if (*val > max) {
        *val = max;
    }
    if (shift != 1) {
        return;
    }
    *val = *val - min;
}

static inline void HSD_PadClampCheck3(s8* x, s8* y, u8 shift, s8 min, s8 max)
{
    f32 r;

    r = sqrtf((f32) *x * (f32) *x + (f32) *y * (f32) *y);

    if (r < min) {
        *y = 0;
        *x = 0;
        return;
    }
    if (r > max) {
        *x = (s8) (((f32) *x * (f32) max) / r);
        *y = (s8) (((f32) *y * (f32) max) / r);
        r = sqrtf((f32) *x * (f32) *x + (f32) *y * (f32) *y);
    }

    if (shift == 1 && r > 1e-10f) {
        *x = (s8) ((f32) *x - (((f32) *x * (f32) min) / r));
        *y = (s8) ((f32) *y - (((f32) *y * (f32) min) / r));
    }
}

static void HSD_PadClamp(HSD_PadStatus* mp)
{
    PadLibData* p = &HSD_PadState;

    switch (p->clamp_stickType) {
    case 0:
        HSD_PadClampCheck3(&mp->stickX, &mp->stickY, p->clamp_stickShift,
                           p->clamp_stickMin, p->clamp_stickMax);
        HSD_PadClampCheck3(&mp->subStickX, &mp->subStickY, p->clamp_stickShift,
                           p->clamp_stickMin, p->clamp_stickMax);
        break;
    default:
        break;
    }
    HSD_PadClampCheck1(&mp->analogL, p->clamp_analogLRShift,
                       p->clamp_analogLRMin, p->clamp_analogLRMax);
    HSD_PadClampCheck1(&mp->analogR, p->clamp_analogLRShift,
                       p->clamp_analogLRMin, p->clamp_analogLRMax);
    HSD_PadClampCheck1(&mp->analogA, p->clamp_analogABShift,
                       p->clamp_analogABMin, p->clamp_analogABMax);
    HSD_PadClampCheck1(&mp->analogB, p->clamp_analogABShift,
                       p->clamp_analogABMin, p->clamp_analogABMax);
}

static inline f64 __ir1_804128DC(f64 v) { return v; }

static inline f32 controller_sqrtf_b(f32 x)
{
    volatile f32 y;

    if (x > 0.0f) {
        f64 guess = __frsqrte((f64) x);
        guess = 0.5 * guess * __fnmsub(x, guess * guess, 3.0);
        guess = 0.5 * guess * __fnmsub(x, guess * guess, 3.0);
        guess = __ir1_804128DC(0.5 * guess * __fnmsub(x, guess * guess, 3.0));
        y = (f32) (x * guess);
        return y;
    }
    return x;
}

static inline void HSD_PadADConvertCheck1(HSD_PadStatus* mp, s8 x, s8 y, u32 up,
                                    u32 down, u32 left, u32 right)
{
    PadLibData* p = &HSD_PadState;
    f32 r;
    f32 a;
    f32 ha;

    r = controller_sqrtf_b((f32) x * (f32) x + (f32) y * (f32) y);

    if (0.0f == (f32) x) {
        if ((f32) y >= 0.0f) {
            a = 1.5707964f;
        } else {
            a = -1.5707964f;
        }
    } else {
        a = (f32) atan2(y, x);
    }

    ha = 0.5f * p->adc_angle;
    if (r < p->adc_th) {
        return;
    }

    if (a < -2.356194490192345 + ha) {
        mp->button |= left;
    }
    if (a >= -2.356194490192345 - ha && a <= -0.7853981633974483 + ha) {
        mp->button |= down;
    }
    if (a > -0.7853981633974483 - ha && a < 0.7853981633974483 + ha) {
        mp->button |= right;
    }
    if (a >= 0.7853981633974483 - ha && a <= 2.356194490192345 + ha) {
        mp->button |= up;
    }
    if (a > 2.356194490192345 - ha) {
        mp->button |= left;
    }
}

static void HSD_PadADConvert(HSD_PadStatus* mp)
{
    PadLibData* p = &HSD_PadState;

    switch (p->adc_type) {
    case 0:
        HSD_PadADConvertCheck1(mp, mp->stickX, mp->stickY, 0x10000, 0x20000,
                                0x40000, 0x80000);
        HSD_PadADConvertCheck1(mp, mp->subStickX, mp->subStickY, 0x100000,
                                0x200000, 0x400000, 0x800000);
        break;
    default:
        return;
    }
}

static inline void HSD_PadScale(HSD_PadStatus* mp)
{
    PadLibData* p = &HSD_PadState;

    mp->nml_stickX = (f32) mp->stickX / (f32) p->scale_stick;
    mp->nml_stickY = (f32) mp->stickY / (f32) p->scale_stick;
    mp->nml_subStickX = (f32) mp->subStickX / (f32) p->scale_stick;
    mp->nml_subStickY = (f32) mp->subStickY / (f32) p->scale_stick;
    mp->nml_analogL = (f32) mp->analogL / (f32) p->scale_analogLR;
    mp->nml_analogR = (f32) mp->analogR / (f32) p->scale_analogLR;
    mp->nml_analogA = (f32) mp->analogA / (f32) p->scale_analogAB;
    mp->nml_analogB = (f32) mp->analogB / (f32) p->scale_analogAB;
}

static inline void HSD_PadCrossDir(HSD_PadStatus* mp)
{
    PadLibData* p = &HSD_PadState;

    switch (p->cross_dir) {
    case 0:
        break;
    case 1:
        if ((mp->button & 0x30000) == 0) {
            return;
        }
        mp->button = mp->button & 0xFFF3FFFF;
        return;
    case 2:
        if ((mp->button & 0xC0000) == 0) {
            return;
        }
        mp->button = mp->button & 0xFFFCFFFF;
        return;
    case 3:
        if ((mp->button & 0x30000) != 0) {
            if ((mp->button & 0xC0000) != 0) {
                if (mp->cross_dir == 1) {
                    mp->button = mp->button & 0xFFF3FFFF;
                    return;
                }
                mp->button = mp->button & 0xFFFCFFFF;
                return;
            } else {
                mp->cross_dir = 1;
                return;
            }
        }
        if ((mp->button & 0xC0000) != 0) {
            mp->cross_dir = 2;
            return;
        }
    }
}

void HSD_PadRenewMasterStatusFromQueue(int count, HSD_PadQueue* p,
                                                          HSD_PadData* queue,
                                                          HSD_PadStatus* mp)
{
    PADStatus* st;
    PadLibData* base = &HSD_PadState;
    
    u32 mask;
    
    s32 repeat_count;
    int i, c;

    { u32 intr = OSDisableInterrupts(); if (p->qcount != 0) {
        queue = &queue[p->qread * count];
        p->qread = (p->qread + 1) % p->qnum;
        p->qcount -= 1;

        for (i = 0; i < count; i++, queue++) {
            st = queue->stat;

            mask = queue->connect_mask;
            for (c = 0; c < 4; c++, mp++, st++) {
                mp->last_button = mp->button;
                mp->err = st->err;
                mp->reset_hit = (mask & pad_bit[c]) != 0;
                mp->assigned_port = -1;
                if (mp->err == 0) {
                    mp->button = st->button;
                    mp->stickX = st->stickX;
                    mp->stickY = st->stickY;
                    mp->subStickX = st->substickX;
                    mp->subStickY = st->substickY;
                    mp->analogL = st->triggerLeft;
                    mp->analogR = st->triggerRight;
                    mp->analogA = st->analogA;
                    mp->analogB = st->analogB;
                    HSD_PadClamp(mp);
                    HSD_PadADConvert(mp);
                    HSD_PadScale(mp);
                    HSD_PadCrossDir(mp);
                } else if (mp->err == -3) {
                    mp->err = 0;
                } else {
                    mp->button = 0;
                    mp->subStickY = 0;
                    mp->subStickX = 0;
                    mp->stickY = 0;
                    mp->stickX = 0;
                    mp->analogB = 0;
                    mp->analogA = 0;
                    mp->analogR = 0;
                    mp->analogL = 0;
                    mp->nml_subStickY = 0.0f;
                    mp->nml_subStickX = 0.0f;
                    mp->nml_stickY = 0.0f;
                    mp->nml_stickX = 0.0f;
                    mp->nml_analogB = 0.0f;
                    mp->nml_analogA = 0.0f;
                    mp->nml_analogR = 0.0f;
                    mp->nml_analogL = 0.0f;
                }
                mp->trigger = mp->button & (mp->last_button ^ mp->button);
                mp->release = mp->last_button & (mp->last_button ^ mp->button);
                if (mp->last_button ^ mp->button) {
                    mp->repeat = mp->trigger;
                    mp->repeat_count = base->repeat_start;
                } else {
                    repeat_count = mp->repeat_count - 1;
                    mp->repeat_count = repeat_count;
                    if (repeat_count != 0) {
                        mp->repeat = 0;
                    } else {
                        mp->repeat = mp->button;
                        mp->repeat_count = base->repeat_interval;
                    }
                }
            }
        }
    }
    OSRestoreInterrupts(intr); }
}

void HSD_PadRenewMasterStatus(void)
{
    PadLibData* p = &HSD_PadState;
    HSD_PadRenewMasterStatusFromQueue(1, &p->q[0], p->q[0].queue, HSD_PadMasterStatus);
}

static inline void assign_ports(HSD_PadStatus* st)
{
    int i;
    int idx;
    int a;

    for (i = 0; i < 4; i++) {
        a = HSD_PadState.port[i].a;
        if (a != -1) {
            idx = (a + 1) * 4 + HSD_PadState.port[i].b;
            st[i] = st[idx];
            st[idx].assigned_port = i;
        } else {
            st[i] = HSD_DefaultPadStatus;
        }
    }
}

void HSD_PadRenewMappedMasterStatus(void)
{
    PadLibData* p = &HSD_PadState;

    HSD_PadRenewMasterStatusFromQueue(4, &p->q[1], p->q[1].queue, &HSD_PadMasterStatus[4]);
    assign_ports(HSD_PadMasterStatus);
}

PadLibData HSD_PadState;

HSD_PadStatus HSD_PadMasterStatus[20];

HSD_PadStatus HSD_PadCopyStatus[20];

HSD_RumbleData HSD_PadRumbleData[4] __attribute__((aligned(8)));

static inline void HSD_PadCopyStatusFields(HSD_PadStatus* dst, HSD_PadStatus* src)
{
    dst->button = src->button;
    dst->stickX = src->stickX;
    dst->stickY = src->stickY;
    dst->subStickX = src->subStickX;
    dst->subStickY = src->subStickY;
    dst->analogL = src->analogL;
    dst->analogR = src->analogR;
    dst->analogA = src->analogA;
    dst->analogB = src->analogB;
    dst->nml_stickX = src->nml_stickX;
    dst->nml_stickY = src->nml_stickY;
    dst->nml_subStickX = src->nml_subStickX;
    dst->nml_subStickY = src->nml_subStickY;
    dst->nml_analogL = src->nml_analogL;
    dst->nml_analogR = src->nml_analogR;
    dst->nml_analogA = src->nml_analogA;
    dst->nml_analogB = src->nml_analogB;
}

static inline void HSD_PadClearStatusFields(HSD_PadStatus* dst)
{
    dst->button = 0;
    dst->subStickY = 0;
    dst->subStickX = 0;
    dst->stickY = 0;
    dst->stickX = 0;
    dst->analogB = 0;
    dst->analogA = 0;
    dst->analogR = 0;
    dst->analogL = 0;
    dst->nml_subStickY = 0.0f;
    dst->nml_subStickX = 0.0f;
    dst->nml_stickY = 0.0f;
    dst->nml_stickX = 0.0f;
    dst->nml_analogB = 0.0f;
    dst->nml_analogA = 0.0f;
    dst->nml_analogR = 0.0f;
    dst->nml_analogL = 0.0f;
}

void HSD_PadCopyStatusWithRepeat(int n, HSD_PadStatus* mp, HSD_PadStatus* cp)
{
    PadLibData* p = &HSD_PadState;
    int iVar1;
    int i;
    int j;

    for (i = 0; i < n; i++) {
        for (j = 0; j < 4; j++, mp++, cp++) {
            cp->last_button = cp->button;
            cp->err = mp->err;
            cp->reset_hit = mp->reset_hit;
            cp->assigned_port = -1;
            if (cp->err == 0) {
                HSD_PadCopyStatusFields(cp, mp);
            } else {
                HSD_PadClearStatusFields(cp);
            }
            cp->trigger = cp->button & (cp->last_button ^ cp->button);
            cp->release = cp->last_button & (cp->last_button ^ cp->button);
            if (cp->last_button ^ cp->button) {
                cp->repeat = cp->trigger;
                cp->repeat_count = p->repeat_start;
            } else {
                iVar1 = cp->repeat_count - 1;
                cp->repeat_count = iVar1;
                if (iVar1 != 0) {
                    cp->repeat = 0;
                } else {
                    cp->repeat = cp->button;
                    cp->repeat_count = p->repeat_interval;
                }
            }
        }
    }
}

void HSD_PadRenewCopyStatus(void)
{
    HSD_PadCopyStatusWithRepeat(1, HSD_PadMasterStatus, HSD_PadCopyStatus);
}

void HSD_PadRenewMappedCopyStatus(void)
{
    int i;
    PadLibData* pp;
    HSD_PadStatus* cp;
    HSD_PadStatus tmp;
    PadLibData* p = &HSD_PadState;

    HSD_PadCopyStatusWithRepeat(4, &HSD_PadMasterStatus[4], &HSD_PadCopyStatus[4]);
    pp = p;
    cp = HSD_PadCopyStatus;
    i = 0;
    tmp = HSD_DefaultPadStatus;
    for (; i < 4; i++, pp = (PadLibData*)((u8*)pp + 2), cp++) {
        int a = pp->port[0].a;
        if (a != -1) {
            HSD_PadStatus* src = &HSD_PadCopyStatus[(a + 1) * 4 + pp->port[0].b];
            *cp = *src;
            src->assigned_port = i;
        } else {
            *cp = tmp;
        }
    }
}

static inline void HSD_PadStatusInitN(HSD_PadStatus* mp, int n)
{
    int i;
    int j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < 4; j++, mp++) {
            *mp = HSD_DefaultPadStatus;
        }
    }
}

void HSD_PadClearMasterStatus(void)
{
    HSD_PadStatusInitN(HSD_PadMasterStatus, 1);
}

void HSD_PadClearMappedMasterStatus(void)
{
    HSD_PadStatusInitN(&HSD_PadMasterStatus[4], 4);
}

void HSD_PadClearCopyStatus(void)
{
    HSD_PadStatusInitN(HSD_PadCopyStatus, 1);
}

void HSD_PadClearMappedCopyStatus(void)
{
    HSD_PadStatusInitN(&HSD_PadCopyStatus[4], 4);
}

static inline void flushq0(void)
{
    BOOL intr2 = OSDisableInterrupts();
    HSD_PadState.q[0].qread = HSD_PadState.q[0].qwrite;
    HSD_PadState.q[0].qcount = 0;
    OSRestoreInterrupts(intr2);
}

static inline void flushq1(void)
{
    PadLibData* const q = &HSD_PadState;
    BOOL intr2 = OSDisableInterrupts();
    q->q[1].qread = q->q[1].qwrite;
    q->q[1].qcount = 0;
    OSRestoreInterrupts(intr2);
}

void HSD_PadReset(void)
{
    PadLibData* p;
    BOOL intr;
    int i;

    p = &HSD_PadState;
    intr = OSDisableInterrupts();
    HSD_PadRumbleRemoveAll();
    for (i = 0; i < 4; i++) {
        HSD_PadRumbleOffN(i);
    }
    flushq0();
    flushq1();
    PADRecalibrate(0xF0000000);
    HSD_PadState.local_gc_index = 0;
    HSD_PadState.port[0].a = 0;
    HSD_PadState.port[0].b = 0;
    HSD_PadState.port[1].a = 0;
    HSD_PadState.port[1].b = 1;
    HSD_PadState.port[2].a = 0;
    HSD_PadState.port[2].b = 2;
    HSD_PadState.port[3].a = 0;
    HSD_PadState.port[3].b = 3;
    p->reset_switch = 0;
    OSRestoreInterrupts(intr);
}

void HSD_PadInit(u8 qnum, HSD_PadData* queue0, HSD_PadData* queue1, u16 nb_list, void* listdatap)
{
    PadLibData* p = &HSD_PadState;

    HSD_PadState = HSD_DefaultPadLibData;
    p->q[0].qnum = qnum;
    p->q[0].queue = queue0;
    p->q[1].qnum = qnum;
    p->q[1].queue = queue1;
    if (OSGetResetCode() == 0x80000000 ? TRUE : FALSE) {
        p->reset[0].state = 2;
        p->reset[1].state = 2;
        p->reset[2].state = 2;
        p->reset[3].state = 2;
    }
    HSD_PadRumbleInit(nb_list, listdatap);
    HSD_PadStatusInitN(HSD_PadMasterStatus, 1);
    HSD_PadStatusInitN(&HSD_PadMasterStatus[4], 4);
    HSD_PadStatusInitN(HSD_PadCopyStatus, 1);
    HSD_PadStatusInitN(&HSD_PadCopyStatus[4], 4);
    PADInit();
}
