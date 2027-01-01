#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/emwork.h"
#include "game/cpdata.h"
#include "game/stage.h"
#include "game/gmglobal.h"
#include "game/cpwork.h"
#include "game/rdwork.h"
#include "game/vcwork.h"
#include "game/itwork.h"
#include "game/machine.h"
#include "game/grlib.h"

s32 cpIsTargetActorIgnored(EmWork* ep) {
    s32 x;
    if (ep->kind == 0x48 || ep->kind == 0x49 || ep->kind == 0x4A) {
        return 1;
    }
    x = ep->state;
    if (x == 8 || (u32)(x - 9) <= 1 || (u32)(x - 1) <= 5 || x == 7) {
        return 1;
    }
    return 0;
}

typedef struct { s32 rule; s32 mode; } CpDefaultMode; /* cpDefaultModeTable, a rule's CpMode (cpdata_GetDefaultMode) */
typedef struct CpLevelStick { s16 stick_step, stick_max; } CpLevelStick; /* cpdata_GetLevelStick: the most stickX moves per Cp_Cmd_StickXToward, and the stick magnitude the steering scales to */
typedef struct CpMachineCaps {  /* one machine's row of cpMachineCapsStar (stars) / cpMachineCapsWheel (wheels), by vcSplitKind */
    s32 kind;                               /* 0x00: the machine\'s index in its table (as cpEnemyInfo / cpItemData's kind) */
    s32 score;                          /* 0x04: cpdata_GetMachineScore: how much a CPU wants this machine: Rider_CPUScanMachines ranks the free machines by it (0 = never taken), the Cp_Action_Alight choice takes a nearby machine scoring higher than its own */
    u8 can_alight : 1;                  /* 0x08 0x80: cpdata_MachineCanAlight: gates Cp_Action_Alight, the CPU may leave it for a better machine */
    u8 can_push : 1;                    /* 0x40: cpdata_MachineCanPush: gates Cp_Action_Start (the ReadyPush before the start) and, with 0x20, Cp_Action_PushDrift */
    u8 can_push_drift : 1;              /* 0x20: cpdata_MachineCanPushDrift: gates Cp_Action_PushDrift (with cpdata_GetMachinePushDriftGate) */
    u8 can_rail_push : 1;               /* 0x10: cpdata_MachineCanRailPush: Rider_CPUActionRail with it set presses A on a dash stretch of the rail or less than 4 frames before the next one and else releases it; clear, only releases it */
    u8 skip_machine2_branch : 1;        /* 0x08: cpdata_MachineSkipsMachine2Branch (cpdata_FindPreferredRoute: on Gr_Kind_Machine2 the empty preferred-route list when set) */
    u8 b2 : 1;
    u8 b1 : 1;
    u8 b0 : 1;
    f32 push_drift_release;             /* 0x0C: cpdata_GetMachinePushDriftRelease: in race mode Rider_CPUActionPushDrift releases A once the charge is above it */
    f32 x10;                            /* 0x10 */
} CpMachineCaps; /* size 0x14 */
/* one machine's row (by vcGetKind) of cpAirGliderParam / cpHighJumpParam, for the CPU's flight in those two rules */
typedef struct CpFlightParam {
    f32 pitch;                          /* the angle (radians) it steers to with StickY, scaled by its skill (getSkillWithRand); below 15 (air glider) / 10 degrees (high jump) the skill moves it from that angle to this one */
    f32 speed;                          /* high jump: at or below this speed the target angle is 0; the air glider rule reads it without using it */
} CpFlightParam;

extern CpMachineCaps cpMachineCapsStar[];
extern CpMachineCaps cpMachineCapsWheel[];
extern CpFlightParam cpAirGliderParam[];
extern CpFlightParam cpHighJumpParam[];
extern CpGood cpGoodTable_Plants1[];
/* the route ids a CPU prefers per ground kind, ended by -1: cpdata_FindPreferredRoute returns the first one that is among the candidates */
s32 var_cpRoutePrefs_Desert1[2] = { 5, -1 };
s32 var_cpRoutePrefs_Machine2Skip[1] = { -1 };
s32 var_cpRoutePrefs_Machine2[2] = { 0x11, -1 };
extern s32 var_cpRoutePrefs_Valley2[];

