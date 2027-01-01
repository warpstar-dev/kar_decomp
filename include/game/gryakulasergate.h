#ifndef _GAME_GRYAKULASERGATE_H_
#define _GAME_GRYAKULASERGATE_H_

/*
 * gryakulasergate (0x8010617C-0x801067C4; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
void grYakuLaserGate_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuLaserGateRun_Enter(struct HSD_GObj* gobj);
void grYakuLaserGateCtrl_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuLaserGateCtrlIdle_Enter(struct HSD_GObj* gobj);
void grYakuLaserGateCtrl_Create(struct HSD_GObj* ground, s32 data_kind);
void grYakuLaserGateCtrl_Trigger(struct HSD_GObj* gobj);

void grYakuTimedGate_Create(struct HSD_GObj* ground, s32 data_kind);
void grYakuLaserGate_Create(struct HSD_GObj* ground, s32 data_kind);

void grYakuTimedGate_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuTimedGateWait_Enter(struct HSD_GObj* gobj);

struct HSD_GObj;
/* credits a break of the yaku gobj to player ply (the breakable yaku callers pass their gobj) */
void grYakuIncrementBreakNum(struct HSD_GObj* gobj, s32 ply);
void grYakuLaserGateStop_Anim(struct HSD_GObj* gobj);
void grYakuLaserGateWait_Anim(struct HSD_GObj* gobj);
void fn_grYakuLaserGateRestart_Anim(struct HSD_GObj* gobj);
void grYakuLaserGateCtrlActive_Anim(struct HSD_GObj* gobj);
struct HSD_GObj;
void grYakuTimedGateWait_Anim(struct HSD_GObj* gobj);
void grYakuTimedGateOpen_Anim(struct HSD_GObj* gobj);
struct MpColl;
struct GrColl;
struct Vec3;
s32 grYakuTimedGate_CollFunc(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, struct Vec3* pos); /* kind 56's GroundYakuFuncs.coll_func */

#ifdef __cplusplus
extern "C" {
#endif
s32 grYakuLaserGateCtrl_IsActive(struct HSD_GObj* gobj);
#ifdef __cplusplus
}
#endif

#endif
