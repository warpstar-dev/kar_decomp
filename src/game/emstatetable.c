#include "types.h"
#include "game/emwork.h"
#include "game/emcommonstate.h"

/* the states every enemy kind shares; no code */
EmStateDesc emCommon_StateTable[14] = {
    { 0, { EnemyKnockback_UpdateAnimRate, EnemyKnockback_DeathThink, EnemyKnockback_TickStun, NULL } },
    { 1, { EnemyKnockback_UpdateAnimRate, EnemyKnockback_DeathThink, EnemyKnockback_TickStun, NULL } },
    { 2, { EnemyKnockback_UpdateAnimRate, EnemyKnockback_DeathThink, EnemyKnockback_TickStun, NULL } },
    { 3, { EnemyKnockback_UpdateAnimRate, EnemyKnockback_DeathThink, EnemyKnockback_TickStun, NULL } },
    { 4, { EnemyKnockback_UpdateAnimRate, EnemyKnockback_DeathThink, EnemyKnockback_TickStun, NULL } },
    { 5, { EnemyKnockback_UpdateAnimRate, EnemyKnockback_DeathThink, EnemyKnockback_TickStun, NULL } },
    { 6, { EnemyKnockback_UpdateAnimRate, EnemyKnockback_DeathThink, EnemyKnockback_TickStun, NULL } },
    { 7, { EnemyKnockback_UpdateAnimRate, EnemyKnockback_DeathThink, EnemyKnockback_TickStun, NULL } },
    { 8, { EnemyKnockback_UpdateAnimRate, EnemyKnockback_DeathThink, EnemyKnockback_TickStun, NULL } },
    { 9, { emRemoved_Anim, NULL, NULL, NULL } },
    { 0xA, { NULL, emCapture_Phys, emCapture_Coll, emCapture_PostColl } },
    { 0xB, { emSuperJump_Anim, emSuperJump_Phys, emSuperJump_Coll, NULL } },
    { 0xC, { NULL, emRailRun_Phys, emRailRun_Coll, NULL } },
    { 0xD, { NULL, emGondola_Phys, emGondola_Coll, NULL } },
};
