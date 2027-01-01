#ifndef GAME_VCSTATE_H
#define GAME_VCSTATE_H

/*
 * Machine (vehicle) state ids, the `action` argument of the vc state change (Machine_ActionStateChange, which stores it
 * in VcWork.state and copies the row's Anim/Input/Phys/Coll callbacks to VcWork.cb).
 * values from the state tables themselves: ids 0..7 are the rows of
 * vcCommon_StateTable (VcWork +0x34), ids 8 and up are row (id - 8) of the family table
 * (+0x38): vcStar_StateTable (22 rows) for star kinds, vcWheel_StateTable
 * (28 rows) for wheel kinds (game/vckind.h). Every id was checked against the enter function that passes it
 * (the caller of Machine_ActionStateChange placed right before that row's callbacks).
 * Star words agree with the community map (refs/UnclePunch_hoshi machine.h MachineStatus), whose
 * WAITSTOP..RUNPUSHFORWARD = 0..8 are off by 8 (its FLY = 17 is right). Wheel words: the earlier
 * Wheel_<State> labels of these rows, consistent with the rows' anim ids (0x55/0x56/0x57 = the
 * PushStart/Push/PushEnd rows of every Push group).
 * the shared ids 0..7 are named by the debug machine-info page's common state table, DbCommon.dat
 * R5[0] (dbMachineInfoPrint prints common[state] for state < 8, kind[kind][state - 8] above; R5[1] / R5[2]
 * match VcStarState / VcWheelState word for word). Row 2 motion 0x51 is machine motion "WaitCrash".
 * Enters: vcBoard_Enter (0), vcBreakDownWait_Enter (1), vcWaitCrash_Enter (2), vcWaitVanish_Enter (3), vcFreeMove_Enter (4),
 * vcSelect_Enter (5), vcBlueImpulseWait_Enter (6), vcBlueImpulseMove_Enter (7).
 */

#define VCSTATE_SHARED_NUM 8 /* rows of vcCommon_StateTable */

typedef enum VcSharedState {
    VCSTATE_BOARD = 0,
    VCSTATE_BREAKDOWNWAIT,
    VCSTATE_WAITCRASH,
    VCSTATE_WAITVANISH,
    VCSTATE_FREEMOVE,        /* 0x04 */
    VCSTATE_SELECT,
    VCSTATE_BLUEIMPULSEWAIT,
    VCSTATE_BLUEIMPULSEMOVE  /* 0x07 */
} VcSharedState;

typedef enum VcStarState {
    VCSTAR_WAITSTOP = VCSTATE_SHARED_NUM, /* 0x08 */
    VCSTAR_WAITRUN,
    VCSTAR_WAITFLY,
    VCSTAR_ADHERE,
    VCSTAR_READY,          /* 0x0C */
    VCSTAR_READYPUSH,
    VCSTAR_RUN,
    VCSTAR_RUNPUSH,        /* vcStarRunPush_Enter */
    VCSTAR_RUNPUSHFORWARD, /* 0x10 */
    VCSTAR_FLY,
    VCSTAR_FLYPUSH,
    VCSTAR_LANDING,
    VCSTAR_DROP,           /* 0x14 */
    VCSTAR_SUPERJUMP,
    VCSTAR_RAILRUN,
    VCSTAR_RAILRUNPUSH,
    VCSTAR_RAILCHANGE,     /* 0x18 */
    VCSTAR_GONDOLA,
    VCSTAR_CANNON,
    VCSTAR_FALLDEATH,
    VCSTAR_REBIRTH,        /* 0x1C */
    VCSTAR_BREAKDOWN,
    VCSTAR_NUM             /* 0x1E */
} VcStarState;

typedef enum VcWheelState {
    VCWHEEL_WAITSTOP = VCSTATE_SHARED_NUM, /* 0x08 */
    VCWHEEL_WAITRUN,
    VCWHEEL_WAITJUMP,
    VCWHEEL_ADHERE,
    VCWHEEL_READY,            /* 0x0C */
    VCWHEEL_READYPUSHSTART,
    VCWHEEL_READYPUSH,
    VCWHEEL_READYPUSHEND,
    VCWHEEL_RUN,              /* 0x10 */
    VCWHEEL_RUNPUSHSTART,
    VCWHEEL_RUNPUSH,
    VCWHEEL_RUNPUSHFORWARD,
    VCWHEEL_RUNPUSHEND,       /* 0x14 */
    VCWHEEL_JUMP,
    VCWHEEL_JUMPPUSH,
    VCWHEEL_LANDING,
    VCWHEEL_DROP,             /* 0x18 */
    VCWHEEL_SUPERJUMP,
    VCWHEEL_RAILRUN,
    VCWHEEL_RAILRUNPUSHSTART,
    VCWHEEL_RAILRUNPUSH,      /* 0x1C */
    VCWHEEL_RAILRUNPUSHEND,
    VCWHEEL_RAILCHANGE,
    VCWHEEL_GONDOLA,
    VCWHEEL_CANNON,           /* 0x20 */
    VCWHEEL_FALLDEATH,
    VCWHEEL_REBIRTH,
    VCWHEEL_BREAKDOWN,
    VCWHEEL_NUM               /* 0x24 */
} VcWheelState;

