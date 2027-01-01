#include "types.h"
#include "dolphin/os.h"
#include "dolphin/ax.h"




#define AX_PRIORITY_STACKS 32




char* __AXVersion = "<< Dolphin SDK - AX\trelease build: Mar 11 2003 11:19:39 (0x2301) >>";

void AXInit(void)
{
    OSRegisterVersion(__AXVersion);
    __AXAllocInit();
    __AXVPBInit();
    __AXSPBInit();
    __AXAuxInit();
    __AXClInit();
    __AXOutInit();
}
