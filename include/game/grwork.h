#ifndef GAME_GRWORK_H
#define GAME_GRWORK_H

/*
 * The ground yaku ("yakumono" = stage gimmick) object: the user_data of every yaku GObj.
 * grYakuCreate (gryaku.c) creates the GObj (class 0xF), takes the object
 * from the HSD_ObjAlloc pool gryaku_userdata_objalloc_data (grInit: 0x190-byte entries), attaches it as
 * user data kind 0xE, counts gp->yaku_num up and seeds it through grYakuInitData(gobj, kind, data).
 * HAL's asserts call the pointer `gyp` ("gyp->kind == Gr_YakuKind_LaserGate",
 * "gyp->scale == Gr_DefaultScale", "0 <= fgmId && fgmId < gyp->fgm.idDataNum",
 * "gyp->lc.gondola.userGObj", "gyp->lc.cannon.userInfo[i].gobj",
 * "gyp->lc.breakFloor.currentAnim >= 1 ..."); refs/kar_wj's per-kind `Yaku` views agree on
 * the owner GObj at 0, kind at 4, the per-kind data at 8, the fgm entry at 0x118 and the
 * per-kind work at 0x130. Names come from those strings; the rest are xNNN offset names.
 *
 * The yaku data (the stage file's per-yaku description, gp->data->yaku lists them:
 * "0 <= data_kind && data_kind < grGetYakuDataNum(gp)") is GroundYakuData below: word 0 is the
 * module's own parameter block (gyp->data->param.<module>).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/grparts.h"
#include "game/grcolltypes.h"
#include "game/graudio.h"
#include "game/grdispbbox.h"
#include "game/lbcolanim.h"
#include "game/lbarealight.h"

struct HSD_GObj;
struct HSD_JObj;
struct GroundYakuData;
struct GrCollJoint;
struct GrFgmParam;
struct GrCollZone;
struct HitObject;
struct HitDamage; /* game/hitcoll.h */

/* GroundYakuFgm (the 0x14-byte fgm entry) and GroundYakuFgmId live in game/graudio.h: GrGlobal holds the map / zone ones */

/*
 * GroundYaku.lc: the per-module work at 0x130. HAL names it per source file: the asserts read
 * "gyp->lc.gondola.userGObj" (gryakugondola.c), "gyp->lc.cannon.userInfo[i].gobj" (gryakucannon.c) and
 * "gyp->lc.breakFloor.currentAnim" (gryakubreakfloor.c), so there is one member per gryaku*.c module,
 * named after the file. The module ranges are refs/kar_wj's splits, checked against the DOL
 * (the kind's create function, its callback record, the per-TU .sdata2 float pool and .data
 * block): kar_wj is off at several kinds. Kinds 22/23 are gryakubreakhouse.c (kar_wj: breakrock), kind 40 is
 * gryakubreakrock.c (kar_wj: pillar); kinds 41/42 sit in gryakurotjumphill.c (kar_wj: recoveryzone; lc.rotJumpHillKind41/42)
 * while kind 21
 * (lc.kind21 below), kind 39 (lc.pillarKind39) and kind 59 (lc.breakFloorKind59) are TUs of their own that
 * assert nothing, so HAL's file names for them are unknown; those members keep kar_wj's module names.
 * Members keep their block offset (xNNN) unless an assert names them.
 * The first member of the modules with a coll_joint is the yaku's collision joint (game/grglobal.h GrCollJoint): the
 * init functions store grcoll_FindJoint(&gp->coll, gp->partsAll.parts[param->joint_index].jobj), set its param to the
 * owner GObj (the point panel and point target also its type (0x8C) to 6), and grcoll_SetJointColl(coll_joint, on)
 * toggles it. The zone modules start with the GrCollZone (grcoll_FindZone) instead, its voidPtr = the owner GObj.
 */

/* gryakucannon.c: one rider held by the cannon ("gyp->lc.cannon.userInfo[i].gobj"); a ring of 10
 * entries, head/tail the read/write indices (grYakuCannonIdle_Anim counts timer down and fires gobj) */
typedef struct GroundYakuCannonUser {
    struct HSD_GObj* gobj;
    s32 timer;
} GroundYakuCannonUser;

typedef struct GroundYakuCommon { /* gryakucommon.c */
    /* 0x130 */ struct GrCollZone* zone; /* the yaku's collision zone (grcoll_FindZone / grcoll_FindZoneByKind), voidPtr = the owner GObj */
    /* 0x134 */ GroundYakuFgm contact_fgm[4]; /* as GroundYakuDownForceZone.contact_fgm; not accessed through this struct */
} GroundYakuCommon;
typedef struct GroundYakuDownForceZone { /* gryakudownforcezone.c */
    /* 0x130 */ struct GrCollZone* zone; /* the zone (grcoll_FindZone), voidPtr = the owner GObj */
    /* 0x134 */ GroundYakuFgm contact_fgm[4]; /* the contact sound entries (gryakudownforcezone_PlayContactFgmAtReport) */
} GroundYakuDownForceZone;

typedef struct GroundYakuKind19 { /* kind 19 (gryakucontactzone.c; was GroundYakuCatchZone, but HAL's gryakucatchzone.c is kind
                                   * 17, whose zone is the common arm's) */
    /* 0x130 */ struct GrCollZone* zone; /* the zone (grcoll_FindZone), voidPtr = the owner GObj */
    /* 0x134 */ GroundYakuFgm contact_fgm[4]; /* the contact sound entries (grYakuContactZone_InitFgm) */
    /* 0x184 */ u8 var_touched : 1; /* grYakuContactZone_Touch sets it, _IsTouched returns it, the post-coll hook clears it */
    u8 x184_pad1 : 7;
} GroundYakuKind19;
/* gryakurecoveryzone.c kind 20 (both creates: gryakurecoveryzone_CreateStageLinkedRecoveryzoneYaku -> gryakurecoveryzone_InitStageLinkedRecoveryzoneYaku, the
 * event one gryakurecoveryzone_CreateEventRecoveryzoneYaku -> gryakurecoveryzone_InitEventRecoveryzoneYaku);
 * "param->efLoopNum <= GrYakuRecoveryZone_EfLoopNumMax" bounds efLoopKey. */
#define GrYakuRecoveryZone_EfLoopNumMax 3
typedef struct GroundYakuRecoveryZone {
    /* 0x130 */ struct GrCollZone* zone; /* the zone (grcoll_FindZone), its voidPtr (fgm) = the owner GObj */
    /* 0x134 */ f32 recover_left;           /* the recovery left: starts at param timing->recover_total, lowered by the HP each rider takes, used up at 0 */
    /* 0x138 */ f32 var_anim_end_frame;    /* the end frame of anim_joint's animation; the joint is put at it * (1 - recover_left / recover_total) */
    u8 pad13C[0x140 - 0x13C];
    /* 0x140 */ u64 efLoopKey[GrYakuRecoveryZone_EfLoopNumMax]; /* the loop effect keys (param efLoop[i], killed when the recovery is used up) */
    /* 0x158 */ u8 stage_linked : 1; /* 1: made by gryakurecoveryzone_InitStageLinkedRecoveryzoneYaku (the stage's zone), 0: the event yaku (gryakurecoveryzone_InitEventRecoveryzoneYaku) */
    u8 x158_pad1 : 7;
} GroundYakuRecoveryZone;
typedef struct GroundYakuKind21 { /* kind 21 (gryakubreakdoor.c: refs/kar_wj says gryakurotjumphill.c, but HAL's
                                   * gryakurotjumphill.c is 0x800FB5D0..0x800FC2D0 = kinds 41/42 and this TU asserts
                                   * nothing: file word unknown; was GroundYakuKind21 / lc.kind21; was lc.rotJumpHill)
                                   * */
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ f32 gauge;           /* the break gauge: param start_value, lowered by each hit; the door breaks at <= 0 */
    /* 0x138 */ s32 damage_stage;    /* the damage stage: param motion_thresholds[] of gauge / start_value */
    /* 0x13C */ s32 hit_fgm_cooldown; /* the hit sound cooldown (param hit_fgm_cooldown), counted down by the states */
} GroundYakuKind21;
/* gryakurotjumphill.c kind 41 (grYakuRotJumpHill_Create creates it; the DOL's callback record and .sdata2 pool put kinds 41/42 in
 * gryakurotjumphill.c, refs/kar_wj in gryakurecoveryzone.c): the hill joint that swings between two rotations */
typedef struct GroundYakuRotJumpHillKind41 {
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ f32 target_rot;           /* the target rotation (param motion_param up_angle / down_angle) */
    /* 0x138 */ f32 rot_step;           /* the rotation step towards target_rot */
    u8 pad13C[0x140 - 0x13C];
    /* 0x140 */ s32 timer;          /* the wait / reset timer (counted down by the state procs) */
    /* 0x144 */ u8 var_auto_cycle : 1;     /* swings on its own (the create flag) */
    u8 var_raise_request : 1;                 /* triggered by the kind-42 controller (grYakuRotJumpHillCtrlIdle_Anim) */
    u8 x144_pad2 : 6;
} GroundYakuRotJumpHillKind41;
/* gryakurotjumphill.c kind 42: the controller that triggers the kind-41 hills in turn
 * ("0 <= refId && refId < param->targetNum") */
typedef struct GroundYakuRotJumpHillKind42 {
    /* 0x130 */ struct HSD_GObj** targets; /* the targets (HSD_Alloc'd, param->targetNum) */
    /* 0x134 */ s32 timer;          /* the trigger timer (counted down by grYakuRotJumpHillCtrlIdle_Anim) */
    /* 0x138 */ s32 next_trigger;           /* the next entry of param->trigger_seq */
    /* 0x13C */ u8 var_running : 1;     /* running */
    u8 x13C_pad1 : 7;
} GroundYakuRotJumpHillKind42;
typedef struct GroundYakuInvisibleBall { /* gryakuinvisibleball.c */
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ struct GrCollJoint* var_visible_coll_joint;/* on while the ball is shown, when coll_joint is off */
    /* 0x138 */ struct HSD_GObj* zone;     /* the param's zone_joint zone (its voidPtr); the hidden ball comes back only while nothing touches it */
    /* 0x13C */ s32 timer;      /* frames until the hidden ball may come back (set from param var_restore_timer when it is hidden, counted down) */
} GroundYakuInvisibleBall;
typedef struct GroundYakuRisingCube { /* gryakurisingcube.c kind 44 */
    /* 0x130 */ struct GrCollJoint** coll_joints; /* one per part: param->parts[0..partNum) (HSD_Alloc'd) */
    /* 0x134 */ s32 frame;      /* the rise / lower state's frame counter (from 0; gryakurisingcube_SetIndexedCollisionTargets switches the parts' collision at it) */
} GroundYakuRisingCube;
/* gryakurisingcube.c kind 45 (grYakuRisingCubeCtrl_Create creates it, grYakuRisingCubeCtrl_Init inits it):
 * "param->upTargetNum <= GrYakuRisingCubeCtrl_GObjNumMax", "param->downTargetNum <= ..."; plays the sound
 * list of its targets' state (grYakuRisingCubeCtrl_Trigger) frame by frame (grYakuRisingCubeCtrl_PlayFgm) */
#define GrYakuRisingCubeCtrl_GObjNumMax 2
typedef struct GroundYakuRisingCubeCtrlSound {
    /* 0x0 */ s32 id;               /* the fgm entry id (graudio_PlayFgmEntryId(&gyp->fgm, id)) */
    /* 0x4 */ s32 frame;            /* played when lc.risingCubeCtrl.frame reaches it */
    /* 0x8 */ s32 x8;
} GroundYakuRisingCubeCtrlSound;
typedef struct GroundYakuRisingCubeCtrl {
    /* 0x130 */ struct HSD_GObj* upTarget[GrYakuRisingCubeCtrl_GObjNumMax]; /* the up targets (param->upTargetNum), NULL past it */
    /* 0x138 */ struct HSD_GObj* downTarget[GrYakuRisingCubeCtrl_GObjNumMax]; /* the down targets (param->downTargetNum) */
    /* 0x140 */ GroundYakuRisingCubeCtrlSound* up_fgm; /* the up targets' sound list [0..up_fgm_num) */
    /* 0x144 */ s32 up_fgm_num;     /* the loop bound of every up_fgm walk (grYakuRisingCubeCtrl_PlayFgm / grYakuRisingCubeCtrl_Trigger) */
    /* 0x148 */ GroundYakuRisingCubeCtrlSound* down_fgm; /* the down targets' sound list [0..down_fgm_num) */
    /* 0x14C */ s32 down_fgm_num;
    /* 0x150 */ s32 frame;           /* the frame counter (to 600) */
} GroundYakuRisingCubeCtrl;
typedef struct GroundYakuGondola { /* gryakugondola.c */
    /* 0x130 */ struct HSD_GObj* userGObj;
    /* 0x134 */ f32 userDist;              /* userGObj's distance from the joint (gryakugondola_RecordNearestCatchCandidate keeps the nearest) */
    /* 0x138 */ s32 release_zone;         /* the release zone's index (grcoll_FindZone's out; grIsPointInZone tests it) */
    /* 0x13C */ u8 userInZone : 1;     /* a user is in the zone (grYakuGondolaRide_Coll) */
    u8 x13C_pad1 : 7;
    u8 pad13D[0x140 - 0x13D];
    /* 0x140 */ s32 x140;
    /* 0x144 */ s32 x144;
    /* 0x148 */ s32 x148;
    /* 0x14C */ s32 x14C;
    /* 0x150 */ s32 x150;
    /* 0x154 */ s32 x154;
    /* 0x158 */ s32 x158;
    /* 0x15C */ s32 x15C;
    /* 0x160 */ s32 x160;
    /* 0x164 */ s32 x164;
    /* 0x168 */ s32 x168;
    /* 0x16C */ s32 x16C;
    /* 0x170 */ s32 x170;
    /* 0x174 */ s32 x174;
    /* 0x178 */ s32 x178;
    /* 0x17C */ s32 x17C;
    /* 0x180 */ s32 x180;
    /* 0x184 */ s32 x184;
    /* 0x188 */ s32 x188;
} GroundYakuGondola;
/* gryakugondola.c kind 47 (grYakuGondolaCtrl_Create creates it, grYakuGondolaCtrl_Init inits it): the controller that plays the gondola sound
 * while one of its gondolas is in state 1 (grYakuGondolaCtrl_UpdateFgm).  gryakugondola.c asserts no bound on param gondolaNum: the array is
 * sized to the lc area */
