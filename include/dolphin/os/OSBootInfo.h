#ifndef _DOLPHIN_OS_OSBOOTINFO_H_
#define _DOLPHIN_OS_OSBOOTINFO_H_

/* Dolphin SDK OSBootInfo (SDK OSBootInfo.h / os.h): the boot info structure at 0x80000000. */

#include "dolphin/dvd.h"

typedef struct OSBootInfo {
    DVDDiskID DVDDiskID;
    u32 magic;
    u32 version;
    u32 memorySize;
    u32 consoleType;
    void* arenaLo;
    void* arenaHi;
    void* FSTLocation;
    u32 FSTMaxLength;
} OSBootInfo;

#endif
