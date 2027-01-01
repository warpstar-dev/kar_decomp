#ifndef GAME_GRYAKURECOVERYZONE_H
#define GAME_GRYAKURECOVERYZONE_H

/*
 * Prototypes of the gryakurecoveryzone functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_GObj;
void grYakuRotJumpHill_Create(struct HSD_GObj*, s32, s32); /* 0x800FB5D0 */

struct HSD_GObj;
void grYakuRecoveryZoneAppear_Enter(struct HSD_GObj* gobj);
void grYakuRecoveryZoneReady_Enter(struct HSD_GObj* gobj);
void fn_grYakuRecoveryZoneUsed_Enter(struct HSD_GObj* gobj);

f32 grYakuRecoveryZone_TryRecover(s32 idx, s32 ply, f32 delta);
void gryakurecoveryzone_CreateStageLinkedRecoveryzoneYaku(struct HSD_GObj* ground, s32 data_kind);
void gryakurecoveryzone_InitStageLinkedRecoveryzoneYaku(struct HSD_GObj* gobj, struct HSD_GObj* ground);
s32 fn_gryakurecoveryzone_FindNearestActiveRecoveryzonePos(Vec3* pos, Vec3* out);

struct HSD_GObj;
struct MpColl;
void grYakuContactZone_Touch(struct MpColl* arg, s32 idx);
void gryakurecoveryzone_InitEventRecoveryzoneYaku(struct HSD_GObj* gobj, s32 arg, f32 f);
void grYakuRecoveryZoneAppear_Anim(struct HSD_GObj* gobj);
void fn_grYakuRecoveryZoneUsed_Anim(struct HSD_GObj* gobj);

struct HSD_GObj;
s32 grYakuContactZone_IsTouched(struct HSD_GObj* gobj);
struct EvState;
void gryakurecoveryzone_CreateEventRecoveryzoneYaku(struct EvState* ev, s32 data_kind, s32 arg, f32 f);
struct GroundYaku;
struct MpColl;
void grYakuContactZone_PlayContactFgm(struct GroundYaku* u, struct MpColl* arg);
struct GroundYaku;
struct HSD_GObj;
void grYakuContactZone_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuContactZoneIdle_Enter(struct HSD_GObj* gobj);
void grYakuContactZoneIdle_Coll(struct HSD_GObj* gobj);
void grYakuRotJumpHill_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground, s32 flag);
void grYakuRotJumpHillIdle_Enter(struct HSD_GObj* gobj);
void grYakuRotJumpHillIdle_Anim(struct HSD_GObj* gobj);
void grYakuRotJumpHillReady_Anim(struct HSD_GObj* gobj);
void grYakuRotJumpHillRaise_Anim(struct HSD_GObj* gobj);
void grYakuRotJumpHillUp_Anim(struct HSD_GObj* gobj);
void grYakuRotJumpHillLower_Anim(struct HSD_GObj* gobj);
void grYakuRotJumpHillCtrl_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void fn_grYakuRotJumpHillCtrlIdle_Enter(struct HSD_GObj* gobj);
void grYakuContactZone_InitFgm(struct GroundYaku* u);
void grYakuContactZone_Free(struct HSD_GObj* gobj);
void gryakurotjumphill_FreeTargets(struct HSD_GObj* gobj);
void grYakuRotJumpHillCtrlIdle_Anim(struct HSD_GObj* gobj);

#endif
