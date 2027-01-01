#ifndef _GAME_GRYAKUBREAKICICLE_H_
#define _GAME_GRYAKUBREAKICICLE_H_

/*
 * gryakubreakicicle (0x80104504-0x80104BE0; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct HSD_GObj;
void grYakuBreakIcicle_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuBreakIcicleIdle_Enter(struct HSD_GObj* gobj);

void grYakuBreakIcicle_Create(struct HSD_GObj* ground, s32 data_kind);

struct HSD_GObj;
struct HitDamage;
void grYakuBreakIcicleBroken_Anim(struct HSD_GObj* gobj);
void grYakuBreakIcicleRestore_Anim(struct HSD_GObj* gobj);
void grYakuBreakIcicle_DamageCb(struct HSD_GObj* gobj, struct HitDamage* damage);

/* the kind's coll_func (GroundYakuFuncs), declared before its desc. */
struct MpColl;
struct GrColl;
struct Vec3;
s32 grYakuBreakIcicle_CollFunc(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, struct Vec3* pos);

#endif
