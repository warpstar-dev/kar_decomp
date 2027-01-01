#ifndef _GAME_GRYAKUGONDOLA_H_
#define _GAME_GRYAKUGONDOLA_H_

/*
 * gryakugondola (0x800FE698-0x800FEC74; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_GObj;
struct HSD_GObj;
void grYakuGondolaIdle_Enter(struct HSD_GObj* gobj);
s32 gryakugondola_IsInZone(struct HSD_GObj* gobj, s32 idx);
void gryakugondola_RecordNearestCatchCandidate(struct HSD_GObj* gobj, struct HSD_GObj* userGObj);
s32 gryakugondola_StartRide(struct HSD_GObj* gobj, struct HSD_GObj* p);
void gryakugondola_GetReferencePositionAndVectors(struct HSD_GObj* gobj, Vec3* a, Vec3* b, Vec3* c);
void gryakugondola_ReplaceCurrentUserGobj(struct HSD_GObj* gobj, struct HSD_GObj* oldAppGObj, struct HSD_GObj* userGObj);
void grYakuGondolaCtrl_Create(void* ground, s32 data_kind);
void grYakuGondolaCtrl_Init(struct HSD_GObj* gobj, void* ground); /* grYakuGondolaCtrl_Create forwards its argument (unused here) */
void grYakuGondolaCtrl_Enter(struct HSD_GObj* gobj);

void grYakuGondola_Create(struct HSD_GObj* ground, s32 data_kind);

s32 grYakuRisingCubeCtrl_IsUp(struct HSD_GObj* gobj);
void grYakuRisingCubeCtrl_PlayFgm(struct HSD_GObj* gobj);
void grYakuGondola_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuRisingCubeCtrl_Trigger(struct HSD_GObj* gobj);

struct HSD_GObj;
void grYakuRisingCubeCtrl_Create(struct HSD_GObj* ground, s32 data_kind);
void grYakuRisingCubeCtrl_Enter(struct HSD_GObj* gobj);
void grYakuGondolaIdle_Anim(struct HSD_GObj* gobj);
void grYakuGondolaRide_Anim(struct HSD_GObj* gobj);
void grYakuGondolaRide_Coll(struct HSD_GObj* gobj);
void grYakuGondolaCtrl_UpdateFgm(struct HSD_GObj* gobj);

struct HSD_GObj;
s32 grYakuRisingCube_IsUp(struct HSD_GObj* gobj);
void grYakuRisingCubeCtrl_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);

#endif