static s32 var_cpLevelPressFrames[9] = {15,12,10,8,6,4,2,1,0};
static CpLevelStick var_cpLevelStick[9] = {{14,115},{14,117},{14,119},{14,121},{14,127},{16,127},{18,127},{20,127},{22,127}};
CpDefaultMode cpDefaultModeTable[17] = {{0,Cp_Mode_Race},{1,Cp_Mode_Race},{2,Cp_Mode_Race},{3,Cp_Mode_Race},{5,Cp_Mode_City},{7,Cp_Mode_Zero},{9,Cp_Mode_Point},{14,Cp_Mode_Death},{8,Cp_Mode_Air},{11,Cp_Mode_Air},{13,Cp_Mode_Batt1},{15,Cp_Mode_Race},{16,Cp_Mode_Race},{18,Cp_Mode_Death},{19,Cp_Mode_Batt1},{21,Cp_Mode_Race},{-1,-1}};
static CpEnemyInfo cpEnemyInfo[79] = {{0,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{1,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{2,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{3,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{4,-1,0,0,0,0.0f,{0,1,0},{0,0,0}},{5,3,4,5,0,2.0f,{1,1,0},{0,0,0}},{6,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{7,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{8,1,1,1,0,0.0f,{1,1,0},{0,0,0}},{9,0,2,3,0,1.5f,{1,1,0},{0,0,0}},{10,2,-1,-1,0,0.0f,{0,1,0},{0,0,0}},{11,8,1,1,0,0.0f,{1,1,0},{0,0,0}},{12,10,1,1,0,0.0f,{1,1,0},{0,0,0}},{13,5,3,5,0,0.0f,{1,1,0},{0,0,0}},{14,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{15,4,3,5,0,0.0f,{1,1,0},{0,0,0}},{16,6,1,1,0,2.0f,{1,1,0},{0,0,0}},{17,6,1,1,0,2.0f,{1,1,0},{0,0,0}},{18,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{19,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{20,9,1,1,0,0.0f,{1,1,0},{0,0,0}},{21,7,3,5,0,0.0f,{1,1,0},{0,0,0}},{22,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{23,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{24,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{25,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{26,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{27,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{28,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{29,3,4,5,0,2.0f,{1,1,0},{0,0,0}},{30,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{31,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{32,1,2,1,0,0.0f,{1,1,0},{0,0,0}},{33,0,3,2,0,1.5f,{1,1,0},{0,0,0}},{34,2,0,0,0,0.0f,{0,1,0},{0,0,0}},{35,8,1,1,0,0.0f,{1,1,0},{0,0,0}},{36,10,1,1,0,0.0f,{1,1,0},{0,0,0}},{37,5,4,5,0,0.0f,{1,1,0},{0,0,0}},{38,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{39,4,4,5,0,0.0f,{1,1,0},{0,0,0}},{40,6,2,2,0,0.0f,{1,1,0},{0,0,0}},{41,6,1,1,0,0.0f,{1,1,0},{0,0,0}},{42,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{43,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{44,9,1,1,0,0.0f,{1,1,0},{0,0,0}},{45,7,4,5,0,0.0f,{1,1,0},{0,0,0}},{46,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{47,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{48,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{49,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{50,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{51,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{52,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{53,3,4,5,0,2.0f,{1,1,0},{0,0,0}},{54,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{55,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{56,1,1,2,0,0.0f,{1,1,0},{0,0,0}},{57,0,2,2,0,1.5f,{1,1,0},{0,0,0}},{58,2,0,0,0,0.0f,{0,1,0},{0,0,0}},{59,8,1,1,0,0.0f,{1,1,0},{0,0,0}},{60,10,1,1,0,0.0f,{1,1,0},{0,0,0}},{61,5,3,5,0,0.0f,{1,1,0},{0,0,0}},{62,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{63,4,4,5,0,0.0f,{1,1,0},{0,0,0}},{64,6,2,2,0,0.0f,{1,1,0},{0,0,0}},{65,6,1,1,0,0.0f,{1,1,0},{0,0,0}},{66,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{67,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{68,9,1,1,0,0.0f,{1,1,0},{0,0,0}},{69,7,4,5,0,0.0f,{1,1,0},{0,0,0}},{70,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{71,-1,1,1,0,0.0f,{1,1,0},{0,0,0}},{72,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{73,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{74,-1,0,0,0,0.0f,{0,0,0},{0,0,0}},{75,-1,-1,-1,0,0.0f,{0,0,0},{0,0,0}},{76,-1,-1,-1,0,0.0f,{0,1,0},{0,0,0}},{77,-1,-1,-1,0,0.0f,{0,1,0},{0,0,0}},{78,-1,-1,-1,0,0.0f,{0,0,0},{0,0,0}}};
static CpItemData cpItemData[0x45] = {{0,50,{1,0,1,0,0},0},{1,1,{1,0,1,0,0},0},{2,1,{1,0,1,0,0},0},{3,50,{1,0,0,0,0},0},{4,-1,{1,0,0,0,0},0},{5,50,{1,0,0,0,0},0},{6,-1,{1,0,0,0,0},0},{7,50,{1,0,0,0,0},0},{8,-1,{1,0,0,0,0},0},{9,50,{1,0,0,0,0},0},{10,-1,{1,0,0,0,0},0},{11,50,{1,0,0,0,0},0},{12,-1,{1,0,0,0,0},0},{13,50,{1,0,0,0,0},0},{14,-1,{1,0,0,0,0},0},{15,50,{1,0,0,0,0},0},{16,-1,{1,0,0,0,0},0},{17,50,{1,0,0,0,0},0},{18,-1,{1,0,0,0,0},0},{19,50,{1,0,0,0,0},0},{20,50,{1,0,0,0,0},0},{21,0,{1,0,0,0,0},0},{22,-1,{1,0,0,0,0},0},{23,0,{1,0,0,0,0},0},{24,0,{1,0,0,0,0},0},{25,0,{1,0,0,0,0},0},{26,-1,{1,0,0,0,0},0},{27,0,{1,0,0,0,0},0},{28,1,{1,0,0,0,0},0},{29,1,{1,0,0,0,0},0},{30,1,{1,0,0,0,0},0},{31,-1,{1,0,0,0,0},0},{32,1,{1,0,0,0,0},0},{33,1,{1,0,0,0,0},0},{34,1,{1,0,0,0,0},0},{35,1,{1,0,0,0,0},0},{36,1,{1,0,0,0,0},0},{37,1,{1,0,0,0,0},0},{38,1,{1,0,0,0,0},0},{39,5,{1,0,0,1,0},0},{40,5,{1,0,0,1,0},0},{41,5,{1,0,0,1,0},0},{42,5,{1,0,0,1,0},0},{43,5,{1,0,0,1,0},0},{44,5,{1,0,0,1,0},0},{45,5,{1,0,0,1,0},0},{46,5,{1,0,0,1,0},0},{47,5,{1,0,0,1,0},0},{48,5,{1,0,0,1,0},0},{49,5,{1,0,0,1,0},0},{50,5,{1,0,0,1,0},0},{51,1,{1,0,0,0,0},0},{52,1,{1,0,0,0,0},0},{53,1,{1,0,0,0,0},0},{54,1,{1,0,0,0,0},0},{55,0,{1,0,0,0,0},0},{56,0,{1,0,0,0,0},0},{57,0,{1,0,0,0,0},0},{58,0,{1,0,0,0,0},0},{59,0,{1,0,0,0,0},0},{60,0,{1,0,0,0,0},0},{61,-1,{1,0,0,0,0},0},{62,-1,{1,0,0,0,0},0},{63,-1,{1,0,0,0,0},0},{64,-1,{1,0,0,0,0},0},{65,-1,{1,0,0,0,0},0},{66,-1,{1,0,0,0,0},0},{67,-1,{1,0,0,0,0},0},{68,-1,{1,0,0,0,0},0}};
CpMachineCaps cpMachineCapsStar[19] = {{0,10,1,1,1,1,1,0,0,0,0.699999988f,0.405092567f},{1,5,1,1,1,1,1,0,0,0,0.5f,0.405092567f},{2,10,1,1,1,1,0,0,0,0,0.0f,0.810185134f},{3,20,1,1,1,1,1,0,0,0,0.5f,0.810185134f},{4,20,0,1,1,1,0,0,0,0,0.899999976f,0.0f},{5,10,1,1,1,1,0,0,0,0,0.899999976f,0.0f},{6,10,1,1,1,1,0,0,0,0,0.5f,0.405092567f},{7,10,1,1,1,1,0,0,0,0,0.699999988f,0.0405092575f},{8,20,0,1,1,1,1,0,0,0,0.5f,0.810185134f},{9,20,1,0,1,0,1,0,0,0,-1.0f,0.0202546287f},{10,10,1,1,1,1,0,0,0,0,0.99000001f,1.01273143f},{11,10,1,1,1,0,0,0,0,0,0.5f,0.810185134f},{12,10,1,0,1,1,0,0,0,0,0.100000001f,0.0202546287f},{13,10,1,1,1,1,0,0,0,0,0.5f,0.810185134f},{14,10,1,1,1,1,0,0,0,0,0.5f,0.810185134f},{15,0,1,1,1,1,0,0,0,0,0.5f,0.810185134f},{16,0,1,1,1,1,0,0,0,0,0.5f,0.810185134f},{17,0,0,0,1,1,1,0,0,0,0.0f,0.0f},{18,0,0,0,1,1,1,0,0,0,0.0f,0.0f}};
CpMachineCaps cpMachineCapsWheel[7] = {{0,0,0,1,1,0,1,0,0,0,0.0f,0.0f},{1,0,0,1,1,0,1,0,0,0,0.0f,0.405092567f},{2,10,1,1,1,0,1,0,0,0,0.0f,0.405092567f},{3,10,1,1,1,0,0,0,0,0,0.0f,0.405092567f},{4,10,1,0,1,0,1,0,0,0,0.0f,0.405092567f},{5,0,0,1,1,0,0,0,0,0,0.0f,0.405092567f},{6,0,0,1,1,0,0,0,0,0,0.0f,0.405092567f}};
CpFlightParam cpAirGliderParam[25] = {{0.331612557f,1.01273143f},{0.0f,1.01273143f},{0.34906584f,1.01273143f},{0.593411922f,1.01273143f},{0.436332315f,1.01273143f},{0.0f,1.01273143f},{0.265290052f,1.01273143f},{0.00209439499f,1.01273143f},{0.401425719f,1.01273143f},{0.191986218f,1.01273143f},{0.0977384374f,1.01273143f},{0.00872664619f,1.01273143f},{0.0f,1.01273143f},{0.837758064f,1.01273143f},{0.785398185f,1.01273143f},{0.0f,0.0f},{0.0f,0.0f},{0.0f,0.0f},{0.322885901f,1.01273143f},{0.0f,0.0f},{0.0f,0.0f},{1.04719758f,1.01273143f},{-0.296705961f,1.01273143f},{-0.69813168f,1.01273143f},{0.603883862f,1.01273143f}};
CpFlightParam cpHighJumpParam[25] = {{0.785398185f,0.202546284f},{0.785398185f,0.202546284f},{0.645771801f,0.202546284f},{0.87266463f,0.202546284f},{0.785398185f,0.202546284f},{0.00872664619f,0.202546284f},{0.785398185f,0.202546284f},{0.610865235f,0.202546284f},{1.04719758f,0.202546284f},{1.04719758f,0.202546284f},{0.52359879f,0.202546284f},{0.436332315f,0.202546284f},{0.0f,0.202546284f},{1.01229095f,0.202546284f},{0.87266463f,0.202546284f},{1.39626336f,0.202546284f},{1.39626336f,0.202546284f},{0.0f,0.0f},{1.39626336f,0.202546284f},{0.0f,0.0f},{0.0f,0.0f},{0.785398185f,0.202546284f},{1.04719758f,0.202546284f},{-0.34906584f,0.202546284f},{0.603883862f,1.01273143f}};
#define CP_ENEMY_CHECK(ep, line) \
    if (cpEnemyInfo[(ep)->kind].kind != (ep)->kind) { \
        __assert("cpdata.c", line, "cpEnemy" "Info[ep->kind].kind==ep->kind"); \
    }

s32 cpdata_GetEnemyCopyKind(EmWork* ep) {
    CP_ENEMY_CHECK(ep, 0x216);
    return cpEnemyInfo[ep->kind].copy_kind;
}

s32 cpdata_GetEnemyInhaleScore(EmWork* ep) {
    if (gmIsDamageEnabled()) {
        CP_ENEMY_CHECK(ep, 0x22A);
        return cpEnemyInfo[ep->kind].inhale_dmg;
    }
    CP_ENEMY_CHECK(ep, 0x220);
    return cpEnemyInfo[ep->kind].inhale;
}

s32 cpdata_GetEnemyRadiusBonus(EmWork* ep) {
    CP_ENEMY_CHECK(ep, 0x23F);
    return cpEnemyInfo[ep->kind].radius_bonus;
}

s32 cpdata_EnemyAllowsAttackScript(EmWork* ep) {
    CP_ENEMY_CHECK(ep, 0x253);
    return cpEnemyInfo[ep->kind].flags.allow_attack_script;
}

s32 cpdata_GetLevelPressFrames(CpWork* cp) {
    BOOL ok = 0;
    if (cp->level >= Cp_Level_Low && cp->level <= Cp_Level_High) {
        ok = 1;
    }
    if (!ok) {
        __assert("cpdata.c", 0x25D, "cp->level>=Cp_Level_Low&&cp->level<=Cp_Level_High");
    }
    return var_cpLevelPressFrames[cp->level];
}

void cpdata_GetLevelStick(CpWork* cp, s32* out1, s32* out2) {
    BOOL ok = 0;
    if (cp->level >= Cp_Level_Low && cp->level <= Cp_Level_High) {
        ok = 1;
    }
    if (!ok) {
        __assert("cpdata.c", 0x267, "cp->level>=Cp_Level_Low&&cp->level<=Cp_Level_High");
    }
    *out1 = var_cpLevelStick[cp->level].stick_step;
    *out2 = var_cpLevelStick[cp->level].stick_max;
}

s32 cpdata_GetDefaultMode(RdWork* s) {
    s32 k = stGetCurrentStageKind();
    s32 rule;
    s32 i;
    CpDefaultMode* p;
    s32 r;
    if (k == 9) {
        return Cp_Mode_City;
    }
    if (k == 0x11) {
        return Cp_Mode_Batt1;
    }
    if (k == 0xF) {
        return Cp_Mode_Point;
    }
    if (k == 0x12) {
        return Cp_Mode_Batt2;
    }
    rule = gmGetRule();
    if (s->player == 4) {
        return Cp_Mode_Dedede;
    }
    for (i = 0; (r = cpDefaultModeTable[i].rule) != -1; i++) {
        if (rule == r) {
            return cpDefaultModeTable[i].mode;
        }
    }
    return Cp_Mode_Race;
}

s32 cpdata_IsItemPickupCandidate(ItWork* it) {
    s32 x = it->state;
    if (x == -1 || (u32)x <= 1 || x == 2) {
        return 0;
    }
    return 1;
}

s32 cpdata_IsBoxItem(s32 kind) {
    BOOL ok = 0;
    CpItemData* data;

    if (kind > It_Kind_None && kind < sizeof(cpItemData) / sizeof(CpItemData)) {
        ok = 1;
    }
    if (!ok) {
        __assert("cpdata.c", 0x2A9, "kind>It_Kind_None && kind<sizeof(cpItem" "Data)/sizeof(CpItem" "Data)");
    }
    data = &cpItemData[kind];
    if (data->kind != kind) {
        __assert("cpdata.c", 0x2AB, "data->kind==kind");
    }
    if (data->flags.is_box) {
        return 1;
    }
    return 0;
}

s32 cpdata_GetItemScore(RdWork* o, s32 kind) {
    BOOL ok = 0;
    CpItemData* data;
    s32 r;

    if (kind > It_Kind_None && kind < sizeof(cpItemData) / sizeof(CpItemData)) {
        ok = 1;
    }
    if (!ok) {
        __assert("cpdata.c", 0x2A9, "kind>It_Kind_None && kind<sizeof(cpItem" "Data)/sizeof(CpItem" "Data)");
    }
    data = &cpItemData[kind];
    if (data->kind != kind) {
        __assert("cpdata.c", 0x2AB, "data->kind==kind");
    }
    r = data->val;
    if (data->flags.var_low_hp_bonus) {
        HSD_GObj* m = o->machine_gobj;
        if (m != NULL) {
            f32 f;
            VcWork* vc = m->user_data;
            f = vc->hp / vc->param.hp_max;
            if (f < 0.25f) { r *= 0x14; }
            else if (f < 0.5f) { r *= 0xA; }
        }
    }
    return r;
}

static inline CpMachineCaps* getMachineCaps(HSD_GObj* p) {
    s32 kind;
    u8 idx;
    vcSplitKind(vcGetKind(p), &kind, &idx);
    if (kind == 0) {
        return &cpMachineCapsStar[idx];
    } else if (kind == 1) {
        return &cpMachineCapsWheel[idx];
    }
    return NULL;
}
s32 cpdata_GetMachineScore(HSD_GObj* p) {
    CpMachineCaps* e = getMachineCaps(p);
    if (e != NULL) {
        return e->score;
    }
    return -1;
}

BOOL cpdata_MachineCanAlight(HSD_GObj* p) {
    CpMachineCaps* e;
    if (p == NULL) {
        return FALSE;
    }
    e = getMachineCaps(p);
    if (e != NULL) {
        return e->can_alight != 0;
    }
    return 0;
}

BOOL cpdata_MachineCanPush(HSD_GObj* p) {
    CpMachineCaps* e = getMachineCaps(p);
    if (e != NULL) {
        return e->can_push != 0;
    }
    return 0;
}

BOOL cpdata_MachineCanPushDrift(HSD_GObj* p) {
    CpMachineCaps* e = getMachineCaps(p);
    if (e != NULL) {
        return e->can_push_drift != 0;
    }
    return 0;
}

f32 cpdata_GetMachinePushDriftRelease(HSD_GObj* p) {
    CpMachineCaps* e = getMachineCaps(p);
    if (e != NULL) {
        return e->push_drift_release;
    }
    return 0.0f;
}

BOOL cpdata_MachineCanRailPush(HSD_GObj* p) {
    CpMachineCaps* e = getMachineCaps(p);
    if (e != NULL) {
        return e->can_rail_push != 0;
    }
    return 0;
}

#pragma push
#pragma auto_inline off /* the binary keeps every call to it: never inlined */
BOOL cpdata_MachineSkipsMachine2Branch(HSD_GObj* p) {
    CpMachineCaps* e = getMachineCaps(p);
    if (e != NULL) {
        return e->skip_machine2_branch != 0;
    }
    return 0;
}
#pragma pop

s32 cpdata_IsMachineKindSlotFilled(HSD_GObj* p) {
    return vcGetSlotGObj(vcGetKind(p)) != 0;
}

s32 cpdata_GetMachinePushDriftGate(HSD_GObj* p, f32* a, f32* b) {
    s32 r = vcGetKind(p);
    if (r == 5) {
        *b = 0.01f;
        *a = 1.0127314f;
        return 1;
    }
    if (r == 4) {
        *b = 0.75f;
        *a = 1.417824f;
        return 1;
    }
    if (r == 10) {
        *b = 0.01f;
        *a = 1.09375f;
        return 1;
    }
    if (r == 7) {
        *b = 0.01f;
        *a = 0.020254629f;
        return 1;
    }
    return 0;
}

s32 cpGetChargeReleaseLevel(HSD_GObj* p, f32* out) {
    s32 r = vcGetKind(p);
    if (r == 5) {
        *out = 0.9f;
        return 1;
    }
    if (r == 4) {
        *out = 0.999f;
        return 1;
    }
    return 0;
}

f32 cpdata_GetLevelSkillFactor(RdWork* p) {
    s16 v = p->cpu->level;
    f32 f;
    if (v == 0) {
        return 0.0f;
    }
    if (v == 8) {
        return 1.0f;
    }
    f = v / 8.0f;
    if (f < 0.0f) {
        return 0.0f;
    }
    if (f > 1.0f) {
        return 1.0f;
    }
    return f;
}
f32 cpdata_GetInverseLevelSkillFactor(RdWork* p) {
    f32 f = 1.0f - cpdata_GetLevelSkillFactor(p);
    if (f < 0.0f) {
        return 0.0f;
    }
    if (f > 1.0f) {
        return 1.0f;
    }
    return f;
}

BOOL cpdata_GetAirGliderMachineParam(RdWork* p, f32* a, f32* b) {
    HSD_GObj* q = p->machine_gobj;
    s32 i;
    if (q == NULL) {
        return FALSE;
    }
    i = vcGetKind(q);
    *a = cpAirGliderParam[i].pitch;
    *b = cpAirGliderParam[i].speed;
    return TRUE;
}

BOOL cpdata_GetHighJumpMachineParam(RdWork* p, f32* a, f32* b) {
    HSD_GObj* q = p->machine_gobj;
    s32 i;
    if (q == NULL) {
        return FALSE;
    }
    i = vcGetKind(q);
    *a = cpHighJumpParam[i].pitch;
    *b = cpHighJumpParam[i].speed;
    return TRUE;
}

s32 cpdata_GetObstacleTable(CpObstacle** p) {
    grGetCurrentCourseKind();
    *p = NULL;
    return 0;
}

s32 cpdata_GetGoodTable(CpGood** p) {
    s32 r;
    switch (grGetCurrentCourseKind()) {
    case 0:
        *p = cpGoodTable_Plants1;
        r = 3;
        break;
    default:
        *p = NULL;
        r = 0;
        break;
    }
    return r;
}

BOOL cpdata_FindPreferredRoute(RdWork* p, s32* list, s32 n, s32* out) {
    s32 i;
    s32* tbl;
    s32 j;
    switch (grGetCurrentCourseKind()) {
    case 2:
        tbl = var_cpRoutePrefs_Desert1;
        break;
    case 4:
        tbl = var_cpRoutePrefs_Valley2;
        break;
    case 5:
        if (p->machine_gobj == NULL) {
            return FALSE;
        }
        if (cpdata_MachineSkipsMachine2Branch(p->machine_gobj)) {
            tbl = var_cpRoutePrefs_Machine2Skip;
        } else {
            tbl = var_cpRoutePrefs_Machine2;
        }
        break;
    default:
        return FALSE;
    }
    for (i = 0; tbl[i] != -1; i++) {
        for (j = 0; j < n; j++) {
            if (tbl[i] == list[j]) {
                *out = tbl[i];
                return TRUE;
            }
        }
    }
    return FALSE;
}

s32 cpdata_GetDededeEscapePointNum(void) {
    return 6;
}
