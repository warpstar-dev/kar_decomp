#include "types.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/rdcommonstate.h"

/* the states every rider kind shares (RdState); no code */
RdStateRow rdCommon_StateTable[RDSTATE_COMMON_NUM] = {
    /* RDSTATE_WAIT */ { -1, 0, { rdWait_Anim, rdWait_Input, rdWait_Phys, rdWait_Coll, rdWait_PostColl, rdWait_Cam } },
    /* RDSTATE_BOARD */ { 0, 0, { rdBoard_Anim, rdBoard_Input, rdBoard_Phys, rdBoard_Coll, rdBoard_PostColl, rdBoard_Cam } },
    /* RDSTATE_BOARDEND */ { 1, 0, { rdBoardEnd_Anim, rdBoardEnd_Input, rdBoardEnd_Phys, rdBoardEnd_Coll, rdBoardEnd_PostColl, rdBoardEnd_Cam } },
    /* RDSTATE_SLEEPSTART */ { 0x54, 0x323, { rdSleepStart_Anim, rdSleepStart_Input, rdSleepStart_Phys, rdSleepStart_Coll, rdSleepStart_PostColl, rdSleepStart_Cam } },
    /* RDSTATE_SLEEP */ { 0x55, 0x323, { rdSleep_Anim, rdSleep_Input, rdSleep_Phys, rdSleep_Coll, rdSleep_PostColl, rdSleep_Cam } },
    /* RDSTATE_SLEEPEND */ { 0x56, 0x323, { rdSleepEnd_Anim, rdSleepEnd_Input, rdSleepEnd_Phys, rdSleepEnd_Coll, rdSleepEnd_PostColl, rdSleepEnd_Cam } },
    /* RDSTATE_DAMAGE */ { 0x1E, 0x31C, { rdDamage_Anim, rdDamage_Input, rdDamage_Phys, rdDamage_Coll, rdDamage_PostColl, rdDamage_Cam } },
    /* RDSTATE_DAMAGEFIRE */ { 0x2A, 0x31D, { rdDamage_Anim, rdDamage_Input, rdDamage_Phys, rdDamage_Coll, rdDamage_PostColl, rdDamage_Cam } },
    /* RDSTATE_DAMAGECUTUP */ { 0x36, 0x31E, { rdDamage_Anim, rdDamage_Input, rdDamage_Phys, rdDamage_Coll, rdDamage_PostColl, rdDamage_Cam } },
    /* RDSTATE_DAMAGESPIN */ { 0x42, 0x31F, { rdDamageSpin_Anim, rdDamageSpin_Input, rdDamageSpin_Phys, rdDamageSpin_Coll, rdDamageSpin_PostColl, rdDamageSpin_Cam } },
    /* RDSTATE_DAMAGEELEC */ { 0x45, 0x320, { rdDamage_Anim, rdDamage_Input, rdDamage_Phys, rdDamage_Coll, rdDamage_PostColl, rdDamage_Cam } },
    /* RDSTATE_DAMAGENUMB */ { 0x49, 0x321, { rdDamage_Anim, rdDamage_Input, rdDamage_Phys, rdDamage_Coll, rdDamage_PostColl, rdDamage_Cam } },
    /* RDSTATE_DAMAGEICE */ { 0x4D, 0x322, { rdDamageIce_Anim, rdDamageIce_Input, rdDamageIce_Phys, rdDamageIce_Coll, rdDamageIce_PostColl, rdDamageIce_Cam } },
    /* RDSTATE_GETOFFDAMAGE */ { 0x58, 0x31C, { rdGetOffDamage_Anim, rdGetOffDamage_Input, rdGetOffDamage_Phys, rdGetOffDamage_Coll, rdGetOffDamage_PostColl, rdGetOffDamage_Cam } },
    /* RDSTATE_GETOFFDAMAGEFIRE */ { 0x59, 0x31D, { rdGetOffDamage_Anim, rdGetOffDamage_Input, rdGetOffDamage_Phys, rdGetOffDamage_Coll, rdGetOffDamage_PostColl, rdGetOffDamage_Cam } },
    /* RDSTATE_GETOFFDAMAGECUTUP */ { 0x5A, 0x31E, { rdGetOffDamage_Anim, rdGetOffDamage_Input, rdGetOffDamage_Phys, rdGetOffDamage_Coll, rdGetOffDamage_PostColl, rdGetOffDamage_Cam } },
    /* RDSTATE_GETOFFDAMAGESPIN */ { 0x5B, 0x31F, { rdGetOffDamageSpin_Anim, rdGetOffDamageSpin_Input, rdGetOffDamageSpin_Phys, rdGetOffDamageSpin_Coll, rdGetOffDamageSpin_PostColl, rdGetOffDamageSpin_Cam } },
    /* RDSTATE_GETOFFDAMAGEELEC */ { 0x5C, 0x320, { rdGetOffDamage_Anim, rdGetOffDamage_Input, rdGetOffDamage_Phys, rdGetOffDamage_Coll, rdGetOffDamage_PostColl, rdGetOffDamage_Cam } },
    /* RDSTATE_GETOFFDAMAGENUMB */ { 0x5D, 0x321, { rdGetOffDamage_Anim, rdGetOffDamage_Input, rdGetOffDamage_Phys, rdGetOffDamage_Coll, rdGetOffDamage_PostColl, rdGetOffDamage_Cam } },
    /* RDSTATE_GETOFFDAMAGEICE */ { 0x5E, 0x322, { rdGetOffDamageIce_Anim, rdGetOffDamageIce_Input, rdGetOffDamageIce_Phys, rdGetOffDamageIce_Coll, rdGetOffDamageIce_PostColl, rdGetOffDamageIce_Cam } },
    /* RDSTATE_GETOFFDAMAGEFALL */ { 0x5F, 0, { rdGetOffDamageFall_Anim, rdGetOffDamageFall_Input, rdGetOffDamageFall_Phys, rdGetOffDamageFall_Coll, rdGetOffDamageFall_PostColl, rdGetOffDamageFall_Cam } },
    /* RDSTATE_GETOFFDOWNBOUND */ { 0x60, 0, { rdGetOffDownBound_Anim, rdGetOffDownBound_Input, rdGetOffDownBound_Phys, rdGetOffDownBound_Coll, rdGetOffDownBound_PostColl, rdGetOffDownBound_Cam } },
    /* RDSTATE_GETOFFDOWNWAIT */ { 0x61, 0, { rdGetOffDownWait_Anim, rdGetOffDownWait_Input, rdGetOffDownWait_Phys, rdGetOffDownWait_Coll, rdGetOffDownWait_PostColl, rdGetOffDownWait_Cam } },
    /* RDSTATE_GETOFFDOWNMOVE */ { 0x62, 0, { rdGetOffDownMove_Anim, rdGetOffDownMove_Input, rdGetOffDownMove_Phys, rdGetOffDownMove_Coll, rdGetOffDownMove_PostColl, rdGetOffDownMove_Cam } },
    /* RDSTATE_GETOFFFALLDEATH */ { 0x63, 0, { rdGetOffFallDeath_Anim, rdGetOffFallDeath_Input, rdGetOffFallDeath_Phys, rdGetOffFallDeath_Coll, rdGetOffFallDeath_PostColl, rdGetOffFallDeath_Cam } },
    /* RDSTATE_GETOFFFALLDEATHWAIT */ { -1, 0, { rdGetOffFallDeathWait_Anim, rdGetOffFallDeathWait_Input, rdGetOffFallDeathWait_Phys, rdGetOffFallDeathWait_Coll, rdGetOffFallDeathWait_PostColl, rdGetOffFallDeathWait_Cam } },
    /* RDSTATE_FREEMOVE */ { 3, 0, { rdFreeMove_Anim, rdFreeMove_Input, rdFreeMove_Phys, rdFreeMove_Coll, rdFreeMove_PostColl, rdFreeMove_Cam } },
    /* RDSTATE_SELECT */ { 3, 0, { rdSelect_Anim, rdSelect_Input, rdSelect_Phys, rdSelect_Coll, rdSelect_PostColl, rdSelect_Cam } },
    /* RDSTATE_DEATHRETURN */ { 0x57, 0, { rdDeathReturn_Anim, rdDeathReturn_Input, rdDeathReturn_Phys, rdDeathReturn_Coll, rdDeathReturn_PostColl, rdDeathReturn_Cam } },
};
