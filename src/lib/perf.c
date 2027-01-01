#include "types.h"

#include "msl/string.h"

#include "dolphin/os.h"

#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/perf.h"

HSD_PerfStat HSD_PerfLastStat = { 0.0F };
HSD_PerfStat HSD_PerfCurrentStat = { 0.0F };

void HSD_PerfInitStat(void)
{
    HSD_PerfLastStat = HSD_PerfCurrentStat;
    memset(&HSD_PerfCurrentStat, 0, sizeof(HSD_PerfStat));
}

static u32 PerfStartTimeLo;
static u32 PerfStartTimeHi;

void HSD_PerfSetStartTime(void)
{
    OSTime t = OSGetTime();
    PerfStartTimeLo = (u32)t;
    PerfStartTimeHi = (u32)(t >> 32);
}

void HSD_PerfSetCPUTime(void) {
    s64 elapsed = OSGetTime() - (PerfStartTimeLo | ((s64) PerfStartTimeHi << 32));
    HSD_PerfCurrentStat.cpu_time = elapsed / (f32) (*(u32*) 0x800000F8 / 4 / 60);
}

void HSD_PerfSetDrawTime(void) {
    s64 elapsed = OSGetTime() - (PerfStartTimeLo | ((s64) PerfStartTimeHi << 32));
    HSD_PerfCurrentStat.draw_time = elapsed / (f32) (*(u32*) 0x800000F8 / 4 / 60);
}

void HSD_PerfSetTotalTime(void) {
    s64 elapsed = OSGetTime() - (PerfStartTimeLo | ((s64) PerfStartTimeHi << 32));
    HSD_PerfCurrentStat.total_time = elapsed / (f32) (*(u32*) 0x800000F8 / 4 / 60);
}

void HSD_PerfCountEnvelopeBlending(s32 n)
{
    HSD_ASSERT(0xA4, n < 32);
    HSD_PerfCurrentStat.env_blend[n]++;
}
