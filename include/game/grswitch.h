#ifndef GAME_GRSWITCH_H
#define GAME_GRSWITCH_H

/* grswitch.c (0x800E853C..0x800E8970): the switch zones, GrGlobal.switchAll (types in game/grglobal.h). */

#include "types.h"
#include "game/grglobal.h"

struct HSD_GObj;

void grInitSwitchZone(GrGlobal* gp);
void grSetSwitchZoneFuncs(GrGlobal* gp, GrSwitchFunc* funcs, s32 funcNum);
void grSetSwitchZoneGObj(GrGlobal* gp, struct HSD_GObj* gobj, s32 refId);
void grSwitchTrigger(struct HSD_GObj* gobj, s32 idx);
void grUpdateSwitchZones(GrGlobal* gp);

/* the stages' switch-zone functions (grXxx1_SwitchFuncs rows) */
void grZeroyon1_TriggerRisingCubeFirst(struct HSD_GObj* gobj, s32 idx);
void grZeroyon1_TriggerRisingCubeSecond(struct HSD_GObj* gobj, s32 idx);
void grDedede1_TriggerRisingCubeCtrl(struct HSD_GObj* gobj, s32 idx);
void grDesert1_TriggerInvisibleBall(struct HSD_GObj* gobj, s32 idx);
void grCheck2_TriggerRisingCube(struct HSD_GObj* gobj, s32 idx);
void grDesert1_TriggerPillarCtrl(struct HSD_GObj* gobj, s32 idx);

#endif
