#ifndef GAME_VCGENERATOR_H
#define GAME_VCGENERATOR_H

/* vcgenerator.c ("vcgenerator.c" asserts; proven text 0x801DDEE8..0x801DFA74;
 * the file starts in 0x801DD9BC..0x801DDEE8 and ends in 0x801DFA74..0x801E0370, not pinned): the machine generator
 * (city-trial star spawns).
 * Prototypes, address order. */

#include "types.h"
#include "dolphin/mtxtypes.h"

/* the generator GObj's user data (CityTrial_VehicleSpawnCreate: HSD_ObjAllocInit(.., 0xC8, 4); var_vcGeneratorGObj is the
 * GObj).  One record: vcGeneratorThink hands its user data to vcGeneratorSpawnByKind / vcGeneratorSpawn /
 * vcGeneratorSpawnFormation, and vcGeneratorSpawn / vcGeneratorAddExist.. read the same object back through
 * var_vcGeneratorGObj. */
#define Vc_Gene_NullPos_Max 0x80
typedef struct VcGenerator {
    /* 0x00 */ struct HSD_GObj* gobj; /* CityMachineSpawn_Init stores its GObj */
    /* 0x04 */ s32 total_match_frames; /* CityMachineSpawn_Init stores gmGetRaceTimeLeft() (the frames left) at creation; vcGeneratorThink: r = 1 - left / total_match_frames (hoshi MachineSpawnData) */
    /* 0x08 */ s32 timer;            /* counted down by vcGeneratorThink, reloaded on 0 */
    /* 0x0C */ s32 vehicle_max;      /* no spawn unless the live machines (less vcFormationNum) are below it (hoshi MachineSpawnData.vehicle_max) */
    /* 0x10 */ s16 untimed_num;              /* the live area machines spawned without the timed-vanish flag (vcGeneratorAddExist / RemoveExist); vcGeneratorAddExist.. count it with position_exist */
    /* 0x12 */ s16 untimed_max; /* from this many on a new machine gets the timed-vanish flag; the players plus half the initial fill */
    /* 0x14 */ s32 vehicle_pos_num;  /* CityMachineSpawn_Init: grGetVehicleposNum(); vcGeneratorSpawnByKind runs while nonzero */
    /* 0x18 */ s32 vehicle_area_pos_num; /* CityMachineSpawn_Init: grGetVehicleAreaposNum(); the position_exist entries in use (vcGeneratorPickAreaPos) */
    /* 0x1C */ s32 fill_left;        /* the initial fill: vehicle_max less the players (CityMachineSpawn_Init); each area
                                    * / kind spawn counts it down and clears state.filling at 0 */
    /* 0x20 */ Vec3 formation_start;             /* vcGeneratorSpawnFormation: the formation's start */
    /* 0x2C */ Vec3 formation_end;   /* ... its end (vcGeneratorSpawnFormation's direction = end - start; vcGeneratorStartFormation sets it) */
    /* 0x38 */ Vec3 var_formation_pos;          /* vcGeneratorStartFormation's third argument, zeroed by CityMachineSpawn_Init; not read */
    /* 0x44 */ Vec3 formation_axis;  /* ... the rotation axis (lbvector_RotateAboutAxis in vcGeneratorSpawnFormation) */
    /* 0x50 */ s8 prev_machine_kind[4]; /* the last 4 kinds spawned (ring, index prev_machine_index; hoshi MachineSpawnData) */
    /* 0x54 */ s32 prev_machine_index;
    /* 0x58 */ struct {
        s32 a;
        s32 b;
    } last_picks[2];                        /* the last 2 vcGeneratorPickAreaPos picks (ring, index last_pick_index) */
    /* 0x68 */ s32 last_pick_index;
    /* 0x6C */ s8 position_exist[0x40]; /* per spawn point: the live stars (vcGeneratorAddExist.. ++ / --; vcgenerator.c asserts "vgp->position_exist[index]") */
    /* 0xAC */ s8 kind_count[26];     /* per kind: the live stars (the players' machines at the start; the generator counts up / down in city mode 2 only) */
    /* 0xC6 */ union {
        /* filling: the initial fill is running (CityMachineSpawn_Init sets it; the first spawn-rate row is used until
         * fill_left reaches 0); formation: a formation event is set up (vcGeneratorStartFormation sets it once with
         * formation_spawn, vcGeneratorLaunchFormation clears it); formation_spawn: the generator spawns the formation's
         * stars (vcGeneratorSpawnFormation clears it at 5) */
        struct { u8 filling:1, formation:1, formation_spawn:1, b10:1, b08:1, b04:1, b02:1, b01:1; };
        struct { u8 hi:2, lo:6; };
    } state;
    u8 padC7[0xC8 - 0xC7];
} VcGenerator; /* size 0xC8 */


#ifdef __cplusplus
extern "C" {
#endif

void vcGeneratorPickKind(VcGenerator* vg, s32* kind, s32* id);
void vcGeneratorPickAreaPos(VcGenerator* vg, s32* arg1, s32* id);
void vcGeneratorAddExist(s32 kind, s32 index, s32 timed_vanish);
void vcGeneratorRemoveExist(s32 kind, s32 index, s32 timed_vanish);

#ifdef __cplusplus
}
#endif

void CityTrial_VehicleSpawnCreate(void);

struct HSD_GObj;
void vcGeneratorThink(struct HSD_GObj* gobj);

extern struct HSD_GObj* var_vcGeneratorGObj; /* the generator GObj (user_data: VcGenerator) */

#endif
