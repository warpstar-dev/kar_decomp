#ifndef _GAME_GRYAKUPILLAR_H_
#define _GAME_GRYAKUPILLAR_H_

/*
 * gryakupillar (0x80100964-0x801012C8; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct HSD_GObj;
void grYakuPillarIdle_Enter(struct HSD_GObj* gobj);
void grYakuPillarCtrl_Create(struct HSD_GObj* gobj, s32 data_kind);
void grYakuPillarCtrl_Trigger(struct HSD_GObj* gobj, struct HSD_GObj* vcGObj);

void grYakuPillar_Create(struct HSD_GObj* gobj, s32 data_kind);

void grYakuPillar_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuPillarCtrl_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuPillarCtrl_Enter(struct HSD_GObj* gobj);

struct HSD_GObj;
void grYakuPillarIdle_Anim(struct HSD_GObj* gobj);
void fn_grYakuPillarRiseStart_Anim(struct HSD_GObj* gobj);
void grYakuPillarRise_Anim(struct HSD_GObj* gobj);
void grYakuPillarReturn_Anim(struct HSD_GObj* gobj);
void fn_grYakuIcePillar_Create(struct HSD_GObj* gobj, s32 data_kind);
struct HSD_GObj;
struct HitDamage;
void fn_grYakuIcePillar_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void fn_grYakuIcePillarReturn_Enter(struct HSD_GObj* gobj);
void fn_grYakuIcePillarDrop_Anim(struct HSD_GObj* gobj);
void fn_grYakuIcePillarGone_Anim(struct HSD_GObj* gobj);
void fn_grYakuIcePillarReturn_Anim(struct HSD_GObj* gobj);
void fn_grYakuIcePillar_DamageCb(struct HSD_GObj* gobj, struct HitDamage* hit);

#endif
