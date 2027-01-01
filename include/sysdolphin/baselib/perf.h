#ifndef SYSDOLPHIN_BASELIB_PERF_H
#define SYSDOLPHIN_BASELIB_PERF_H

/* HSD performance counters (sysdolphin baselib perf.c; layout and names as in the Melee decomp's perf.h). */

#include "types.h"

typedef struct _HSD_PerfStat {
    /* 0x00 */ f32 cpu_time;
    /* 0x04 */ f32 draw_time;
    /* 0x08 */ f32 total_time;
    /* 0x0C */ u32 nb_mtx_load;   /* HSD_PObj matrix loads */
    /* 0x10 */ u32 env_blend[32]; /* HSD_PerfCountEnvelopeBlending(n) */
} HSD_PerfStat; /* size 0x90 */

extern HSD_PerfStat HSD_PerfCurrentStat;
extern HSD_PerfStat HSD_PerfLastStat;

void HSD_PerfInitStat(void);
void HSD_PerfSetStartTime(void);
void HSD_PerfSetCPUTime(void);
void HSD_PerfSetDrawTime(void);
void HSD_PerfSetTotalTime(void);
void HSD_PerfCountEnvelopeBlending(s32 n);

#endif
