#ifndef GAME_LBCOLANIM_H
#define GAME_LBCOLANIM_H

/*
 * lb colour-animation scripts.  lbcolanim.c (asserts in lbcolanim_SetupLightTev..lbcolanim_SetupTev) runs three Script2
 * colour scripts per light context (LightCtx); the Script2 opcode handlers sit at 0x80068DF0..0x8006A2D8
 * and the simpler frame-timed Script interpreter at 0x80068B0C..0x80068DC4 (the file between lbcamera.c
 * and lbcolanim.c).  The opcode words (Script2Cmd) stay local to lbcolanimcmd.c, their only reader
 * (no binary or reference name).
 * the Script2 file is lbcolanimcmd.c = 0x80068DBC..0x8006A4B0 (its handler table lbcolanim_CmdFuncTable lists
 * lbcolanim_CmdEnd first; its .sdata2 pool 0x805DEB70..0x805DEBD4 follows the Script file's pad at 0x805DEB6C, and
 * lbcolanim.c's pool restarts at 0x805DEBD8 with a second 1.0f; caMObjInfoInit sets up lbcolanim.c's ca_mobj class).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"

typedef struct HSD_LObj HSD_LObj;

/* one opcode word of a Script */
typedef struct ScriptCmd {
    u32 op : 6;
    u32 a : 8;
    u32 b : 18;
} ScriptCmd;

/* The signals the animation script raises in a work block (EmWork, ItWork, RdWork, VcWork, WnWork: script_signals), cleared as
 * one word together with script_timer, the script timer at the last frame signal. The five work blocks have one copy each of the
 * script command that sets them (EnemyScript_SetSignal, ItemScript_SetSignal, RiderScript_SetSignal, MachineScript_SetSignal, WeaponScript_SetSignal: arg 0 frame_signal, arg 1 b20). */
typedef union ScriptSignals {
    s32 word;
    struct {
        u8 fire_signal : 1;         /* 0x80: the script commands RiderScript_SetFireSignal (rider) and MachineScript_SetFireSignal (machine) set it:
                                     *  the rider's readers (the bomb, plasma, spit-star, gordo and time-bomb states)
                                     *  then create or throw their object and clear it */
        u8 frame_signal : 1;        /* 0x40: the motion's frame signal: the state's anim callback tests and clears it (rdBoard_Anim, rdSleepEnd_Anim,
                                     *  vcActionQuickSpinTurn_Anim ..) */
        u8 b20 : 1;                 /* 0x20 set only */
        u8 : 5;
    };
} ScriptSignals;

typedef struct Script {
    f32 timer;
    f32 frame;
    u32* cur;
    s32 sp;
    u32 stack[1];
} Script;

/* 0xAC: a colour script (two RGBA colours with per-channel current / delta / step, alpha). */
typedef struct Script2 {
    s32 timer;          /* 0x00 */
    s32 life;           /* 0x04 */
    u8* cur;            /* 0x08 */
    s32 sp;             /* 0x0C */
    u32 stack[6];       /* 0x10 */
    s32 id;             /* 0x28: the running script's index in its table (lbcolanim_Start; 0 = none, lbcolanim_GetTopSlot) */
    GXColor col0;        /* 0x2C */
    f32 col0f[4];       /* 0x30 */
    f32 col0d[4];       /* 0x40 */
    f32 col0s[4];       /* 0x50 */
    GXColor col1;        /* 0x60 */
    f32 col1f[4];       /* 0x64 */
    f32 col1d[4];       /* 0x74 */
    f32 col1s[4];       /* 0x84 */
    Vec3 vec;           /* 0x94 */
    f32 alphad;         /* 0xA0 */
    f32 alphaf;         /* 0xA4 */
    u8 alpha;           /* 0xA8 */
    u8 prio;            /* 0xA9: its table priority; a new script starts only at >= prio (lbcolanim_Start) */
    u8 color_on : 1;       /* 0xAA: col0 is drawn (CmdSetColor / CmdColorOff) */
    u8 light_on : 1; /* col1 / vec light the model (CmdSetLight / CmdLightOff) */
    u8 alpha_light : 1; /* an LOBJ_ALPHA light: added in the TEV instead of by the light colour (CmdSetLight's flag) */
    u8 var_light_color_changed : 1; /* col1 changed: lbcolanim_Resolve hands it to the light */
    u8 var_light_fading : 1; /* col1f steps by col1d each frame (CmdFadeLightColor) */
    u8 var_alpha_fading : 1; /* alphaf steps by alphad each frame (CmdFadeAlpha) */
    u8 f02 : 1;
    u8 f01 : 1;
} Script2;

/* one entry of a colour-script table (colanim_scripts of the rider / machine common data, colanims of the enemy's): the
 * script and the priority a new script needs to replace the running one (lbcolanim_Apply / lbcolanim_Start) */
typedef struct ScriptEntry {
    u8* script;
    u8 prio;
} ScriptEntry;

typedef struct Col4f {
    f32 v[4];
} Col4f;

