#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/vccommonstate.h"

/* the states both machine families share (VcSharedState), then the actions they share (VcAction); no code */
VcStateRow vcCommon_StateTable[VCSTATE_SHARED_NUM] = {
    /* VCSTATE_BOARD */ { 0, 0, { vcBoard_Anim, vcBoard_Input, vcBoard_Phys, vcBoard_Coll } },
    /* VCSTATE_BREAKDOWNWAIT */ { -1, 0, { vcBreakDownWait_Anim, vcBreakDownWait_Input, vcBreakDownWait_Phys, vcBreakDownWait_Coll } },
    /* VCSTATE_WAITCRASH */ { 0x51, 0, { vcWaitCrash_Anim, vcWaitCrash_Input, vcWaitCrash_Phys, vcWaitCrash_Coll } },
    /* VCSTATE_WAITVANISH */ { -1, 0, { vcWaitVanish_Anim, vcWaitVanish_Input, vcWaitVanish_Phys, vcWaitVanish_Coll } },
    /* VCSTATE_FREEMOVE */ { -1, 0, { vcFreeMove_Anim, vcFreeMove_Input, vcFreeMove_Phys, vcFreeMove_Coll } },
    /* VCSTATE_SELECT */ { -1, 0, { vcSelect_Anim, vcSelect_Input, vcSelect_Phys, vcSelect_Coll } },
    /* VCSTATE_BLUEIMPULSEWAIT */ { -1, 0, { vcBlueImpulseWait_Anim, vcBlueImpulseWait_Input, vcBlueImpulseWait_Phys, vcBlueImpulseWait_Coll } },
    /* VCSTATE_BLUEIMPULSEMOVE */ { -1, 0, { vcBlueImpulseMove_Anim, vcBlueImpulseMove_Input, vcBlueImpulseMove_Phys, vcBlueImpulseMove_Coll } },
};

VcActionRow vcCommon_ActionTable[14] = {
    /* VCACTION_NONE */ { -1, 0, NULL, NULL, NULL },
    /* VCACTION_QUICKSPINTURN */ { 0x41, 0x110, vcActionQuickSpinTurn_Anim, vcActionQuickSpinTurn_Input, vcActionQuickSpinTurn_Phys },
    /* VCACTION_SPINTURN */ { 0x43, 0x110, vcActionSpinTurn_Anim, vcActionSpinTurn_Input, vcActionSpinTurn_Phys },
    /* VCACTION_SPINTURNEND */ { 0x44, 0, vcActionSpinTurnEnd_Anim, vcActionSpinTurnEnd_Input, vcActionSpinTurnEnd_Phys },
    /* VCACTION_DAMAGE */ { 0x11, 0, vcActionDamage_Anim, vcActionDamage_Input, vcActionDamage_Phys },
    /* VCACTION_DAMAGEFIRE */ { 0x1D, 0, vcActionDamageFire_Anim, vcActionDamageFire_Input, vcActionDamageFire_Phys },
    /* VCACTION_DAMAGECUTUP */ { 0x29, 0, vcActionDamageCutup_Anim, vcActionDamageCutup_Input, vcActionDamageCutup_Phys },
    /* VCACTION_DAMAGESPIN */ { 0x35, 0, vcActionDamageSpin_Anim, vcActionDamageSpin_Input, vcActionDamageSpin_Phys },
    /* VCACTION_DAMAGEELEC */ { 0x38, 0, vcActionDamageElec_Anim, vcActionDamageElec_Input, vcActionDamageElec_Phys },
    /* VCACTION_DAMAGENUMB */ { 0x3C, 0, vcActionDamageNumb_Anim, vcActionDamageNumb_Input, vcActionDamageNumb_Phys },
    /* VCACTION_DAMAGEICE */ { 0x40, 0, vcActionDamageIce_Anim, vcActionDamageIce_Input, vcActionDamageIce_Phys },
    /* VCACTION_DAMAGESLEEP */ { -1, 0, vcActionDamageSleep_Anim, vcActionDamageSleep_Input, vcActionDamageSleep_Phys },
    /* VCACTION_DAMAGESLEEPEND */ { -1, 0, vcActionDamageSleepEnd_Anim, vcActionDamageSleepEnd_Input, vcActionDamageSleepEnd_Phys },
    /* VCACTION_SLEEP */ { -1, 0, vcActionSleep_Anim, vcActionSleep_Input, vcActionSleep_Phys },
};
