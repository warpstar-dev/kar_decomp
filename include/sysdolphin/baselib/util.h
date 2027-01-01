#ifndef _SYSDOLPHIN_BASELIB_UTIL_H_
#define _SYSDOLPHIN_BASELIB_UTIL_H_

#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "msl/float.h"
#include "msl/math_inline.h"

/* sysdolphin/baselib/util.c (lib/util.c): prototypes (refs/melee util.h) */
void HSD_MulColor(GXColor* arg0, GXColor* arg1, GXColor* dest);
extern s32 HSD_Index2PosNrmMtx[10]; /* GX_PNMTX0 .. GX_PNMTX9 by matrix index */
s32 HSD_GetNbBits(u32 c); /* objalloc.c's caller proves a signed result */

/* Not static: HSD_CObjSetRoll reaches it below the inline depth limit, and cobj.c then carries an out-of-line copy. */
inline int vec_normalize_check(Vec3* src, Vec3* dst)
{
    if (!src || !dst) {
        return -1;
    }
    if (fabs(src->x) <= FLT_MIN && fabs(src->y) <= FLT_MIN && fabs(src->z) <= FLT_MIN) {
        return -1;
    }
    PSVECNormalize(src, dst);
    return 0;
}

#endif
