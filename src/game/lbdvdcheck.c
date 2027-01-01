#include "types.h"
#include "game/lbdvd.h"

void lbDvdCheckDiskError(void)
{
    if (lbDvdGetNextDiskError() != -1) {
        lbDvdHandleDiskError();
    }
}
