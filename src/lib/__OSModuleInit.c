#include "types.h"
#include "dolphin/os/OSModule.h"
#include "dolphin/os.h"

void __OSModuleInit(void) {
    __OSModuleInfoList.head = __OSModuleInfoList.tail = 0;
    __OSStringTable = 0;
}