typedef struct GroundYakuGondolaKind47 {
    /* 0x130 */ struct HSD_GObj* gondolas[(0x190 - 0x130) / 4]; /* the gondolas: param gondolas[0..gondolaNum) yakumono GObj indices */
} GroundYakuGondolaKind47;
typedef struct GroundYakuCannon { /* gryakucannon.c kind 48 (grYakuCannon_Create creates it, grYakuCannon_Init clears it) */
    /* 0x130 */ GroundYakuCannonUser userInfo[10];
    /* 0x180 */ s32 head;      /* the oldest queued rider: fired and advanced by grYakuCannonIdle_Anim */
    /* 0x184 */ s32 tail;      /* the next free entry: gryakucannon_EnqueueUser stores and advances it */
    /* 0x188 */ s32 shot_wait; /* param shot_wait after a shot, counted down by grYakuCannonReload_Anim */
} GroundYakuCannon;
typedef struct GroundYakuPushOutWall { /* gryakupushoutwall.c */
    /* 0x130 */ struct HSD_GObj* next_wall; /* the kind-49 wall param->next_wall names (stage yakumono list); armed with
                                            * grYakuPushOutWall_Trigger when next_delay runs out */
    /* 0x134 */ s32 wait;              /* state 0 counts it down from param->params->wait; at 0 the wall enters state 1 */
    /* 0x138 */ s32 next_delay;        /* param->next_delay when the wall enters state 3; counted down in every state */
    /* 0x13C */ u8 var_push_request : 1;        /* set in states 1 / 2 by grYakuPushOutWall_Trigger:
                                        * the next update enters state 3 */
    u8 x13C_pad1 : 7;
    u8 pad13D[0x140 - 0x13D];
    /* 0x140 */ s32 x140;
    /* 0x144 */ s32 x144;
} GroundYakuPushOutWall;
/* gryakupushoutwall.c kind 50, the controller of the kind-49 walls ("0 < param->targetNum && param->targetNum <=
 * GrYakuPushOutWallCtrl_GObjNumMax", "... param->endTargetNum ..."; grYakuPushOutWallCtrl_Init inits it) */
#define GrYakuPushOutWallCtrl_GObjNumMax 2
typedef struct GroundYakuPushOutWallCtrl {
    /* 0x130 */ struct HSD_GObj* target[GrYakuPushOutWallCtrl_GObjNumMax]; /* the walls (param->targetNum) */
    /* 0x138 */ struct HSD_GObj* endTarget[GrYakuPushOutWallCtrl_GObjNumMax]; /* the end targets (param->endTargetNum) */
    /* 0x140 */ s32 target_state;      /* target[0]'s yaku state (grYakuGetState) */
    /* 0x144 */ s32 prev_target_state; /* the previous frame's target_state */
} GroundYakuPushOutWallCtrl;
/* gryakulighttunnel.c: kind 51, the light-zone controller (grYakuLightTunnel_Create creates it,
 * grAreaLight_LerpZone per light zone). refs/kar_wj splits the file one kind late: kind 52 is
 * Gr_YakuKind_Pillar (gryakupillar.c asserts it on kind 0x34), and the kind-52 callback table opens gryakupillar.c's
 * .data (grYakuPillarCtrl_Trigger / grYakuPillarCtrl_Init address the "gryakupillar.c" strings from it); grYakuLightTunnel_Trigger and grYakuLightTunnelOpen_Anim share
 * gryakulighttunnel.c's strings. */
typedef struct GroundYakuLightTunnel { /* gryakulighttunnel.c (kind 51) */
    /* 0x130 */ s32 close_delay;           /* the close delay (grYakuLightTunnelWait_Anim counts it down) */
} GroundYakuLightTunnel;
/* gryakupillar.c kind 52 (Gr_YakuKind_Pillar): the pillar a PillarCtrl raises; delay is the trigger delay
 * the controller sets, timer the motion frame counter, raised_y the rest height and speed the per-frame rise */
typedef struct GroundYakuPillar { /* gryakupillar.c */
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ struct HSD_JObj* jobj; /* the moving joint (param move_part) */
    /* 0x138 */ s32 timer;          /* the state timer: param coll_off_delay down to the collision going off (state 1), the rise frames up (state 2) */
    /* 0x13C */ s32 delay;          /* the trigger delay (fn_gryakupillar_Trigger's delay, counted down in state 0) */
    /* 0x140 */ f32 speed;          /* the rise per frame: param rise_height / rise_frames */
    /* 0x144 */ f32 raised_y;       /* the joint's raised translate.y (its start value; lowered: raised_y - rise_height) */
    /* 0x148 */ u8 triggered : 1;   /* triggered (the delay runs) */
    u8 coll_on : 1;                 /* collision on (grcoll_SetJointColl(coll_joint, coll_on)) */
    u8 raised : 1;                  /* raised */
    u8 x148_pad3 : 5;
} GroundYakuPillar;
/* gryakupillar.c kind 53 (Gr_YakuKind_PillarCtrl): "param->targetNum <= GrYakuPillarCtrl_GObjNumMax" */
#define GrYakuPillarCtrl_GObjNumMax 7
typedef struct GroundYakuPillarCtrl {
    /* 0x130 */ struct HSD_GObj* gobj[GrYakuPillarCtrl_GObjNumMax]; /* the controlled pillars, NULL past targetNum */
} GroundYakuPillarCtrl;
/* kind 39 (refs/kar_wj: gryakupillar.c's ice pillar that drops on contact; the DOL has it in a TU of its own) */
typedef struct GroundYakuPillarKind39 {
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ s32 timer;          /* the drop / respawn delay */
} GroundYakuPillarKind39;
/* gryakubreakhouse.c kinds 22/23 (grYakuBreakHouse_Init / fn_grYakuBreakHouse_CreateColosseum init them; gryakubreakhouse.c addresses "gryakubreakhouse.c"
 * from the kind-22 table): "param->efBreakNum <= GrYakuBreakHouse_RemoveEffectIdNumMax" bounds removeEffectId */
/* gryakubreakrock.c kind 40 (grYakuBreakRock_Init / grYakuBreakRock_Reset init it; gryakubreakrock.c addresses "gryakubreakrock.c" from the
 * kind-40 table): "param->efBreakNum <= GrYakuBreakRock_RemoveEffectIdNumMax" bounds removeEffectId */
#define GrYakuBreakRock_RemoveEffectIdNumMax 3
#define GrYakuBreakFan_RemoveEffectIdNumMax 3
#define GrYakuBreakHpColl_RemoveEffectIdNumMax 3
#define Gr_DefaultScale 1.0f
#define Gr_Parts_None -1
typedef struct GroundYakuBreakRock {
    /* 0x130 */ struct EvState* event_rock; /* the rock event's state: grEventRock_Start passes it to the kind's init, the break                                            * hands it back to the event (fn_grEventRock_NotifyBroken) */
    /* 0x134 */ struct GrCollJoint* coll_joint; /* grcoll_FindJoint of param anim_joint (grYakuBreakRock_Init) */
    /* 0x138 */ f32 gauge;           /* the break gauge: param gauge->start_value, lowered by each hit's damage */
    /* 0x13C */ s32 damage_stage;    /* the damage stage: param stage_thresholds[] of gauge / gauge->start_value */
    /* 0x140 */ s32 timer;           /* a countdown of the state: at 0 the delay starts the rise, a hit's intangibility ends (stand, prefall) or the joint's collision goes off (fall) */
    /* 0x144 */ s32 x144;
    /* 0x148 */ u64 removeEffectId[GrYakuBreakRock_RemoveEffectIdNumMax]; /* the break effect keys */
} GroundYakuBreakRock;
#define GrYakuBreakHouse_RemoveEffectIdNumMax 3
typedef struct GroundYakuBreakHouse {
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ f32 gauge;           /* the break gauge: param gauge[0], lowered by gryakubreakcommon_ApplyDamageFalloffToBreakGauge */
    /* 0x138 */ s32 damage_stage;           /* the damage stage: param stage_thresholds[] of gauge / param gauge[0] */
    /* 0x13C */ s32 x13C;
    /* 0x140 */ u64 removeEffectId[GrYakuBreakHouse_RemoveEffectIdNumMax]; /* the break effect keys (as gryakubreakrock.c) */
    /* 0x158 */ s32 hit_ef_cooldown;           /* the hit effect cooldown (param hit_ef_cooldown) */
} GroundYakuBreakHouse;
/* gryakuanimfloor.c kind 54 (grYakuAnimFloor_Create creates it, grYakuAnimFloor_Init inits it): the floor that plays
 * its animation while ridden; gryakuanimfloor_SetExternalTriggerFlag sets trigger for one frame (refs/kar_wj's
 * animfloor range also held kind 55 and the start of gryakubreakcoral.c) */
typedef struct GroundYakuAnimFloor {
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ struct HSD_GObj* contact_owner; /* the contact zone's voidPtr ("zone->voidPtr"), NULL when param zone_joint is -1 */
    /* 0x138 */ u8 trigger : 1;       /* the external trigger (cleared every frame) */
    u8 x138_pad1 : 7;
} GroundYakuAnimFloor;
/* kind 55 (grYakuSwingFloor_Create creates it; its own TU after gryakuanimfloor.c, no asserts: HAL's file name unknown) */
typedef struct GroundYakuAnimFloorKind55 {
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ f32 rest_rot;             /* the rest rotation (the joint's rotate.x at init) */
    /* 0x138 */ f32 push;             /* the push of this frame (grYakuSwingFloor_AddPush adds the hit's moment) */
    /* 0x13C */ f32 inertia;             /* the inertia (param length, mass: a rod's m * L * L / 12) */
    /* 0x140 */ f32 speed;            /* the swing speed (added to the angle every frame) */
    /* 0x144 */ u8 armed : 1;         /* the swing sound is armed */
    u8 x144_pad1 : 7;
} GroundYakuAnimFloorKind55;
/* gryakubreakcoral.c kinds 24..29 (grYakuBreakCoral_CollFunc asserts "param->efBreakNum <= GrYakuBreakCoral_RemoveEffectIdNumMax") */
#define GrYakuBreakCoral_RemoveEffectIdNumMax 3
typedef struct GroundYakuBreakCoral {
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ s32 x134;
    /* 0x138 */ u64 remove_effect_id[GrYakuBreakCoral_RemoveEffectIdNumMax]; /* the break effect keys (named as GroundYakuBreakColl's) */
    /* 0x150 */ u8 var_hit_once : 1;       /* set by a hit too weak to break it: the next hit breaks it whatever its force (grYakuBreakCoral_CollFunc) */
    u8 x150_pad1 : 7;
} GroundYakuBreakCoral;
/* gryakubreakicicle.c kind 31 (grYakuBreakIcicle_Create creates it, grYakuBreakIcicle_Init inits it; "!lbEqZeroVec(damage->attack_vector)"):
 * breaks on a strong enough hit and grows back once its zone is clear */
typedef struct GroundYakuBreakIcicle {
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ struct HSD_GObj* contact_owner; /* the contact zone's voidPtr ("zone->voidPtr"), NULL when param zone_joint is -1 */
    /* 0x138 */ s32 restore_delay;             /* the restore delay (param restore_delay) */
    /* 0x13C */ u8 var_hit_once : 1;       /* hit once: the next hit breaks it */
    u8 x13C_pad1 : 7;
} GroundYakuBreakIcicle;
typedef struct GroundYakuBreakCommon { /* gryakubreakcommon.c */
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ s32 x134;
} GroundYakuBreakCommon;
/* kind 56 (grYakuTimedGate_Create creates it, grYakuTimedGate_Init inits it; its own TU before gryakulasergate.c:
 * the .sdata2 pool 805DFA30 restarts): the joint that opens after a random delay and closes when its motion ends */
typedef struct GroundYakuLaserGateKind56 {
    /* 0x130 */ struct GrCollJoint* coll_joint; /* param = the owner; grcoll_SetJointForcedReflect toggles it */
    /* 0x134 */ s32 var_open_delay;           /* the open delay: param var_open_delay + rand(var_open_delay_max - var_open_delay) */
} GroundYakuLaserGateKind56;
/* gryakulasergate.c kind 57 (Gr_YakuKind_LaserGate: "gyp->kind == Gr_YakuKind_LaserGate"; grYakuLaserGate_Create creates it,
 * grYakuLaserGate_Init inits it) */
typedef struct GroundYakuLaserGate {
    /* 0x130 */ f32 start_frame;           /* the motion start frame (the aobj frame grYakuLaserGateCtrl_Trigger stopped the gate at) */
    /* 0x134 */ s32 wait_timer;           /* the wait timer (param wait) */
} GroundYakuLaserGate;
/* gryakulasergate.c kind 58 (Gr_YakuKind_LaserGateCtrl; grYakuLaserGateCtrl_Create creates it, grYakuLaserGateCtrl_Init inits it):
 * "0 < param->targetNum && param->targetNum <= GrYakuLaserGateCtrl_GObjNumMax" */
