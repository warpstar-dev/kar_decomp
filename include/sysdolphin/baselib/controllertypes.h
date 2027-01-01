#ifndef _KAR_HSD_CONTROLLERTYPES_H_
#define _KAR_HSD_CONTROLLERTYPES_H_

/* HSD_PadData alone (split from controller.h, like gobjtypes.h), for headers that embed it. */

#include "types.h"
#include "dolphin/padtypes.h"

typedef struct HSD_PadData {
    PADStatus stat[4];
    u32 connect_mask;
} HSD_PadData;

#endif
