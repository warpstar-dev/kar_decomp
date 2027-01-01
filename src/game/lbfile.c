#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "game/lbarchive.h"
#include "dolphin/dvd.h"
#include "game/gmglobal.h"
#include "game/lbfile.h"
#include "game/lbdvd.h"

/* devcom.h: the destination and the callback argument are u32 there; the pointers are passed as they are here */
extern void HSD_DevComRequest(s32 file, void* src, void* dest, u32 size, s32 type, s32 pri, void* cb, void* args);
char lbfile_path_buffer[0x20];
s32 cancel;

static void lbfile_AsyncDoneCallback(s32 a, void* b, s32 c, s32 cancelflag)
{
    if (cancelflag != 0) {
        __assert("lbfile.c", 0x4F, "!cancelflag");
    }
    cancel = 1;
}

#pragma push
#pragma dont_inline on
static s32 discIsDone(void)
{
    lbDvdCheckDiskError();
    return cancel;
}
#pragma pop

static inline void waitForDisc(void)
{
    do {
    } while (!discIsDone());
}

char* lbfile_BuildLocalizedFilename(char* name)
{
    char* src = name;
    int i = 0;

    while (*src != 0 && *src != '.' && *src != '_') {
        if (i > 0x1C) {
            OSReport("Error : file name too long %s.", name);
            __assert("lbfile.c", 0xAA, "NULL");
        }
        lbfile_path_buffer[i++] = *src++;
    }
    if (*src != 0 && src[1] != 0) {
        strcpy(lbfile_path_buffer, name);
    } else if (*src == '.') {
        lbfile_path_buffer[i++] = '.';
        switch (gmGetDist()) {
        case 0:
            strcpy(lbfile_path_buffer + i, "dat");
            break;
        case 1:
            strcpy(lbfile_path_buffer + i, "dat");
            break;
        default:
            strcpy(lbfile_path_buffer + i, "dat");
            break;
        }
    } else if (*src == '_') {
        lbfile_path_buffer[i++] = '.';
        switch (gmGetLanguage()) {
        case 0:
            strcpy(lbfile_path_buffer + i, "dat");
            break;
        case 1:
            strcpy(lbfile_path_buffer + i, "dat");
            break;
        default:
            strcpy(lbfile_path_buffer + i, "dat");
            break;
        }
    } else {
        lbfile_path_buffer[i++] = '.';
        strcpy(lbfile_path_buffer + i, "dat");
    }
    return lbfile_path_buffer;
}

u32 lbfile_PathExists(char* name)
{
    return DVDConvertPathToEntrynum(lbfile_BuildLocalizedFilename(name)) != -1;
}

u32 lbfile_GetSizeByEntrynum(s32 entry)
{
    DVDFileInfo fi;
    u32 len;
    s32 intr = (s32)OSDisableInterrupts();

    if (DVDFastOpen(entry, &fi) == 0) {
        OSReport("Cannot open file no=%d.", entry);
        __assert("lbfile.c", 0x126, "0");
    }
    len = fi.length;
    DVDClose(&fi);
    (s32)OSRestoreInterrupts(intr);
    return len;
}

u32 lbfile_GetSizeByPath(char* name)
{
    char* path = lbfile_BuildLocalizedFilename(name);
    s32 entry_num = DVDConvertPathToEntrynum(path);

    if (entry_num == -1) {
        OSReport("file isn't exist %s = %d\n", path, entry_num);
        __assert("lbfile.c", 0x13C, "entry_num != -1");
    }
    return lbfile_GetSizeByEntrynum(entry_num);
}

void lbfile_CopyARAMToDRAM(void* src, void* dst, u32 size, s32 f)
{
    cancel = 0;
    HSD_DevComRequest(0, src, dst, size, 0x19, f, lbfile_AsyncDoneCallback, NULL);
    waitForDisc();
}

void lbfile_ReadEntrynumAsync(s32 entry, void* dst, u32* sizep, s32 f, void* cb, void* arg)
{
    *sizep = lbfile_GetSizeByEntrynum(entry);
    HSD_DevComRequest(entry, 0, dst, (*sizep + 0x1F) & ~0x1F, (u32)dst >= 0x80000000 ? 0x21 : 0x23, f, cb, arg);
}

static inline void loadByName(char* name, void* dst, u32* sizep, void* cb, void* arg)
{
    char* path = lbfile_BuildLocalizedFilename(name);
    s32 entry_num = DVDConvertPathToEntrynum(path);

    if (entry_num == -1) {
        OSReport("file isn't exist %s = %d\n", path, entry_num);
        __assert("lbfile.c", 0x18A, "entry_num != -1");
    }
    lbfile_ReadEntrynumAsync(entry_num, dst, sizep, 1, cb, arg);
}

void lbfile_LoadSync(char* name, void* dst, u32* sizep)
{
    cancel = 0;
    loadByName(name, dst, sizep, lbfile_AsyncDoneCallback, NULL);
    waitForDisc();
}
