#include "types.h"
#include "game/fl_dvd.h"
#include "dolphin/dvd.h"
#include "game/lbdvd.h"
#include "game/heap.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"

/* DVDData's read callback: the file's user data is the DVDData */
void FL_DVDData_OnLoaded(s32 result, DVDFileInfo* file) {
    ((DVDData*)file->cb.userData)->loaded = 1;
}

FL_DVDFileInfo::FL_DVDFileInfo(const char* path)
{
    entrynum = DVDConvertPathToEntrynum(path);
    preloaded = (u8*)lbDvd_GetPreloadedArchive(entrynum);
    Open(entrynum);
}

FL_DVDFileInfo::~FL_DVDFileInfo()
{
    Close();
}

/* DVDFastOpen of the file's entrynum */
s32 FL_DVDFileInfo::Open(s32 entry)
{
    return DVDFastOpen(entry, &info);
}

void FL_DVDFileInfo::Close()
{
    DVDClose(&info);
}

s32 FL_DVDFileInfo::Read(void* dst, s32 len, s32 off, DVDCallback cb)
{
    if (preloaded != NULL) {
        if (dst != preloaded) {
            memcpy(dst, preloaded + off, len);
            if (cb != NULL) {
                cb(len, &info);
            }
            OSReport("[FL_DVDFileInfo] Preload Warning ! entrynum:%d 's memory was already alloc!\n", entrynum);
        }
        return len;
    }
    if (cb != NULL) {
        return DVDReadAsyncPrio(&info, dst, len, off, cb, 2);
    }
    return DVDReadPrio(&info, dst, len, off, 2);
}

s32 FL_DVDFileInfo::GetLength()
{
    if (preloaded != NULL) {
        return lbDvd_GetPreloadedFileSize(entrynum);
    }
    return info.length;
}

void FL_DVDFileInfo::SetUserData(void* user, void* unused) {
    info.cb.userData = user;
}
