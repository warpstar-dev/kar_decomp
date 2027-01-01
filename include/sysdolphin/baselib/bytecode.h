#ifndef SYSDOLPHIN_BASELIB_BYTECODE_H
#define SYSDOLPHIN_BASELIB_BYTECODE_H

/*
 * bytecode (0x8041E6D8-0x80420540; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

float HSD_ByteCodeEval(u8* bytecode, f32* args, s32 nb_args);
f32 bytecode_cos(f32 x);
f32 bytecode_sin(f32 x);

#ifdef __cplusplus
}
#endif

#endif