#define GrYakuLaserGateCtrl_GObjNumMax 4
typedef struct GroundYakuLaserGateCtrl {
    /* 0x130 */ struct HSD_GObj* gobj[GrYakuLaserGateCtrl_GObjNumMax]; /* the gates, NULL past targetNum */
} GroundYakuLaserGateCtrl;
/* gryakubreakfloor.c kind 32 (grYakuBreakFloor_Init inits it; gryakubreakfloor.c asserts "1 <= gyp->lc.breakFloor.currentAnim ..."):
 * the floor that cracks one stage per hit and breaks after param wpp->crackStateNum stages */
typedef struct GroundYakuBreakFloor {
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ struct HSD_GObj* contact_owner; /* the contact zone's voidPtr ("zone->voidPtr"), NULL when param zone_joint is -1 */
    /* 0x138 */ s32 timer;            /* the stage timer */
    /* 0x13C */ s32 currentAnim;      /* the crack stage, 1..param wpp->crackStateNum */
    /* 0x140 */ s32 break_ply;        /* who broke it (gryakubreakcommon_ResolveBreakCreditPlayer), 5 = nobody */
} GroundYakuBreakFloor;
/* gryakubreakfan.c kind 30 (grYakuBreakFan_Init; refs/kar_wj starts the file at grYakuBreakFan_HurtboxDetectCb, the DOL's .sdata2 pool and the
 * kind-30 create grYakuBreakFan_Create put the init here) */
typedef struct GroundYakuBreakFan {
    /* 0x130 */ u64 remove_effect_id[3]; /* the break effect keys ([efBreakNum], "param->efBreakNum <= GrYakuBreakFan_RemoveEffectIdNumMax");
                            * grYakuBreakFanBroken_Anim frees the yaku once every one has ended */
} GroundYakuBreakFan;
/* kind 59 (its own TU after gryakubreakfloor.c), the floor bouncing between two endpoints (refs/kar_wj
 * kar_gryakubreakfloor_update_kind59_bounce_wait_to_motion / _bounce_between_endpoints, grYakuEnemyMoverWait_Anim / grYakuEnemyMoverMove_Anim):
 * enemy_gobj moves by velocity each frame towards endpoint[to_end1]; on arrival velocity flips and wait_timer restarts from
 * param.breakFloorKind59->end_wait */
typedef struct GroundYakuBreakFloorKind59 {
    /* 0x130 */ struct HSD_GObj* enemy_gobj;/* the enemy it moves */
    /* 0x134 */ Vec3 endpoint[2];
    /* 0x14C */ Vec3 velocity;
    /* 0x158 */ s32 wait_timer;
    /* 0x15C */ u8 to_end1 : 1;
    u8 x15C_rest : 7;
} GroundYakuBreakFloorKind59;
/* "param->efBreakNum <= GrYakuBreakColl_RemoveEffectIdNumMax" (gryakubreakcoll_BreakTargetByIndex) */
#define GrYakuBreakColl_RemoveEffectIdNumMax 3
typedef struct GroundYakuBreakColl { /* gryakubreakcoll.c (kinds 33..35: the create / break / update functions) */
    /* 0x130 */ struct GrCollJoint** coll_joints; /* the targets' collision joints: grcoll_FindJoint per param->targets[i], param = the yaku */
    /* 0x134 */ s32 targets_left;        /* targets left: param->targetNum, -1 per broken target */
    /* 0x138 */ u64 remove_effect_id[GrYakuBreakColl_RemoveEffectIdNumMax]; /* the efBreak effect keys
                                         * (gryakueffect_RequestByEntryMode / gryakueffect_IsEffectKeyActive) */
    /* 0x150 */ s32* fgm_handles;        /* per-target FGM track group handles (-1 = none; refs/kar_wj fgm_handles) */
} GroundYakuBreakColl;
/* gryakubreakhpcoll.c kinds 36..38 (Gr_YakuKind_BreakHpCollDoor..House, param.breakHpCollKind36):
 * grYakuBreakHpCollDoor_Create allocates the arrays [param->targetNum], grYakuBreakHpColl_Free (the kinds' cleanup
 * callback) frees them. */
typedef struct GroundYakuBreakHpColl {
    /* 0x130 */ struct GrCollJoint** coll_joints; /* the targets' collision joints (grcoll_FindJoint; param = the yaku GObj) */
    /* 0x134 */ f32* hp;              /* the targets' hit points (start: param->damage_falloff->hp) */
    /* 0x138 */ u8* crack_stage;        /* per target, the index into param crack_thresholds[] its hp has passed
                                       * (grYakuBreakHpColl_CollFunc counts it up; the crack_motion frame) */
    /* 0x13C */ u8* crack_cooldown;     /* per-target countdowns (grYakuBreakHpCollIdle_Anim: -1 per frame while != 0;
                                       * restarted from param crack_cooldown when the efCrack effects play, which wait
                                       * for 0) */
    /* 0x140 */ s32 targets_left;               /* targets left (-1 per broken target; <= 0: wait for the effects, then free) */
    u8 pad144[0x148 - 0x144];
    /* 0x148 */ u64 remove_effect_id[3]; /* the efBreak effect keys, [GrYakuBreakHpColl_RemoveEffectIdNumMax] (the assert bounding
                                       * efBreakNum; gryakueffect_RequestByEntryMode / gryakueffect_IsEffectKeyActive) */
    /* 0x160 */ s32* fgm_handles;       /* per-target FGM track groups (-1 = none; GroundYakuBreakColl.fgm_handles' twin) */
    /* 0x164 */ u32 alt_mask;               /* the alternate joints chosen (gryakulib_RandomChooseKOfNMask; bit i: param->alt->entries[i]) */
} GroundYakuBreakHpColl;
/* Kinds 61..68: eight TUs without a file string (one .sdata2 pool each) between
 * gryakubreakhpcoll.c and gryakuwhispywoods.c (kind 69); named after gryakubreakhpcoll.c + kind, like the other unnamed
 * TUs (pillarKind39, animFloorKind55).  Kinds 62 / 63 use lc.pointPanel. */
/* kind 65 (grStationFire_StartAll creates it, grYakuStationFire_Anim is its state callback) */
typedef struct GroundYakuBreakHpCollKind65 {
    /* 0x130 */ s32 fgm_timer; /* frames to the next fgm: param fgm_interval_min + HSD_Randi(fgm_interval_max - fgm_interval_min) */
} GroundYakuBreakHpCollKind65;
/* kind 67 (grYakuUFO_Create creates it; gryakuufo.c / grYakuUFOLeave_Phys / grYakuUFO_Finish / grYakuUFO_IsPointInside) */
typedef struct GroundYakuBreakHpCollKind67 {
    /* 0x130 */ s32 entry_idx;               /* HSD_Randi(desc->tbl->count): the entry picked */
    /* 0x134 */ struct HSD_JObj* jobj;  /* HSD_JObjLoadJoint, removed by grYakuUFO_Finish; animated every frame */
    /* 0x138 */ struct LbAreaLight* light1; /* lbarealight_CreateLine(&param->light1), freed by lbarealight_FreeLine; kept on line1 (lbarealight_SetLinePos) */
    /* 0x13C */ struct LbAreaLight* light2; /* lbarealight_CreateLine(&param->light2); kept on line2 */
    /* 0x140 */ struct HSD_GObj* shadow_gobj; /* SimpleShadow_CreateGObj(0) (cf. EmWork.shadow_gobj) */
    /* 0x144 */ s32 items_spawned;               /* set once the entry's items were spawned (grYakuUFOArrive_Anim / grYakuUFOOpen_Anim / ...) */
} GroundYakuBreakHpCollKind67;
/* kind 68 (Lighthouse_Create creates it, Lighthouse_Init inits it; gryakulighthouse.c) */
typedef struct GroundYakuBreakHpCollKind68 {
    /* 0x130 */ struct EvState* event;  /* the lighthouse event (grEventLighthouse_Start -> CityLighthouse_Begin), finished by grEventLighthouse_EnterFinishState */
    /* 0x134 */ u8 var_restart : 1;        /* CityLighthouse_Begin under state 4; LighthouseStop_Anim restarts with it */
    u8 var_end_requested : 1;                    /* Lighthouse_RequestEnd sets it, LighthouseActive_Anim waits for it */
    u8 x134_rest : 6;
    /* 0x138 */ void* x138;
    /* 0x13C */ void* x13C;
    /* 0x140 */ void* x140;
} GroundYakuBreakHpCollKind68;
typedef struct GroundYakuWhispyWoods { /* gryakuwhispywoods.c kind 69 */
    /* 0x130 */ struct GrCollJoint* coll_joint; /* grYakuWhispyWoods_Init; grYakuWhispyWoods_CollFunc hands it to mpIsTouchingJoint */
    /* 0x134 */ s32 hits_left;       /* kind 69: the hits left (param->edit->hit_count, grYakuWhispyWoods_CollFunc counts it down; kar_wj
                                 * hit_count) */
    /* 0x138 */ s32 wait_timer; /* waits left before the wait-ex motion: waitExMotionReqCountMin..Max (the assert),
                                 * counted down by grYakuWhispyWoodsIdle_Anim (kar_wj wait_timer) */
} GroundYakuWhispyWoods;
typedef struct GroundYakuPointPanel { /* kinds 62 / 63 (grYakuPointPanel_Init / grYakuPointTarget_Init) */
    /* 0x130 */ struct GrCollJoint* coll_joint;
    /* 0x134 */ s32 point;      /* the points a contact is worth: their create argument, 0 once taken */
} GroundYakuPointPanel;
/* kind 61 (grYakuTimedMotion_Create creates it, grYakuTimedMotion_Init inits it, grYakuTimedMotionWait_Anim / grYakuTimedMotionActive_Anim update) */
typedef struct GroundYakuBreakHpCollKind61 {
    /* 0x130 */ GroundYakuFgm fgm[2]; /* grYakuTimedMotion_InitFgm(.., param fgm[i]); grYakuTimedMotionActive_Anim
                                       * plays param fgm_spawns on [0], var_sub_fgm_spawns on [1] */
    /* 0x158 */ s32 timer;          /* the wait before the motion restarts: param wait_min + HSD_Randi(wait_max - wait_min)
                                     * (grYakuTimedMotionWait_Enter), counted down by grYakuTimedMotionWait_Anim; then the frames since (grYakuTimedMotionActive_Anim counts
                                     * it up, the timed sounds play at their frame) */
} GroundYakuBreakHpCollKind61;
/* kind 66 (grYakuSecretChamber_Create creates it on a stage joint, grYakuSecretChamber_Anim frees it when the joint's animation ends) */
typedef struct GroundYakuBreakHpCollKind66 {
    /* 0x130 */ struct HSD_JObj* jobj;      /* GrGlobal.partsAll.parts[param.kind66->joint_index].jobj */
    /* 0x134 */ struct GrCollJoint* coll_joint; /* grcoll_FindJoint(&gp->coll, jobj); grcoll_SetJointColl(coll_joint, 0) on the way out */
} GroundYakuBreakHpCollKind66;

typedef union GroundYakuLc {
    GroundYakuCommon common;
    GroundYakuDownForceZone downForceZone;
    GroundYakuKind19 kind19;
    GroundYakuRecoveryZone recoveryZone;
    GroundYakuKind21 kind21;
    GroundYakuRotJumpHillKind41 rotJumpHillKind41;
    GroundYakuRotJumpHillKind42 rotJumpHillKind42;
    GroundYakuInvisibleBall invisibleBall;
    GroundYakuRisingCube risingCube;
    GroundYakuRisingCubeCtrl risingCubeCtrl;
    GroundYakuGondola gondola;
    GroundYakuGondolaKind47 gondolaKind47;
    GroundYakuCannon cannon;
    GroundYakuPushOutWall pushOutWall;
    GroundYakuPushOutWallCtrl pushOutWallCtrl;
    GroundYakuLightTunnel lightTunnel;
    GroundYakuPillar pillar;
    GroundYakuPillarCtrl pillarCtrl;
    GroundYakuPillarKind39 pillarKind39;
    GroundYakuBreakRock breakRock;
    GroundYakuBreakHouse breakHouse;
    GroundYakuAnimFloor animFloor;
    GroundYakuAnimFloorKind55 animFloorKind55;
    GroundYakuBreakCoral breakCoral;
    GroundYakuBreakIcicle breakIcicle;
    GroundYakuBreakCommon breakCommon;
    GroundYakuLaserGateKind56 laserGateKind56;
    GroundYakuLaserGate laserGate;
    GroundYakuLaserGateCtrl laserGateCtrl;
    GroundYakuBreakFloor breakFloor;
    GroundYakuBreakFan breakFan;
    GroundYakuBreakFloorKind59 breakFloorKind59;
    GroundYakuBreakColl breakColl;
    GroundYakuBreakHpColl breakHpColl;
    GroundYakuBreakHpCollKind61 breakHpCollKind61;
    GroundYakuBreakHpCollKind65 breakHpCollKind65;
    GroundYakuBreakHpCollKind66 breakHpCollKind66;
    GroundYakuBreakHpCollKind67 breakHpCollKind67;
    GroundYakuBreakHpCollKind68 breakHpCollKind68;
    GroundYakuWhispyWoods whispyWoods;
    GroundYakuPointPanel pointPanel;
    u8 raw[0x190 - 0x130];
} GroundYakuLc;



/*
 * GroundYakuData (gyp->data): the yaku's entry in the stage file (refs/kar_wj YakuParamLink: `param` at 0,
 * `fgm_param` at 0x14).  Word 0 points to the module's own parameter block, so `param` is a union of one
 * view per gryaku<module>.c (members named after the module, like GroundYakuLc); gryakuanim.c reads the
 * display, animation and collision descriptions at 4/8/0xC.
 */

/* gryakucommon.c (zones driven by grSyncIndexedAnchorJobjMatrix) */
typedef struct GroundYakuCommonParam {
    /* 0x00 */ s32 joint_index;  /* the zone joint: partsAll.parts[joint_index] */
    /* 0x04 */ s32 anchor_index;        /* partsAll.parts[] index of the yaku's joint that takes stage_jobj's matrix (grSyncIndexedAnchorJobjMatrix), -1 = none */
} GroundYakuCommonParam;