/*
 * Machine action ids (VcWork.action, the `action` argument of vcSetAction; vcResetAction sets 0): a second table next
 * to the states, layered on top of them (spin turns, damage reactions, sleep). Ids below VCACTION_COMMON_NUM are the
 * rows of vcCommon_ActionTable (VcWork.common_actions, {motion, atk_id, anim / input / phys pre-callbacks}), higher ids the
 * kind's rows (VcKindFuncs.actions). words from the debug machine-info page's action table, DbCommon.dat R6
 * (dbMachineInfoPrint prints common[action] for action < 0xE); the row motions agree with the machine motion labels
 * (R7: 0x41 QuickSpinTurnL, 0x43 SpinTurnL, 0x44 SpinTurnLEnd, 0x11 DamageL1, ..., 0x40 DamageIce). Row functions:
 * vcAction<Action>_{Enter,Anim,Input,Phys}.
 */
typedef enum VcAction {
    VCACTION_NONE = 0,
    VCACTION_QUICKSPINTURN,
    VCACTION_SPINTURN,
    VCACTION_SPINTURNEND,
    VCACTION_DAMAGE,          /* 0x04 */
    VCACTION_DAMAGEFIRE,
    VCACTION_DAMAGECUTUP,
    VCACTION_DAMAGESPIN,
    VCACTION_DAMAGEELEC,      /* 0x08 */
    VCACTION_DAMAGENUMB,
    VCACTION_DAMAGEICE,
    VCACTION_DAMAGESLEEP,
    VCACTION_DAMAGESLEEPEND,  /* 0x0C */
    VCACTION_SLEEP,
    VCACTION_COMMON_NUM       /* 0x0E: first per-kind action id */
} VcAction;

/*
 * machine motion ids: VcStateRow.anim, the anim argument of Machine_ActionStateChange / vcSetAction and
 * VcWork.motion.id. Words: the game's own motion-name tables in DbCommon.dat (root "dbLoadCommonData" R7; dbMachineInfoPrint prints common[id] for id < 0x55, else kind[VcWork.kind][id - 0x55]
 * with kind 0 = star, 1 = wheel). Label upper-cased, '_' dropped. Alignment: the rows of
 * vcStar_StateTable (WaitStop..WaitFly 0x50 = Wait, RunPushForward 0x54, Drop 0x0E = Drop1,
 * RailChange 0x53, FallDeath 4, Rebirth 5, BreakDown 0x4F), shared row 2 0x51 = WaitCrash, the wheel Push rows
 * 0x55..0x57 = RunPushStart / RunPush / RunPushEnd.
 */
