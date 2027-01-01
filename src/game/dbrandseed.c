#include "types.h"
#include "sysdolphin/baselib/hsd_3924.h"
#include "sysdolphin/baselib/random.h"
#include "msl/stdio.h"
#include "game/gmglobal.h"
#include "game/gmmain.h"
#include "game/dbcpu.h"
#include "game/dbmap.h"

s32 var_dbRandSeedRecord[3];

void dbRecordRandSeed(void) {
    s32 v = *HSD_RandSeedPtr;
    (var_dbRandSeedRecord + (gmGetGameFrame() & 1))[1] = v;
}

void dbResetRandSeed(void) {
    s32* p = var_dbRandSeedRecord;
    if (DbLevel >= 3 && p[0] == 1) {
        *HSD_RandSeedPtr = 0;
    }
}

/* the overlay lines: the overlay's random seed at the start of the last two frames */
DispItem var_dbRandSeedText[1];

DispItem* dbPrintRandSeed(void)
{
    s32* const g = var_dbRandSeedRecord;
    s32 a;
    s32 b;

    if (!(gmGetGameFrame() & 1)) {
        a = gmGetGameFrame();
        b = a ? gmGetGameFrame() - 1 : 0;
    } else {
        a = gmGetGameFrame() - 1;
        b = gmGetGameFrame();
    }
    {
    DispItem* const d = var_dbRandSeedText;
    d->type = 0;
    sprintf(d->content.text, "\\cffff00%5d \\cffffff%8x \\cffff00%5d \\cffffff%8x", a, g[1], b, g[2]);
    d->next = &var_dbRandSeedText[1];
    d->next = NULL;
    }
    return var_dbRandSeedText;
}

void dbClearRandSeedRecord(void) {
    var_dbRandSeedRecord[0] = 0;
    var_dbRandSeedRecord[2] = 0;
    var_dbRandSeedRecord[1] = 0;
}