/* gryakudownforcezone.c (refs/kar_wj DownForceZoneParam) */
typedef struct GroundYakuDownForceZoneParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ f32 force;
    /* 0x08 */ f32 min_contact_speed;
    /* 0x0C */ s32 audio_id;
} GroundYakuDownForceZoneParam;

/* kind 19's param (gryakucontactzone.c; was GroundYakuCatchZoneParam, read by kinds 17..19 through crossed arms; x4 / x30 match
 * the recovery zone param's, which gryakurecoveryzone_InitEventRecoveryzoneYaku reads) */
typedef struct GroundYakuKind19Motion {
    /* 0x00 */ f32 x0;
    u8 pad4[0x10 - 0x4];
    /* 0x10 */ s32 x10;          /* gryakucommon_SyncJobjToEventposMatrix argument */
} GroundYakuKind19Motion;
typedef struct GroundYakuKind19Param {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 zone_joint;           /* not read by kind 19; GroundYakuRecoveryZoneParam.zone_joint sits here */
    u8 pad8[0xC - 0x8];
    /* 0x0C */ s32 state0_anim;           /* not read by kind 19; GroundYakuRecoveryZoneParam.var_appear_motion sits here */
    u8 pad10[0x30 - 0x10];
    /* 0x30 */ GroundYakuKind19Motion* x30;
} GroundYakuKind19Param;
/* kind 17 CatchZone's param (gryakucatchzone.c: Init / Enter and the target search
 * fn_gryakucatchzone_FindCatchTargetForPlayer; was GroundYakuCatchZoneGroupParam) */
typedef struct GroundYakuCatchZoneParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32* cannon_ids;  /* the ids (GroundYakuCannonParam.cannon_id) of the cannons it feeds: only the cannon target search (target_kind 0x30)
                                  *  reads them; the gondola path (0x2E) does not */
    /* 0x08 */ s32 cannon_num;   /* the length of cannon_ids */
    /* 0x0C */ s32 target_kind;  /* the yaku kind it catches for (0x2E gondola, 0x30 cannon): the target search takes only yaku of this kind;
                                  *  fn_gryakucatchzone_GetTargetYakuKind returns it */
} GroundYakuCatchZoneParam;

/* gryakurecoveryzone.c: the recovery zone (refs/kar_wj RecoveryZoneParam) */
/* its timing block (kar_wj `timing`, an f32 array there): recover_total the amount lc.recoveryZone.recover_left starts at,
 * var_dobj_anim_rate..var_dobj_anim_rate_end the range grYakuRecoveryZoneAppear_Anim /
 * gryakurecoveryzone_ConsumeRecovery interpolate over it */
typedef struct GroundYakuRecoveryZoneTiming {
    /* 0x00 */ f32 recover_total;      /* the amount lc.recoveryZone.recover_left starts at */
    /* 0x04 */ f32 var_recover_max;             /* the most one call takes off recover_left (the HP asked for is capped at it) */
    /* 0x08 */ f32 var_dobj_anim_rate;  /* the dobj animation's rate while full (gryakuanim_StartDobjAnimForEntry) ... */
    /* 0x0C */ f32 var_dobj_anim_rate_end;      /* ... and used up; blended over recover_left / recover_total */
    /* 0x10 */ s32 snap_to_ground;          /* gryakucommon_SyncJobjToEventposMatrix argument (gryakurecoveryzone_InitEventRecoveryzoneYaku) */
} GroundYakuRecoveryZoneTiming;
/* the refs/kar_wj member names (kind41_joint_index, path_nodes, ...) do not fit their uses (motions handed to
 * Gr_StateChange as ints; kind 41 is gryakurotjumphill.c): offset names, HAL's efLoopNum */
typedef struct GroundYakuRecoveryZoneParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 zone_joint;           /* the zone joint of the event yaku (gryakurecoveryzone_InitEventRecoveryzoneYaku: gyp->partsAll.parts index) */
    /* 0x08 */ s32 anim_joint;           /* the animated joint (gyp->partsAll.parts index) */
    /* 0x0C */ s32 var_appear_motion;           /* the motions handed to Gr_StateChange: state 0, played once as the zone appears; recover_motion: state 1, var_disabled_motion: states 2 / 3, the used-up zone */
    /* 0x10 */ s32 recover_motion;
    /* 0x14 */ s32 dobj_anim;          /* the dobj animation entry (gryakuanim_StartDobjAnimForEntry) */
    /* 0x18 */ s32 anim_entry;          /* the animation entry (gryaku_PlayAnimEntry) */
    /* 0x1C */ s32 var_disabled_motion;
    /* 0x20 */ struct GroundYakuEffectEntry* efLoop; /* the loop effects [0..efLoopNum) */
    /* 0x24 */ s32 efLoopNum;    /* "param->efLoopNum <= GrYakuRecoveryZone_EfLoopNumMax" */
    /* 0x28 */ struct GroundYakuEffectEntry* var_efDisable;/* requested when the used-up motion ends and the zone goes off [0..var_efDisableNum) */
    /* 0x2C */ s32 var_efDisableNum;
    /* 0x30 */ GroundYakuRecoveryZoneTiming* timing;
} GroundYakuRecoveryZoneParam;
/* gryakurotjumphill.c kind 41, the swinging joint (refs/kar_wj Kind41Param / Kind41MotionParam, in its recoveryzone range) */
typedef struct GroundYakuRotJumpHillKind41Motion {
    /* 0x00 */ f32 up_angle;            /* the raised angle in degrees: lc.rotJumpHillKind41.target_rot of the first move */
    /* 0x04 */ f32 down_angle;          /* the rest angle in degrees: set at init, target_rot of the way back */
    /* 0x08 */ f32 up_speed;            /* degrees per frame toward up_angle (|it|) */
    /* 0x0C */ f32 down_speed;          /* degrees per frame back to down_angle (|it|) */
    /* 0x10 */ s32 ready_timer;         /* -> lc.rotJumpHillKind41.timer: the wait of state 1 (Ready), between the sound and the raise */
    /* 0x14 */ s32 up_timer;            /* -> lc.rotJumpHillKind41.timer on reaching up_angle */
    /* 0x18 */ s32 wait_timer;   /* -> lc.rotJumpHillKind41.timer */
} GroundYakuRotJumpHillKind41Motion;
typedef struct GroundYakuRotJumpHillKind41Param {
    /* 0x00 */ GroundYakuRotJumpHillKind41Motion* motion_param;
    /* 0x04 */ s32 joint_index;
    /* 0x08 */ s32 motion_joint_index;
    /* 0x0C */ s32 motion;           /* the motion handed to Gr_StateChange (kar_wj: path_nodes) */
    /* 0x10 */ s32 return_motion;       /* state 4's animation, -1 = motion */
} GroundYakuRotJumpHillKind41Param;
/* gryakurotjumphill.c kind 42, the trigger controller */
typedef struct GroundYakuRotJumpHillKind42Entry {
    /* 0x00 */ s32 refId;        /* the target to trigger: lc.rotJumpHillKind42.targets[refId] */
    /* 0x04 */ s32 time;         /* the delay to the next entry */
} GroundYakuRotJumpHillKind42Entry;
typedef struct GroundYakuRotJumpHillKind42Param {
    /* 0x00 */ s32 first_delay;           /* the first delay -> lc.rotJumpHillKind42.timer (fn_grYakuRotJumpHillCtrlIdle_Enter) */
    /* 0x04 */ GroundYakuRotJumpHillKind42Entry* trigger_seq; /* the trigger sequence [0..trigger_seq_num), cycled */
    /* 0x08 */ s32 trigger_seq_num;
    /* 0x0C */ s32* target;          /* the targets' yakumono GObj indices [0..targetNum) */
    /* 0x10 */ s32 targetNum;    /* "refId < param->targetNum" */
} GroundYakuRotJumpHillKind42Param;

/* gryakueffect.c entry (gryakueffect_RequestByEntryMode) */
typedef struct GroundYakuEffectEntry {
    /* 0x00 */ s32 id;          /* efRequest's id (EfKind_*) */
    /* 0x04 */ s32 kind;        /* gryakueffect_RequestByEntryMode's switch: 0 / 4 at pos, 1 / 5 at the part, 2 oriented at pos
                                 * (gryakueffect_RequestOrientedWorldEffect), 3 oriented at the part (..ModelEffect); 4 / 5 pass scale */
    /* 0x08 */ f32 axis_scale;  /* the oriented requests scale the axis vector by it */
    /* 0x0C */ f32 scale;          /* kinds 4 / 5: efRequest's float argument (form 0x67) */
    /* 0x10 */ Vec3 offset;     /* added to the position */
} GroundYakuEffectEntry; /* size 0x1C */

/* kind 21 (grYakuBreakDoor_Init, gryakubreakdoor.c: its own TU, file word unknown; was GroundYakuKind21Param) */
typedef struct GroundYakuKind21Param {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 motion;           /* the idle / break motion handed to Gr_StateChange */
    /* 0x08 */ f32 start_value;           /* the start value of lc.kind21.gauge */
    /* 0x0C */ f32 break_speed_loss;         /* the hitter's MpColl.break_speed_loss at zero excess ... */
    /* 0x10 */ f32 var_break_speed_loss_range;   /* ... falling to 0 at this much gauge below 0 */
    /* 0x14 */ f32* motion_thresholds;         /* the gauge / start_value thresholds of the damage stages [0..damage_stage_num) */
    /* 0x18 */ s32 damage_stage_num; /* also the motion's frame count: the stage is the frame (the break shows the last one) */
    /* 0x1C */ s32 hide_on_break;       /* hide the joint on break */
    u8 pad20[0x24 - 0x20];
    /* 0x24 */ s32 range_spl;          /* a range spline enabled on break, -1 = none */
    /* 0x28 */ s32 hit_fgm_cooldown; /* the hit sound cooldown -> lc.kind21.hit_fgm_cooldown */
} GroundYakuKind21Param;

/* gryakuinvisibleball.c */
typedef struct GroundYakuInvisibleBallParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 coll_part;           /* lc.invisibleBall.coll_joint's joint (GrGlobal.partsAll.parts index) */
    /* 0x08 */ s32 var_visible_coll_part;    /* lc.invisibleBall.var_visible_coll_joint's joint */
    /* 0x0C */ s32 var_restore_timer;       /* -> lc.invisibleBall.timer when the ball is hidden */
    /* 0x10 */ s32* switchZone; /* the switch zones (GrSwitchParam refId, the GrGlobal.switchAll.zone index) this yaku registers on: grSetSwitchZoneGObj */
    /* 0x14 */ s32 switchZoneNum;
    /* 0x18 */ s32 range_spline; /* enabled by grYakuInvisibleBall_Trigger (the hidden state), disabled by gryakuinvisibleball_UpdateRestoreWhenZoneClear; -1 = none */
    /* 0x1C */ s32 zone_joint;   /* a joint index whose collision zone grYakuInvisibleBall_Init looks up (grcoll_FindZone), -1 = none */
    /* 0x20 */ GroundYakuEffectEntry* effects; /* requested on each switch (gryakuinvisibleball_UpdateRestoreWhenZoneClear / grYakuInvisibleBall_Trigger) */
    /* 0x24 */ s32 effectNum;
} GroundYakuInvisibleBallParam;

/* gryakurisingcube.c */
typedef struct GroundYakuRisingCubePart {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 lower_frame;  /* gryakurisingcube_SetIndexedCollisionTargets: the lower state's frame at which this part's collision goes off */
    /* 0x08 */ s32 rise_frame;   /* ... and the rise state's frame at which it comes on (lc.risingCube.frame) */
    /* 0x0C */ s32 switch_coll;         /* 0 = the part's collision is never switched */
} GroundYakuRisingCubePart;
typedef struct GroundYakuRisingCubeParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ GroundYakuRisingCubePart* parts; /* [partNum]: lc.risingCube.coll_joints[i] is parts[i]'s joint */
    /* 0x08 */ s32 partNum;
    /* 0x0C */ s32 rise_motion;  /* the motions handed to Gr_StateChange: state 1 (rise), 2 (peak wait), 3 (lower) */
    /* 0x10 */ s32 peak_motion;  /* (state names: kar_wj's kar_gryakurisingcube_start_cube_*_state at the same addresses) */
    /* 0x14 */ s32 lower_motion;
    /* 0x18 */ s32 anim_index;   /* the global animation granim_StartPartTexAnim plays on joint_index with each motion, -1 = none */
    /* 0x1C */ s32* switchZone; /* the switch zones (GrSwitchParam refId, the GrGlobal.switchAll.zone index) this yaku registers on: grSetSwitchZoneGObj */
    /* 0x20 */ s32 switchZoneNum;
    /* 0x24 */ s32 down_spline;  /* course splines toggled in pairs, -1 = none: on in the idle state (grYakuRisingCubeIdle_Enter), */
    /* 0x28 */ s32 up_spline;    /* off from the rise state on, while up_spline is on (the ctrl's up / down targets) */
    /* 0x2C */ s32 down_range_spline; /* the same pair of range splines (grrangespline_SetSplineEnabled) */
    /* 0x30 */ s32 up_range_spline;
    /* 0x34 */ s32 var_init_kind;       /* the index of the init handler (state) entered at create */
} GroundYakuRisingCubeParam;
/* gryakurisingcube.c kind 45 */
typedef struct GroundYakuRisingCubeCtrlParam {
    /* 0x00 */ s32* switchZone; /* the switch zones (GrSwitchParam refId, the GrGlobal.switchAll.zone index) this yaku registers on: grSetSwitchZoneGObj */
    /* 0x04 */ s32 switchZoneNum;
    /* 0x08 */ s32* upTarget;          /* the up targets' yakumono GObj indices [0..upTargetNum) */
    /* 0x0C */ s32 upTargetNum;  /* "param->upTargetNum <= GrYakuRisingCubeCtrl_GObjNumMax" */
    /* 0x10 */ s32* downTarget;         /* the down targets' indices [0..downTargetNum) */
    /* 0x14 */ s32 downTargetNum;
    /* 0x18 */ GroundYakuRisingCubeCtrlSound* up_fgm; /* the up sound list of the rise state */
    /* 0x1C */ s32 up_fgm_num;    /* up_fgm's count: grYakuRisingCubeCtrl_Trigger copies the pair into lc */
    /* 0x20 */ GroundYakuRisingCubeCtrlSound* up_lower_fgm;/* up_fgm's list while the up target is in the lower state (3); up_fgm is the rise state's (1) */
    /* 0x24 */ s32 up_lower_fgm_num;    /* its count */
    /* 0x28 */ GroundYakuRisingCubeCtrlSound* down_fgm; /* the down sound list of the rise state */
    /* 0x2C */ s32 down_fgm_num;  /* down_fgm's count, likewise */
    /* 0x30 */ GroundYakuRisingCubeCtrlSound* down_lower_fgm;/* down_fgm's, likewise */
    /* 0x34 */ s32 down_lower_fgm_num;  /* its count */
} GroundYakuRisingCubeCtrlParam;

