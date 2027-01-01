#include "types.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"

static u32 ErrorTable[18] = {
    0x000000, 0x023A00, 0x062800, 0x030200, 0x031100, 0x052000,
    0x052001, 0x052100, 0x052400, 0x052401, 0x052402, 0x0B5A01,
    0x056300, 0x020401, 0x020400, 0x040800, 0x100007, 0x000000,
};

static u8 ErrorCode2Num(u32 errorCode)
{
    u32 i;

    for (i = 0; i < 18; i++) {
        if (errorCode == ErrorTable[i]) {
            return i;
        }
    }
    if (errorCode >= 0x100000 && errorCode <= 0x100008) {
        return 17;
    }
    return 29;
}

static inline u8 Convert(u32 error)
{
    u32 statusCode;
    u32 errorCode;
    u8 errorNum;

    if (error == 0x01234567) {
        return 255;
    }
    if (error == 0x01234568) {
        return 254;
    }
    statusCode = (error & 0xFF000000) >> 24;
    errorCode = error & 0x00FFFFFF;
    errorNum = ErrorCode2Num(errorCode);
    if (statusCode >= 6) {
        statusCode = 6;
    }
    return statusCode * 30 + errorNum;
}

void __DVDStoreErrorCode(u32 error)
{
    OSSramEx* sram;
    u8 num;

    num = Convert(error);
    sram = __OSLockSramEx();
    sram->dvdErrorCode = num;
    __OSUnlockSramEx(TRUE);
}