typedef enum VcMotionId {
    VCMOTION_BOARD1 = 0x00, /* 0x00 */
    VCMOTION_BOARD2,
    VCMOTION_BOARD3,
    VCMOTION_BOARD4,
    VCMOTION_FALLDEATH, /* 0x04 */
    VCMOTION_REBIRTH,
    VCMOTION_LANDINGL1,
    VCMOTION_LANDINGL2,
    VCMOTION_LANDINGR1, /* 0x08 */
    VCMOTION_LANDINGR2,
    VCMOTION_LANDINGF1,
    VCMOTION_LANDINGF2,
    VCMOTION_LANDINGB1, /* 0x0C */
    VCMOTION_LANDINGB2,
    VCMOTION_DROP1,
    VCMOTION_DROP2,
    VCMOTION_DROP3, /* 0x10 */
    VCMOTION_DAMAGEL1,
    VCMOTION_DAMAGEL2,
    VCMOTION_DAMAGEL3,
    VCMOTION_DAMAGER1, /* 0x14 */
    VCMOTION_DAMAGER2,
    VCMOTION_DAMAGER3,
    VCMOTION_DAMAGEF1,
    VCMOTION_DAMAGEF2, /* 0x18 */
    VCMOTION_DAMAGEF3,
    VCMOTION_DAMAGEB1,
    VCMOTION_DAMAGEB2,
    VCMOTION_DAMAGEB3, /* 0x1C */
    VCMOTION_DAMAGEFIREL1,
    VCMOTION_DAMAGEFIREL2,
    VCMOTION_DAMAGEFIREL3,
    VCMOTION_DAMAGEFIRER1, /* 0x20 */
    VCMOTION_DAMAGEFIRER2,
    VCMOTION_DAMAGEFIRER3,
    VCMOTION_DAMAGEFIREF1,
    VCMOTION_DAMAGEFIREF2, /* 0x24 */
    VCMOTION_DAMAGEFIREF3,
    VCMOTION_DAMAGEFIREB1,
    VCMOTION_DAMAGEFIREB2,
    VCMOTION_DAMAGEFIREB3, /* 0x28 */
    VCMOTION_DAMAGECUTUPL1,
    VCMOTION_DAMAGECUTUPL2,
    VCMOTION_DAMAGECUTUPL3,
    VCMOTION_DAMAGECUTUPR1, /* 0x2C */
    VCMOTION_DAMAGECUTUPR2,
    VCMOTION_DAMAGECUTUPR3,
    VCMOTION_DAMAGECUTUPF1,
    VCMOTION_DAMAGECUTUPF2, /* 0x30 */
    VCMOTION_DAMAGECUTUPF3,
    VCMOTION_DAMAGECUTUPB1,
    VCMOTION_DAMAGECUTUPB2,
    VCMOTION_DAMAGECUTUPB3, /* 0x34 */
    VCMOTION_DAMAGESPIN1,
    VCMOTION_DAMAGESPIN2,
    VCMOTION_DAMAGESPIN3,
    VCMOTION_DAMAGEELEC1, /* 0x38 */
    VCMOTION_DAMAGEELEC2,
    VCMOTION_DAMAGEELEC3,
    VCMOTION_DAMAGEELEC4,
    VCMOTION_DAMAGENUMB1, /* 0x3C */
    VCMOTION_DAMAGENUMB2,
    VCMOTION_DAMAGENUMB3,
    VCMOTION_DAMAGENUMB4,
    VCMOTION_DAMAGEICE, /* 0x40 */
    VCMOTION_QUICKSPINTURNL,
    VCMOTION_QUICKSPINTURNR,
    VCMOTION_SPINTURNL,
    VCMOTION_SPINTURNLEND, /* 0x44 */
    VCMOTION_SPINTURNR,
    VCMOTION_SPINTURNREND,
    VCMOTION_TORNADOSPINL,
    VCMOTION_TORNADOSPINLEND, /* 0x48 */
    VCMOTION_TORNADOSPINR,
    VCMOTION_TORNADOSPINREND,
    VCMOTION_MININADOL,
    VCMOTION_MININADOLEND, /* 0x4C */
    VCMOTION_MININADOR,
    VCMOTION_MININADOREND,
    VCMOTION_BREAKDOWN,
    VCMOTION_WAIT, /* 0x50 */
    VCMOTION_WAITCRASH,
    VCMOTION_RADARCHART,
    VCMOTION_RAILCHANGE,
    VCMOTION_RUNPUSHFORWARD, /* 0x54 */
    VCMOTION_COMMON_NUM /* 0x55: first per-family id */
} VcMotionId;

