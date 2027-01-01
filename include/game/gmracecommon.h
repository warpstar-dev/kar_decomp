#ifndef _GAME_GMRACECOMMON_H_
#define _GAME_GMRACECOMMON_H_

/*
 * gmracecommon (0x8000FC70-0x800132B8; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

/* The race manager's user data (0xE4 bytes, HSD_ObjAlloc'd by gmCreateManagerGObj from gmracecommon_userdata_objalloc_data (HSD_ObjAllocInit(.., 0xE4, 4))
 * and linked to the manager GObj; ref decomp RaceUserData); gmRaceUserData points at it.  Names from the race
 * phase machine Game_Think. */
typedef struct GmRaceUserData {
    /* 0x00 */ u32 timer;
    /* 0x04 */ u32 endTimer;
    /* 0x08 */ s32 bgm_timer; /* frames of the lowered BGM: 300 when a human wins (fn_lbaudio_DuckBGMVolume(0x19, 1) sets the BGM volume), Game_Think ramps it back at 120 and restores it at 0 */
    /* 0x0C */ s16 fade;
    /* 0x0E */ u16 numPlayers;  /* slots whose kind != 4 (gmCreateManagerGObj) */
    /* 0x10 */ u8 x10[5];
    /* 0x15 */ s8 phase[5];
    u8 pad1A[0x6C - 0x1A];
    /* 0x6C */ s32 course_id[5]; /* per player: the last CoursePos.id (gmRaceUpdateLaps) */
    /* 0x80 */ f32 course_t[5];  /* per player: the last CoursePos.t */
    /* 0x94 */ s32 lap_start[5]; /* per player: race time in frames when the current lap began (gmRaceCompleteLap; gmGetLapTime measures from it) */
    /* 0xA8 */ s32 respawn_fade[5]; /* per player: Respawner_Update's fade (lbfade_Create) */
    /* 0xBC */ s32 respawn_timer[5]; /* per player: Respawner_Update's countdown (150 after a fall death -> 0) */
    /* 0xD0 */ s32 count[5];    /* fn_Game_AddHitIcon */
} GmRaceUserData; /* size 0xE4 */

/* the "gmDataAll" archive (gmLoadData loads its root symbol "gmDataAll" into stc_gmDataAll; gmGetDataAll
 * returns that root). root member names and the ct_cpu_stat / patch names from the community map (hoshi gmDataAll,
 * karchipelago gmGameParams). */