/* gryakugondola.c */
typedef struct GroundYakuGondolaParam {
    /* 0x00 */ s32 x0;
    /* 0x04 */ s32 joint;        /* the gondola's joint: its position / vectors (grGetPartsTranslate / grGetPartsAxisZ / grGetPartsAxisY) */
    u8 pad8[0xC - 0x8];
    /* 0x0C */ s32 release_joint;         /* the release zone's joint (zone kind 19, the joint of the stage's kind 18 yaku; grcoll_FindZone -> lc.gondola.release_zone) */
    /* 0x10 */ f32 launch_speed;          /* the launch speed (grYakuGondolaRide_Anim) */
    /* 0x14 */ Vec3* launch_dir;        /* the launch direction, NULL = towards grGetPartsAxisZ(joint) */
    /* 0x18 */ s32 launch_target;          /* a GrData24.gondola launch target, -1 = none */
} GroundYakuGondolaParam;
/* gryakugondola.c kind 47 */
typedef struct GroundYakuGondolaKind47Param {
    /* 0x00 */ s32* gondolas;          /* the gondolas' yakumono GObj indices [0..gondolaNum) */
    /* 0x04 */ s32 gondolaNum;
} GroundYakuGondolaKind47Param;

/* gryakucannon.c */
typedef struct GroundYakuCannonParam {
    /* 0x00 */ s32 cannon_id;           /* the id GroundYakuCatchZoneParam.cannon_ids lists */
    /* 0x04 */ s32 joint_index;      /* the yaku's joint (gryakuaudio_ConfigureFgmEmitterFromJoint in grYakuCannon_Init, gryakucannon_GetReferencePositionAndVectors) */
    /* 0x08 */ s32 user_timer;    /* a caught rider's lc.cannon.userInfo[].timer (gryakucannon_EnqueueUser) */
    /* 0x0C */ s32 shot_wait;               /* the wait after a shot -> lc.cannon.shot_wait (grYakuCannonIdle_Anim) */
    /* 0x10 */ s32 launch_target;              /* index into the stage's data->sub_anim_data->cannon table (gryakucannon_GetLaunchAnimJoint) */
    /* 0x14 */ s32 sfx;                 /* the launch sound */
} GroundYakuCannonParam;

/* gryakupushoutwall.c */
typedef struct GroundYakuPushOutWallMotion {
    /* 0x00 */ s32 wait;         /* -> lc.pushOutWall.wait (state 0's length) */
    /* 0x04 */ f32 var_return_rate;     /* state 1's animation rate: the way back after the wait */
    /* 0x08 */ f32 var_push_rate;       /* state 3's animation rate: started by the controller or the neighbour wall */
    /* 0x0C */ f32 xC;
} GroundYakuPushOutWallMotion;
typedef struct GroundYakuPushOutWallParam {
    /* 0x00 */ GroundYakuPushOutWallMotion* params;
    /* 0x04 */ s32 joint_index;  /* GrGlobal.partsAll.parts index: Gr_StateChange's joint (grYakuPushOutWallIdle_Enter, grYakuPushOutWallWait_Anim), the AObj slot (grYakuPushOutWallCtrl_Trigger) */
    /* 0x08 */ s32 var_return_motion;   /* state 1's animation (Gr_StateChange): ends in the rest state 2 */
    /* 0x0C */ s32 var_push_motion;     /* state 3's animation: started from rest (grYakuPushOutWallCtrl_Trigger, next_wall) */
    /* 0x10 */ s32 next_wall;    /* the stage yakumono index of lc.pushOutWall.next_wall (< 0: none) */
    /* 0x14 */ s32 next_delay;   /* -> lc.pushOutWall.next_delay */
} GroundYakuPushOutWallParam;

/* gryakupushoutwall.c kind 50 */
typedef struct GroundYakuPushOutWallCtrlParam {
    /* 0x00 */ s32* switchZone; /* the switch zones (GrSwitchParam refId, the GrGlobal.switchAll.zone index) this yaku registers on: grSetSwitchZoneGObj */
    /* 0x04 */ s32 switchZoneNum;
    /* 0x08 */ s32* target;          /* the walls' yakumono GObj indices [0..targetNum) */
    /* 0x0C */ s32 targetNum;
    /* 0x10 */ s32* endTarget;         /* the end targets' yakumono GObj indices [0..endTargetNum) */
    /* 0x14 */ s32 endTargetNum;
} GroundYakuPushOutWallCtrlParam;

/* gryakulighttunnel.c kind 51, the light-zone controller */
typedef struct GroundYakuLightTunnelZone {
    /* 0x00 */ s32 close_delay;           /* the close delay -> lc.lightTunnel.close_delay */
    /* 0x04 */ struct LbAreaLightDesc* light_lit;/* the light-zone apply's two blend sources: this at 1 (fully lit) ... */
    /* 0x08 */ struct LbAreaLightDesc* light_unlit;/* ... this at 0 */
} GroundYakuLightTunnelZone;
typedef struct GroundYakuLightTunnelParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 motions;           /* the idle motions and the opening */
    /* 0x08 */ s32 var_wait_motion;     /* state 2: the wait with the zones fully lit */
    /* 0x0C */ s32 close_motion;        /* state 3 */
    /* 0x10 */ s32* switchZone; /* the switch zones (GrSwitchParam refId, the GrGlobal.switchAll.zone index) this yaku registers on: grSetSwitchZoneGObj */
    /* 0x14 */ s32 switchZoneNum;
    /* 0x18 */ s32* light_zones;        /* the light zones [0..light_zone_num): GrColl.zone indices */
    /* 0x1C */ s32 light_zone_num;
    /* 0x20 */ GroundYakuLightTunnelZone* zone; /* its close_delay goes to lc.lightTunnel.close_delay (gryakulighttunnel.c) */
} GroundYakuLightTunnelParam;
/* gryakupillar.c kind 52 (Gr_YakuKind_Pillar) */
typedef struct GroundYakuPillarParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 coll_part;           /* the collision joint (gp->partsAll.parts index) */
    /* 0x08 */ s32 move_part;           /* the moving joint (gp->partsAll.parts index; lc.pillar.jobj) */
    /* 0x0C */ s32 var_open_motion;     /* state 1's animation, before the pillar is lifted (state 2 has none) */
    /* 0x10 */ s32 var_return_motion;       /* the return motion */
    /* 0x14 */ f32 rise_height;          /* the rise height (lc.pillar.speed = rise_height / rise_frames) */
    /* 0x18 */ s32 rise_frames;  /* the rise frames */
    /* 0x1C */ s32 coll_off_delay;      /* -> lc.pillar.timer in state 1: frames until the collision goes off */
    /* 0x20 */ s32 var_up_frames;           /* lc.pillar.timer at which it returns */
} GroundYakuPillarParam;
/* gryakupillar.c kind 53 (Gr_YakuKind_PillarCtrl) */
typedef struct GroundYakuPillarCtrlParam {
    /* 0x00 */ s32 delay_range;           /* the pillars' random delay range (HSD_Randi) */
    /* 0x04 */ s32* fallPillarNumTable;  /* by ranking: the pillars to raise */
    /* 0x08 */ s32 fallPillarNumTableSize; /* "ranking < param->fallPillarNumTableSize" */
    /* 0x0C */ s32* switchZone; /* the switch zones (GrSwitchParam refId, the GrGlobal.switchAll.zone index) this yaku registers on: grSetSwitchZoneGObj */
    /* 0x10 */ s32 switchZoneNum;
    /* 0x14 */ s32* target;         /* the pillars' yakumono GObj indices [0..targetNum) */
    /* 0x18 */ s32 targetNum;    /* "param->targetNum <= GrYakuPillarCtrl_GObjNumMax" */
} GroundYakuPillarCtrlParam;
/* kind 39 (refs/kar_wj: gryakupillar.c; its own TU) */
typedef struct GroundYakuPillarKind39Param {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 coll_part;           /* the collision joint (gp->partsAll.parts index) */
    /* 0x08 */ s32* ef_joint;          /* the effect joints [0..ef_joint_num) (ef_joint[0] also places the fgm track) */
    /* 0x0C */ s32 ef_joint_num;
    /* 0x10 */ s32 drop_motion;          /* the drop motion */
    /* 0x14 */ s32 raise_motion;          /* the raised / respawn motion */
    /* 0x18 */ GroundYakuEffectEntry* drop_ef; /* the drop effects [0..drop_ef_num) per joint */
    /* 0x1C */ s32 drop_ef_num;
    /* 0x20 */ s32 drop_delay;          /* the drop delay -> lc.pillarKind39.timer */
    /* 0x24 */ f32 drop_speed;          /* the contact speed that drops it */
    /* 0x28 */ s32 hide_on_drop;          /* hide the joint while dropped */
} GroundYakuPillarKind39Param;

