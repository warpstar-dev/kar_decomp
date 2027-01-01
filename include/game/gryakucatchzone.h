#ifndef _GAME_GRYAKUCATCHZONE_H_
#define _GAME_GRYAKUCATCHZONE_H_

/*
 * gryakucatchzone (0x800FA3C0-0x800FA610; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct HSD_GObj* fn_gryakucatchzone_FindCatchTargetForPlayer(s32 idx, struct HSD_GObj* arg);
s32 fn_gryakucatchzone_GetTargetYakuKind(s32 idx);

void grYakuCatchZone_Create(struct HSD_GObj* ground, s32 data_kind);

void grYakuCatchZone_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);

void fn_grYakuReleaseZone_Create(struct HSD_GObj* ground, s32 data_kind);
void grYakuContactZone_Create(struct HSD_GObj* ground, s32 data_kind);
struct HSD_GObj;
void fn_grYakuReleaseZone_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void fn_grYakuReleaseZone_Enter(struct HSD_GObj* gobj);

#endif
