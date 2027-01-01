#ifndef GAME_RDCOMMONSTATE_H
#define GAME_RDCOMMONSTATE_H

/* the callbacks of the states every rider kind shares: the rows of rdCommon_StateTable (rdstatetable.c); every one is an
 * RdWorkFn */

struct RdWork;

void rdWait_Anim(struct RdWork* p);
void rdWait_Input(struct RdWork* p);
void rdWait_Phys(struct RdWork* p);
void rdWait_Coll(struct RdWork* p);
void rdWait_PostColl(struct RdWork* p);
void rdWait_Cam(struct RdWork* p);

void rdBoard_Anim(struct RdWork* p);
void rdBoard_Input(struct RdWork* p);
void rdBoard_Phys(struct RdWork* p);
void rdBoard_Coll(struct RdWork* p);
void rdBoard_PostColl(struct RdWork* p);
void rdBoard_Cam(struct RdWork* p);

void rdBoardEnd_Anim(struct RdWork* p);
void rdBoardEnd_Input(struct RdWork* p);
void rdBoardEnd_Phys(struct RdWork* p);
void rdBoardEnd_Coll(struct RdWork* p);
void rdBoardEnd_PostColl(struct RdWork* p);
void rdBoardEnd_Cam(struct RdWork* p);

void rdSleepStart_Anim(struct RdWork* p);
void rdSleepStart_Input(struct RdWork* p);
void rdSleepStart_Phys(struct RdWork* p);
void rdSleepStart_Coll(struct RdWork* p);
void rdSleepStart_PostColl(struct RdWork* p);
void rdSleepStart_Cam(struct RdWork* p);

void rdSleep_Anim(struct RdWork* p);
void rdSleep_Input(struct RdWork* p);
void rdSleep_Phys(struct RdWork* p);
void rdSleep_Coll(struct RdWork* p);
void rdSleep_PostColl(struct RdWork* p);
void rdSleep_Cam(struct RdWork* p);

void rdSleepEnd_Anim(struct RdWork* p);
void rdSleepEnd_Input(struct RdWork* p);
void rdSleepEnd_Phys(struct RdWork* p);
void rdSleepEnd_Coll(struct RdWork* p);
void rdSleepEnd_PostColl(struct RdWork* p);
void rdSleepEnd_Cam(struct RdWork* p);

void rdDamage_Anim(struct RdWork* p);
void rdDamage_Input(struct RdWork* p);
void rdDamage_Phys(struct RdWork* p);
void rdDamage_Coll(struct RdWork* p);
void rdDamage_PostColl(struct RdWork* p);
void rdDamage_Cam(struct RdWork* p);

void rdDamageSpin_Anim(struct RdWork* p);
void rdDamageSpin_Input(struct RdWork* p);
void rdDamageSpin_Phys(struct RdWork* p);
void rdDamageSpin_Coll(struct RdWork* p);
void rdDamageSpin_PostColl(struct RdWork* p);
void rdDamageSpin_Cam(struct RdWork* p);

void rdDamageIce_Anim(struct RdWork* p);
void rdDamageIce_Input(struct RdWork* p);
void rdDamageIce_Phys(struct RdWork* p);
void rdDamageIce_Coll(struct RdWork* p);
void rdDamageIce_PostColl(struct RdWork* p);
void rdDamageIce_Cam(struct RdWork* p);

void rdGetOffDamage_Anim(struct RdWork* p);
void rdGetOffDamage_Input(struct RdWork* p);
void rdGetOffDamage_Phys(struct RdWork* p);
void rdGetOffDamage_Coll(struct RdWork* p);
void rdGetOffDamage_PostColl(struct RdWork* p);
void rdGetOffDamage_Cam(struct RdWork* p);

void rdGetOffDamageSpin_Anim(struct RdWork* p);
void rdGetOffDamageSpin_Input(struct RdWork* p);
void rdGetOffDamageSpin_Phys(struct RdWork* p);
void rdGetOffDamageSpin_Coll(struct RdWork* p);
void rdGetOffDamageSpin_PostColl(struct RdWork* p);
void rdGetOffDamageSpin_Cam(struct RdWork* p);

