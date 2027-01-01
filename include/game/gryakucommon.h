#ifndef _GAME_GRYAKUCOMMON_H_
#define _GAME_GRYAKUCOMMON_H_

/*
 * gryakucommon (0x800F87E4-0x800F8854; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_JObj;
struct GroundYaku;
struct HSD_JObj* gryakucommon_GetJobjByAnchorScope(struct GroundYaku* gyp, s32 idx, s32 kind);

struct HSD_GObj;
void gryakucommon_SyncJobjToEventposMatrix(struct HSD_GObj* gobj, s32 id, s32 flag, f32 height, f32 scale);
struct GrKeyTbl;
s32 gryakucommon_LookupKeyTbl(struct GrKeyTbl* l, s32 key);

#endif
