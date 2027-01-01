#ifndef GAME_EMCOMMONSTATE_H
#define GAME_EMCOMMONSTATE_H

/* the callbacks of the 14 states every enemy kind shares: the rows of emCommon_StateTable (emstatetable.c); every one is
 * an EmWorkFn */

struct EmWork;

void EnemyKnockback_UpdateAnimRate(struct EmWork* p);
void EnemyKnockback_DeathThink(struct EmWork* p);
void EnemyKnockback_TickStun(struct EmWork* p);

void emRemoved_Anim(struct EmWork* p);

void emCapture_Phys(struct EmWork* p);
void emCapture_Coll(struct EmWork* p);
void emCapture_PostColl(struct EmWork* p);

void emSuperJump_Anim(struct EmWork* p);
void emSuperJump_Phys(struct EmWork* p);
void emSuperJump_Coll(struct EmWork* p);

void emRailRun_Phys(struct EmWork* p);
void emRailRun_Coll(struct EmWork* p);

void emGondola_Phys(struct EmWork* p);
void emGondola_Coll(struct EmWork* p);

extern struct EmStateDesc emCommon_StateTable[];

#endif
