/* HSD performance bar display (Melee sysdolphin baselib hsd_392A.c). */
#include "types.h"
#include "msl/stdio.h"
#include "sysdolphin/baselib/perf.h"
#include "sysdolphin/baselib/hsd_392A.h"





static DispItem perfDispItems[6];


/* .sbss is emitted in reverse declaration order; the last one is padded to 8. */
static s32 perfMaxOn[2]; /* [0]: the max line is shown (HSD_PerfSetDisplay's enable); [1]: .sbss pad */
static f32 perfTotalMax;
static f32 perfDrawMax;
static f32 perfCpuMax;
static s32 perfTotalPeakHold;
static s32 perfDrawPeakHold;
static s32 perfCpuPeakHold;
static f32 perfTotalPeak;
static f32 perfDrawPeak;
static f32 perfCpuPeak;
static f32 perfTotal;
static f32 perfDraw;
static f32 perfCpu;

static inline void upd(HSD_PerfStat* s)
{
    f32 total;
    f32 draw;
    f32 cpu;

    cpu = s->cpu_time;
    draw = s->draw_time;
    total = s->total_time;
    perfCpu = cpu;
    perfDraw = draw;
    perfTotal = total;
    if (perfCpuPeak < cpu || perfCpuPeakHold-- < 0) { perfCpuPeak = cpu; perfCpuPeakHold = 0x3C; }
    if (perfDrawPeak < draw || perfDrawPeakHold-- < 0) { perfDrawPeak = draw; perfDrawPeakHold = 0x3C; }
    if (perfTotalPeak < total || perfTotalPeakHold-- < 0) { perfTotalPeak = total; perfTotalPeakHold = 0x3C; }
    if (perfCpuMax < cpu) { perfCpuMax = cpu; }
    if (perfDrawMax < draw) { perfDrawMax = draw; }
    if (perfTotalMax < total) { perfTotalMax = total; }
}

void HSD_PerfUpdatePeaks(void)
{
    upd(&HSD_PerfLastStat);
}


static s32 perfBarFrames = 4;
static s32 perfTextOn = 1;

void HSD_PerfSetDisplay(s32 a, s32 b, s32 enable)
{
    s32 prev = perfMaxOn[0];

    perfBarFrames = a;
    perfTextOn = b;

    if (prev == 0 && enable != 0) {
        perfCpuMax = 0.0f;
        perfDrawMax = 0.0f;
        perfTotalMax = 0.0f;
    }

    perfMaxOn[0] = enable;
}

static s32 perfDrawColor = -1;
static s32 perfBarOverColor = (s32) 0xFF0000FF;
static s32 perfCpuColor = 0x00FF00FF;
static s32 perfTotalColor = 0x00FFFFFF;
static s32 perfTotalFrameColor = 0x8080FF;
static s32 perfBarWarnColor = (s32) 0xC0C000FF;



DispItem* HSD_PerfGetDispItems(void)
{
    volatile s32 green;
    s32 numFrames;
    s32 bar_count;
    s32 count;
    DispItem* entry;
    DispItem* entry2;

    count = 0;
    numFrames = perfBarFrames;
    if (0 != numFrames) {
        u8* counts;
        u8* colors;
        perfDispItems[0].type = 1;
        perfDispItems[0].content.bars[0].count = 1;
        bar_count = count;
        bar_count++;
        perfDispItems[0].content.bars[0].u.rgba = green = perfCpuColor;
        counts = &perfDispItems[0].content.bytes[0];
        colors = &perfDispItems[0].content.bytes[4];
        if (numFrames > 1) {
            *(s32*) (counts + bar_count * 8) = (numFrames - 1 <= 3) ? numFrames - 1 : 3;
            *(s32*) (colors + bar_count * 8) = perfBarWarnColor;
            bar_count = 2;
        }
        if (numFrames > 4) {
            *(s32*) (counts + bar_count * 8) = numFrames - 4;
            *(s32*) (colors + bar_count * 8) = perfBarOverColor;
            bar_count++;
        }
        *(s32*) (counts + bar_count * 8) = -1;
        perfDispItems[0].next = &perfDispItems[1];
        perfDispItems[1].type = 2;
        count = 4;
        perfDispItems[1].content.gradient[0].pos =
            perfTotal / (f32) numFrames;
        perfDispItems[1].content.gradient[0].u.rgba = perfTotalColor;
        perfDispItems[1].content.gradient[1].pos =
            (f32) (s32) (0.9999F + perfTotal) / (f32) numFrames;
        perfDispItems[1].content.gradient[1].u.rgba = perfTotalFrameColor;
        perfDispItems[1].content.gradient[2].pos = -1.0F;
        perfDispItems[1].next = &perfDispItems[2];
        perfDispItems[2].type = 2;
        perfDispItems[2].content.gradient[0].pos =
            perfDraw / (f32) numFrames;
        perfDispItems[2].content.gradient[0].u.rgba = perfDrawColor;
        perfDispItems[2].content.gradient[1].pos = -1.0F;
        perfDispItems[2].next = &perfDispItems[3];
        perfDispItems[3].type = 2;
        perfDispItems[3].content.gradient[0].pos =
            perfCpu / (f32) numFrames;
        perfDispItems[3].content.gradient[0].u.rgba = green;
        perfDispItems[3].content.gradient[1].pos = -1.0F;
        perfDispItems[3].next = &perfDispItems[4];
    }
    if (perfTextOn != 0) {
        perfDispItems[count].type = 0;
        sprintf(perfDispItems[count].content.text,
                "\134c00ff00%2.3f \134cffffff%2.3f \134c00ffff%2.3f  \134c00ff00%2.3f \134cffffff%2.3f \134c00ffff%2.3f\000",
                perfCpu, perfDraw, perfTotal, perfCpuPeak,
                perfDrawPeak, perfTotalPeak);
        perfDispItems[count].next = &perfDispItems[count + 1];
        count++;
        if (perfMaxOn[0] != 0) {
            perfDispItems[count].type = 0;
            entry2 = &perfDispItems[count];
            sprintf(entry2->content.text,
                    "\134c00ff00%2.3f \134cffffff%2.3f \134c00ffff%2.3f\000",
                    perfCpuMax, perfDrawMax, perfTotalMax);
            entry2->next = &perfDispItems[count + 1];
            count++;
        }
    }
    if (count == 0) {
        return NULL;
    }
    perfDispItems[count - 1].next = NULL;
    return perfDispItems;
}

