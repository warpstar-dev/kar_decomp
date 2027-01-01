#ifndef SYSDOLPHIN_BASELIB_GENERATOR_H
#define SYSDOLPHIN_BASELIB_GENERATOR_H

/*
 * generator (0x80430394-0x80433240; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct HSD_CObj;
struct HSD_Generator;
void psApplyJObjToGenerator(struct HSD_Generator* gen);
f32 generator_cos(f32 x);
f32 generator_sin(f32 x);
void psSetBillboardCamera(struct HSD_CObj* cobj);

u16 psGetNewIDNum(void);
void psRemoveGenerator(void);

#ifdef __cplusplus
}
#endif

#endif
