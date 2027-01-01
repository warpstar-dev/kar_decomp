#include "types.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "dolphin/exi.h"
#include "dolphin/card.h"
#include "dolphin/dsp.h"
#include "msl/string.h"
#include "dolphin/os/OSThread.h"

u32 __OSBusClock : 0x800000F8;

#define OS_TIMER_CLOCK (__OSBusClock / 4)
#define OSTicksToSeconds(ticks) ((ticks) / OS_TIMER_CLOCK)

s32 CARDRenameAsync(s32 chan, const char* oldName, const char* newName,
                    CARDCallback callback)
{
    CARDControl* card;
    CARDDir* dir;
    CARDDir* ent;
    s32 result;
    int fileNo;
    int newNo;
    int oldNo;

    if (oldName[0] == 0xFF || newName[0] == 0xFF || oldName[0] == 0 || newName[0] == 0) {
        return CARD_RESULT_FATAL_ERROR;
    }
    if (CARD_FILENAME_MAX < (u32) strlen(oldName) ||
        CARD_FILENAME_MAX < (u32) strlen(newName))
    {
        return CARD_RESULT_NAMETOOLONG;
    }
    result = __CARDGetControlBlock(chan, &card);
    if (result < 0) {
        return result;
    }
    newNo = oldNo = -1;
    dir = __CARDGetDirBlock(card);
    for (fileNo = 0; fileNo < CARD_MAX_FILE; fileNo++) {
        ent = &dir[fileNo];
        if (ent->gameName[0] == 0xFF) {
            continue;
        }

        if (memcmp(ent->gameName, card->diskID->gameName,
                   sizeof(ent->gameName)) != 0 ||
            memcmp(ent->company, card->diskID->company,
                   sizeof(ent->company)) != 0)
        {
            continue;
        }

        if (__CARDCompareFileName(ent, oldName)) {
            oldNo = fileNo;
        }
        if (__CARDCompareFileName(ent, newName)) {
            newNo = fileNo;
        }
    }

    if (oldNo == -1) {
        return __CARDPutControlBlock(card, CARD_RESULT_NOFILE);
    }
    if (newNo != -1) {
        return __CARDPutControlBlock(card, CARD_RESULT_EXIST);
    }

    ent = &dir[oldNo];
    result = __CARDAccess(card, ent);
    if (result < 0) {
        return __CARDPutControlBlock(card, result);
    }

    strncpy((char*) ent->fileName, newName, CARD_FILENAME_MAX);
    ent->time = (u32) OSTicksToSeconds(OSGetTime());

    result = __CARDUpdateDir(chan, callback);
    if (result < 0) {
        __CARDPutControlBlock(card, result);
    }

    return result;
}

s32 CARDRename(s32 chan, char* oldName, char* newName)
{
    s32 result = CARDRenameAsync(chan, oldName, newName, __CARDSyncCallback);

    if (result < 0) {
        return result;
    }
    return __CARDSync(chan);
}
