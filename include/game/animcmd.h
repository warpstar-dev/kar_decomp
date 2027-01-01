#ifndef GAME_ANIMCMD_H
#define GAME_ANIMCMD_H

/*
 * the per-object motion-script (frame event) commands.  Each object kind runs a lbcolanim.h Script
 * over its motion's event list; opcodes 0..0xA are the common Script ops (Command_Execute), the rest index a
 * {handler, skip handler, word count} table at opcode - 0xB (rider rdFrameCommandTable, machine vcFrameCommandTable; the
 * enemy / wn / item tables keep the same commands at their own numbers).  One word = one opcode word, read
 * through the member that matches the handler; the commands that span several words read the following
 * data words as w / s / u.  The hitbox command (six words) is HitCmd (hitcmd.h).
 * Member names are the handlers' roles where a callee name gives one (effect, colanim, sfx, face,
 * dispgroup, var), otherwise the field widths.
 */

#include "types.h"
#include "game/lbcolanim.h"

/* one 26-bit argument: hwOff slot, collision-state kind, the frame-event kind of opcode 0xB, ... */
typedef struct AnimCmdArg {
    u32 op : 6;
    u32 arg : 26;
} AnimCmdArg;

/* the flag in the first bit after the opcode */
typedef struct AnimCmdFlag {
    u32 op : 6;
    u32 flag : 1;
    u32 pad : 25;
} AnimCmdFlag;

/* the flag in the last bit of the word */
typedef struct AnimCmdFlagLo {
    u32 op : 6;
    u32 pad : 25;
    u32 flag : 1;
} AnimCmdFlagLo;

/* set one of the four per-object script variables (rider 0x808.., enemy 0xAF0.., wn 0x19C..) */
typedef struct AnimCmdVar {
    u32 op : 6;
    u32 idx : 2;
    u32 val : 24;
} AnimCmdVar;

/* Rider_ApplyColAnim / vcApplyColAnim (flag: the alternative handler) */
typedef struct AnimCmdColAnim {
    u32 op : 6;
    u32 a : 8;
    u32 b : 17;
    u32 flag : 1;
} AnimCmdColAnim;

/* Rider_PlaySFX / vcPlaySFX; the next word is the sound id (+ HSD_Randi(rn) when rnd) */
typedef struct AnimCmdSfx {
    u32 op : 6;
    u32 c : 16;
    u32 fa : 1;
    u32 fb : 1;
    u32 rnd : 1;
    u32 rn : 7;
} AnimCmdSfx;

/* RiderKirby_SetFaceTexture (a, b), then (c, b) when flag */
typedef struct AnimCmdFace {
    u32 op : 6;
    u32 flag : 1;
    s32 a : 7;
    s32 c : 7;
    s32 b : 11;
} AnimCmdFace;

/* Rider_SetDisplayGroupState */
typedef struct AnimCmdDispGroup {
    u32 op : 6;
    s32 a : 7;
    s32 b : 19;
} AnimCmdDispGroup;

/* the effect request (ItemScript_RequestEffect); then the id word and s16 / u16 offset pairs */
typedef struct AnimCmdEffect {
    u32 op : 6;
    u32 a : 8;
    u32 b : 1;
    u32 c : 16;
    u32 d : 1;
} AnimCmdEffect;

/* the machine's effect request (MachineScript_RequestEffect) */
typedef struct AnimCmdVcEffect {
    u32 op : 6;
    u32 part : 8;
    u32 which : 1;
    u32 f : 15;
    u32 attach : 1;
    u32 alt : 1;
} AnimCmdVcEffect;

typedef struct AnimCmdA8 {
    u32 op : 6;
    u32 a : 8;
    u32 r : 2;
    u32 rest : 16;
} AnimCmdA8;

typedef struct AnimCmdA8C17 {
    u32 op : 6;
    u32 a : 8;
    u32 flag : 1;
    u32 c : 17;
} AnimCmdA8C17;

typedef struct AnimCmdA12B13 {
    u32 op : 6;
    u32 flag : 1;
    u32 a : 12;
    u32 b : 13;
} AnimCmdA12B13;

/* the enemy's scaled effect (EnemyScript_RequestQuakeEffect: EventActor_SpawnEffect(kind, scale * val)); the next word is skipped */
typedef struct AnimCmdK3V16 {
    u32 op : 6;
    u32 kind : 3;
    u32 val : 16;
    u32 rest : 7;
} AnimCmdK3V16;

