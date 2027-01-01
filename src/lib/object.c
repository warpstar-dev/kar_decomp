#include "types.h"
#include "sysdolphin/baselib/object.h"

HSD_ObjInfo hsdObj = { ObjInfoInit };

void ObjInfoInit(void)
{
    hsdInitClassInfo(&hsdObj.parent, &hsdClass, "sysdolphin_base_library", "hsd_obj", 0x3C, 8);
}
