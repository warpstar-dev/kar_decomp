#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/sfxid.h"
#include "game/lbarchive.h"
#include "game/machine.h"
#include "game/hitcoll.h"
#include "game/flagbits.h"
#include "game/lbdebug.h"
#include "game/plclearcheckerlib.h"
#include "game/ability.h"
#include "game/lbairride.h"
#include "game/mpcoll.h"
#include "game/rdstate.h"
#include "game/emwork.h"
#include "game/efrequest.h"
#include "game/rddata.h"
#include "game/cpdata.h"
#include "game/plclearchecker.h"

s32 rdKirby_GetMaterialColor(RdWork* p) {
    return var_rdKirbyMaterialColors[p->color];
}

/* the rider kind's state table (RdWork.kind_states: rows for ids from state_base, 0x1D, on) and its RdKindDesc (rdKindDescTable[0]) */
RdStateRow rdKirby_StateTable[] = {
    { RDMOTION_RUN1, 0, { rdKirbyReady_Anim, rdKirbyReady_Input, rdKirbyReady_Phys, rdKirbyReady_Coll, rdKirbyReady_PostColl, rdKirbyReady_Cam } },
    { RDKIRBYMOTION_PUSHSTART, 0, { rdKirbyReadyPushStart_Anim, rdKirbyReadyPushStart_Input, rdKirbyReadyPushStart_Phys, rdKirbyReadyPushStart_Coll, rdKirbyReadyPushStart_PostColl, rdKirbyReadyPushStart_Cam } },
    { RDKIRBYMOTION_PUSH, 0, { rdKirbyReadyPush_Anim, rdKirbyReadyPush_Input, rdKirbyReadyPush_Phys, rdKirbyReadyPush_Coll, rdKirbyReadyPush_PostColl, rdKirbyReadyPush_Cam } },
    { RDKIRBYMOTION_PUSHEND, 0, { rdKirbyReadyPushEnd_Anim, rdKirbyReadyPushEnd_Input, rdKirbyReadyPushEnd_Phys, rdKirbyReadyPushEnd_Coll, rdKirbyReadyPushEnd_PostColl, rdKirbyReadyPushEnd_Cam } },
    { RDMOTION_RUN1, 0, { rdKirbyRun_Anim, rdKirbyRun_Input, rdKirbyRun_Phys, rdKirbyRun_Coll, rdKirbyRun_PostColl, rdKirbyRun_Cam } },
    { RDKIRBYMOTION_RUN2, 0, { rdKirbyRun2_Anim, rdKirbyRun2_Input, rdKirbyRun2_Phys, rdKirbyRun2_Coll, rdKirbyRun2_PostColl, rdKirbyRun2_Cam } },
    { RDMOTION_FLY1, 0, { rdKirbyFly_Anim, rdKirbyFly_Input, rdKirbyFly_Phys, rdKirbyFly_Coll, rdKirbyFly_PostColl, rdKirbyFly_Cam } },
    { RDMOTION_ACCELN, 0, { rdKirbyAccelN_Anim, rdKirbyAccelN_Input, rdKirbyAccelN_Phys, rdKirbyAccelN_Coll, rdKirbyAccelN_PostColl, rdKirbyAccelN_Cam } },
    { RDMOTION_ACCELNEND, 0, { rdKirbyAccelNEnd_Anim, rdKirbyAccelNEnd_Input, rdKirbyAccelNEnd_Phys, rdKirbyAccelNEnd_Coll, rdKirbyAccelNEnd_PostColl, rdKirbyAccelNEnd_Cam } },
    { RDMOTION_ACCELF, 0, { rdKirbyAccelF_Anim, rdKirbyAccelF_Input, rdKirbyAccelF_Phys, rdKirbyAccelF_Coll, rdKirbyAccelF_PostColl, rdKirbyAccelF_Cam } },
    { RDMOTION_ACCELFEND, 0, { rdKirbyAccelFEnd_Anim, rdKirbyAccelFEnd_Input, rdKirbyAccelFEnd_Phys, rdKirbyAccelFEnd_Coll, rdKirbyAccelFEnd_PostColl, rdKirbyAccelFEnd_Cam } },
    { RDKIRBYMOTION_PUSHSTART, 0, { rdKirbyPushStart_Anim, rdKirbyPushStart_Input, rdKirbyPushStart_Phys, rdKirbyPushStart_Coll, rdKirbyPushStart_PostColl, rdKirbyPushStart_Cam } },
    { RDKIRBYMOTION_PUSH, 0, { rdKirbyPush_Anim, rdKirbyPush_Input, rdKirbyPush_Phys, rdKirbyPush_Coll, rdKirbyPush_PostColl, rdKirbyPush_Cam } },
    { RDKIRBYMOTION_PUSHEND, 0, { rdKirbyPushEnd_Anim, rdKirbyPushEnd_Input, rdKirbyPushEnd_Phys, rdKirbyPushEnd_Coll, rdKirbyPushEnd_PostColl, rdKirbyPushEnd_Cam } },
    { RDKIRBYMOTION_PUSHFORWARD, 0, { rdKirbyPushForward_Anim, rdKirbyPushForward_Input, rdKirbyPushForward_Phys, rdKirbyPushForward_Coll, rdKirbyPushForward_PostColl, rdKirbyPushForward_Cam } },
    { RDKIRBYMOTION_QUICKSPINTURNL, 0, { rdKirbyQuickSpinTurn_Anim, rdKirbyQuickSpinTurn_Input, rdKirbyQuickSpinTurn_Phys, rdKirbyQuickSpinTurn_Coll, rdKirbyQuickSpinTurn_PostColl, rdKirbyQuickSpinTurn_Cam } },
    { RDKIRBYMOTION_SPINTURNL, 0x110, { rdKirbySpinTurn_Anim, rdKirbySpinTurn_Input, rdKirbySpinTurn_Phys, rdKirbySpinTurn_Coll, rdKirbySpinTurn_PostColl, rdKirbySpinTurn_Cam } },
    { RDKIRBYMOTION_SPINTURNLEND, 0, { rdKirbySpinTurnEnd_Anim, rdKirbySpinTurnEnd_Input, rdKirbySpinTurnEnd_Phys, rdKirbySpinTurnEnd_Coll, rdKirbySpinTurnEnd_PostColl, rdKirbySpinTurnEnd_Cam } },
    { RDKIRBYMOTION_DRAWSTART, 0, { rdKirbyDrawStart_Anim, rdKirbyDrawStart_Input, rdKirbyDrawStart_Phys, rdKirbyDrawStart_Coll, rdKirbyDrawStart_PostColl, rdKirbyDrawStart_Cam } },
    { RDKIRBYMOTION_DRAW, 0, { rdKirbyDraw_Anim, rdKirbyDraw_Input, rdKirbyDraw_Phys, rdKirbyDraw_Coll, rdKirbyDraw_PostColl, rdKirbyDraw_Cam } },
    { RDKIRBYMOTION_DRAWEND, 0, { rdKirbyDrawEnd_Anim, rdKirbyDrawEnd_Input, rdKirbyDrawEnd_Phys, rdKirbyDrawEnd_Coll, rdKirbyDrawEnd_PostColl, rdKirbyDrawEnd_Cam } },
    { RDKIRBYMOTION_HOLD, 0, { rdKirbyHold_Anim, rdKirbyHold_Input, rdKirbyHold_Phys, rdKirbyHold_Coll, rdKirbyHold_PostColl, rdKirbyHold_Cam } },
    { RDKIRBYMOTION_SPIT, 0, { rdKirbySpit_Anim, rdKirbySpit_Input, rdKirbySpit_Phys, rdKirbySpit_Coll, rdKirbySpit_PostColl, rdKirbySpit_Cam } },
    { RDKIRBYMOTION_SWALLOW, 0, { rdKirbySwallow_Anim, rdKirbySwallow_Input, rdKirbySwallow_Phys, rdKirbySwallow_Coll, rdKirbySwallow_PostColl, rdKirbySwallow_Cam } },
    { RDKIRBYMOTION_SLEEPGET, 0, { rdKirbySleepGet_Anim, rdKirbySleepGet_Input, rdKirbySleepGet_Phys, rdKirbySleepGet_Coll, rdKirbySleepGet_PostColl, rdKirbySleepGet_Cam } },
    { RDKIRBYMOTION_CPSLEEPSTART, 0, { rdKirbyCpSleepStart_Anim, rdKirbyCpSleepStart_Input, rdKirbyCpSleepStart_Phys, rdKirbyCpSleepStart_Coll, rdKirbyCpSleepStart_PostColl, rdKirbyCpSleepStart_Cam } },
    { RDKIRBYMOTION_CPSLEEP, 0x104, { rdKirbyCpSleep_Anim, rdKirbyCpSleep_Input, rdKirbyCpSleep_Phys, rdKirbyCpSleep_Coll, rdKirbyCpSleep_PostColl, rdKirbyCpSleep_Cam } },
    { RDKIRBYMOTION_CPSLEEPEND, 0, { rdKirbyCpSleepEnd_Anim, rdKirbyCpSleepEnd_Input, rdKirbyCpSleepEnd_Phys, rdKirbyCpSleepEnd_Coll, rdKirbyCpSleepEnd_PostColl, rdKirbyCpSleepEnd_Cam } },
    { RDKIRBYMOTION_FIREGET, 0, { rdKirbyFireGet_Anim, rdKirbyFireGet_Input, rdKirbyFireGet_Phys, rdKirbyFireGet_Coll, rdKirbyFireGet_PostColl, rdKirbyFireGet_Cam } },
    { RDKIRBYMOTION_SWORDGET, 0, { rdKirbySwordGet_Anim, rdKirbySwordGet_Input, rdKirbySwordGet_Phys, rdKirbySwordGet_Coll, rdKirbySwordGet_PostColl, rdKirbySwordGet_Cam } },
    { RDKIRBYMOTION_BOMBGET, 0, { rdKirbyBombGet_Anim, rdKirbyBombGet_Input, rdKirbyBombGet_Phys, rdKirbyBombGet_Coll, rdKirbyBombGet_PostColl, rdKirbyBombGet_Cam } },
    { RDKIRBYMOTION_PLASMAGET, 0, { rdKirbyPlasmaGet_Anim, rdKirbyPlasmaGet_Input, rdKirbyPlasmaGet_Phys, rdKirbyPlasmaGet_Coll, rdKirbyPlasmaGet_PostColl, rdKirbyPlasmaGet_Cam } },
    { RDKIRBYMOTION_NEEDLEGET, 0x10A, { rdKirbyNeedleGet_Anim, rdKirbyNeedleGet_Input, rdKirbyNeedleGet_Phys, rdKirbyNeedleGet_Coll, rdKirbyNeedleGet_PostColl, rdKirbyNeedleGet_Cam } },
    { RDKIRBYMOTION_MIKEGET, 0x10C, { rdKirbyMikeGet_Anim, rdKirbyMikeGet_Input, rdKirbyMikeGet_Phys, rdKirbyMikeGet_Coll, rdKirbyMikeGet_PostColl, rdKirbyMikeGet_Cam } },
    { RDKIRBYMOTION_FREEZEGET, 0, { rdKirbyFreezeGet_Anim, rdKirbyFreezeGet_Input, rdKirbyFreezeGet_Phys, rdKirbyFreezeGet_Coll, rdKirbyFreezeGet_PostColl, rdKirbyFreezeGet_Cam } },
    { RDKIRBYMOTION_TORNADOGET, 0, { rdKirbyTornadoGet_Anim, rdKirbyTornadoGet_Input, rdKirbyTornadoGet_Phys, rdKirbyTornadoGet_Coll, rdKirbyTornadoGet_PostColl, rdKirbyTornadoGet_Cam } },
    { RDKIRBYMOTION_WHEELGET, 0, { rdKirbyWheelGet_Anim, rdKirbyWheelGet_Input, rdKirbyWheelGet_Phys, rdKirbyWheelGet_Coll, rdKirbyWheelGet_PostColl, rdKirbyWheelGet_Cam } },
    { RDKIRBYMOTION_WINGGET, 0, { rdKirbyWingGet_Anim, rdKirbyWingGet_Input, rdKirbyWingGet_Phys, rdKirbyWingGet_Coll, rdKirbyWingGet_PostColl, rdKirbyWingGet_Cam } },
    { RDKIRBYMOTION_ITEMGET, 0, { rdKirbyCrackerGet_Anim, rdKirbyCrackerGet_Input, rdKirbyCrackerGet_Phys, rdKirbyCrackerGet_Coll, rdKirbyCrackerGet_PostColl, rdKirbyCrackerGet_Cam } },
    { RDKIRBYMOTION_ITEMRUN, 0, { rdKirbyCrackerRun_Anim, rdKirbyCrackerRun_Input, rdKirbyCrackerRun_Phys, rdKirbyCrackerRun_Coll, rdKirbyCrackerRun_PostColl, rdKirbyCrackerRun_Cam } },
    { RDKIRBYMOTION_ITEMPUSHSTART, 0, { rdKirbyCrackerPushStart_Anim, rdKirbyCrackerPushStart_Input, rdKirbyCrackerPushStart_Phys, rdKirbyCrackerPushStart_Coll, rdKirbyCrackerPushStart_PostColl, rdKirbyCrackerPushStart_Cam } },
    { RDKIRBYMOTION_ITEMPUSH, 0, { rdKirbyCrackerPush_Anim, rdKirbyCrackerPush_Input, rdKirbyCrackerPush_Phys, rdKirbyCrackerPush_Coll, rdKirbyCrackerPush_PostColl, rdKirbyCrackerPush_Cam } },
    { RDKIRBYMOTION_ITEMPUSHEND, 0, { rdKirbyCrackerPushEnd_Anim, rdKirbyCrackerPushEnd_Input, rdKirbyCrackerPushEnd_Phys, rdKirbyCrackerPushEnd_Coll, rdKirbyCrackerPushEnd_PostColl, rdKirbyCrackerPushEnd_Cam } },
    { RDKIRBYMOTION_TIMEBOMBGET, 0, { rdKirbyTimeBombGet_Anim, rdKirbyTimeBombGet_Input, rdKirbyTimeBombGet_Phys, rdKirbyTimeBombGet_Coll, rdKirbyTimeBombGet_PostColl, rdKirbyTimeBombGet_Cam } },
    { RDKIRBYMOTION_TIMEBOMBRUN, 0, { rdKirbyTimeBombRun_Anim, rdKirbyTimeBombRun_Input, rdKirbyTimeBombRun_Phys, rdKirbyTimeBombRun_Coll, rdKirbyTimeBombRun_PostColl, rdKirbyTimeBombRun_Cam } },
    { RDKIRBYMOTION_TIMEBOMBCHARGESTART, 0, { rdKirbyTimeBombPushStart_Anim, rdKirbyTimeBombPushStart_Input, rdKirbyTimeBombPushStart_Phys, rdKirbyTimeBombPushStart_Coll, rdKirbyTimeBombPushStart_PostColl, rdKirbyTimeBombPushStart_Cam } },
    { RDKIRBYMOTION_TIMEBOMBTHROW, 0, { rdKirbyTimeBombPush_Anim, rdKirbyTimeBombPush_Input, rdKirbyTimeBombPush_Phys, rdKirbyTimeBombPush_Coll, rdKirbyTimeBombPush_PostColl, rdKirbyTimeBombPush_Cam } },
    { RDKIRBYMOTION_GORDOGET, 0, { rdKirbyGordoGet_Anim, rdKirbyGordoGet_Input, rdKirbyGordoGet_Phys, rdKirbyGordoGet_Coll, rdKirbyGordoGet_PostColl, rdKirbyGordoGet_Cam } },
    { RDKIRBYMOTION_GORDORUN, 0, { rdKirbyGordoRun_Anim, rdKirbyGordoRun_Input, rdKirbyGordoRun_Phys, rdKirbyGordoRun_Coll, rdKirbyGordoRun_PostColl, rdKirbyGordoRun_Cam } },
    { RDKIRBYMOTION_GORDOCHARGESTART, 0, { rdKirbyGordoPushStart_Anim, rdKirbyGordoPushStart_Input, rdKirbyGordoPushStart_Phys, rdKirbyGordoPushStart_Coll, rdKirbyGordoPushStart_PostColl, rdKirbyGordoPushStart_Cam } },
    { RDKIRBYMOTION_GORDOTHROW, 0, { rdKirbyGordoPush_Anim, rdKirbyGordoPush_Input, rdKirbyGordoPush_Phys, rdKirbyGordoPush_Coll, rdKirbyGordoPush_PostColl, rdKirbyGordoPush_Cam } },
    { RDKIRBYMOTION_MININADOLSTART, 0, { rdKirbyMininadoStart_Anim, rdKirbyMininadoStart_Input, rdKirbyMininadoStart_Phys, rdKirbyMininadoStart_Coll, rdKirbyMininadoStart_PostColl, rdKirbyMininadoStart_Cam } },
    { RDKIRBYMOTION_MININADOL, 0x114, { rdKirbyMininadoLoop_Anim, rdKirbyMininadoLoop_Input, rdKirbyMininadoLoop_Phys, rdKirbyMininadoLoop_Coll, rdKirbyMininadoLoop_PostColl, rdKirbyMininadoLoop_Cam } },
    { RDKIRBYMOTION_MININADOLEND, 0, { rdKirbyMininadoEnd_Anim, rdKirbyMininadoEnd_Input, rdKirbyMininadoEnd_Phys, rdKirbyMininadoEnd_Coll, rdKirbyMininadoEnd_PostColl, rdKirbyMininadoEnd_Cam } },
    { RDKIRBYMOTION_SWORDATTACK1START, 0, { rdKirbySwordAttack1Start_Anim, rdKirbySwordAttack1Start_Input, rdKirbySwordAttack1Start_Phys, rdKirbySwordAttack1Start_Coll, rdKirbySwordAttack1Start_PostColl, rdKirbySwordAttack1Start_Cam } },
    { RDKIRBYMOTION_SWORDATTACK1, 0x105, { rdKirbySwordAttack1_Anim, rdKirbySwordAttack1_Input, rdKirbySwordAttack1_Phys, rdKirbySwordAttack1_Coll, rdKirbySwordAttack1_PostColl, rdKirbySwordAttack1_Cam } },
    { RDKIRBYMOTION_SWORDATTACK1END, 0, { rdKirbySwordAttack1End_Anim, rdKirbySwordAttack1End_Input, rdKirbySwordAttack1End_Phys, rdKirbySwordAttack1End_Coll, rdKirbySwordAttack1End_PostColl, rdKirbySwordAttack1End_Cam } },
    { RDKIRBYMOTION_SWORDATTACK2, 0x106, { rdKirbySwordAttack2_Anim, rdKirbySwordAttack2_Input, rdKirbySwordAttack2_Phys, rdKirbySwordAttack2_Coll, rdKirbySwordAttack2_PostColl, rdKirbySwordAttack2_Cam } },
    { RDKIRBYMOTION_SWORDATTACK2END, 0, { rdKirbySwordAttack2End_Anim, rdKirbySwordAttack2End_Input, rdKirbySwordAttack2End_Phys, rdKirbySwordAttack2End_Coll, rdKirbySwordAttack2End_PostColl, rdKirbySwordAttack2End_Cam } },
    { RDKIRBYMOTION_SWORDATTACK3, 0x107, { rdKirbySwordAttack3_Anim, rdKirbySwordAttack3_Input, rdKirbySwordAttack3_Phys, rdKirbySwordAttack3_Coll, rdKirbySwordAttack3_PostColl, rdKirbySwordAttack3_Cam } },
    { RDKIRBYMOTION_SWORDATTACK3END, 0, { rdKirbySwordAttack3End_Anim, rdKirbySwordAttack3End_Input, rdKirbySwordAttack3End_Phys, rdKirbySwordAttack3End_Coll, rdKirbySwordAttack3End_PostColl, rdKirbySwordAttack3End_Cam } },
    { RDKIRBYMOTION_BOMBRUN, 0, { rdKirbyBombRun_Anim, rdKirbyBombRun_Input, rdKirbyBombRun_Phys, rdKirbyBombRun_Coll, rdKirbyBombRun_PostColl, rdKirbyBombRun_Cam } },
    { RDKIRBYMOTION_BOMBCHARGESTART, 0, { rdKirbyBombChargeStart_Anim, rdKirbyBombChargeStart_Input, rdKirbyBombChargeStart_Phys, rdKirbyBombChargeStart_Coll, rdKirbyBombChargeStart_PostColl, rdKirbyBombChargeStart_Cam } },
    { RDKIRBYMOTION_BOMBCHARGE, 0, { rdKirbyBombCharge_Anim, rdKirbyBombCharge_Input, rdKirbyBombCharge_Phys, rdKirbyBombCharge_Coll, rdKirbyBombCharge_PostColl, rdKirbyBombCharge_Cam } },
    { RDKIRBYMOTION_BOMBTHROW, 0, { rdKirbyBombThrow_Anim, rdKirbyBombThrow_Input, rdKirbyBombThrow_Phys, rdKirbyBombThrow_Coll, rdKirbyBombThrow_PostColl, rdKirbyBombThrow_Cam } },
    { RDKIRBYMOTION_PLASMACHARGESTART, 0, { rdKirbyPlasmaChargeStart_Anim, rdKirbyPlasmaChargeStart_Input, rdKirbyPlasmaChargeStart_Phys, rdKirbyPlasmaChargeStart_Coll, rdKirbyPlasmaChargeStart_PostColl, rdKirbyPlasmaChargeStart_Cam } },
    { RDKIRBYMOTION_PLASMACHARGE, 0, { rdKirbyPlasmaCharge_Anim, rdKirbyPlasmaCharge_Input, rdKirbyPlasmaCharge_Phys, rdKirbyPlasmaCharge_Coll, rdKirbyPlasmaCharge_PostColl, rdKirbyPlasmaCharge_Cam } },
    { RDKIRBYMOTION_PLASMASHOOT, 0, { rdKirbyPlasmaShoot_Anim, rdKirbyPlasmaShoot_Input, rdKirbyPlasmaShoot_Phys, rdKirbyPlasmaShoot_Coll, rdKirbyPlasmaShoot_PostColl, rdKirbyPlasmaShoot_Cam } },
    { RDKIRBYMOTION_CPMIKELOOP, 0x10C, { rdKirbyCpMikeLoop_Anim, rdKirbyCpMikeLoop_Input, rdKirbyCpMikeLoop_Phys, rdKirbyCpMikeLoop_Coll, rdKirbyCpMikeLoop_PostColl, rdKirbyCpMikeLoop_Cam } },
    { RDKIRBYMOTION_CPMIKEEND, 0, { rdKirbyCpMikeEnd_Anim, rdKirbyCpMikeEnd_Input, rdKirbyCpMikeEnd_Phys, rdKirbyCpMikeEnd_Coll, rdKirbyCpMikeEnd_PostColl, rdKirbyCpMikeEnd_Cam } },
    { RDKIRBYMOTION_TORNADOSPINLSTART, 0, { rdKirbyTornadoSpinStart_Anim, rdKirbyTornadoSpinStart_Input, rdKirbyTornadoSpinStart_Phys, rdKirbyTornadoSpinStart_Coll, rdKirbyTornadoSpinStart_PostColl, rdKirbyTornadoSpinStart_Cam } },
    { RDKIRBYMOTION_TORNADOSPINL, 0x10E, { rdKirbyTornadoSpin_Anim, rdKirbyTornadoSpin_Input, rdKirbyTornadoSpin_Phys, rdKirbyTornadoSpin_Coll, rdKirbyTornadoSpin_PostColl, rdKirbyTornadoSpin_Cam } },
    { RDKIRBYMOTION_TORNADOSPINLEND, 0, { rdKirbyTornadoSpinEnd_Anim, rdKirbyTornadoSpinEnd_Input, rdKirbyTornadoSpinEnd_Phys, rdKirbyTornadoSpinEnd_Coll, rdKirbyTornadoSpinEnd_PostColl, rdKirbyTornadoSpinEnd_Cam } },
    { RDMOTION_PITCHU, 0, { rdKirbyWingPitchUp_Anim, rdKirbyWingPitchUp_Input, rdKirbyWingPitchUp_Phys, rdKirbyWingPitchUp_Coll, rdKirbyWingPitchUp_PostColl, rdKirbyWingPitchUp_Cam } },
    { RDMOTION_PITCHD, 0, { rdKirbyWingPitchDown_Anim, rdKirbyWingPitchDown_Input, rdKirbyWingPitchDown_Phys, rdKirbyWingPitchDown_Coll, rdKirbyWingPitchDown_PostColl, rdKirbyWingPitchDown_Cam } },
    { RDKIRBYMOTION_SITDOWN, 0, { rdKirbySitDown_Anim, rdKirbySitDown_Input, rdKirbySitDown_Phys, rdKirbySitDown_Coll, rdKirbySitDown_PostColl, rdKirbySitDown_Cam } },
    { RDMOTION_REBOUNDR1, 0, { rdKirbyRebound_Anim, rdKirbyRebound_Input, rdKirbyRebound_Phys, rdKirbyRebound_Coll, rdKirbyRebound_PostColl, rdKirbyRebound_Cam } },
    { RDMOTION_LANDING, 0, { rdKirbyLanding_Anim, rdKirbyLanding_Input, rdKirbyLanding_Phys, rdKirbyLanding_Coll, rdKirbyLanding_PostColl, rdKirbyLanding_Cam } },
    { RDMOTION_DROPS, 0, { rdKirbyDrop_Anim, rdKirbyDrop_Input, rdKirbyDrop_Phys, rdKirbyDrop_Coll, rdKirbyDrop_PostColl, rdKirbyDrop_Cam } },
    { RDMOTION_FALLDEATH, 0, { rdKirbyFallDeath_Anim, rdKirbyFallDeath_Input, rdKirbyFallDeath_Phys, rdKirbyFallDeath_Coll, rdKirbyFallDeath_PostColl, rdKirbyFallDeath_Cam } },
    { RDMOTION_REBIRTH, 0, { rdKirbyRebirth_Anim, rdKirbyRebirth_Input, rdKirbyRebirth_Phys, rdKirbyRebirth_Coll, rdKirbyRebirth_PostColl, rdKirbyRebirth_Cam } },
    { RDKIRBYMOTION_WKGETOFF, 0, { rdKirbyGetOff_Anim, rdKirbyGetOff_Input, rdKirbyGetOff_Phys, rdKirbyGetOff_Coll, rdKirbyGetOff_PostColl, rdKirbyGetOff_Cam } },
    { RDKIRBYMOTION_WKLANDING, 0, { rdKirbyWkLanding_Anim, rdKirbyWkLanding_Input, rdKirbyWkLanding_Phys, rdKirbyWkLanding_Coll, rdKirbyWkLanding_PostColl, rdKirbyWkLanding_Cam } },
    { RDKIRBYMOTION_WKFALL, 0, { rdKirbyFall_Anim, rdKirbyFall_Input, rdKirbyFall_Phys, rdKirbyFall_Coll, rdKirbyFall_PostColl, rdKirbyFall_Cam } },
    { RDKIRBYMOTION_WKWAIT1, 0, { rdKirbyWait_Anim, rdKirbyWait_Input, rdKirbyWait_Phys, rdKirbyWait_Coll, rdKirbyWait_PostColl, rdKirbyWait_Cam } },
    { RDKIRBYMOTION_WKSLOW, 0, { rdKirbyWalk_Anim, rdKirbyWalk_Input, rdKirbyWalk_Phys, rdKirbyWalk_Coll, rdKirbyWalk_PostColl, rdKirbyWalk_Cam } },
    { RDKIRBYMOTION_WKGETON, 0, { rdKirbyGetOn_Anim, rdKirbyGetOn_Input, rdKirbyGetOn_Phys, rdKirbyGetOn_Coll, rdKirbyGetOn_PostColl, rdKirbyGetOn_Cam } },
    { RDKIRBYMOTION_WKRUNBRAKE, 0, { rdKirbyRunBrake_Anim, rdKirbyRunBrake_Input, rdKirbyRunBrake_Phys, rdKirbyRunBrake_Coll, rdKirbyRunBrake_PostColl, rdKirbyRunBrake_Cam } },
    { RDKIRBYMOTION_WKRUNTURN, 0, { rdKirbyRunTurn_Anim, rdKirbyRunTurn_Input, rdKirbyRunTurn_Phys, rdKirbyRunTurn_Coll, rdKirbyRunTurn_PostColl, rdKirbyRunTurn_Cam } },
    { RDKIRBYMOTION_WKSQUAT, 0, { rdKirbySquat_Anim, rdKirbySquat_Input, rdKirbySquat_Phys, rdKirbySquat_Coll, rdKirbySquat_PostColl, rdKirbySquat_Cam } },
    { RDKIRBYMOTION_WKJUMP, 0, { rdKirbyJump_Anim, rdKirbyJump_Input, rdKirbyJump_Phys, rdKirbyJump_Coll, rdKirbyJump_PostColl, rdKirbyJump_Cam } },
    { RDKIRBYMOTION_WKDASH, 0, { rdKirbyDash_Anim, rdKirbyDash_Input, rdKirbyDash_Phys, rdKirbyDash_Coll, rdKirbyDash_PostColl, rdKirbyDash_Cam } },
    { RDKIRBYMOTION_WKWATERWAIT, 0, { rdKirbyWaterWait_Anim, rdKirbyWaterWait_Input, rdKirbyWaterWait_Phys, rdKirbyWaterWait_Coll, rdKirbyWaterWait_PostColl, rdKirbyWaterWait_Cam } },
    { RDKIRBYMOTION_WKSWIM, 0, { rdKirbySwim_Anim, rdKirbySwim_Input, rdKirbySwim_Phys, rdKirbySwim_Coll, rdKirbySwim_PostColl, rdKirbySwim_Cam } },
    { RDKIRBYMOTION_WKSWIMDASH, 0, { rdKirbySwimDash_Anim, rdKirbySwimDash_Input, rdKirbySwimDash_Phys, rdKirbySwimDash_Coll, rdKirbySwimDash_PostColl, rdKirbySwimDash_Cam } },
    { RDKIRBYMOTION_WKAERIALFLY1, 0, { rdKirbyWkFly_Anim, rdKirbyWkFly_Input, rdKirbyWkFly_Phys, rdKirbyWkFly_Coll, rdKirbyWkFly_PostColl, rdKirbyWkFly_Cam } },
    { RDKIRBYMOTION_WKDOWNSTAND, 0, { rdKirbyDownStand_Anim, rdKirbyDownStand_Input, rdKirbyDownStand_Phys, rdKirbyDownStand_Coll, rdKirbyDownStand_PostColl, rdKirbyDownStand_Cam } },
    { RDKIRBYMOTION_WKSLEEPSTART, 0, { rdKirbyWkSleepStart_Anim, rdKirbyWkSleepStart_Input, rdKirbyWkSleepStart_Phys, rdKirbyWkSleepStart_Coll, rdKirbyWkSleepStart_PostColl, rdKirbyWkSleepStart_Cam } },
    { RDKIRBYMOTION_WKSLEEP, 0x104, { rdKirbyWkSleep_Anim, rdKirbyWkSleep_Input, rdKirbyWkSleep_Phys, rdKirbyWkSleep_Coll, rdKirbyWkSleep_PostColl, rdKirbyWkSleep_Cam } },
    { RDKIRBYMOTION_WKSLEEPEND, 0, { rdKirbyWkSleepEnd_Anim, rdKirbyWkSleepEnd_Input, rdKirbyWkSleepEnd_Phys, rdKirbyWkSleepEnd_Coll, rdKirbyWkSleepEnd_PostColl, rdKirbyWkSleepEnd_Cam } },
    { RDKIRBYMOTION_WKREBIRTH, 0, { rdKirbyWkRebirth_Anim, rdKirbyWkRebirth_Input, rdKirbyWkRebirth_Phys, rdKirbyWkRebirth_Coll, rdKirbyWkRebirth_PostColl, rdKirbyWkRebirth_Cam } },
    { RDKIRBYMOTION_VSDRAGOON, 0, { rdKirbyVisualScene_Anim, rdKirbyVisualScene_Input, rdKirbyVisualScene_Phys, rdKirbyVisualScene_Coll, rdKirbyVisualScene_PostColl, rdKirbyVisualScene_Cam } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
    { 0, 0, { NULL, NULL, NULL, NULL, NULL, NULL } },
};

RdKindDesc rdKirby_KindDesc = {
    rdKirby_StateTable,
    Rider_LoadMotionFile, rdKirby_PreloadMotion, rdKirby_Create, fn_rdKirby_LoadModel,
    rdKirby_CopyAttr, rdKirby_ReloadParam, fn_rdKirby_GX, NULL,
    rdKirby_DebugDraw, rdKirby_OnStateChange, rdKirby_AnimThink, rdKirby_Input,
    rdKirby_Trigger, rdKirby_Attack, rdKirby_GetMotionId, rdKirby_SetDisplayChannelVisible,
    rdKirby_RestoreColAnim, fn_rdKirby_BoardEnter, rdKirbyReady_Enter, rdKirby_RaceStart,
    rdKirbyRun_Enter, rdKirby_EnterDefaultState, rdKirby_DamageStart, rdKirby_DamageEnd,
    rdKirbyRebirth_Enter
};

/* the copy abilities' give functions (Rider_GiveAbility) */
RdWorkFn rdKirbyCopyGet_EnterTable[11] = {
    rdKirbyFireGet_Enter, rdKirbyWheelGet_Enter, rdKirbySleepGet_Enter, rdKirbySwordGet_Enter,
    rdKirbyBombGet_Enter, rdKirbyPlasmaGet_Enter, rdKirbyNeedleGet_Enter, rdKirbyMikeGet_Enter,
    rdKirbyFreezeGet_Enter, rdKirbyTornadoGet_Enter, rdKirbyWingGet_Enter
};

/* the colour of each Kirby colour slot (fn_rdKirby_LoadModel) */
s32 var_rdKirbyMaterialColors[8] = { 0, 1, 2, 7, 3, 5, 6, 4 };

void Rider_LoadMotionFile(s32 a, s32 b) {
    RdData* ability;
    RdData* d = stc_rdDataLookup[0];
    RdMotionGroup* motion = d->motion;
    s32 i;

    if (a != 0) {
        lbLoadArchive(0, "RdKirbyMotionDemo.dat", &motion[0].desc, "rdMotionKirbyDemo", 0);
        return;
    }
    lbLoadArchive(0, "RdKirbyMotion.dat", &motion[0].desc, "rdMotionKirby", 0);
    if (b != 0) {
        lbLoadArchive(0, "RdKirbyMotionWalk.dat", &motion[1].desc, "rdMotionKirbyWalk", 0);
        for (i = 0x1E8; i < 0x222; i++) {
            rdResolveSharedMotion(motion, i);
        }
    }
    /* the ability file's root carries the weapon data and the hat model table that go to RdData.weapons / models */
    lbLoadArchive(0, "RdKirbyAbility.dat", &ability, "rdDataKirbyAbility", 0);
    d->weapons = ability->weapons;
    d->models = ability->models;
}

void rdKirby_PreloadMotion(s32 a, s32 b) {
    if (a != 0) {
        Rider_PreloadArchive("RdKirbyMotionDemo.dat");
        return;
    }
    Rider_PreloadArchive("RdKirbyMotion.dat");
    if (b != 0) {
        Rider_PreloadArchive("RdKirbyMotionWalk.dat");
    }
    Rider_PreloadArchive("RdKirbyAbility.dat");
    vcPreloadMachineFiles(1, 1);
    vcPreloadMachineFiles(0, 0x11);
}

void rdKirby_Create(RdWork* p)
{
}

void fn_rdKirby_LoadModel(RdWork* p) {
    Rider_RequestDisplayGroup(p, 0, 0);
    Rider_RequestDisplayGroup(p, 1, 0);
    Rider_RequestDisplayGroup(p, 2, -1);
    RiderKirby_SetMaterialColor(p, 0, var_rdKirbyMaterialColors[p->color]);
    RiderKirby_SetMaterialColor(p, 1, 0);
    RiderKirby_SetMaterialColor(p, 2, 0);
    p->kv.kirby.hat.dobjs.list = NULL;
    p->kv.kirby.hat.jobj = NULL;
    p->kv.kirby.cb_ability_tick = 0;
    p->kv.kirby.cb_ability_input = 0;
    p->kv.kirby.cb_ability_trigger = 0;
    p->kv.kirby.cb_ability_attack = 0;
    p->kv.kirby.copy_timer = 0;
    p->kv.kirby.copy_warn_time = 0;
    p->copy_motions = 0;
    p->wing = 0;
    p->on_bike = 0;
    p->inhaling = 0;
    p->wheel_spinning = 0;
    p->wheel_slot = -1;
    p->kinds = 0;
    Rider_ClearInhaled(p);
    if (p->can_get_off) {
        p->kv.kirby.getoff_timer = p->attr.kirby->getoff_hold_frames;
    } else {
        p->kv.kirby.getoff_timer = 0;
    }
}

/* copy the rider data's attribute block (0x324 bytes) into the HSD_ObjAlloc'd RdWork.attr */
void rdKirby_CopyAttr(RdWork* p) {
    *p->attr.kirby = *(RdKirbyAttr*)p->data->attr;
}

void rdKirby_ReloadParam(RdWork* p)
{
}

/* jobj.h line 0x495's HSD_JObjCopyMtx (jobj.h has no copy of it) */

void fn_rdKirby_GX(RdWork* p, u32 pass, MtxPtr vmtx) {
    if (p->kv.kirby.hat.jobj != NULL && p->hat_loaded) {
        HSD_JObjCopyMtx(p->kv.kirby.hat.jobj, HSD_JObjGetMtxPtr(p->parts[6].jobj));
        HSD_JObjDispAll(p->kv.kirby.hat.jobj, vmtx, HSD_GObj_GetRenderMask(pass), 0);
    }
    if (p->model2_root != NULL && p->model2_visible) {
        HSD_JObjDispAll(p->model2_root, vmtx, HSD_GObj_GetRenderMask(pass), 0);
    }
}

void Rider_UpdateMotionCapsule(RdWork* p) {
    collision_UpdateMotionDescFromModel(&p->motion_capsule, p->base_scale);
}

void rdKirby_OnStateChange(RdWork* p) {
    p->inhaling = 0;
}

void rdKirby_AnimThink(RdWork* p) {
    if (p->kv.kirby.hat.jobj != NULL) {
        HSD_JObjAnimAll(p->kv.kirby.hat.jobj);
    }
    if (p->kv.kirby.cb_ability_tick != NULL) {
        p->kv.kirby.cb_ability_tick(p);
    }
}

void rdKirby_Input(RdWork* p) {
    if (p->kv.kirby.cb_ability_input != NULL) {
        p->kv.kirby.cb_ability_input(p);
    }
}

void rdKirby_Trigger(RdWork* p) {
    if (p->kv.kirby.cb_ability_trigger != NULL) {
        p->kv.kirby.cb_ability_trigger(p);
    }
    if (Rider_IsOnMachine(p) != 0) {
        if (rdKirbyFallDeath_CheckEnter(p) != 0) {
            return;
        }
    }
}

void rdKirby_Attack(RdWork* p) {
    if (p->kv.kirby.cb_ability_attack != NULL) {
        p->kv.kirby.cb_ability_attack(p);
    }
}

s32 rdKirby_DebugDraw(RdWork* p, s32 pass) {
    if (p->draw_switch.inhale) {
        if (p->kv.kirby.inhaled_count == 0 && p->charging && p->copy_kind == COPYKIND_NONE) {
            if (Hit_DrawInhaleCapsule(&p->motion_capsule, pass, p->base_scale) != 0) {
                return 1;
            }
        } else if (p->inhaling && Rider_IsInhaleFull(p) == 0 && dbRiderDrawInhaleAxes(p->gobj, pass) != 0) {
            return 1;
        }
    }
    if (p->draw_switch.hit_coll && p->copy_kind == COPYKIND_SWORD && !p->ability.sword.attack_disabled && p->ability.sword.swing_cooldown == 0 &&
        Hit_DrawCapsule(&p->motion_capsule, pass, p->base_scale) != 0) {
        return 1;
    }
    return 0;
}

s32 Rider_CanStartInhale(RdWork* k) {
    if (Rider_IsInhaleFull(k) == 0 && k->charging && k->copy_kind == COPYKIND_NONE) {
        return 1;
    }
    return 0;
}

s32 rdKirby_GiveCopyAbility(RdWork* p, s32 ability) {
    if (ability != -1 && rdKirbyCopyGet_EnterTable[ability] != NULL) {
        Rider_RunAbilityInterrupt(p);
        Rider_AbilityClearQueued(p);
        plRecordCopyAbility(p->player, ability);
        rdKirbyCopyGet_EnterTable[ability](p);
        return 1;
    }
    return 0;
}

static inline s32 adjA(s32 as) {
    if (as < 0x98) {
        if (as >= 0x45 && as <= 0x50) {
            return as;
        }
        if (as >= 0x64) {
            return as + 0x76;
        }
        return as + 0x95;
    }
    return as;
}

static inline s32 adjB(s32 as) {
    if (as < 0x98) {
        if (as >= 0x64) {
            return as + 0xFD;
        }
        return as + 0x10E;
    }
    return as;
}

static inline s32 adjC(s32 as) {
    if (as < 0x98) {
        if (as >= 0x76) {
            return as;
        }
        if (as >= 0x64) {
            return as + 0x15E;
        }
        return as + 0x16A;
    }
    return as;
}

static inline s32 adjAC(s32 as) {
    if (as >= 5 && as <= 6) {
        return as + 0x1CF;
    }
    if (as >= 0xEC) {
        if (as >= 0xFE && as <= 0x10F) {
            return as + 0xD8;
        }
        return as;
    }
    if (as >= 0x6A && as <= 0x75) {
        return as + 0x15E;
    }
    return adjA(as);
}

s32 rdKirby_GetMotionId(RdWork* p, s32 as) {
    if (p->copy_motions && p->on_bike) {
        return adjAC(as);
    }
    if (p->copy_motions) {
        return adjA(as);
    }
    if (p->wing) {
        return adjB(as);
    }
    if (p->on_bike) {
        return adjC(as);
    }
    return as;
}

void rdKirby_SetDisplayChannelVisible(RdWork* p, s32 ch, s32 flag) {
    if (p->kv.kirby.hat.dobjs.list != NULL) {
        if (flag != 0) {
            if (p->kv.kirby.hat.jobj != NULL) {
                Rider_ShowDisplayGroupChannel(&p->kv.kirby.hat.groups, ch, &p->kv.kirby.hat.dobjs);
            } else {
                Rider_ShowDisplayGroupChannel(&p->kv.kirby.hat.groups, ch, &p->kv.kirby.hat.dobjs);
            }
        } else {
            Rider_HideDisplayGroupChannel(&p->kv.kirby.hat.groups, ch, &p->kv.kirby.hat.dobjs);
        }
    }
}

void Rider_ListHatDObjs(RdWork* rd, HSD_JObj* jobj, RdModelDObjs* out) {
    s32 i;
    HSD_DObj* dobj;
    HSD_MObj* mobj;
    HSD_DObj* next;

    i = 0;
    while (jobj != NULL) {
        dobj = HSD_JObjGetDObj(jobj);
        while (1) {
            if (dobj == NULL) {
                break;
            }
            out->list[i] = dobj;
            mobj = HSD_DObjGetMObj(dobj);
            if (mobj != NULL) {
                hsdChangeClass(mobj, &caMObj);
            }
            if (dobj != NULL) {
                next = dobj->next;
            } else {
                next = NULL;
            }
            dobj = next;
            i++;
        }
        if (!(HSD_JObjGetFlags(jobj) & 0x1000) && HSD_JObjGetChild(jobj) != NULL) {
            jobj = HSD_JObjGetChild(jobj);
        } else if (HSD_JObjGetNext(jobj) != NULL) {
            jobj = HSD_JObjGetNext(jobj);
        } else {
            while (1) {
                if (HSD_JObjGetParent(jobj) == NULL) {
                    jobj = NULL;
                    break;
                }
                if (HSD_JObjGetNext(HSD_JObjGetParent(jobj)) != NULL) {
                    jobj = HSD_JObjGetNext(HSD_JObjGetParent(jobj));
                    break;
                }
                jobj = HSD_JObjGetParent(jobj);
            }
        }
    }
}

void Rider_RemoveHat(RdWork* p) {
    if (p->kv.kirby.hat.jobj != NULL) {
        HSD_JObjRemoveAll(p->kv.kirby.hat.jobj);
        p->kv.kirby.hat.jobj = NULL;
        HSD_ObjFree(&rdDObjListPool, p->kv.kirby.hat.dobjs.list);
        p->kv.kirby.hat.dobjs.list = NULL;
    }
}

void rdKirbyCopy_LoadHat(RdWork* k, u32 ability) {
    switch (ability) {
    case 0:
        rdKirbyCopyFire_LoadHat(k);
        break;
    case 1:
        rdKirbyCopyWheel_LoadHat(k);
        break;
    case 2:
        rdKirbyCopySleep_LoadHat(k);
        break;
    case 3:
        rdKirbyCopySword_LoadHat(k);
        break;
    case 4:
        rdKirbyCopyBomb_LoadHat(k);
        break;
    case 5:
        rdKirbyCopyPlasma_LoadHat(k);
        break;
    case 6:
        rdKirbyCopyNeedle_LoadHat(k);
        break;
    case 7:
        rdKirbyCopyMike_LoadHat(k);
        break;
    case 8:
        rdKirbyCopyFreeze_LoadHat(k);
        break;
    case 9:
        rdKirbyCopyTornado_LoadHat(k);
        break;
    case 10:
        rdKirbyCopyWing_LoadHat(k);
        break;
    }
}

void rdKirbyCopyShuffle_RemoveHat(RdWork* p) {
    Rider_RemoveHat(p);
}

static inline void setHatAnim(RdWork* k, struct HSD_AnimJoint* anim) {
    Rider_RemoveJObjAnim(k->kv.kirby.hat.jobj);
    HSD_JObjAddAnimAll(k->kv.kirby.hat.jobj, anim, NULL, NULL);
    HSD_JObjReqAnimAll(k->kv.kirby.hat.jobj, 0.0f);
    JObj_SetAllAOBJLoopByFlags(k->kv.kirby.hat.jobj, 0xFB7F);
    HSD_JObjAnimAll(k->kv.kirby.hat.jobj);
}

void rdKirbyCopyFire_LoadHat(RdWork* k) {
    ModelDesc* desc;

    if (k->kv.kirby.hat.jobj == NULL) {
        desc = k->data->models[0];
        k->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        k->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        k->hat_loaded = 1;
        Rider_ListHatDObjs(k, k->kv.kirby.hat.jobj, &k->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &k->kv.kirby.hat.groups, &k->kv.kirby.hat.dobjs);
        if (desc->matanim != NULL) {
            HSD_JObjAddAnimAll(k->kv.kirby.hat.jobj, NULL, desc->matanim, NULL);
            HSD_JObjReqAnimAll(k->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(k->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(k->kv.kirby.hat.jobj);
        }
        setHatAnim(k, desc->animjoint);
    }
}

void rdKirbyCopyFire_GiveHat(RdWork* k) {
    rdKirbyCopyFire_LoadHat(k);
    RiderKirby_SetMaterialColorAndUpdate(k, 0, 8);
}

void rdKirbyCopyFire_RemoveHat(RdWork* r) {
    RiderKirby_SetMaterialColorAndUpdate(r, 0, 0);
}

void rdKirbyCopyWheel_LoadHat(RdWork* k) {
    ModelDesc* desc;

    if (k->kv.kirby.hat.jobj == NULL) {
        desc = k->data->models[1];
        k->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        k->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        k->hat_loaded = 1;
        Rider_ListHatDObjs(k, k->kv.kirby.hat.jobj, &k->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &k->kv.kirby.hat.groups, &k->kv.kirby.hat.dobjs);
        if (desc->matanim != NULL) {
            HSD_JObjAddAnimAll(k->kv.kirby.hat.jobj, NULL, desc->matanim, NULL);
            HSD_JObjReqAnimAll(k->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(k->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(k->kv.kirby.hat.jobj);
        }
    }
}

void rdKirbyCopySleep_LoadHat(RdWork* obj) {
    ModelDesc* desc;
    HSD_MatAnimJoint* anim;

    if (obj->kv.kirby.hat.jobj == NULL) {
        desc = obj->data->models[2];
        obj->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        obj->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        obj->hat_loaded = 1;
        Rider_ListHatDObjs(obj, obj->kv.kirby.hat.jobj, &obj->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &obj->kv.kirby.hat.groups, &obj->kv.kirby.hat.dobjs);
        anim = desc->matanim;
        if (anim != NULL) {
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, NULL, anim, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(obj->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
        }
    }
}

void rdKirbyCopySleep_GiveHat(RdWork* obj) {
    rdKirbyCopySleep_LoadHat(obj);
}

void rdKirbyCopySleep_RemoveHat(RdWork* p) {
}

void rdKirbyCopySword_LoadHat(RdWork* obj) {
    ModelDesc* desc;
    HSD_MatAnimJoint* anim;

    if (obj->kv.kirby.hat.jobj == NULL) {
        desc = obj->data->models[3];
        obj->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        obj->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        obj->hat_loaded = 1;
        Rider_ListHatDObjs(obj, obj->kv.kirby.hat.jobj, &obj->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &obj->kv.kirby.hat.groups, &obj->kv.kirby.hat.dobjs);
        anim = desc->matanim;
        if (anim != NULL) {
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, NULL, anim, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(obj->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
        }
    }
}

void rdKirbyCopySword_GiveHat(RdWork* obj) {
    rdKirbyCopySword_LoadHat(obj);
}

void rdKirbyCopySword_RemoveHat(RdWork* p) {
}

void rdKirbyCopyBomb_LoadHat(RdWork* obj) {
    ModelDesc* desc;
    HSD_MatAnimJoint* anim;

    if (obj->kv.kirby.hat.jobj == NULL) {
        desc = obj->data->models[4];
        obj->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        obj->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        obj->hat_loaded = 1;
        Rider_ListHatDObjs(obj, obj->kv.kirby.hat.jobj, &obj->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &obj->kv.kirby.hat.groups, &obj->kv.kirby.hat.dobjs);
        anim = desc->matanim;
        if (anim != NULL) {
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, NULL, anim, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(obj->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
        }
    }
}

void rdKirbyCopyBomb_GiveHat(RdWork* obj) {
    rdKirbyCopyBomb_LoadHat(obj);
}

void rdKirbyCopyBomb_RemoveHat(void)
{
}

void rdKirbyCopyPlasma_LoadHat(RdWork* obj) {
    ModelDesc* desc;
    HSD_MatAnimJoint* anim;

    if (obj->kv.kirby.hat.jobj == NULL) {
        desc = obj->data->models[5];
        obj->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        obj->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        obj->hat_loaded = 1;
        Rider_ListHatDObjs(obj, obj->kv.kirby.hat.jobj, &obj->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &obj->kv.kirby.hat.groups, &obj->kv.kirby.hat.dobjs);
        anim = desc->matanim;
        if (anim != NULL) {
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, NULL, anim, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(obj->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
        }
        setHatAnim(obj, desc->animjoint);
    }
}

void rdKirbyCopyPlasma_GiveHat(RdWork* obj) {
    rdKirbyCopyPlasma_LoadHat(obj);
}

void rdKirbyCopyPlasma_RemoveHat(RdWork* p) {
}

void rdKirbyCopyNeedle_LoadHat(RdWork* obj) {
    ModelDesc* desc;
    HSD_MatAnimJoint* anim;

    if (obj->kv.kirby.hat.jobj == NULL) {
        desc = obj->data->models[6];
        obj->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        obj->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        obj->hat_loaded = 1;
        Rider_ListHatDObjs(obj, obj->kv.kirby.hat.jobj, &obj->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &obj->kv.kirby.hat.groups, &obj->kv.kirby.hat.dobjs);
        anim = desc->matanim;
        if (anim != NULL) {
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, NULL, anim, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(obj->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
        }
        rdKirbyCopyNeedle_SetHatAnim(obj, 0);
    }
}

void rdKirbyCopyNeedle_GiveHat(RdWork* obj) {
    rdKirbyCopyNeedle_LoadHat(obj);
}

void rdKirbyCopyNeedle_SetHatAnim(RdWork* obj, s32 needle) {
    struct HSD_AnimJoint* anim;
    ModelDesc* desc;

    if (obj->kv.kirby.hat.jobj != NULL) {
        desc = obj->data->models[6];
        switch (needle) {
        case 0:
            setHatAnim(obj, desc->animjoints[0]);
            break;
        case 1:
            anim = desc->animjoints[1];
            Rider_RemoveJObjAnim(obj->kv.kirby.hat.jobj);
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, anim, NULL, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
            break;
        case 2:
            setHatAnim(obj, desc->animjoints[2]);
            break;
        case 3:
            anim = desc->animjoints[3];
            Rider_RemoveJObjAnim(obj->kv.kirby.hat.jobj);
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, anim, NULL, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
            break;
        }
        obj->ability.spike.needle.st = needle;
    }
}

void rdKirbyCopyNeedle_RemoveHat(RdWork* p) {
}

void rdKirbyCopyMike_LoadHat(RdWork* obj) {
    ModelDesc* desc;
    HSD_MatAnimJoint* anim;

    if (obj->kv.kirby.hat.jobj == NULL) {
        desc = obj->data->models[7];
        obj->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        obj->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        obj->hat_loaded = 1;
        Rider_ListHatDObjs(obj, obj->kv.kirby.hat.jobj, &obj->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &obj->kv.kirby.hat.groups, &obj->kv.kirby.hat.dobjs);
        anim = desc->matanim;
        if (anim != NULL) {
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, NULL, anim, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(obj->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
        }
    }
}

void rdKirbyCopyMike_GiveHat(RdWork* obj) {
    rdKirbyCopyMike_LoadHat(obj);
}

void rdKirbyCopyMike_RemoveHat(RdWork* p) {
}

void rdKirbyCopyFreeze_LoadHat(RdWork* obj) {
    ModelDesc* desc;
    HSD_MatAnimJoint* anim;

    if (obj->kv.kirby.hat.jobj == NULL) {
        desc = obj->data->models[8];
        obj->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        obj->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        obj->hat_loaded = 1;
        Rider_ListHatDObjs(obj, obj->kv.kirby.hat.jobj, &obj->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &obj->kv.kirby.hat.groups, &obj->kv.kirby.hat.dobjs);
        anim = desc->matanim;
        if (anim != NULL) {
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, NULL, anim, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(obj->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
        }
    }
}

void rdKirbyCopyFreeze_GiveHat(RdWork* obj) {
    rdKirbyCopyFreeze_LoadHat(obj);
}

void rdKirbyCopyFreeze_RemoveHat(RdWork* p) {
}

void rdKirbyCopyTornado_LoadHat(RdWork* obj) {
    ModelDesc* desc;
    HSD_MatAnimJoint* anim;

    if (obj->kv.kirby.hat.jobj == NULL) {
        desc = obj->data->models[9];
        obj->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        obj->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        obj->hat_loaded = 1;
        Rider_ListHatDObjs(obj, obj->kv.kirby.hat.jobj, &obj->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &obj->kv.kirby.hat.groups, &obj->kv.kirby.hat.dobjs);
        anim = desc->matanim;
        if (anim != NULL) {
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, NULL, anim, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(obj->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
        }
        setHatAnim(obj, desc->animjoint);
    }
}

void rdKirbyCopyTornado_GiveHat(RdWork* obj) {
    rdKirbyCopyTornado_LoadHat(obj);
}

void rdKirbyCopyTornado_RemoveHat(void)
{
}

void rdKirbyCopyWing_LoadHat(RdWork* obj) {
    ModelDesc* desc;
    HSD_MatAnimJoint* anim;

    if (obj->kv.kirby.hat.jobj == NULL) {
        desc = obj->data->models[10];
        obj->kv.kirby.hat.dobjs.list = HSD_ObjAlloc(&rdDObjListPool);
        obj->kv.kirby.hat.jobj = HSD_JObjLoadJoint(desc->joint);
        obj->hat_loaded = 1;
        Rider_ListHatDObjs(obj, obj->kv.kirby.hat.jobj, &obj->kv.kirby.hat.dobjs);
        rdInitModelGroups(&desc->groups, &obj->kv.kirby.hat.groups, &obj->kv.kirby.hat.dobjs);
        anim = desc->matanim;
        if (anim != NULL) {
            HSD_JObjAddAnimAll(obj->kv.kirby.hat.jobj, NULL, anim, NULL);
            HSD_JObjReqAnimAll(obj->kv.kirby.hat.jobj, 0.0f);
            JObj_SetAllAOBJLoopByFlags(obj->kv.kirby.hat.jobj, 0xFFFF);
            HSD_JObjAnimAll(obj->kv.kirby.hat.jobj);
        }
    }
}

void rdKirbyCopyWing_GiveHat(RdWork* obj) {
    Rider_AttachModel(obj, &obj->kv.kirby.hat.dobjs, &obj->kv.kirby.hat.tobjs, &obj->kv.kirby.hat.groups, &obj->data->models[10]->branch);
    RiderKirby_SetMaterialColorAndUpdate(obj, 0, 0x18);
}

void rdKirbyCopyWing_RemoveHat(RdWork* obj) {
    Rider_DetachModel(obj, &obj->kv.kirby.hat.dobjs, &obj->data->models[10]->branch);
    RiderKirby_SetMaterialColorAndUpdate(obj, 0, 0);
}

void Rider_SetCopyTimer(RdWork* p, s32 t) {
    f32 f;
    f32 scale;

    if (p->kind == 0 && p->copy_kind != COPYKIND_NONE) {
        f = t;
        if (p->can_get_off) {
            scale = p->attr.kirby->ability_charge_scale;
        } else {
            scale = 1.0f;
        }
        p->kv.kirby.copy_timer = f * scale;
    }
    p->kv.kirby.copy_warn_time = 0.25f * p->kv.kirby.copy_timer;
}

void Rider_TickCopyTimer(RdWork* obj) {
    if (*(s32*)(&obj->kind) == 0 && obj->copy_kind != COPYKIND_NONE) {
        if (obj->kv.kirby.copy_timer != 0) {
            obj->kv.kirby.copy_timer -= 1;
        }
        if (obj->kv.kirby.copy_timer < obj->kv.kirby.copy_warn_time) {
            Rider_ApplyColAnim(obj, 0x2B, 0);
            obj->kv.kirby.copy_warn_time = 0;
        }
    }
}

void rdKirby_ReduceCopyTimerByDamage(RdWork* p) {
    f32 f;

    if (p->machine_gobj != NULL) {
        f = MachineGObj_GetDamageTaken(p->machine_gobj);
        p->kv.kirby.copy_timer -= (s32)(f * p->attr.kirby->copy_damage_scale);
        if (p->kv.kirby.copy_timer <= 0) {
            p->kv.kirby.copy_timer = 0;
        }
    }
}

void rdKirbyCopy_Remove(RdWork* obj) {
    if (obj->kv.kirby.hat.jobj != NULL) {
        HSD_JObjRemoveAll(obj->kv.kirby.hat.jobj);
        obj->kv.kirby.hat.jobj = NULL;
        HSD_ObjFree(&rdDObjListPool, obj->kv.kirby.hat.dobjs.list);
        obj->kv.kirby.hat.dobjs.list = NULL;
    }
    Rider_ClearCopyKind(obj);
    obj->kv.kirby.cb_ability_tick = 0;
    obj->kv.kirby.cb_ability_input = 0;
    obj->kv.kirby.cb_ability_trigger = 0;
    obj->kv.kirby.cb_ability_attack = 0;
    obj->ability_on_interrupt = 0;
    obj->ability_on_damage = 0;
    obj->ability_on_recover = 0;
}

void rdKirbyCracker_CreateModel(RdWork* obj) {
    if (obj->model2_root == NULL) {
        Rider_LoadSecondModel(obj, *stc_rdDataCommon->cracker_model);
        JObj_AttachPositionRotation(obj->model2_joints[1], obj->parts[25].jobj);
    }
}

void rdKirbyCracker_RemoveModel(RdWork* p) {
    Rider_RemoveSecondModel(p);
}

void Rider_CalcInhaledOffset(RdWork* obj, Vec3* out, s32 idx) {
    Vec3 b;
    Vec3 a;

    Enemy_GetCenter(obj->kv.kirby.inhaled[idx], &a);
    JObj_GetWorldPosition(obj->parts[18].jobj, NULL, &b);
    out->x = a.x - b.x;
    out->y = a.y - b.y;
    out->z = a.z - b.z;
}

void Rider_GetInhaledPos(RdWork* obj, Vec3* out, s32 idx) {
    Vec3 pos;

    if (obj->kv.kirby.inhaled[idx] != NULL) {
        JObj_GetWorldPosition(obj->parts[18].jobj, NULL, &pos);
        out->x = pos.x + obj->kv.kirby.draw.mouth_offset[idx].x;
        out->y = pos.y + obj->kv.kirby.draw.mouth_offset[idx].y;
        out->z = pos.z + obj->kv.kirby.draw.mouth_offset[idx].z;
    } else {
        out->x = out->y = out->z = 0.0f;
    }
}

f32 Rider_GetFireChargeScale(RdWork* obj) {
    f32 f;

    if (obj->machine_gobj != NULL) {
        f = MachineGObj_GetCharge(obj->machine_gobj);
        return f * (obj->attr.kirby->fire_charge_scale_max - 1.0f) + 1.0f;
    }
    return 1.0f;
}

f32 Rider_GetFirePowerRatio(RdWork* obj) {
    return obj->ability.fire.shot_power / obj->attr.kirby->fire_power_min;
}

f32 Rider_GetFirePower(RdWork* obj) {
    return obj->ability.fire.shot_power;
}

BOOL Rider_IsFirePowerMax(RdWork* obj) {
    return obj->ability.fire.shot_power >= obj->attr.kirby->fire_power_max;
}

BOOL Rider_HasTornado(RdWork* obj) {
    return obj->copy_kind == COPYKIND_TORNADO;
}

void rdKirby_DamageStart(RdWork* obj) {
    RiderKirby_SetFaceTexture(obj, 1, 3);
}

void rdKirby_DamageEnd(RdWork* obj) {
    RiderKirby_SetFaceTexture(obj, 1, 0);
}

void Rider_SetCopyKind(RdWork* obj, s32 ability, s32 flag) {
    obj->copy_kind = ability;
    if (ability == 10) {
        obj->wing = 1;
    } else {
        obj->copy_motions = flag;
    }
    efRequest(obj->gobj, EfKind_Change, obj->ef_group[0], 0xC8, obj->parts[2].jobj);
}

static inline void setB6(RdWork* obj, s32 flag) {
    obj->copy_motions = flag;
    efRequest(obj->gobj, EfKind_Rechange, obj->ef_group[0], 0xC8, obj->parts[2].jobj);
}

void Rider_ClearCopyKind(RdWork* obj) {
    obj->copy_kind = COPYKIND_NONE;
    Rider_ClearPickupBlock(obj);
    setB6(obj, obj->wing = 0);
    Rider_PlaySFX(obj, SFX_kirby_sute, 1.0f);
    Rider_ApplyColAnim(obj, 0x2C, 0);
}

s32 Rider_GiveAbility(RdWork* p, s32 item) {
    if (Rider_CheckUnableAbility(p) != 0) {
        if (p->queued_ability_kind == -1 && p->queued_powerup_kind == -1) {
            p->queued_ability_kind = item;
            return 0;
        }
    } else if (item == -1) {
        rdKirbySpit_Enter(p, 0);
    } else if (item != -1 && rdKirbyCopyGet_EnterTable[item] != NULL) {
        Rider_RunAbilityInterrupt(p);
        Rider_AbilityClearQueued(p);
        plRecordCopyAbility((*(u8*)(&p->player)), item);
        rdKirbyCopyGet_EnterTable[item](p);
        return 1;
    } else {
        return 0;
    }
    return 0;
}

s32 Rider_GivePowerup(RdWork* p, s32 item) {
    if (Rider_CheckUnableAbility(p) != 0) {
        if (p->queued_ability_kind == -1 && p->queued_powerup_kind == -1) {
            p->queued_powerup_kind = item;
            return 0;
        }
    } else {
        return rdKirby_GivePowerup(p, item);
    }
    return 0;
}

s32 rdKirby_GivePowerup(RdWork* p, s32 item) {
    s32 ret = 0;
    Rider_RunAbilityInterrupt(p);
    Rider_AbilityClearQueued(p);
    switch (item) {
    case 0:
        Rider_SetPowerupKind(p, item);
        rdKirbyCrackerGet_Enter(p);
        ret = 1;
        break;
    case 1:
        Rider_SetPowerupKind(p, item);
        rdKirbyTimeBombGet_Enter(p);
        ret = 1;
        break;
    case 2:
        Rider_SetPowerupKind(p, item);
        rdKirbyGordoGet_Start(p);
        ret = 1;
        break;
    case 3:
        Rider_SetPowerupKind(p, item);
        rdKirbyMininadoStart_Enter(p, 1);
        ret = 1;
        break;
    }
    return ret;
}

s32 rdKirby_CanWalk(RdWork* p) {
    if (p->can_get_off || Rider_IsKirbyMachineAdhered(p) != 0) {
        return 1;
    }
    return 0;
}

s32 Rider_CanRemount(RdWork* p) {
    if (p->can_get_off && p->away_from_dismount) {
        return 1;
    }
    return 0;
}

static inline s32 apply_pending(RdWork* p) {
    s32 item;
    if (p->queued_ability_kind != -1) {
        Rider_RunInterruptCallbacks(p);
        item = p->queued_ability_kind;
        rdKirby_GiveCopyAbility(p, item);
        p->queued_ability_kind = -1;
        p->queued_powerup_kind = -1;
        return 1;
    }
    item = p->queued_powerup_kind;
    if (item != -1) {
        rdKirby_GivePowerup(p, item);
        p->queued_ability_kind = -1;
        p->queued_powerup_kind = -1;
        return 1;
    }
    return 0;
}

void rdKirby_EnterDefaultState(RdWork* p) {
    if (apply_pending(p) == 0 && rdKirbyTornadoSpin_CheckResume(p) == 0 && rdKirbyMininadoLoop_CheckResume(p) == 0 &&
        rdKirbySpinTurn_CheckResume(p) == 0 && rdKirbyQuickSpinTurn_CheckResume(p) == 0 &&
        rdKirbyPushStart_CheckEnter(p) == 0 && rdKirbyFly_CheckEnter(p) == 0) {
        rdKirbyRun_Enter(p);
    }
}

s32 rdKirbyWing_CheckResume(RdWork* p) {
    if (apply_pending(p) != 0) {
        return 1;
    }
    if (rdKirbyTornadoSpin_CheckResume(p) != 0) {
        return 1;
    }
    if (rdKirbyMininadoLoop_CheckResume(p) != 0) {
        return 1;
    }
    if (rdKirbySpinTurn_CheckResume(p) != 0) {
        return 1;
    }
    if (rdKirbyQuickSpinTurn_CheckResume(p) != 0) {
        return 1;
    }
    return rdKirbyPushStart_CheckEnter(p) != 0;
}

void fn_rdKirby_BoardEnter(RdWork* p, s32 kind) {
    if (kind == 3) {
        rdBoardEnd_Enter(p);
    }
}

s32 rdKirby_GetCopyShuffleKind(RdWork* p) {
    if (p->wheel_spinning) {
        return Rider_GetCopyShuffleKind(p);
    }
    return -1;
}

void rdKirby_RestoreColAnim(RdWork* p) {
    rdKirbyCopyPlasma_RestoreColAnim(p);
}

void Rider_ActivateMotionCapsule(RdWork* p, RdCollDesc* desc) {
    Rider_ActivateHitSlot(p, desc, &p->motion_capsule);
}

static inline s32 check_all(RdWork* p) {
    if (Rider_IsMachineInSuperJump(p) == 0 && Rider_IsMachineInCannon(p) == 0 && Rider_IsMachineInGondola(p) == 0 &&
        Rider_IsMachineOnRail(p) == 0 && Rider_IsMachineQuickSpin(p) == 0) {
        return 1;
    }
    return 0;
}

s32 Rider_CheckGetOffInput(RdWork* p) {
    Vec3 v;
    f32 len;
    Rider_GetMachinePosDelta(p, &v);
    len = PSVECMag(&v);
    if (check_all(p) && len < p->attr.kirby->getoff_speed_max &&
        p->nml_stickY <= -stc_rdCommonParam->stick_max_y &&
        p->race_started) {
        p->kv.kirby.getoff_timer = p->kv.kirby.getoff_timer - 1;
        return p->kv.kirby.getoff_timer <= 0;
    }
    p->kv.kirby.getoff_timer = p->attr.kirby->getoff_hold_frames;
    return 0;
}

void rdKirby_GetOffMachine(RdWork* p, s32 flag) {
    HSD_GObj* q = p->machine_gobj;
    Rider_ExitMachine(p);
    if (Rider_IsKirbyMachineGObjAdhered(p, q) == 0 && flag == 0) {
        MachineGObj_EnterWait(q);
    }
    p->dismount_pos = p->pos;
    p->away_from_dismount = 0;
    Rider_StopTempEffectSfx(p);
    p->kv.kirby.getoff_timer = p->attr.kirby->getoff_hold_frames;
}

s32 Rider_CanBoardMachine(RdWork* p, HSD_GObj* q) {
    if (Rider_IsKirbyMachineGObjAdhered(p, q) == 0 && MachineGObj_GetRiderGObj(q) == 0 && MachineGObj_GetBoardingRider(q) == 0 &&
        MachineGObj_IsDamaged(q) == 0 && MachineGObj_IsKnockedAway(q) == 0 && MachineGObj_IsVanishing(q) == 0 &&
        Rider_GetBoardingMachine(p) == 0 && Rider_CheckUnableAbility(p) == 0 && fn_Rider_CanKirbyRemount(p) != 0) {
        if (MachineGObj_HasFormationSlot(q) != 0) {
            if (MachineGObj_IsInFormation(q) == 0) {
                fn_cpCheerBoardFormation(p->player);
                return 1;
            }
        } else if (Rider_IsPathClearToMachine(p, q, 0.2f) != 0) {
            return 1;
        }
    }
    return 0;
}

void rdKirbyGetOn_Start(HSD_GObj* gobj, RdWork* b) {
    Rider_LinkBoardingMachine(b, gobj);
    Rider_ClearAllMotion(b);
}

void rdKirbyGetOn_End(RdWork* p) {
    s32 machine;
    Rider_SetCameraOnFoot(p, 0);
    Rider_ClearAllMotion(p);
    Rider_BoardMachine(p);
    Rider_EnterDefaultState(p);
    MachineGObj_EnterDefaultState(p->machine_gobj);
    MachineGObj_RestoreTempEffects(p->machine_gobj);
    cpCheerGetOn(p->player);
    machine = plGetMachineKind(p->player);
    if (plGetIsBike(p->player) == 0 && (machine == 8 || machine == 4)) {
        cpCheerLegendaryMachine(p->player, 5);
    }
    p->ko = 0;
}