typedef union AnimCmd {
    AnimCmdArg arg;
    AnimCmdFlag flag;
    AnimCmdFlagLo flaglo;
    AnimCmdVar var;
    AnimCmdColAnim colanim;
    AnimCmdSfx sfx;
    AnimCmdFace face;
    AnimCmdDispGroup dispgroup;
    AnimCmdEffect effect;
    AnimCmdVcEffect vceffect;
    AnimCmdA8 a8;
    AnimCmdA8C17 a8c17;
    AnimCmdA12B13 a12b13;
    AnimCmdK3V16 k3v16;
    s32 w;
    s16 s[2];
    u16 u[2];
} AnimCmd;

/* the opcode byte the frame-event loops read before dispatching (Rider_RunFrameCommands, vcRunFrameCommands, ...) */
typedef struct AnimCmdOp {
    u8 op : 6;
    u8 rest : 2;
} AnimCmdOp;

/* one row of a module's command table (opcode - 0xB; the colour animation tables at opcode - 0x19): run executes the command in the
 * event loop, skip is called when the motion is entered mid-way (Rider_AdvanceScript / Rider_SkipStateColAnimCommand), else the n words
 * are skipped. Each module's commands take its own work struct (the item's its GObj). */
struct RdWork;
struct VcWork;
struct EmWork;
struct WnWork;
struct HSD_GObj;
struct GroundYaku;
typedef struct RdAnimCmdDesc {
    void (*run)(struct RdWork*, Script*);
    void (*skip)(struct RdWork*, Script*);
    u8 n;
} RdAnimCmdDesc;
typedef struct VcAnimCmdDesc {
    void (*run)(struct VcWork*, Script*);
    void (*skip)(struct VcWork*, Script*);
    u8 n;
} VcAnimCmdDesc;
typedef struct EmAnimCmdDesc {
    void (*run)(struct EmWork*, Script*);
    void (*skip)(struct EmWork*, Script*);
    u8 n;
} EmAnimCmdDesc;
typedef struct WnAnimCmdDesc {
    void (*run)(struct WnWork*, Script*);
    void (*skip)(struct WnWork*, Script*);
    u8 n;
} WnAnimCmdDesc;
typedef struct ItAnimCmdDesc {
    void (*run)(struct HSD_GObj*, Script*);
    void (*skip)(struct HSD_GObj*, Script*);
    u8 n;
} ItAnimCmdDesc;
typedef struct GrYakuAnimCmdDesc {
    void (*run)(struct GroundYaku*, Script*);
    void (*skip)(struct GroundYaku*, Script*);
    u8 n;
} GrYakuAnimCmdDesc;
/* emFrameCommandTable's rows: the word count is a whole word here */
typedef struct EmFrameCmdDesc {
    void (*run)(struct EmWork*, Script*);
    void (*skip)(struct EmWork*, Script*);
    s32 n;
} EmFrameCmdDesc;

extern RdAnimCmdDesc var_rdColAnimCommandTable[]; /* the rider script commands from 0x19 */
extern VcAnimCmdDesc var_vcColAnimCommandTable[]; /* the machine script commands from 0x19 */
extern EmAnimCmdDesc var_emColAnimCommandTable[]; /* the enemy script commands from 0x19 */

