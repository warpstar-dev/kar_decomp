#include "types.h"

#include "dolphin/mtxtypes.h"

#include "dolphin/gxcolor.h"

#include "sysdolphin/baselib/debug.h"

#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/util.h"

Mtx HSD_IdentityMtx = {
    { 1.0F, 0.0F, 0.0F, 0.0F },
    { 0.0F, 1.0F, 0.0F, 0.0F },
    { 0.0F, 0.0F, 1.0F, 0.0F },
};

s32 HSD_Index2PosNrmMtx[10] = { 0, 3, 6, 9, 12, 15, 18, 21, 24, 27 };

void HSD_MulColor(GXColor* arg0, GXColor* arg1, GXColor* dest)
{
    dest->r = (arg0->r * arg1->r) / 255U;
    dest->g = (arg0->g * arg1->g) / 255U;
    dest->b = (arg0->b * arg1->b) / 255U;
    dest->a = (arg0->a * arg1->a) / 255U;
}

s32 HSD_GetNbBits(u32 c)
{
    int ret = 0;
    int i;

    for (i = 0; i < 32; i++) {
        if (c & (1 << i)) {
            ret++;
        }
    }
    return ret;
}