/* gryakuanimfloor.c kind 54 */
typedef struct GroundYakuAnimFloorParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 motions;           /* the motions handed to Gr_StateChange: state 0..2 (motions), state 3 (var_return_motion) */
    /* 0x08 */ s32 var_return_motion;   /* the motion of the way back (state 3, entered when the floor is no longer pressed) */
    /* 0x0C */ f32 var_rate;           /* their rates */
    /* 0x10 */ f32 var_return_rate;     /* its animation rate */
    /* 0x14 */ s32 zone_joint;          /* the contact zone's joint, -1 = none */
} GroundYakuAnimFloorParam;
/* kind 55 (its own TU): the joint that swings back to its rest rotation (lc.animFloorKind55.rest_rot) when pushed */
typedef struct GroundYakuAnimFloorKind55Param {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 motion;           /* the motion handed to Gr_StateChange */
    /* 0x08 */ f32 length;       /* length * (mass * length) / 12 -> lc.animFloorKind55.inertia (a rod's moment of inertia) */
    /* 0x0C */ f32 mass;
    /* 0x10 */ f32 stiffness;    /* the restoring factor: torque = -(angle * stiffness - push) */
    /* 0x14 */ f32 swing_limit;  /* the swing limit (degrees) */
    /* 0x18 */ f32 damping;          /* the per-frame damping of lc.animFloorKind55.speed */
    /* 0x1C */ f32 rest_range;          /* the rest range (degrees) that re-arms the sound (armed) */
} GroundYakuAnimFloorKind55Param;
/* gryakubreakcoral.c kinds 24..29 (grYakuBreakCoral_Init / grYakuBreakCoralGate_Create / grYakuBreakCoralStar_Create init them, grYakuBreakCoral_CollFunc is the coll_func) */
typedef struct GroundYakuBreakCoralParam {
    /* 0x00 */ s32 joint_index;  /* the model joint (gp->partsAll.parts: hidden on break when hide_on_break) */
    /* 0x04 */ s32 coll_part;           /* the collision joint (gp->partsAll.parts index) */
    /* 0x08 */ s32 ef_part;           /* the joint the break effects follow */
    /* 0x0C */ s32 hit_motion;           /* the motion of a hit that does not break it, -1 = none */
    /* 0x10 */ s32 break_motion; /* the break motion (Gr_StateChange state 2 after the break effects; as GroundYakuBreakIcicleParam.break_motion) */
    /* 0x14 */ struct GrYakuDamageFalloff* falloff; /* the damage falloff (gryakubreakcommon_TestDamageFalloffThreshold) */
    /* 0x18 */ GroundYakuEffectEntry* efBreak; /* the break effects [0..efBreakNum) */
    /* 0x1C */ s32 efBreakNum;   /* "param->efBreakNum <= GrYakuBreakCoral_RemoveEffectIdNumMax" */
    /* 0x20 */ s32 hide_on_break; /* hide the joint on break (as GroundYakuBreakHpCollKind36Param.hide_on_break) */
    /* 0x24 */ s32 coll_result;          /* the coll_func result on break */
    /* 0x28 */ struct GrYakuBreakPowerUp* powerups; /* the powerups (gryakubreakcommon_SpawnItems) */
} GroundYakuBreakCoralParam;
/* gryakubreakicicle.c kind 31 */
typedef struct GroundYakuBreakIcicleParam {
    /* 0x00 */ s32 joint_index;  /* the model joint (gp->partsAll.parts: hidden while broken) */
    /* 0x04 */ s32 coll_part;           /* the collision joint (gp->partsAll.parts index) */
    /* 0x08 */ s32 ef_part;           /* the joint the effects and the fgm track follow */
    /* 0x0C */ s32 hit_motion;           /* the motions handed to Gr_StateChange: first hit (hit_motion, -1 = breaks at once), */
    /* 0x10 */ s32 break_motion;  /*  break (break_motion), restore (restore_motion; state 3, which shows the model and re-enables the joint) */
    /* 0x14 */ s32 restore_motion;
    /* 0x18 */ struct GrYakuDamageFalloff* falloff; /* the damage falloff (gryakubreakcommon_TestDamageFalloffThreshold) */
    /* 0x1C */ GroundYakuEffectEntry* efBreak; /* the break effects [0..efBreakNum) */
    /* 0x20 */ s32 efBreakNum;   /* the efBreak / efBreakNum pair of the other break params (coral, rock, ...) */
    /* 0x24 */ s32 restore_delay;          /* the restore delay -> lc.breakIcicle.restore_delay */
    /* 0x28 */ s32 zone_joint;          /* the contact zone's joint, -1 = none */
} GroundYakuBreakIcicleParam;
/* gryakubreakrock.c kind 40: the gauge block (param gauge) */
typedef struct GroundYakuBreakRockGauge {
    /* 0x00 */ f32 start_value;           /* the start value of lc.breakRock.gauge */
    /* 0x04 */ s32 intangible_frames;   /* per hit: collision off for this many frames (lc.breakRock.timer), 0 = never */
    /* 0x08 */ s32 prefall_rate;        /* the standing animation's rate in the prefall state (1 while it stands) */
    /* 0x0C */ s32 snap_to_ground;           /* gryakucommon_SyncJobjToEventposMatrix arguments */
    /* 0x10 */ f32 scale;               /* the model's scale at the eventpos */
} GroundYakuBreakRockGauge;
/* gryakubreakrock.c kind 40 (grYakuBreakRock_Init, gryakubreakrock.c) */
typedef struct GroundYakuBreakRockParam {
    /* 0x00 */ s32 joint_index;  /* the model joint (gyp->partsAll.parts: hidden while broken) */
    /* 0x04 */ s32 anim_joint;           /* the collision / animated joint (gyp->partsAll.parts index) */
    /* 0x08 */ s32 x8;
    /* 0x0C */ s32 rise_motion;         /* the motion of rising out of the ground: held in states 0 and 6, played in 1 */
    /* 0x10 */ s32 stand_anim;          /* the animation entry played on anim_joint while the rock stands and before it falls (states 2 and 3) */
    /* 0x14 */ s32 stage_dobj_anim;          /* the damage-stage dobj animation (gryakuanim_StartDobjAnimForEntry) */
    /* 0x18 */ s32 stand_motion;        /* the motion of the standing rock (states 2, 3; held in 4, broken) */
    /* 0x1C */ s32 fall_motion;         /* the motion of the fall (state 5) */
    /* 0x20 */ s32 x20;
    /* 0x24 */ struct GrYakuBreakPowerUp* powerups; /* the powerups (gryakubreakcommon_SpawnItems) */
    /* 0x28 */ GroundYakuBreakRockGauge* gauge;
    /* 0x2C */ f32* stage_thresholds;         /* the damage-stage thresholds of lc.breakRock.gauge / gauge->start_value [0..damage_stage_num) */
    /* 0x30 */ s32 damage_stage_num;
    /* 0x34 */ GroundYakuEffectEntry* efHit;/* the hit effects [0..efHitNum) */
    /* 0x38 */ s32 efHitNum;
    /* 0x3C */ GroundYakuEffectEntry* efBreak; /* the break effects [0..efBreakNum) */
    /* 0x40 */ s32 efBreakNum;   /* "param->efBreakNum <= GrYakuBreakRock_RemoveEffectIdNumMax" */
    /* 0x44 */ s32 fall_coll_frames;    /* frames into the fall until the joint's collision goes off (lc.breakRock.timer) */
    /* 0x48 */ s32 start_delay;          /* the start delay -> lc.breakRock.timer (grYakuBreakRock_Reset) */
} GroundYakuBreakRockParam;
/* gryakubreakhouse.c kinds 22/23 (grYakuBreakHouse_Init, gryakubreakhouse.c) */
typedef struct GroundYakuBreakHouseParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 motion;           /* the motion handed to Gr_StateChange */
    /* 0x08 */ f32* gauge;          /* gauge[0] is the start value of lc.breakHouse.gauge */
    /* 0x0C */ f32* stage_thresholds;          /* the damage-stage thresholds [0..stage_num) */
    /* 0x10 */ s32 stage_num;    /* the damage-stage count (grYakuBreakHouse_CollFunc steps lc.breakHouse.damage_stage up to stage_num - 1) */
    /* 0x14 */ GroundYakuEffectEntry* hit_ef; /* the hit effects [0..hit_ef_num), requested once hit_ef_cooldown has run out */
    /* 0x18 */ s32 hit_ef_num;
    /* 0x1C */ GroundYakuEffectEntry* efBreak; /* the break effects [0..efBreakNum) */
    /* 0x20 */ s32 efBreakNum;
    /* 0x24 */ s32 hide_on_break;          /* hide the joint on break (HSD_JObjSetFlagsAll 0x10) */
    /* 0x28 */ s32 coll_result;          /* the coll_func result on break */
    /* 0x2C */ s32 hit_ef_cooldown;          /* the hit effect cooldown -> lc.breakHouse.hit_ef_cooldown */
    /* 0x30 */ struct GrYakuBreakPowerUp* powerups; /* the powerups (gryakubreakcommon_SpawnItems) */
} GroundYakuBreakHouseParam;

/* gryakubreakfloor.c kind 32: the crack stages */
typedef struct GroundYakuBreakFloorStages {
    /* 0x00 */ s32* durations;          /* the stage durations [0..crackStateNum) -> lc.breakFloor.timer */
    /* 0x04 */ s32 crackStateNum;  /* the stage count ("param->wpp->crackStateNum") */
    /* 0x08 */ s32 restore_delay;       /* the wait after the break */
} GroundYakuBreakFloorStages;
typedef struct GroundYakuBreakFloorParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 motions;           /* the motions handed to Gr_StateChange: idle, crack, break, restore */
    /* 0x08 */ s32 break_motion;
    /* 0x0C */ s32 restore_motion;
    /* 0x10 */ GroundYakuBreakFloorStages* wpp; /* "param->wpp->crackStateNum" (gryakubreakfloor.c:0x8E) */
    /* 0x14 */ s32 zone_joint;          /* the contact zone's joint, -1 = none */
    /* 0x18 */ GroundYakuEffectEntry* crack_ef; /* the crack effects [0..crack_ef_num) */
    /* 0x1C */ s32 crack_ef_num;
    /* 0x20 */ GroundYakuEffectEntry* break_ef; /* the break effects [0..break_ef_num) */
    /* 0x24 */ s32 break_ef_num;
} GroundYakuBreakFloorParam;
/* gryakubreakfan.c kind 30 */
typedef struct GroundYakuBreakFanParam {
    /* 0x00 */ s32 break_part;  /* the part hidden on break (hide_on_break != 0) and Gr_StateChange's joint */
    /* 0x04 */ s32 fgm_joint;           /* the joint its sound track and the break effects are kept at */
    /* 0x08 */ s32 idle_motion;         /* Gr_StateChange's animation of state 0 */
    /* 0x0C */ s32 break_motion;        /* ... of state 1 */
    /* 0x10 */ s32 x10;
    /* 0x14 */ struct GroundYakuEffectEntry* efBreak; /* the break effects [efBreakNum] */
    /* 0x18 */ s32 efBreakNum; /* gryakubreakfan.c:0xA1 asserts <= GrYakuBreakFan_RemoveEffectIdNumMax (3) */
    /* 0x1C */ s32 hide_on_break;       /* nonzero: break_part is hidden */
} GroundYakuBreakFanParam;
/* kind 56 (grYakuTimedGate_Init) */
typedef struct GroundYakuLaserGateKind56Param {
    /* 0x00 */ s32 joint_index;  /* the animated joint (Gr_StateChange, JObj_IsAnimPlaying) */
    /* 0x04 */ s32 coll_part;           /* the collision joint -> lc.laserGateKind56.coll_joint */
    /* 0x08 */ s32 var_open_motion;           /* the open motion */
    /* 0x0C */ s32 var_open_delay;           /* the open delay range [var_open_delay, var_open_delay_max) */
    /* 0x10 */ s32 var_open_delay_max;      /* the open delay is var_open_delay + rand(this - var_open_delay) */
    /* 0x14 */ s32 var_open_fgm;          /* the stage fgm entry played on opening, -1 = none */
} GroundYakuLaserGateKind56Param;
/* gryakulasergate.c kind 57 */
typedef struct GroundYakuLaserGateParam {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 run_joint;           /* the joint shown while the gate runs (HSD_JObjClearFlags / SetFlags 0x10) */
    /* 0x08 */ s32 run_motion;           /* the motions handed to Gr_StateChange: run (run_motion), stop (stop_motion), restart (restart_motion) */
    /* 0x0C */ s32 restart_motion;      /* state 3 */
    /* 0x10 */ s32 stop_motion;         /* state 1 */
    /* 0x14 */ s32 wait;          /* the wait -> lc.laserGate.wait_timer */
} GroundYakuLaserGateParam;
/* gryakulasergate.c kind 58 */
typedef struct GroundYakuLaserGateCtrlParam {
    /* 0x00 */ s32* switchZone; /* the switch zones (GrSwitchParam refId, the GrGlobal.switchAll.zone index) this yaku registers on: grSetSwitchZoneGObj */
    /* 0x04 */ s32 switchZoneNum;
    /* 0x08 */ s32* target;          /* the gates' yakumono GObj indices [0..targetNum) */
    /* 0x0C */ s32 targetNum;    /* "0 < param->targetNum && param->targetNum <= GrYakuLaserGateCtrl_GObjNumMax" */
} GroundYakuLaserGateCtrlParam;
/* kind 59 (gryakuenemymover.c, its own TU) */
typedef struct GroundYakuBreakFloorKind59Param {
    u8 pad0[0x14];
    /* 0x14 */ s32 end_wait;          /* the endpoint wait -> lc.breakFloorKind59.wait_timer */
} GroundYakuBreakFloorKind59Param;

/* gryakubreakcoll.c (refs/kar_wj BreakCollParam / BreakCollTarget) */
typedef struct GroundYakuBreakCollTarget {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 collision_joint_index;
    /* 0x08 */ s32 effect_resource;  /* the part handed to gryakueffect_RequestByEntryMode */
    /* 0x0C */ s32 motion;           /* the break motion handed to Gr_StateChange (kar_wj: path_nodes) */
} GroundYakuBreakCollTarget;
typedef struct GroundYakuBreakCollParam {
    /* 0x00 */ GroundYakuBreakCollTarget* targets;
    /* 0x04 */ s32 targetNum;        /* "i < param->targetNum" */
    /* 0x08 */ struct GrYakuDamageFalloff* damage_falloff;
    /* 0x0C */ GroundYakuEffectEntry* effect_entries;
    /* 0x10 */ s32 efBreakNum;       /* "param->efBreakNum <= GrYakuBreakColl_RemoveEffectIdNumMax" */
    /* 0x14 */ s32 hide_joint;
} GroundYakuBreakCollParam;

/* kind 65 (refs/kar_wj *_kind65_random_timer_fgm_loop) */
typedef struct GroundYakuBreakHpCollKind65Param {
    /* 0x00 */ f32 fire_scale;          /* the EfKind_StationfireStart / StationfireEnd effects' scale (efRequest 0x6D's float) */
    /* 0x04 */ s32 fgm_interval_min;    /* lc.breakHpCollKind65.fgm_timer = min + rand(max - min) (grYakuStationFire_Anim) */
    /* 0x08 */ s32 fgm_interval_max;
} GroundYakuBreakHpCollKind65Param;

/* gryakubreakhpcoll.c kinds 36..38 (its assert "Gr_YakuKind_BreakHpCollDoor <= yakuKind && yakuKind <= Gr_YakuKind_BreakHpCollHouse";
 * work lc.breakHpColl): breakable targets with hit points; alt picks one of two joints per alternate at random */
