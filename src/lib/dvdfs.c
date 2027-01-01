#include "types.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/os/OSBootInfo.h"
#include "msl/ctype.h"



#define OS_BUS_CLOCK (*(u32*)0x800000F8)
#define OS_TIMER_CLOCK (OS_BUS_CLOCK / 4)
#define OSSecondsToTicks(sec) ((sec) * OS_TIMER_CLOCK)
#define OSMillisecondsToTicks(msec) ((msec) * (OS_TIMER_CLOCK / 1000))
#define OSMicrosecondsToTicks(usec) (((usec) * (OS_TIMER_CLOCK / 125000)) / 8)

volatile u32 __DIRegs[16] : 0xCC006000;
volatile u32 __PIRegs[16] : 0xCC003000;



#define OSPhysicalToCached(paddr) ((void*) ((u32)(paddr) + 0x80000000))

struct FSTEntry {
    u32 isDirAndStringOff;
    u32 parentOrPosition;
    u32 nextEntryOrLength;
};


/*DATA*/
static OSBootInfo* BootInfo;
static struct FSTEntry* FstStart;
static char* FstStringStart;
static u32 MaxEntryNum;
static u32 currentDirectory;
OSThreadQueue __DVDThreadQueue;
u32 __DVDLongFileNameFlag;
/*ENDDATA*/

void __DVDFSInit(void)
{
    BootInfo = (OSBootInfo*) OSPhysicalToCached(0);
    FstStart = BootInfo->FSTLocation;
    if (FstStart) {
        MaxEntryNum = FstStart->nextEntryOrLength;
        FstStringStart = (char*) FstStart + (MaxEntryNum * 0xC);
    }
}

#define entryIsDir(i)                                                         \
    (((FstStart[i].isDirAndStringOff & 0xff000000) == 0) ? FALSE : TRUE)
#define stringOff(i) (FstStart[i].isDirAndStringOff & ~0xff000000)
#define parentDir(i) (FstStart[i].parentOrPosition)
#define nextDir(i) (FstStart[i].nextEntryOrLength)
#define filePosition(i) (FstStart[i].parentOrPosition)
#define fileLength(i) (FstStart[i].nextEntryOrLength)

static inline BOOL isSame(const char* path, const char* string)
{
    while (*string != '\0') {
        if (tolower(*path++) != tolower(*string++)) {
            return FALSE;
        }
    }

    if ((*path == '/') || (*path == '\0')) {
        return TRUE;
    }

    return FALSE;
}

s32 DVDConvertPathToEntrynum(const char* pathPtr)
{
    const char* ptr;
    char* stringPtr;
    BOOL isDir;
    u32 length;
    u32 dirLookAt;
    u32 i;
    const char* origPathPtr = pathPtr;
    const char* extentionStart;
    BOOL illegal;
    BOOL extention;

    dirLookAt = currentDirectory;

    while (1) {
        if (*pathPtr == '\0') {
            return (s32) dirLookAt;
        } else if (*pathPtr == '/') {
            dirLookAt = 0;
            pathPtr++;
            continue;
        } else if (*pathPtr == '.') {
            if (*(pathPtr + 1) == '.') {
                if (*(pathPtr + 2) == '/') {
                    dirLookAt = parentDir(dirLookAt);
                    pathPtr += 3;
                    continue;
                } else if (*(pathPtr + 2) == '\0') {
                    return (s32) parentDir(dirLookAt);
                }
            } else if (*(pathPtr + 1) == '/') {
                pathPtr += 2;
                continue;
            } else if (*(pathPtr + 1) == '\0') {
                return (s32) dirLookAt;
            }
        }

        if (__DVDLongFileNameFlag == 0) {
            extention = FALSE;
            illegal = FALSE;

            for (ptr = pathPtr; (*ptr != '\0') && (*ptr != '/'); ptr++) {
                if (*ptr == '.') {
                    if ((ptr - pathPtr > 8) || (extention == TRUE)) {
                        illegal = TRUE;
                        break;
                    }
                    extention = TRUE;
                    extentionStart = ptr + 1;

                } else if (*ptr == ' ') {
                    illegal = TRUE;
                }
            }

            if ((extention == TRUE) && (ptr - extentionStart > 3)) {
                illegal = TRUE;
            }

            if (illegal) {
                OSPanic("dvdfs.c", 379,
                        "DVDConvertEntrynumToPath(possibly DVDOpen or "
                        "DVDChangeDir or DVDOpenDir): "
                        "specified directory or file (%s) doesn't match "
                        "standard 8.3 format. This is a "
                        "temporary restriction and will be removed soon\n",
                        origPathPtr);
            }
        } else {
            for (ptr = pathPtr; (*ptr != '\0') && (*ptr != '/'); ptr++);
        }

        isDir = (*ptr == '\0') ? FALSE : TRUE;
        length = (u32) (ptr - pathPtr);

        ptr = pathPtr;

        for (i = dirLookAt + 1; i < nextDir(dirLookAt);
             i = entryIsDir(i) ? nextDir(i) : (i + 1))
        {
            if ((entryIsDir(i) == FALSE) && (isDir == TRUE)) {
                continue;
            }

            stringPtr = FstStringStart + stringOff(i);

            if (isSame(ptr, stringPtr) == TRUE) {
                goto next_hier;
            }
        }

        return -1;

    next_hier:
        if (!isDir) {
            return (s32) i;
        }

        dirLookAt = i;
        pathPtr += length + 1;
    }
}

