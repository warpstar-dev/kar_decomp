#include "types.h"
#include "game/cmglobal.h"
#include "game/lbarchive.h"
#include "game/cmlib.h"

void cmLoadCommon(void)
{
    u8 buf[8];

    lbLoadArchive((struct HSD_Archive**)buf, "CmCommon.dat", &cmGlobal.param, "cmMainParamCommon",
                     &cmGlobal.anim_table, "cmMainAnimTable", 0);
}