/* 0x238: a light colour-animation context (three Script2 tracks). */
typedef struct LightCtx {
    Script2 s[3];       /* 0x000 */
    HSD_LObj* lobj;     /* 0x204 */
    HSD_LObj* lobjs;    /* 0x208 */
    HSD_LObj* infinite; /* 0x20C: the stage lights' infinite light (LObj_FindInfinite, via lbcolanim_Init); lbcolanim_SetupLight dims its colour */
    GXColor color;      /* 0x210 */
    Col4f colf;         /* 0x214 */
    GXColor color2;     /* 0x224 */
    Vec3 pos;           /* 0x228 */
    u8 alpha;                           /* 0x234: the resolved script's alpha (lbcolanim_Resolve: Script2.alpha), 0xFF = none */
    u8 color_on : 1;       /* 0x235: color2 is drawn (lbcolanim_SetupTev) */
    u8 light_on : 1; /* the script light is set (lbcolanim_Resolve) */
    u8 alpha_light : 1; /* as Script2.alpha_light */
    u8 var_light_color_changed : 1; /* lbcolanim_SetupLight sets the LObj colour and clears it */
    u8 var_light_dir_local : 1; /* pos is in model space (the light comes from the running script, not from the area light): lbcolanim_SetupLight transforms it */
    u8 f04 : 1;
    u8 f02 : 1;
    u8 f01 : 1;
} LightCtx;

void lbcolanim_SetLightDir(Script2* s, f32 a, f32 b);                      /* 0x80068E2C: Script2.vec from two angles (radians) */
f32 lbcolanim_cos(f32 x);                                          /* 0x80068EC4: polynomial cosine (sine of x + pi/2) */
f32 lbcolanim_sin(f32 x);                                          /* 0x80069320: polynomial sine */
/* the common opcodes 0..10, in this order */
void Command_Reset(Script* s);
void Command_SynchronousTimer(Script* s);
void Command_AsynchronousTimer(Script* s);
void Command_SetLoop(Script* s);
void Command_ExecuteLoop(Script* s);
void Command_Subroutine(Script* s);
void Command_Return(Script* s);
void Command_Goto(Script* s);
void Command_SetTimerAnimation(Script* s);
void Command_ApplyCamFlash(Script* s);
void Command_ResetCamFlash(Script* s);
void Command_Clear(Script* s);
s32 Command_Execute(Script* s, u32 op); /* runs one of the common opcodes (0..10); 0 when op is not one of them */
void lbcolanim_Reset(Script2* s);                                    /* 0x8006A250 */
/* 0x8006A2D8: starts script tbl[idx] on s for life frames when its priority allows (c0 / c1: the start colours, NULL = white) */
s32 lbcolanim_Start(Script2* s, ScriptEntry* tbl, s32 idx, s32 life, Col4f* c0, Col4f* c1);
s32 lbcolanim_Apply(Script2* s, ScriptEntry* tbl, s32 idx, s32 life); /* 0x8006A3F0: lbcolanim_Start with white start colours */
Script2* lbcolanim_GetTopSlot(LightCtx* l);                               /* 0x8006AD20 */
void lbcolanim_ResetState(LightCtx* l);                                   /* 0x8006AD80 */
void lbcolanim_ResetAll(LightCtx* l);                                   /* 0x8006ADA4 */
void lbcolanim_Free(LightCtx* l);                                   /* 0x8006ADE0 */
/* steps s by one frame; opcodes past the Script2 set go to cb with the owner (the rider / machine / enemy work) */
s32 lbcolanim_Think(void* owner, Script2* s, void (*cb)(void*, Script2*, u32));

struct LightCtx;
void lbcolanim_SetupLight(struct LightCtx* l, void* mtx);
/* definer form; the rider and machine callers pass the stage light set and its infinite light */
void lbcolanim_Init(LightCtx* m, HSD_LObj* lobjs, HSD_LObj* infinite);

/* lbcolanim.c (lbcolanim_SetupLightTev .. lbcolanim_SetupTev); the TExp constant is texp.h's HSD_TECnst */
struct HSD_MObj;
struct _HSD_TECnst* lbcolanim_SetupLightTev(LightCtx* l, struct HSD_MObj* mobj, struct _HSD_TECnst* te, u32 rm);
void lbcolanim_SetupTev(LightCtx* fp, void* mobj, void* texp);
void lbcolanim_Resolve(LightCtx* l, void* mtx, Script2* def, u32 flag);
void lbcolanim_ClearCurrent(LightCtx* l); /* the rider passes its own context (Rider_ClearCurrentColAnim) */

/* the light context being drawn: lbcolanim_Resolve sets it, lbcolanim_ClearCurrent clears it, the MObj setup caMObjSetup reads it */
/* the "ca_mobj" HSD_MObj class (caMObjInfoInit); hsdChangeClass switches the rider / machine / enemy MObjs to it */
extern struct HSD_MObjInfo caMObj;

/* the stage light of riders and machines (lbcolanim_Init takes the first two): its LObj list, and the infinite and the ambient
 * light in it, which get the area light's diffuse / ambient colour */
extern HSD_LObj* rdStageLObj;
extern HSD_LObj* rdInfiniteLObj;
extern HSD_LObj* rdAmbientLObj;

#endif