/* the star family's motions (DbCommon.dat R7 kind 0) */
typedef enum VcStarMotionId {
    VCSTARMOTION_RESULT1 = 0x55, /* 0x55 */
    VCSTARMOTION_RESULT2,
    VCSTARMOTION_RESULT3,
    VCSTARMOTION_RESULT4, /* 0x58 */
    VCSTARMOTION_TITLE,
    VCSTARMOTION_WINGBOARD1,
    VCSTARMOTION_WINGBOARD2,
    VCSTARMOTION_WINGBOARD3, /* 0x5C */
    VCSTARMOTION_WINGBOARD4,
    VCSTARMOTION_WINGFALLDEATH,
    VCSTARMOTION_WINGREBIRTH,
    VCSTARMOTION_WINGLANDINGL1, /* 0x60 */
    VCSTARMOTION_WINGLANDINGL2,
    VCSTARMOTION_WINGLANDINGR1,
    VCSTARMOTION_WINGLANDINGR2,
    VCSTARMOTION_WINGLANDINGF1, /* 0x64 */
    VCSTARMOTION_WINGLANDINGF2,
    VCSTARMOTION_WINGLANDINGB1,
    VCSTARMOTION_WINGLANDINGB2,
    VCSTARMOTION_WINGDROP1, /* 0x68 */
    VCSTARMOTION_WINGDROP2,
    VCSTARMOTION_WINGDROP3,
    VCSTARMOTION_WINGDAMAGEL1,
    VCSTARMOTION_WINGDAMAGEL2, /* 0x6C */
    VCSTARMOTION_WINGDAMAGEL3,
    VCSTARMOTION_WINGDAMAGER1,
    VCSTARMOTION_WINGDAMAGER2,
    VCSTARMOTION_WINGDAMAGER3, /* 0x70 */
    VCSTARMOTION_WINGDAMAGEF1,
    VCSTARMOTION_WINGDAMAGEF2,
    VCSTARMOTION_WINGDAMAGEF3,
    VCSTARMOTION_WINGDAMAGEB1, /* 0x74 */
    VCSTARMOTION_WINGDAMAGEB2,
    VCSTARMOTION_WINGDAMAGEB3,
    VCSTARMOTION_WINGDAMAGEFIREL1,
    VCSTARMOTION_WINGDAMAGEFIREL2, /* 0x78 */
    VCSTARMOTION_WINGDAMAGEFIREL3,
    VCSTARMOTION_WINGDAMAGEFIRER1,
    VCSTARMOTION_WINGDAMAGEFIRER2,
    VCSTARMOTION_WINGDAMAGEFIRER3, /* 0x7C */
    VCSTARMOTION_WINGDAMAGEFIREF1,
    VCSTARMOTION_WINGDAMAGEFIREF2,
    VCSTARMOTION_WINGDAMAGEFIREF3,
    VCSTARMOTION_WINGDAMAGEFIREB1, /* 0x80 */
    VCSTARMOTION_WINGDAMAGEFIREB2,
    VCSTARMOTION_WINGDAMAGEFIREB3,
    VCSTARMOTION_WINGDAMAGECUTUPL1,
    VCSTARMOTION_WINGDAMAGECUTUPL2, /* 0x84 */
    VCSTARMOTION_WINGDAMAGECUTUPL3,
    VCSTARMOTION_WINGDAMAGECUTUPR1,
    VCSTARMOTION_WINGDAMAGECUTUPR2,
    VCSTARMOTION_WINGDAMAGECUTUPR3, /* 0x88 */
    VCSTARMOTION_WINGDAMAGECUTUPF1,
    VCSTARMOTION_WINGDAMAGECUTUPF2,
    VCSTARMOTION_WINGDAMAGECUTUPF3,
    VCSTARMOTION_WINGDAMAGECUTUPB1, /* 0x8C */
    VCSTARMOTION_WINGDAMAGECUTUPB2,
    VCSTARMOTION_WINGDAMAGECUTUPB3,
    VCSTARMOTION_WINGDAMAGESPIN1,
    VCSTARMOTION_WINGDAMAGESPIN2, /* 0x90 */
    VCSTARMOTION_WINGDAMAGESPIN3,
    VCSTARMOTION_WINGDAMAGEELEC1,
    VCSTARMOTION_WINGDAMAGEELEC2,
    VCSTARMOTION_WINGDAMAGEELEC3, /* 0x94 */
    VCSTARMOTION_WINGDAMAGEELEC4,
    VCSTARMOTION_WINGDAMAGENUMB1,
    VCSTARMOTION_WINGDAMAGENUMB2,
    VCSTARMOTION_WINGDAMAGENUMB3, /* 0x98 */
    VCSTARMOTION_WINGDAMAGENUMB4,
    VCSTARMOTION_WINGDAMAGEICE,
    VCSTARMOTION_WINGQUICKSPINTURNL,
    VCSTARMOTION_WINGQUICKSPINTURNR, /* 0x9C */
    VCSTARMOTION_WINGSPINTURNL,
    VCSTARMOTION_WINGSPINTURNLEND,
    VCSTARMOTION_WINGSPINTURNR,
    VCSTARMOTION_WINGSPINTURNREND, /* 0xA0 */
    VCSTARMOTION_NUM
} VcStarMotionId;

/* the wheel family's motions (DbCommon.dat R7 kind 1) */
typedef enum VcWheelMotionId {
    VCWHEELMOTION_RUNPUSHSTART = 0x55, /* 0x55 */
    VCWHEELMOTION_RUNPUSH,
    VCWHEELMOTION_RUNPUSHEND,
    VCWHEELMOTION_WAIT, /* 0x58 */
    VCWHEELMOTION_NUM
} VcWheelMotionId;

#include "types.h"

struct VcWork;

/* machine.c: the vc state change (action = a VcStarState or shared id, then the anim, flags,
 * start frame and rate); its definition spells the machine as u8* and does not include this header. */
void Machine_ActionStateChange(struct VcWork* p, s32 action, s32 anim, s32 flags, f32 frame, f32 rate);

#endif