BOOL DVDFastOpen(s32 entrynum, DVDFileInfo* fileInfo)
{
    if ((entrynum < 0) || (entrynum >= MaxEntryNum) || entryIsDir(entrynum)) {
        return FALSE;
    }

    fileInfo->startAddr = filePosition(entrynum);
    fileInfo->length = fileLength(entrynum);
    fileInfo->callback = (DVDCallback) NULL;
    fileInfo->cb.state = 0;

    return TRUE;
}

BOOL DVDOpen(char* fileName, DVDFileInfo* fileInfo)
{
    s32 entry;
    char currentDir[128];

    entry = DVDConvertPathToEntrynum(fileName);

    if (0 > entry) {
        DVDGetCurrentDir(currentDir, 128);
        OSReport("Warning: DVDOpen(): file '%s' was not found under %s.\n",
                 fileName, currentDir);
        return FALSE;
    }

    if (entryIsDir(entry)) {
        return FALSE;
    }

    fileInfo->startAddr = filePosition(entry);
    fileInfo->length = fileLength(entry);
    fileInfo->callback = (DVDCallback) NULL;
    fileInfo->cb.state = 0;

    return TRUE;
}

BOOL DVDClose(DVDFileInfo* fileInfo)
{
    DVDCancel(&(fileInfo->cb));
    return TRUE;
}

static inline u32 myStrncpy(char* dest, char* src, u32 maxlen)
{
    u32 i = maxlen;

    while ((i > 0) && (*src != 0)) {
        *dest++ = *src++;
        i--;
    }

    return (maxlen - i);
}

static u32 entryToPath(u32 entry, char* path, u32 maxlen)
{
    char* name;
    u32 loc;

    if (entry == 0) {
        return 0;
    }

    name = FstStringStart + stringOff(entry);

    loc = entryToPath(parentDir(entry), path, maxlen);

    if (loc == maxlen) {
        return loc;
    }

    *(path + loc++) = '/';

    loc += myStrncpy(path + loc, name, maxlen - loc);

    return loc;
}

static inline BOOL DVDConvertEntrynumToPath(s32 entrynum, char* path, u32 maxlen)
{
    u32 loc;

    loc = entryToPath((u32) entrynum, path, maxlen);

    if (loc == maxlen) {
        path[maxlen - 1] = '\0';
        return FALSE;
    }

    if (entryIsDir(entrynum)) {
        if (loc == maxlen - 1) {
            path[loc] = '\0';
            return FALSE;
        }

        path[loc++] = '/';
    }

    path[loc] = '\0';
    return TRUE;
}

BOOL DVDGetCurrentDir(char* path, u32 maxlen)
{
    return DVDConvertEntrynumToPath((s32) currentDirectory, path, maxlen);
}

static void cbForReadAsync(s32 result, DVDCommandBlock* block);
BOOL DVDReadAsyncPrio(DVDFileInfo* fileInfo, void* addr, s32 length,
                      s32 offset, DVDCallback callback, s32 prio)
{
    if (!((0 <= offset) && (offset < fileInfo->length))) {
        OSPanic("dvdfs.c", 742,
                "DVDReadAsync(): specified area is out of the file  ");
    }

    if (!((0 <= offset + length) &&
          (offset + length < fileInfo->length + 32)))
    {
        OSPanic("dvdfs.c", 748,
                "DVDReadAsync(): specified area is out of the file  ");
    }

    fileInfo->callback = callback;
    DVDReadAbsAsyncPrio(&(fileInfo->cb), addr, length,
                        (s32) (fileInfo->startAddr + offset), cbForReadAsync,
                        prio);

    return TRUE;
}

static void cbForReadAsync(s32 result, DVDCommandBlock* block)
{
    DVDFileInfo* fileInfo;

    fileInfo = (DVDFileInfo*) block;
    if (fileInfo->callback) {
        (fileInfo->callback)(result, fileInfo);
    }
}


static void cbForReadSync(s32 result, DVDCommandBlock* block);
s32 DVDReadPrio(DVDFileInfo* fileInfo, void* addr, s32 length,
                 s32 offset, s32 prio)
{
    BOOL result;
    DVDCommandBlock* block;
    s32 state;
    BOOL enabled;
    s32 retVal;

    if (!((0 <= offset) && (offset < fileInfo->length))) {
        OSPanic("dvdfs.c", 0x32C,
                "DVDRead(): specified area is out of the file  ");
    }

    if (!((0 <= offset + length) &&
          (offset + length < fileInfo->length + 32)))
    {
        OSPanic("dvdfs.c", 0x332,
                "DVDRead(): specified area is out of the file  ");
    }

    block = &fileInfo->cb;
    result =
        DVDReadAbsAsyncPrio(block, addr, length, fileInfo->startAddr + offset,
                            cbForReadSync, prio);
    if (result == 0) {
        return -1;
    }
    enabled = OSDisableInterrupts();

    while (1) {
        state = ((volatile DVDCommandBlock*) block)->state;
        if (state == 0) {
            retVal = (s32) block->transferredSize;
            break;
        } else if (state == -1) {
            retVal = -1;
            break;
        } else if (state == 10) {
            retVal = -3;
            break;
        }
        OSSleepThread(&__DVDThreadQueue);
    }
    OSRestoreInterrupts(enabled);
    return retVal;
}

static void cbForReadSync(s32 result, DVDCommandBlock* block)
{
    OSWakeupThread(&__DVDThreadQueue);
}

void defaultOptionalCommandChecker(DVDCommandBlock* block, DVDLowCallback cb)
{
}
