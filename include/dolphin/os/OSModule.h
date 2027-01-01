#ifndef DOLPHIN_OS_OSMODULE_H
#define DOLPHIN_OS_OSMODULE_H

/* Relocatable modules (OSModule.h). The game loads none; __OSModuleInit clears the list. */

#include "types.h"

struct OSModuleInfo;
typedef struct OSModuleQueue {
    struct OSModuleInfo* head;
    struct OSModuleInfo* tail;
} OSModuleQueue;

OSModuleQueue __OSModuleInfoList : 0x800030C8;
void* __OSStringTable : 0x800030D0;

#endif