/* the commands of those tables */
#ifdef __cplusplus
extern "C" {
#endif
void RiderScript_SetSignal(struct RdWork* p, Script* s);
void RiderScript_SetFireSignal(struct RdWork* p, Script* s);
void RiderScript_SetHitColl(struct RdWork* gobj, Script* cmd);
void RiderScript_ClearHitColl(struct RdWork* p, Script* s);
void RiderScript_ClearAllHitColl(struct RdWork* p, Script* s);
void RiderScript_SetHurtState(struct RdWork* p, Script* s);
void RiderScript_SetDisplayGroup(struct RdWork* p, Script* s);
void RiderScript_ApplyDisplayGroups(struct RdWork* p, Script* s);
void RiderScript_ResetDisplayGroups(struct RdWork* p, Script* s);
void RiderScript_RequestEffect(struct RdWork* p, Script* s);
void RiderScript_ApplyColAnim(struct RdWork* p, Script* s);
void RiderScript_ResetColAnim(struct RdWork* p, Script* s);
void RiderScript_ChangeFace(struct RdWork* p, Script* s);
void RiderScript_StartRumble(struct RdWork* p, Script* s);
void RiderScript_StopRumble(struct RdWork* p, Script* s);
void RiderScript_PlaySFX(struct RdWork* p, Script* s);
void RiderScript_SetVariable(struct RdWork* p, Script* s);
void RiderScript_ApplyCamFlash(struct RdWork* p, Script* s);
void RiderScript_ResetCamFlash(struct RdWork* p, Script* s);
void RiderColAnimScript_RequestEffect(struct RdWork* p, Script* s);
void RiderColAnimScript_PlaySFX(struct RdWork* p, Script* s);
void MachineScript_SetSignal(struct VcWork* p, Script* s);
void MachineScript_SetFireSignal(struct VcWork* p, Script* s);
void MachineScript_SetHitColl(struct VcWork* gobj, Script* cmd);
void MachineScript_ClearHitColl(struct VcWork* p, Script* s);
void MachineScript_ClearAllHitColl(struct VcWork* p, Script* s);
void MachineScript_SetHurtState(struct VcWork* p, Script* s);
void MachineScript_RequestEffect(struct VcWork* p, Script* s);
void MachineScript_ApplyColAnim(struct VcWork* p, Script* s);
void MachineScript_ResetColAnim(struct VcWork* p, Script* s);
void MachineScript_PlaySFX(struct VcWork* p, Script* s);
void MachineScript_ApplyCamFlash(struct VcWork* p, Script* s);
void MachineScript_ResetCamFlash(struct VcWork* p, Script* s);
void vcColAnimScript_RequestEffect(struct VcWork* p, Script* s);
void vcColAnimScript_PlaySFX(struct VcWork* p, Script* s);
void EnemyScript_SetSignal(struct EmWork* p, Script* s);
void EnemyScript_SetHitColl(struct EmWork* gobj, Script* cmd);
void EnemyScript_ClearHitColl(struct EmWork* p, Script* s);
void EnemyScript_ClearAllHitColl(struct EmWork* p, Script* s);
void EnemyScript_RequestEffect(struct EmWork* p, Script* s);
void EnemyScript_StartRumble(struct EmWork* p, Script* s);
void EnemyScript_SkipOneWord(struct EmWork* p, Script* s);
void EnemyScript_RequestQuakeEffect(struct EmWork* p, Script* s);
void EnemyScript_SkipThreeWords(struct EmWork* p, Script* s);
void EnemyScript_PlaySFX(struct EmWork* p, Script* s);
void EnemyScript_PlayRandomSFX(struct EmWork* p, Script* s);
void EnemyScript_SetVariable(struct EmWork* p, Script* s);
void EnemyScript_RequestRemove(struct EmWork* p, Script* s);
void EnemyScript_ApplyColAnim(struct EmWork* p, Script* s);
void EnemyScript_ResetColAnim(struct EmWork* p, Script* s);
void EnemyColAnimScript_RequestEffect(struct EmWork* p, Script* s);
void EnemyColAnimScript_PlaySFX(struct EmWork* p, Script* s);
void WeaponScript_SetSignal(struct WnWork* p, Script* s);
void WeaponScript_SetHitColl(struct WnWork* p, Script* cmd);
void WeaponScript_ClearHitColl(struct WnWork* p, Script* s);
void WeaponScript_ClearAllHitColl(struct WnWork* p, Script* s);
void WeaponScript_PlaySFX(struct WnWork* p, Script* s);
void WeaponScript_RequestEffect(struct WnWork* p, Script* s);
void WeaponScript_SetVariable(struct WnWork* p, Script* s);
void ItemScript_SetSignal(struct HSD_GObj* gobj, Script* s);
void ItemScript_SetHitColl(struct HSD_GObj* gobj, Script* cmd);
void ItemScript_ClearHitColl(struct HSD_GObj* gobj, Script* s);
void ItemScript_ClearAllHitColl(struct HSD_GObj* gobj, Script* s);
void ItemScript_RequestEffect(struct HSD_GObj* gobj, Script* s);
void fn_gryakucommon_OpcodeNoopPrimary(struct GroundYaku* p, Script* s);
void fn_gryakucommon_OpcodeNoopSecondary(struct GroundYaku* p, Script* s);
void gryakucommon_CmdSetHitColl(struct GroundYaku* yaku, Script* cmd);
void gryakucommon_FlushClobjectSlotsOpcode(struct GroundYaku* gyp, Script* s);
void gryakucommon_DecodeAnimlistEffectOpcode(struct GroundYaku* yaku, Script* ctx);
void fn_gryakucommon_OpcodeNoopTerminator(struct GroundYaku* p, Script* s);
#ifdef __cplusplus
}
#endif

#endif
