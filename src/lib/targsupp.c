#include "types.h"
#include "dolphin/trk.h"

asm u8 TRKAccessFile(register u8 command, register u32 file_handle, register u32* length, register u8* buffer)
{
    nofralloc
    twi 31, r0, 0x0
    blr
}

asm void TRKOpenFile(void)
{
    nofralloc
    twi 31, r0, 0x0
    blr
}

asm void TRKCloseFile(void)
{
    nofralloc
    twi 31, r0, 0x0
    blr
}

asm void TRKPositionFile(void)
{
    nofralloc
    twi 31, r0, 0x0
    blr
}
