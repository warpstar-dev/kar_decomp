#ifndef GAME_VCCOMMONSTATE_H
#define GAME_VCCOMMONSTATE_H

/* the callbacks of the states and actions both machine families share: the rows of vcCommon_StateTable and
 * vcCommon_ActionTable (vcstatetable.c); every one is a VcWorkFn */

struct VcWork;

void vcBoard_Anim(struct VcWork* p);
void vcBoard_Input(struct VcWork* p);
void vcBoard_Phys(struct VcWork* p);
void vcBoard_Coll(struct VcWork* p);

void vcBreakDownWait_Anim(struct VcWork* p);
void vcBreakDownWait_Input(struct VcWork* p);
void vcBreakDownWait_Phys(struct VcWork* p);
void vcBreakDownWait_Coll(struct VcWork* p);

void vcWaitCrash_Anim(struct VcWork* p);
void vcWaitCrash_Input(struct VcWork* p);
void vcWaitCrash_Phys(struct VcWork* p);
void vcWaitCrash_Coll(struct VcWork* p);

void vcWaitVanish_Anim(struct VcWork* p);
void vcWaitVanish_Input(struct VcWork* p);
void vcWaitVanish_Phys(struct VcWork* p);
void vcWaitVanish_Coll(struct VcWork* p);

void vcFreeMove_Anim(struct VcWork* p);
void vcFreeMove_Input(struct VcWork* p);
void vcFreeMove_Phys(struct VcWork* p);
void vcFreeMove_Coll(struct VcWork* p);

void vcSelect_Anim(struct VcWork* p);
void vcSelect_Input(struct VcWork* p);
void vcSelect_Phys(struct VcWork* p);
void vcSelect_Coll(struct VcWork* p);

void vcBlueImpulseWait_Anim(struct VcWork* p);
void vcBlueImpulseWait_Input(struct VcWork* p);
void vcBlueImpulseWait_Phys(struct VcWork* p);
void vcBlueImpulseWait_Coll(struct VcWork* p);

void vcBlueImpulseMove_Anim(struct VcWork* p);
void vcBlueImpulseMove_Input(struct VcWork* p);
void vcBlueImpulseMove_Phys(struct VcWork* p);
void vcBlueImpulseMove_Coll(struct VcWork* p);

void vcActionQuickSpinTurn_Anim(struct VcWork* p);
void vcActionQuickSpinTurn_Input(struct VcWork* p);
void vcActionQuickSpinTurn_Phys(struct VcWork* p);

void vcActionSpinTurn_Anim(struct VcWork* p);
void vcActionSpinTurn_Input(struct VcWork* p);
void vcActionSpinTurn_Phys(struct VcWork* p);

void vcActionSpinTurnEnd_Anim(struct VcWork* p);
void vcActionSpinTurnEnd_Input(struct VcWork* p);
void vcActionSpinTurnEnd_Phys(struct VcWork* p);

void vcActionDamage_Anim(struct VcWork* p);
void vcActionDamage_Input(struct VcWork* p);
void vcActionDamage_Phys(struct VcWork* p);

void vcActionDamageFire_Anim(struct VcWork* p);
void vcActionDamageFire_Input(struct VcWork* p);
void vcActionDamageFire_Phys(struct VcWork* p);

void vcActionDamageCutup_Anim(struct VcWork* p);
void vcActionDamageCutup_Input(struct VcWork* p);
void vcActionDamageCutup_Phys(struct VcWork* p);

void vcActionDamageSpin_Anim(struct VcWork* p);
void vcActionDamageSpin_Input(struct VcWork* p);
void vcActionDamageSpin_Phys(struct VcWork* p);

void vcActionDamageElec_Anim(struct VcWork* p);
void vcActionDamageElec_Input(struct VcWork* p);
void vcActionDamageElec_Phys(struct VcWork* p);

void vcActionDamageNumb_Anim(struct VcWork* p);
void vcActionDamageNumb_Input(struct VcWork* p);
void vcActionDamageNumb_Phys(struct VcWork* p);

void vcActionDamageIce_Anim(struct VcWork* p);
void vcActionDamageIce_Input(struct VcWork* p);
void vcActionDamageIce_Phys(struct VcWork* p);

void vcActionDamageSleep_Anim(struct VcWork* p);
void vcActionDamageSleep_Input(struct VcWork* p);
void vcActionDamageSleep_Phys(struct VcWork* p);

void vcActionDamageSleepEnd_Anim(struct VcWork* p);
void vcActionDamageSleepEnd_Input(struct VcWork* p);
void vcActionDamageSleepEnd_Phys(struct VcWork* p);

void vcActionSleep_Anim(struct VcWork* p);
void vcActionSleep_Input(struct VcWork* p);
void vcActionSleep_Phys(struct VcWork* p);

extern struct VcStateRow vcCommon_StateTable[];
extern struct VcActionRow vcCommon_ActionTable[];

#endif