typedef struct GroundYakuBreakHpCollTarget {
    /* 0x00 */ s32 part;           /* the stage joint: hidden on break, grGetPartsTranslate, Gr_StateChange's joint */
    /* 0x04 */ s32 coll_part;           /* the collision joint (grcoll_FindJoint(parts[coll_part].jobj)) */
    /* 0x08 */ s32 ef_part;           /* the part handed to gryakueffect_RequestByEntryMode */
    /* 0x0C */ s32 crack_motion;   /* the crack motion handed to Gr_StateChange (mode 1, frame = the target's crack stage) */
    /* 0x10 */ s32 break_motion;          /* the break motion handed to Gr_StateChange */
} GroundYakuBreakHpCollTarget;
typedef struct GroundYakuBreakHpCollDebris { /* grYakuBreakHpColl_SpawnAltDebris: an item spawned at the alternate's joint */
    /* 0x00 */ Vec3 pos;         /* in the joint's frame */
    /* 0x0C */ s32 gene_group;          /* the box generator group the item is drawn from (CityItemSpawn_GetRandomItemID's kind), as ItWork.gene_group */
    /* 0x10 */ s32 item_group;          /* the item group drawn (CityItemSpawn_GetRandomItemID's match, -1 = any) */
    /* 0x14 */ s32 debris_mode;          /* the mode handed to itlib_SpawnItemAtPos */
} GroundYakuBreakHpCollDebris;
typedef struct GroundYakuBreakHpCollDebrisList {
    /* 0x00 */ GroundYakuBreakHpCollDebris* entries;
    /* 0x04 */ s32 num;
} GroundYakuBreakHpCollDebrisList;
typedef struct GroundYakuBreakHpCollAltEntry {
    /* 0x00 */ s32 part;           /* the joint used when the mask bit is set */
    /* 0x04 */ s32 alt_part;     /* the joint used otherwise */
    /* 0x08 */ s32 base_part;           /* the joint the debris positions are relative to */
    /* 0x0C */ GroundYakuBreakHpCollDebrisList* debris; /* spawned when the alternate breaks with its bit clear (grYakuBreakHpColl_SpawnAltDebris) */
} GroundYakuBreakHpCollAltEntry;
typedef struct GroundYakuBreakHpCollAlt {
    /* 0x00 */ GroundYakuBreakHpCollAltEntry* entries;
    /* 0x04 */ s32 entry_num;    /* gryakulib_RandomChooseKOfNMask(n, k): n */
    /* 0x08 */ s32 pick_num;     /* k */
} GroundYakuBreakHpCollAlt;
typedef struct GroundYakuBreakHpCollKind36Param {
    /* 0x00 */ GroundYakuBreakHpCollTarget* targets; /* the targets [0..targetNum) */
    /* 0x04 */ s32 targetNum;           /* the target count (the cleanup grYakuBreakHpColl_Free loops over it) */
    /* 0x08 */ struct GrYakuDamageFalloff* damage_falloff; /* gryakubreakcommon_ApplyDamageFalloffToBreakGauge's block (as
                                 * GroundYakuBreakCollParam's); hp: each target's start hit points */
    /* 0x0C */ f32* crack_thresholds; /* hp / damage_falloff->hp thresholds of the crack stages (grYakuBreakHpColl_CollFunc: lc.breakHpColl.crack_stage + 1) */
    /* 0x10 */ s32 x10;
    /* 0x14 */ GroundYakuEffectEntry* efCrack; /* the hit effects [0..efCrackNum) */
    /* 0x18 */ s32 efCrackNum;   /* "param->efCrackNum <= GrYakuBreakHpColl_RemoveEffectIdNumMax" (3) */
    /* 0x1C */ GroundYakuEffectEntry* efBreak; /* the break effects [0..efBreakNum) */
    /* 0x20 */ s32 efBreakNum;   /* "param->efBreakNum <= GrYakuBreakHpColl_RemoveEffectIdNumMax" (3) */
    /* 0x24 */ s32 hide_on_break;          /* hide the target's joint on break */
    /* 0x28 */ s32 crack_cooldown; /* frames between the efCrack hit effects, copied to lc.breakHpColl.crack_cooldown */
    /* 0x2C */ GroundYakuBreakHpCollAlt* alt;
} GroundYakuBreakHpCollKind36Param;

/* gryakubreakhpcoll.c kind 68, the lighthouse (refs/kar_wj kar_gryakubreakhpcoll_*_kind68_*) */
/* kind 67's parameters (gryakuufo.c): a table of motion entries, one picked at random per appearance. */
typedef struct GroundYakuBreakHpCollKind67Entry {
    /* 0x00 */ s32 x[8];                /* x[0] the GrData24.breakHpCollKind67 anim, x[1..5] the frames of the states, x[6] the
                                         * motion length, x[7] the frame the items spawn on */
} GroundYakuBreakHpCollKind67Entry;
typedef struct GroundYakuBreakHpCollKind67Table {
    /* 0x0 */ GroundYakuBreakHpCollKind67Entry* entries;
    /* 0x4 */ s32 count;
} GroundYakuBreakHpCollKind67Table;
typedef struct GroundYakuBreakHpCollKind67Points {
    /* 0x0 */ Vec3* pts;                /* the item spawn points (joint space) */
    /* 0x4 */ s32 num;
} GroundYakuBreakHpCollKind67Points;
typedef struct GroundYakuBreakHpCollKind67Param {
    /* 0x00 */ GroundYakuBreakHpCollKind67Table* tbl;
    /* 0x04 */ s32 joint_idx;                  /* the joint (partsAll.parts[joint_idx]) the lines and the volume follow */
    /* 0x08 */ f32 var_open_anim_len;   /* state 1 (opening): the joint animation's length, spread over the state's frames */
    /* 0x0C */ f32 var_close_anim_len;  /* the same of state 3 (closing) */
    /* 0x10 */ Vec3 line1_a;            /* line 1, joint space (lbarealight_SetLinePos(lc.light1, a, b)) */
    /* 0x1C */ Vec3 line1_b;
    /* 0x28 */ struct LbAreaLightDesc light1; /* line light 1: lbarealight_CreateLine(&light1) -> lc.light1 */
    /* 0x78 */ Vec3 line2_a;            /* line 2 (lc.light2) */
    /* 0x84 */ Vec3 line2_b;
    /* 0x90 */ struct LbAreaLightDesc light2; /* line light 2: lbarealight_CreateLine(&light2) -> lc.light2 */
    /* 0xE0 */ Vec3 volume;                /* the volume's endpoints and size (lc.shadow_gobj) */
    /* 0xEC */ Vec3 volume_b;           /* the second endpoint (SimpleShadow_SetEndpoints(.., volume, volume_b)) */
    /* 0xF8 */ f32 volume_size;         /* the extents are K * volume_size on every axis (SimpleShadow_SetExtents) */
    /* 0xFC */ GroundYakuBreakHpCollKind67Points* item_points;
} GroundYakuBreakHpCollKind67Param;
/* kind 66 (grYakuSecretChamber_Create; spawnSecretChamberItems spawns event item 9 at each point, moved into the event location's basis) */
typedef struct GroundYakuKind66Points {
    /* 0x00 */ Vec3* pos;
    /* 0x04 */ s32 num;
} GroundYakuKind66Points;
typedef struct GroundYakuKind66Param {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32 anim_entry;                  /* the animation handed to Gr_StateChange */
    /* 0x08 */ GroundYakuKind66Points* items;
} GroundYakuKind66Param;
typedef struct GroundYakuBreakHpCollKind68Param {
    /* 0x00 */ s32 joint_index;
    /* 0x04 */ s32* segments;        /* segment ids [0..segment_count) (grGetPartsTranslate / grGetPartsAxisY) */
    /* 0x08 */ s32 segment_count;
    /* 0x0C */ s32* zones;           /* GrGlobal.zone ids [0..zoneNum): enabled set while the light is on (LighthouseStart_Anim / LighthouseActive_Anim) */
    /* 0x10 */ s32 zoneNum;
    /* 0x14 */ s32 start_motion;        /* the motion of state 2 (the event begins); motions handed to Gr_StateChange */
    /* 0x18 */ s32 light_motion;        /* the motion of state 3 (the light is on) */
    /* 0x1C */ s32 end_motion;          /* the motion of state 4 (the event ends) */
    /* 0x20 */ s32 idle_motion;      /* states 0 / 1 (LighthouseIdle_Enter; refs/kar_wj start_kind68_idle_motion) */
    /* 0x24 */ f32 light_length;        /* the light cone's length along each segment joint's -Y axis */
    /* 0x28 */ f32 light_radius_growth; /* the cone's radius = growth * (0..1 along it) + light_radius */
    /* 0x2C */ f32 light_radius;        /* the cone's radius at the joint */
    /* 0x30 */ f32* var_light_heal_max; /* the most HP the light gives per call */
} GroundYakuBreakHpCollKind68Param;

/* gryakuwhispywoods.c (refs/kar_wj WhispyParam / WhispyEditParam) */
typedef struct GroundYakuWhispyEdit {
    /* 0x00 */ s32 hit_count;
    /* 0x04 */ s32 waitExMotionReqCountMin;
    /* 0x08 */ s32 waitExMotionReqCountMax;
} GroundYakuWhispyEdit;
typedef struct GroundYakuWhispyWoodsParam {
    /* 0x00 */ s32 joint_index;
    /* motions handed to Gr_StateChange per state (kar_wj idle / extra / damage / break_path_nodes; the
     * waitExMotionReqCount assert names state 1's) */
    /* 0x04 */ s32 idle_motion;    /* state 0 */
    /* 0x08 */ s32 wait_ex_motion; /* state 1, after wait_timer waits */
    /* 0x0C */ s32 damage_motion;  /* state 2, a hit that leaves hits */
    /* 0x10 */ s32 break_motion;   /* state 3, the last hit */
    /* 0x14 */ GroundYakuWhispyEdit* edit;
} GroundYakuWhispyWoodsParam;
/* kind 61 (grYakuTimedMotion_Init / grYakuTimedMotionWait_Enter / grYakuTimedMotionWait_Anim / grYakuTimedMotionActive_Anim) */
typedef struct GroundYakuBreakHpCollKind61Spawn { /* grYakuTimedMotionActive_Anim: one timed sound */
    /* 0x0 */ s32 id;     /* the fgm entry id (graudio_PlayFgmEntryId) */
    /* 0x4 */ s32 frame;  /* the lc.breakHpCollKind61.timer count it plays at */
    /* 0x8 */ s32 joint;  /* the position it plays at (grGetPartsTranslate) */
} GroundYakuBreakHpCollKind61Spawn;
typedef struct GroundYakuBreakHpCollKind61Param {
    /* 0x00 */ s32 joint_index;  /* Gr_StateChange's joint, gryakuaudio_ConfigureFgmEmitterFromJoint */
    /* 0x04 */ s32 stage_joint[2];    /* two stage animations: GrGlobal.partsAll.parts[stage_joint[i]] plays
                                    * GrData.anims[stage_anim[i]] with the yaku's motion (granim_StartPart /
                                    * granim_StepPart), -1 = none */
    /* 0x0C */ s32 motion;           /* the motion handed to Gr_StateChange */
    /* 0x10 */ s32 stage_anim[2];
    /* 0x18 */ f32 restart_rate;          /* the rate grYakuTimedMotionWait_Anim restarts the motion with */
    /* 0x1C */ s32 wait_min;     /* the wait range [wait_min, wait_max) (grYakuTimedMotionWait_Enter); 0 restarts at once (grYakuTimedMotionActive_Anim) */
    /* 0x20 */ s32 wait_max;
    /* 0x24 */ s32* fgm_frames;         /* grYakuTimedMotionActive_Anim: frames [0..fgm_frame_num) at which the yaku's own fgm may play */
    /* 0x28 */ s32 fgm_frame_num;
    /* 0x2C */ f32 fgm_chance;   /* played when HSD_Randf() <= this */
    /* 0x30 */ GroundYakuBreakHpCollKind61Spawn* fgm_spawns; /* [0..fgm_spawn_num): sounds of entry fgm[0] (lc.breakHpCollKind61.fgm[0]) */
    /* 0x34 */ s32 fgm_spawn_num;
    /* 0x38 */ GroundYakuBreakHpCollKind61Spawn* var_sub_fgm_spawns; /* [0..var_sub_fgm_spawn_num): sounds of entry fgm[1] (lc.breakHpCollKind61.fgm[1]) */
    /* 0x3C */ s32 var_sub_fgm_spawn_num;
    /* 0x40 */ struct GrFgmParam* fgm[2]; /* the two sound entries (lc.breakHpCollKind61.fgm[i]), NULL = none */
} GroundYakuBreakHpCollKind61Param;

/* kind 63 (gryakupointtarget.c, lc.pointPanel): not the whispy woods param (anim_rate is a float) */
typedef struct GroundYakuKind63Param {
    /* 0x00 */ s32 joint_index;  /* the animated joint (gryakuanim_SetPartAnimRate, gryakuanim_GetPartCurrFrame, Gr_StateChange) */
    /* 0x04 */ s32 height_part;         /* the parts index whose matrix [1][1] bounds the hit height */
    /* 0x08 */ f32 anim_rate;           /* joint_index's animation rate */
} GroundYakuKind63Param;

typedef union GroundYakuParam {
    void* raw;
    GroundYakuCommonParam* common;
    GroundYakuDownForceZoneParam* downForceZone;
    GroundYakuCatchZoneParam* catchZone;
    GroundYakuKind19Param* kind19;
    GroundYakuRecoveryZoneParam* recoveryZone;
    GroundYakuRotJumpHillKind41Param* rotJumpHillKind41;
    GroundYakuRotJumpHillKind42Param* rotJumpHillKind42;
    GroundYakuKind21Param* kind21;
    GroundYakuInvisibleBallParam* invisibleBall;
    GroundYakuRisingCubeParam* risingCube;
    GroundYakuRisingCubeCtrlParam* risingCubeCtrl;
    GroundYakuGondolaParam* gondola;
    GroundYakuGondolaKind47Param* gondolaKind47;
    GroundYakuCannonParam* cannon;
    GroundYakuPushOutWallParam* pushOutWall;
    GroundYakuPushOutWallCtrlParam* pushOutWallCtrl;
    GroundYakuLightTunnelParam* lightTunnel;
    GroundYakuPillarParam* pillar;
    GroundYakuPillarCtrlParam* pillarCtrl;
    GroundYakuPillarKind39Param* pillarKind39;
    GroundYakuAnimFloorParam* animFloor;
    GroundYakuAnimFloorKind55Param* animFloorKind55;
    GroundYakuBreakCoralParam* breakCoral;
    GroundYakuBreakIcicleParam* breakIcicle;
    GroundYakuBreakRockParam* breakRock;
    GroundYakuBreakHouseParam* breakHouse;
    GroundYakuLaserGateKind56Param* laserGateKind56;
    GroundYakuLaserGateParam* laserGate;
    GroundYakuLaserGateCtrlParam* laserGateCtrl;
    GroundYakuBreakFloorParam* breakFloor;
    GroundYakuBreakFanParam* breakFan;
    GroundYakuBreakFloorKind59Param* breakFloorKind59;
    GroundYakuBreakCollParam* breakColl;
    GroundYakuBreakHpCollKind36Param* breakHpCollKind36; /* kinds 36..38 */
    GroundYakuBreakHpCollKind61Param* breakHpCollKind61;
    GroundYakuBreakHpCollKind65Param* breakHpCollKind65;
    GroundYakuBreakHpCollKind67Param* breakHpCollKind67;
    GroundYakuKind63Param* kind63;
    GroundYakuKind66Param* kind66;
    GroundYakuBreakHpCollKind68Param* breakHpCollKind68;
    GroundYakuWhispyWoodsParam* whispyWoods;
} GroundYakuParam;

