#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "game/lbarchive.h"
#include "game/lbrumble.h"
#include "game/lbkdcoll.h"

static RumbleEntry* lbRumbleData;

void lbLoadRumble(void) {
    lbLoadArchive(0, "LbRumble.dat", &lbRumbleData, "lbRumbleData", 0);
}

void lbRumbleAdd(u8 a, s32 b, s32 idx, s32 pri) {
    HSD_PadRumbleAdd(a, b, pri != 0 ? pri : -2, lbRumbleData[idx].pri, lbRumbleData[idx].list);
}

void lbStopRumble(u8 no) {
    HSD_PadRumbleRemove(no);
    HSD_PadRumbleOffH(no);
}

void lbStopRumbleAll(void) {
    s32 i = 0;
    do {
        HSD_PadRumbleRemove(i);
        HSD_PadRumbleOffH(i);
        i++;
    } while (i < 4);
}