typedef struct GmGameParams {
    /* 0x000 */ u32 startDelay;     /* the race phase machine (Game_Think): the start cue fires once timer >= startDelay */
    /* 0x004 */ f32 cue_rate;             /* the ready-go / finish anim rate (ifCreateReadyGoElement); Game_Think divides its cue times by it */
    /* 0x008 */ u32 endDelay;       /* Game_Think: frames from the end until the fade */
    /* 0x00C */ s32 fadeLen;        /* Game_Think: the fade length */
    /* 0x010 */ s32 plynum_range;   /* its getter's sole caller ifPlyNumGX draws a player-number marker only while the
                                     * marked player is nearer than this (squared-distance compare against range *
                                     * range) */
    /* 0x014 */ s32 plicon_range;   /* its getter's sole caller ifPliconGX links a player icon only while the marked
                                     * player is nearer than this (and farther than 2.0) */
    /* 0x018 */ s32 patch_max;      /* gmGetPatchMax (read as s8) */
    /* 0x01C */ s32 patch_min;      /* gmGetPatchMin (read as s8) */
    /* 0x020 */ u32 level_interval;            /* gmTickBoostLevels: gmUpdateBoostLevels runs every level_interval race frames while gmGetBoost() != 0 */
    /* 0x024 */ f32 level_thresholds[4];         /* the 4 level thresholds when GmGlobal.options.boost == 1 (Game_MinorLoad -> GmGlobal.options.level_thresholds) */
    /* 0x034 */ f32 level_thresholds_alt[4];         /* ... otherwise */
    /* 0x044 */ f32 damage_brake_scale[5]; /* per level: the machine's VcWork.damage_brake_scale (MachineGObj_SetDamageBrakeScale) */
    /* 0x058 */ f32 damage_scale[5];    /* per level: the rider's RdWork.damage_scale (RiderGObj_SetDamageScale); [2] at Rider_ExitMachine (gmlib getter) */
    /* 0x06C */ s32 accel_bonus_frames[5]; /* per level: VcWork.accel_bonus_frames (MachineGObj_SetAccelBonus's s32 argument) */
    /* 0x080 */ s32 time_attack_accel_bonus_frames;/* accel_bonus_frames of a human player's machine in the Air Ride Time Attack (Game_MinorLoad: air ride mode 1) */
    /* 0x084 */ f32 accel_bonus[5];     /* per level: VcWork.accel_bonus (MachineGObj_SetAccelBonus's f32 argument) */
    /* 0x098 */ f32 time_attack_accel_bonus;/* accel_bonus of the same */
    /* 0x09C */ f32 handicap_rate[9]; /* by handicap 0..8 (GmGlobalEntryAC8.handicap, 8 = the default): gmCreateRacePlayer -> GmGlobal.options.handicap_rate */
    /* 0x0C0 */ f32 dedede_scale;   /* gmCreateRacePlayer: plSetScale(4, ..) for King Dedede (player 4) in stadium kind 0x17 (gmInitDededeStats's vs-Dedede) */
    /* 0x0C4 */ f32 dedede_stat6_scale;            /* gmInitDededeStats: the vs-Dedede CPU's stats 6..8 = level * dedede_stat6_scale / dedede_stat7_scale / dedede_stat8_scale */
    /* 0x0C8 */ f32 dedede_stat7_scale;
    /* 0x0CC */ f32 dedede_stat8_scale;
    /* 0x0D0 */ s32 cheat_interval;            /* gmUpdateDededeCheat: runs every cheat_interval race frames */
    /* 0x0D4 */ f32 hp_gap_scale;            /* gmUpdateDededeCheat: the HP-gap stat scale */
    /* 0x0D8 */ f32 cpu_level_bonus[9];         /* gmUpdateBoostLevels's bonus by CPU level */
    /* 0x0FC */ f32 human_gap_thresholds[4]; /* a CPU's GmRaceState.dist_to_human is levelled against these 4 (as level_thresholds) */
    /* 0x10C */ f32 human_gap_bonus[9]; /* by CPU level: that gap level times it is added to the CPU's level (as cpu_level_bonus) */
    /* 0x130 */ f32 rank_window_bonus[9];        /* gmUpdateBoostLevels's rank-window bonus by CPU level */
    /* 0x154 */ f32 ct_cpu_stat_seed[9];   /* by CPU level: the City Trial CPU stat pool (Game_MinorLoad -> GmCitySettings.cpu_stat_pool) */
    /* 0x178 */ f32 ct_cpu_stat_rate[9];   /* by CPU level: the pool's drain per tick (CityTrial_GrowCpuStats) */
    /* 0x19C */ u32 ct_cpu_stat_interval;  /* CityTrial_GrowCpuStats ticks every this many frames of the race timer */
} GmGameParams;

/* the per-stadium weights of the random stadium pick (gmSelectRandomStadium) */
typedef struct GmStadiumWeights {
    /* 0x00 */ s32 x0;
    /* 0x04 */ s32 weights[24];     /* by stadium kind */
} GmStadiumWeights;

/* one stadium's descriptor (24, by stadium kind): what CityTrial_ApplyStadiumDesc copies into the race setup */
typedef struct GmStadiumDesc {
    /* 0x0 */ u8 rule;              /* -> GmGlobal.options.rule */
    /* 0x1 */ u8 map;               /* -> GmGlobal.options.map (MnRadar_Init) */
    /* 0x2 */ s16 time_limit;
    /* 0x4 */ u8 hitpoint : 1;      /* -> GmGlobal.options.hitpoint */
    /* 0x4 */ u8 perma_death : 1;   /* -> GmGlobal.options.perma_death */
    /* 0x4 */ u8 body_attack : 1;   /* -> GmGlobal.options.body_attack */
    /* 0x4 */ u8 x4_1F : 5;
    /* 0x5 */ u8 pad5;
} GmStadiumDesc; /* size 6 */

typedef struct GmDataAll {
    /* 0x0 */ GmGameParams* game_params;
    /* 0x4 */ GmStadiumWeights* stadium_weights;
    /* 0x8 */ GmStadiumDesc* stadium_desc;
} GmDataAll;

GmDataAll* gmGetDataAll(void);

void gmGetLapTime(s32* out_minutes, s32* out_seconds, s32* out_centiseconds);

#endif
