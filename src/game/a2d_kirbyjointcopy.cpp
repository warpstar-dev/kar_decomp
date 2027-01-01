#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/lbairride.h"

extern "C" void KirbyJointAnim_CopyTreeSRT(HSD_JObj* a, HSD_JObj* b)
{
    HSD_JObj* ca;
    HSD_JObj* cb;
    if (a != NULL && b != NULL) {
        lbCopyJObjSRT(b, a);
        if (!(b->flags & 0x1000)) {
            for (ca = a->child, cb = b->child; cb != NULL; ca = ca->next, cb = cb->next) {
                KirbyJointAnim_CopyTreeSRT(ca, cb);
            }
        }
    }
}