typedef struct GroundYakuData {
    /* 0x00 */ GroundYakuParam param;   /* the module's parameter block: param.<module> */
    /* 0x04 */ GrDataCEnt** model_data;      /* the model's display description (game/grdispbbox.h) */
    /* 0x08 */ struct GrAnimSet* anims; /* the animation entries (granim_StartParts, gyp->anim_entry) */
    /* 0x0C */ struct GrCollDesc* localCollData; /* the collision description (grcoll_Setup ...; "!yaku_data->localCollData", gryaku.c) */
    /* 0x10 */ struct HurtTable* hurt; /* the hurt segments (grYakuInitHurtData / gryakulib_RefreshCollisionSegments), may be NULL */
    /* 0x14 */ struct GrFgmParam* fgm_param; /* refs/kar_wj YakuParamLink.fgm_param (game/grglobal.h) */
} GroundYakuData;

/* the yaku kinds HAL's asserts name (GroundYaku.kind, the kind argument of grYakuCreate and the gryaku_Create*
 * functions; grYakuFuncTable has 70 rows). Values from the compares that guard each assert. The common kinds
 * (GrYakuCommonData.kind, created through var_grYakuCommonCreateFuncs) run below Gr_YakuKind_CommonTerminate
 * ("common_data->kind < Gr_YakuKind_CommonTerminate", gryaku.c: `kind >= 16`), so it equals the first stage kind,
 * DownForceZone. Unnamed kinds stay numbers. */
enum {
    Gr_YakuKind_CommonTerminate = 0x10,
    Gr_YakuKind_DownForceZone = 0x10,   /* gryakudownforcezone.c */
    Gr_YakuKind_CatchZone = 0x11,       /* gryakucatchzone.c */
    Gr_YakuKind_RecoveryZone = 0x14,    /* gryakurecoveryzone.c */
    Gr_YakuKind_BreakCoral = 0x18,      /* gryakubreakcoral.c's first kind; its stage data (grDataDesert1) plays SFX_desert_coral_crash */
    Gr_YakuKind_BreakCoralGate = 0x1C,  /* the same file's kind 28: its stage data (grDataValley2) plays SFX_valley_gate_crash */
    Gr_YakuKind_BreakCoralStar = 0x1D,  /* kind 29: its stage data (grDataCity1) plays SFX_map_city_star_crash */
    Gr_YakuKind_BreakCollCoral = 0x21,  /* gryakubreakcoll.c, by grDataCity1: 10 targets + SFX_map_city_coral_crash = EndingCtAll BreakCoral (10) */
    Gr_YakuKind_BreakCollTree = 0x22,   /* 53 targets + SFX_map_city_tree_crash = BreakTree (53) */
    Gr_YakuKind_BreakCollStone = 0x23,  /* 41 targets + SFX_map_city_stone_crash = BreakGranit (14) + BreakKarst (27) */
    Gr_YakuKind_BreakHpCollDoor = 0x24, /* gryakubreakhpcoll.c: "Gr_YakuKind_BreakHpCollDoor <= yakuKind && yakuKind <= Gr_YakuKind_BreakHpCollHouse" */
    Gr_YakuKind_BreakHpCollHouse = 0x26,
    Gr_YakuKind_Cannon = 0x30,          /* gryakucannon.c (grlib.c grGetCannonAnimJoint: "grYakuGetKind(yakuGObj) == Gr_YakuKind_Cannon") */
    Gr_YakuKind_Pillar = 0x34,          /* gryakupillar.c */
    Gr_YakuKind_PillarCtrl = 0x35,
    Gr_YakuKind_LaserGate = 0x39,       /* gryakulasergate.c */
    Gr_YakuKind_LaserGateCtrl = 0x3A
};

typedef struct GroundYaku {
    /* 0x000 */ struct HSD_GObj* gobj;     /* the owner GObj */
    /* 0x004 */ s32 kind;                  /* Gr_YakuKind_* */
    /* 0x008 */ struct GroundYakuData* data;
    /* 0x00C */ GrDispBBox dispBBox;       /* display bbox records (gryakuanim_InitDisplayBboxRecords) */
    /* 0x01C */ GrColl coll;            /* the yaku's own collision tables, allocated from the GrGlobal pools by
                                         * grcoll_Setup (gryakuanim_InitCollisionRecords); grcoll_FindZone /
                                         * grcoll_FindZoneByKind look its zones up by jobj, as they do on &gp->coll */
    /* 0x064 */ GrPartsAll partsAll; /* the model's joints by index / DObjs (gryakuanim_UpdateVisibleModelParts) / PObjs
                                   * (game/grparts.h; grYakuAllocParts fills it; granim_StartParts /
                                   * grcoll_Setup / grdispbbox_InitRuntimeRecords take &partsAll) */
    /* 0x070 */ struct HSD_JObj* stage_jobj;      /* the stage joint the yaku hangs on: GrGlobal.partsAll.parts[idx].jobj (gryaku_CreateYakuAtPart), else NULL */
    /* 0x074 */ s32 state;                /* the current state: Gr_StateChange sets it, grYakuGetState returns it */
    /* 0x078 */ s32 common_num;         /* states below it use states_common (grYakuInitData: 0), as WnWork / ItWork common_num */
    /* 0x07C */ s32 anim_index;         /* Gr_StateChange's anim argument: anim_entry = &anims[anim_index], -1 = none
                                         * (as GroundYakuBreakHpCollKind61Param / GhWork anim_index) */
    /* 0x080 */ struct GroundYakuStateFuncs* state_cbs; /* the state callbacks of states < common_num (Gr_StateChange; grYakuInitData clears it) */
    /* 0x084 */ struct GroundYakuStateFuncs* states_kind; /* states >= common_num: states_kind[state - common_num] (grYakuInitData:
                                         * grYakuFuncTable[kind]->states; WnWork / EmWork states_kind) */
    /* 0x088 */ Vec3 forward;           /* the orientation's first vector made perpendicular to up ({0, 0, 1} at grYakuInitData) */
    /* 0x094 */ Vec3 up;                /* ... the second vector normalized ({0, 1, 0} at grYakuInitData) */
    /* 0x0A0 */ s32 xA0;
    /* 0x0A4 */ f32 scale;                 /* Gr_DefaultScale (grYakuInitData) */
    /* 0x0A8 */ s32 anchor_scope;                  /* the hurt table's anchor scope (HurtTable.anchor_scope, -1 without one; gryakucommon_GetJobjByAnchorScope) */
    /* 0x0AC */ f32 damage;             /* grYakuAddDamage adds each hit's HitDamage.taken, capped at 9999 (WnWork.damage) */
    /* 0x0B0 */ s32 attacker_ply;       /* the damage log's attacker player, 5 = none
                                         * (gryakulib_UpdateAttackerPly; ItWork / EmWork attacker_ply); the
                                         * break code credits it */
    /* 0x0B4 */ struct GrAnimSet* anim_entry;   /* the current animation entry (Gr_StateChange: data->anims[anim_index] or the global GrData.anims[anim_index]) */
    /* 0x0B8 */ struct HSD_JObj* anim_jobj; /* the JObj whose animation the yaku follows: its own
                                         * (gryakuanim_StartLocalAnim; gryakuanim_RemoveLocalAnim clears it) or a stage
                                         * part (gryakuanim_StartGlobalAnim; gryakuanim_RemoveGlobalAnim); anim_frame
                                         * reads its frame */
    /* 0x0BC */ Script script;           /* the yaku's opcode stream: grYakuSetFrameCommandStream points it at the anim
                                          * set's script, grYakuRunFrameCommands steps it, grYakuClearScript
                                          * (Command_Clear) clears it */
    u8 padD0[0xE0 - 0xD0];
    /* 0x0E0 */ f32 anim_frame;         /* the current animation frame: lbGetJObjCurrFrame(anim_jobj) while the entry
                                         * has an anim joint, else advanced by anim_rate per step
                                         * (gryakuanim_StepLocalAnimFrame / gryakuanim_StepGlobalAnimFrame); start frame
                                         * - rate at the start */
    /* 0x0E4 */ f32 anim_frame_ofs;     /* fn_gryaku_ResetAnimState clears it; grYakuRunFrameCommands runs the script at anim_frame + it (= RdWork / WnWork / ItWork.anim_frame_ofs) */
    /* 0x0E8 */ f32 anim_rate;          /* the start's rate argument (fb), 1.0 from fn_gryaku_ResetAnimState */
    /* 0x0EC */ struct HitObject* hit_coll;  /* the yaku's collision object (game/hitcoll.h; clobject_FreeHandle ...) */
    /* 0x0F0..0x108: the per-kind callbacks the yaku's GObj procs run (gryaku.c: grYakuThink (proc 1) calls anim_cb,
     * grYakuPhys (proc 4) phys_cb, grYakuEnvColl (proc 5) coll_cb, grYakuPostColl (proc 6) postcoll_cb: Gr_StateChange
     * copies the state row's f[0..3] into them; named after the same proc slots of ItStateCallbacks / WnStateCallbacks
     * / EmStateCallbacks anim / phys / coll / postcoll), grYakuTriggerThink trigger_cb; gryaku_ProcDamageCallbacks
     * calls damage_cb / hurtbox_detect_cb with the collision hit); grYakuInitData clears them */
    /* 0x0F0 */ void (*anim_cb)(struct HSD_GObj*);
    /* 0x0F4 */ void (*phys_cb)(struct HSD_GObj*);
    /* 0x0F8 */ void (*coll_cb)(struct HSD_GObj*);
    /* 0x0FC */ void (*postcoll_cb)(struct HSD_GObj*);
    /* 0x100 */ void (*damage_cb)(struct HSD_GObj*, struct HitDamage* damage); /* the hit taken (HitObject.damage); called
                                         * when damage.amount != 0, as RdWork / VcWork / ItWork / WnWork damage_cb */
    /* 0x104 */ void (*hurtbox_detect_cb)(struct HSD_GObj* gobj, struct HSD_GObj** owner); /* else, with &HitObject.detect_owner when that is set (RdWork / VcWork /
                                         * WnWork hurtbox_detect_cb, Melee's hurtbox_detect_cb line) */
    /* 0x108 */ void (*trigger_cb)(struct HSD_GObj*); /* run by grYakuTriggerThink before the hit-object update (WnWork / ItWork
                                         * trigger_cb); Gr_StateChange clears it */
    /* 0x10C */ s32 ef_group;              /* the yaku's effect group: gryakuanim_AllocEfGroup efAllocGroup,
                                          * gryakuanim_FreeEfGroup frees it; efRequest's group argument (as
                                          * vcwork.h ef_group) */
    /* 0x110 */ u64 var_effect_key;    /* only cleared, beside ef_group, as ItWork.effect_key */
    /* 0x118 */ GroundYakuFgm fgm;
    /* 0x12C */ u8 sync_anchor : 1; /* the model follows the stage joint every frame (grYakuPhys: grSyncRootAnchorJobjMatrix; the dash zones grSyncIndexedAnchorJobjMatrix) */
    u8 var_undo_stage_scale : 1; /* the anchor matrix is scaled by 1 / grGetStageScale() before it goes to the model */
    u8 var_coll_desc_dirty : 1; /* Gr_StateChange re-points the hurt segments while set (gryakulib_RefreshCollisionSegments clears it); no setter in C (= RdWork / VcWork / WnWork coll_desc_dirty) */
    u8 var_force_visible : 1;           /* its parts are shown without the on-screen size test */
    u8 var_inactive : 1; /* !active of gryaku_SetActiveState: the model is not drawn, its faces and zones are off */
    u8 b5 : 3;
    u8 pad12D[0x130 - 0x12D];
    /* 0x130 */ GroundYakuLc lc;           /* per-module work: gyp->lc.gondola / lc.cannon / lc.breakFloor ... */
} GroundYaku; /* size 0x190 (the pool entry size) */

/* One grYakuFuncTable entry (grYakuFuncTable[gyp->kind], 70 kinds; each gryaku*.c TU defines its kinds' state rows
 * and descs at the start of its .data, followed by its strings): gryaku.c's asserts name
 * coll_func ("grYakuFuncTable[gyp->kind]->coll_func", grYakuCallCollFunc), adhere_update_func
 * (gryaku_CallAdhereUpdateFunc) and get_point_func (gryaku_DispatchGetPointFunc); grYakuFreeUserData calls free before freeing the yaku. */
/* one state's callbacks: Gr_StateChange copies f[0..3] to GroundYaku.anim_cb / phys_cb / coll_cb / postcoll_cb */
typedef struct GroundYakuStateFuncs {
    void (*f[4])(struct HSD_GObj*);
} GroundYakuStateFuncs;

struct MpColl; /* game/mpcoll.h */
typedef struct GroundYakuFuncs {
    GroundYakuStateFuncs* states;   /* the kind's state table (-> GroundYaku.states_kind) */
    /* the callers (grYakuCallCollFunc) pass the hitting MpColl, the ground collision, the face id and the hit point */
    s32 (*coll_func)(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, Vec3* pos);
    void (*free)(struct HSD_GObj*); /* grYakuFreeUserData runs it before it frees the yaku (ItKindDesc / EmKindDesc free) */
    void (*adhere_update_func)(struct HSD_GObj* gobj, s32 face, s32 arg); /* grCallAdhereUpdateFunc: the face id and its argument */
    s32 (*get_point_func)(struct HSD_GObj* gobj, s32 face, Vec3* pos); /* the definers (grYakuPointTarget_GetPointCb) return s32 */
} GroundYakuFuncs; /* size 0x14 (the descs are 5 words; a 4-byte pad follows the last one of a TU) */

/* the per-kind table (.data 0x804A5BE8, 70 entries; read by gryaku.c) */
extern GroundYakuFuncs* grYakuFuncTable[];

#endif
