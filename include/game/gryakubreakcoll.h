#ifndef _GAME_GRYAKUBREAKCOLL_H_
#define _GAME_GRYAKUBREAKCOLL_H_

/*
 * gryakubreakcoll (0x8010757C-0x80108034; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct Vec3;
void gryakubreakcoll_BreakTargetByIndex(struct HSD_GObj* gobj, s32 idx, struct Vec3* axis, s32 ply);
void grYakuBreakCollCoral_Create(struct HSD_GObj* ground, s32 link);
void grYakuBreakCollTree_Create(struct HSD_GObj* ground, s32 link);
void grYakuBreakCollStone_Create(struct HSD_GObj* ground, s32 link);
/* every caller passes (gobj, index) like all yaku creates; the index goes on to grYakuCreate(kind, data_kind) untouched
   in r4 (cf. gryakubreakhpcoll grYakuBreakHpCollDoor_Create) */

void grYakuBreakCollBroken_Anim(struct HSD_GObj* gobj);
struct HSD_GObj;
void grYakuBreakHpColl_Free(struct HSD_GObj* gobj);

#endif