void rdGetOffDamageIce_Anim(struct RdWork* p);
void rdGetOffDamageIce_Input(struct RdWork* p);
void rdGetOffDamageIce_Phys(struct RdWork* p);
void rdGetOffDamageIce_Coll(struct RdWork* p);
void rdGetOffDamageIce_PostColl(struct RdWork* p);
void rdGetOffDamageIce_Cam(struct RdWork* p);

void rdGetOffDamageFall_Anim(struct RdWork* p);
void rdGetOffDamageFall_Input(struct RdWork* p);
void rdGetOffDamageFall_Phys(struct RdWork* p);
void rdGetOffDamageFall_Coll(struct RdWork* p);
void rdGetOffDamageFall_PostColl(struct RdWork* p);
void rdGetOffDamageFall_Cam(struct RdWork* p);

void rdGetOffDownBound_Anim(struct RdWork* p);
void rdGetOffDownBound_Input(struct RdWork* p);
void rdGetOffDownBound_Phys(struct RdWork* p);
void rdGetOffDownBound_Coll(struct RdWork* p);
void rdGetOffDownBound_PostColl(struct RdWork* p);
void rdGetOffDownBound_Cam(struct RdWork* p);

void rdGetOffDownWait_Anim(struct RdWork* p);
void rdGetOffDownWait_Input(struct RdWork* p);
void rdGetOffDownWait_Phys(struct RdWork* p);
void rdGetOffDownWait_Coll(struct RdWork* p);
void rdGetOffDownWait_PostColl(struct RdWork* p);
void rdGetOffDownWait_Cam(struct RdWork* p);

void rdGetOffDownMove_Anim(struct RdWork* p);
void rdGetOffDownMove_Input(struct RdWork* p);
void rdGetOffDownMove_Phys(struct RdWork* p);
void rdGetOffDownMove_Coll(struct RdWork* p);
void rdGetOffDownMove_PostColl(struct RdWork* p);
void rdGetOffDownMove_Cam(struct RdWork* p);

void rdGetOffFallDeath_Anim(struct RdWork* p);
void rdGetOffFallDeath_Input(struct RdWork* p);
void rdGetOffFallDeath_Phys(struct RdWork* p);
void rdGetOffFallDeath_Coll(struct RdWork* p);
void rdGetOffFallDeath_PostColl(struct RdWork* p);
void rdGetOffFallDeath_Cam(struct RdWork* p);

void rdGetOffFallDeathWait_Anim(struct RdWork* p);
void rdGetOffFallDeathWait_Input(struct RdWork* p);
void rdGetOffFallDeathWait_Phys(struct RdWork* p);
void rdGetOffFallDeathWait_Coll(struct RdWork* p);
void rdGetOffFallDeathWait_PostColl(struct RdWork* p);
void rdGetOffFallDeathWait_Cam(struct RdWork* p);

void rdFreeMove_Anim(struct RdWork* p);
void rdFreeMove_Input(struct RdWork* p);
void rdFreeMove_Phys(struct RdWork* p);
void rdFreeMove_Coll(struct RdWork* p);
void rdFreeMove_PostColl(struct RdWork* p);
void rdFreeMove_Cam(struct RdWork* p);

void rdSelect_Anim(struct RdWork* p);
void rdSelect_Input(struct RdWork* p);
void rdSelect_Phys(struct RdWork* p);
void rdSelect_Coll(struct RdWork* p);
void rdSelect_PostColl(struct RdWork* p);
void rdSelect_Cam(struct RdWork* p);

void rdDeathReturn_Anim(struct RdWork* p);
void rdDeathReturn_Input(struct RdWork* p);
void rdDeathReturn_Phys(struct RdWork* p);
void rdDeathReturn_Coll(struct RdWork* p);
void rdDeathReturn_PostColl(struct RdWork* p);
void rdDeathReturn_Cam(struct RdWork* p);

extern struct RdStateRow rdCommon_StateTable[];

#endif
