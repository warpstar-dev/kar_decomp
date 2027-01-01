#ifndef _SYSDOLPHIN_BASELIB_HSD_392A_H_
#define _SYSDOLPHIN_BASELIB_HSD_392A_H_

/* HSD hsd_392A.c (src/lib/hsd_392A.c; Melee src/sysdolphin/baselib/hsd_392A.h). */

#include "types.h"
#include "sysdolphin/baselib/hsd_3924.h"

#ifdef __cplusplus
extern "C" {
#endif

void HSD_PerfUpdatePeaks(void);
void HSD_PerfSetDisplay(s32 a, s32 b, s32 enable);
DispItem* HSD_PerfGetDispItems(void);

#ifdef __cplusplus
}
#endif

#endif
