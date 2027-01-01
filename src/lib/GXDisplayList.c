/* Dolphin SDK GXDisplayList.c (KAR keeps only GXCallDisplayList) */
#include "types.h"

#include "dolphin/gx/__gx.h"


#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gx.h"

#define GX_SET_REG(reg, x, st, end) \
    ((reg) = __rlwimi((reg), (x), 31 - (end), (st), (end)))
#define SET_REG_FIELD2(reg, size, shift, val) \
    ((reg) = __rlwimi((reg), (val), (shift), 32 - (shift) - (size), 31 - (shift)))

void GXCallDisplayList(void* list, u32 nbytes)
{
    if (gx->dirtyState != 0) {
        __GXSetDirtyState();
    }
    if (*(u32*)&gx->vNumNot == 0) {
        __GXSendFlushPrim();
    }
    GX_WRITE_U8(0x40);
    GX_WRITE_U32(list);
    GX_WRITE_U32(nbytes);
}
