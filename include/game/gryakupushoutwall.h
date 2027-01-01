#ifndef _GAME_GRYAKUPUSHOUTWALL_H_
#define _GAME_GRYAKUPUSHOUTWALL_H_

/*
 * gryakupushoutwall (0x800FF5CC-0x801001BC; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
void grYakuPushOutWallCtrl_Create(struct HSD_GObj* ground, s32 data_kind);
void grYakuPushOutWallCtrl_Trigger(struct HSD_GObj* gobj);

void grYakuPushOutWall_Create(struct HSD_GObj* ground, s32 data_kind);

void grYakuPushOutWall_Trigger(struct HSD_GObj* gobj);
void grYakuPushOutWall_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuPushOutWallIdle_Enter(struct HSD_GObj* gobj);
void grYakuPushOutWallCtrl_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuPushOutWallCtrl_Enter(struct HSD_GObj* gobj);

struct HSD_GObj;
void grYakuPushOutWallWait_Anim(struct HSD_GObj* gobj);
void grYakuPushOutWallReturn_Anim(struct HSD_GObj* gobj);
void grYakuPushOutWallIdle_Anim(struct HSD_GObj* gobj);
void grYakuPushOutWallPush_Anim(struct HSD_GObj* gobj);
void grYakuPushOutWallCtrl_Anim(struct HSD_GObj* gobj);

#endif
