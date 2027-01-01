#ifndef _GAME_GRYAKUCANNON_H_
#define _GAME_GRYAKUCANNON_H_

/*
 * gryakucannon (0x800FEE00-0x800FF50C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_AnimJoint;

struct HSD_GObj;
void grYakuCannonIdle_Enter(struct HSD_GObj* gobj);
void gryakucannon_GetReferencePositionAndVectors(struct HSD_GObj* gobj, Vec3* pos, Vec3* a, Vec3* b);
void gryakucannon_GetLaunchAnimJoint(struct HSD_GObj* gobj, struct HSD_AnimJoint** out);
void gryakucannon_ReplaceQueuedUserGobj(struct HSD_GObj* gobj, struct HSD_GObj* old, struct HSD_GObj* new);

void grYakuCannon_Create(void* ground, s32 data_kind);

void grYakuCannon_Init(struct HSD_GObj* gobj);

struct HSD_GObj;
void grYakuCannonIdle_Anim(struct HSD_GObj* gobj);
void grYakuCannonReload_Anim(struct HSD_GObj* gobj);
s32 gryakucannon_EnqueueUser(struct HSD_GObj* gobj, struct HSD_GObj* user);

#endif
