/* target_options.c: MetroTRK target_options.c (GetUseSerialIO, SetUseSerialIO) */
#include "types.h"
#include "dolphin/trk.h"

static u8 bUseSerialIO;

void SetUseSerialIO(u8 v) {
    bUseSerialIO = v;
}

u8 GetUseSerialIO(void) {
    return bUseSerialIO;
}
