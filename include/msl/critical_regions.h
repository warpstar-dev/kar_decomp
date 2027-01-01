#ifndef _MSL_CRITICAL_REGIONS_H_
#define _MSL_CRITICAL_REGIONS_H_

/* MSL_C critical_regions.gamecube.c (src/lib/critical_regions.gamecube.c): empty in this build. */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void __begin_critical_region(int region);
void __end_critical_region(int region);
void __kill_critical_regions(void);

#ifdef __cplusplus
}
#endif

#endif
