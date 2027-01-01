#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/string.h"
#include "game/plwork.h"
#include "game/gmglobal.h"
#include "game/machine.h"
#include "game/rider.h"
#include "game/grcoursespline.h"
#include "game/plclearchecker.h"
#include "game/plclearcheckerlib.h"
#include "game/lbarchive.h"
#include "game/cpdata.h"
#include "game/wnlib.h"

/* a player's rider and machine, created from its PlayerData */

/* City Trial, but not its mode 2 */
static inline s32 fn_plIsCityTrial(void) {
    if (gmIsInCity() == 0) {
        return 0;
    }
    if (gmGetCurrentCityMode() == 2) {
        return 0;
    }
    return 1;
}

void plCreateMachine(s32 i, s32 flag) {
    VcDesc d;
    PlayerData* p = &var_plPlayers[i];

    d.is_bike = p->is_bike;
    d.machine_kind = p->machine_kind;
    d.forward = p->forward;
    d.up = p->up;
    d.pos = p->pos;
    d.model_scale = p->machine_scale;
    d.replaced = 0;
    d.timed_vanish = 0;
    if (p->kind == 2) {
        d.is_demo = 1;
        d.snap_to_ground = 0;
    } else {
        d.is_demo = 0;
        if (flag) {
            d.snap_to_ground = 1;
        } else {
            d.snap_to_ground = 0;
        }
        if (fn_plIsCityTrial()) {
            d.timed_vanish = 1;
        }
    }
    d.hp = p->hp;
    d.hp_max = p->hp_max;
    d.stats = p->stats;
    d.stats2 = p->stats2;
    d.matanim_frame = 0;
    p->machine_gobj = Machine_Create(&d);
}

static inline void plCreateRider(s32 player) {
    RdDesc d;
    PlayerData* p = &var_plPlayers[player];

    d.player = player;
    d.kind = p->rider_kind;
    d.is_bike = p->is_bike;
    d.is_demo = p->kind == 2;
    d.machine_kind = p->machine_kind;
    d.pos = p->pos;
    d.forward = p->forward;
    d.up = p->up;
    d.base_scale = p->rider_scale;
    d.stats = p->stats;
    d.is_boss = p->is_boss;
    p->rider_gobj = Rider_Create(&d);
}

void plCreateBoardingPlayer(int i) {
    PlayerData* p = &var_plPlayers[i];
    plCreateRider(i);
    plCreateMachine(i, 1);
    RiderGObj_EnterBoard(p->rider_gobj, p->machine_gobj);
}

void plCreateReadyPlayer(int i) {
    PlayerData* p = &var_plPlayers[i];
    plCreateRider(i);
    plCreateMachine(i, 1);
    RiderGObj_EnterReady(p->rider_gobj, p->machine_gobj);
}

/* the same with is_demo set late: the result and title players */
static inline void fn_plCreateSelectRider(s32 player) {
    RdDesc d;
    PlayerData* p = &var_plPlayers[player];

    d.player = player;
    d.kind = p->rider_kind;
    d.is_bike = p->is_bike;
    d.machine_kind = p->machine_kind;
    d.pos = p->pos;
    d.forward = p->forward;
    d.up = p->up;
    d.base_scale = p->rider_scale;
    d.stats = p->stats;
    d.is_demo = p->kind == 2;
    d.is_boss = p->is_boss;
    p->rider_gobj = Rider_Create(&d);
}

void plCreateResultPlayer(s32 i, s32 x) {
    PlayerData* p = &var_plPlayers[i];
    fn_plCreateSelectRider(i);
    plCreateMachine(i, 1);
    RiderGObj_EnterSelect(p->rider_gobj, x, 1, p->machine_gobj);
}

void plCreateTitlePlayer(void) {
    PlayerData* p = &var_plPlayers[0];
    fn_plCreateSelectRider(0);
    plCreateMachine(0, 1);
    RiderGObj_EnterSelect(p->rider_gobj, 0, 2, p->machine_gobj);
}

void plCreateSelectMachine(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    plCreateMachine(i, 1);
    MachineGObj_EnterSelect(p->machine_gobj, i, 3);
}

void plGetPosition(s32 i, Vec3* out) {
    PlayerData* p = &var_plPlayers[i];
    *out = p->pos;
}

void plStorePosition(int i, Vec3* in) {
    PlayerData* p = &var_plPlayers[i];
    p->pos = *in;
}

void plGetForwardAndUpVector(s32 i, Vec3* fwd, Vec3* up) {
    PlayerData* p = &var_plPlayers[i];
    *fwd = p->forward;
    *up = p->up;
}

void plStoreForwardAndUpVector(int i, Vec3* a, Vec3* b) {
    PlayerData* p = &var_plPlayers[i];
    p->forward = *a;
    p->up = *b;
}

f32 plGetMachineScale(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->machine_scale;
}

void plSetScale(s32 i, f32 f) {
    PlayerData* p = &var_plPlayers[i];
    p->rider_scale = f;
    p->machine_scale = f;
}

u8 plGetColor(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->color;
}

void plSetColor(int i, s32 color) {
    PlayerData* p = &var_plPlayers[i];
    p->color = color;
}

u8 plGetControllerIndex(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->controller_index;
}

s32 plGetFromControllerIndex(s32 i) {
    if (i != 4) {
        return var_plControllerPlayers[i];
    }
    return 5;
}

void plSetControllerIndex(int i, s32 controller_index) {
    PlayerData* p = &var_plPlayers[i];
    p->controller_index = controller_index;
    if (controller_index != 4) {
        var_plControllerPlayers[controller_index] = i;
    }
}

s32 plIsMachineInCannon(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    struct HSD_GObj* o = p->machine_gobj;
    if (o != NULL) {
        return MachineGObj_IsInCannon(o);
    }
    return 0;
}

void plGetPosDelta(s32 i, Vec3* v) {
    PlayerData* p = &var_plPlayers[i];
    if (p->machine_gobj != NULL) {
        MachineGObj_GetPosDelta(p->machine_gobj, v);
    } else {
        Rider_GetPosDelta(p->rider_gobj, v);
    }
}

void plGetMoveDelta(s32 i, Vec3* v) {
    PlayerData* p = &var_plPlayers[i];
    if (p->machine_gobj != NULL) {
        MachineGObj_GetMoveDelta(p->machine_gobj, v);
    } else {
        Rider_GetMoveDelta(p->rider_gobj, v);
    }
}

/* POOL: this file's pool is 0.0f, 1.0f. As literals plInitAllPlayers below colours its two locals the other way round (0.0f
 * lands in f30, not f31; also with swapped declarations or assignments, direct literals, initialisers, or only one of the
 * two named), so both stay named words defined here and read through a cast. */
const f32 STRUCT_FLOAT_COUNT_1805E2A28 = 0.0f;
const f32 STRUCT_FLOAT_COUNT_1805E2A2C = 1.0f;
/* END POOL */

f32 plGetCharge(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    struct HSD_GObj* o = p->machine_gobj;
    if (o != NULL) {
        return MachineGObj_GetCharge(o);
    }
    return *(f32*)&STRUCT_FLOAT_COUNT_1805E2A28;
}

struct CmCam* plGetRiderCam(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return Rider_GetCam(p->rider_gobj);
}

s32 plGetPKind(s32 i) {
    return var_plPlayers[i].kind;
}

void plSetPKind(int i, s32 kind) {
    var_plPlayers[i].kind = kind;
}

s32 plGetRiderKind(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->rider_kind;
}

void plSetRiderKind(int i, s32 rider_kind) {
    PlayerData* p = &var_plPlayers[i];
    p->rider_kind = rider_kind;
}

s32 plGetIsBike(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->is_bike;
}

void plSetIsBike(int i, s32 is_bike) {
    PlayerData* p = &var_plPlayers[i];
    p->is_bike = is_bike;
}

s32 plGetMachineKind(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->machine_kind;
}

void plSetMachineKind(int i, s32 machine_kind) {
    PlayerData* p = &var_plPlayers[i];
    p->machine_kind = machine_kind;
}

s32 plGetVcKind(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return vcMakeKind(p->is_bike, p->machine_kind);
}

u8 plGetTeam(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->team;
}

void plSetTeam(int i, int team) {
    PlayerData* p = &var_plPlayers[i];
    p->team = team;
}

s32 plGetOwnLod(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->own_lod;
}

void plSetOwnLod(int i, s32 own_lod) {
    PlayerData* p = &var_plPlayers[i];
    p->own_lod = own_lod;
}

s32 plGetOtherLod(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->other_lod;
}

void plSetOtherLod(int i, s32 other_lod) {
    PlayerData* p = &var_plPlayers[i];
    p->other_lod = other_lod;
}

s32 plGetStartAnim(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->start_anim;
}

void plSetStartAnim(int i, s8 start_anim) {
    PlayerData* p = &var_plPlayers[i];
    p->start_anim = start_anim;
}

f32 plGetHp(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->hp;
}

void plStoreHp(int i, f32 v) {
    PlayerData* p = &var_plPlayers[i];
    p->hp = v;
}

void plSetHp(s32 i, f32 f) {
    PlayerData* p = &var_plPlayers[i];
    p->hp = f;
    if (p->machine_gobj != NULL) {
        MachineGObj_SetHp(p->machine_gobj, f);
    }
}

f32 plGetHpMax(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->hp_max;
}

void plSetHpMax(int i, f32 hp_max) {
    PlayerData* p = &var_plPlayers[i];
    p->hp_max = hp_max;
}

s32 plGetStartFrame(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->start_frame;
}

void plSetStartFrame(int i, s32 start_frame) {
    PlayerData* p = &var_plPlayers[i];
    p->start_frame = start_frame;
}

s32 plIsShowKeylever(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return RiderGObj_IsShowKeylever(p->rider_gobj);
}

f32 plGetBombChargeRatio(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return RiderGObj_GetBombChargeRatio(p->rider_gobj);
}

f32 plGetPlasmaChargeRatio(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return RiderGObj_GetPlasmaChargeRatio(p->rider_gobj);
}

struct HSD_GObj* plGetRiderGObj(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->rider_gobj;
}

s32 plGetCopyKind(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return Rider_GetCopyKind(p->rider_gobj);
}

s32 plGetCopyShuffleKind(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return fn_RiderGObj_GetCopyShuffleKind(p->rider_gobj);
}

s32 plGetRumble(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->rumble;
}

void plSetRumble(int i, s32 rumble) {
    PlayerData* p = &var_plPlayers[i];
    p->rumble = rumble;
}

s32 plIsFallDeath(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return RiderGObj_IsFallDeath(p->rider_gobj);
}

s32 plGetRebirthReq(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->rebirth_req;
}

void plSetRebirthReq(s32 i, u8 rebirth_req) {
    PlayerData* p = &var_plPlayers[i];
    p->rebirth_req = rebirth_req;
}

void plUpdateHydraCollection(s32 i, s32 v) {
    PlayerData* p = &var_plPlayers[i];
    p->hydra_bits = p->hydra_bits | v;
}

void plSetHydraBits(s32 i, s32 hydra_bits) {
    var_plPlayers[i].hydra_bits = hydra_bits;
}

int plGetHydraBits(s32 i) {
    return var_plPlayers[i].hydra_bits;
}

s32 plGetHydraCollection(s32 i) {
    s32 n = 0;
    s32 k;
    u8 v = var_plPlayers[i].hydra_bits;
    for (k = 0; k < 3; k++) {
        if (v & (1 << k)) {
            n++;
        }
    }
    return n;
}

void plUpdateDragoonCollection(s32 i, s32 v) {
    PlayerData* p = &var_plPlayers[i];
    p->dragoon_bits = p->dragoon_bits | v;
}

void plSetDragoonBits(s32 i, s32 dragoon_bits) {
    var_plPlayers[i].dragoon_bits = dragoon_bits;
}

s32 plGetDragoonBits(s32 i) {
    return var_plPlayers[i].dragoon_bits;
}

s32 plGetDragoonCollection(s32 i) {
    s32 n = 0;
    s32 k;
    u16 v = var_plPlayers[i].dragoon_bits;
    for (k = 0; k < 3; k++) {
        if (v & (1 << k)) {
            n++;
        }
    }
    return n;
}

void plStartRace(void) {
    PlayerData* p;
    s32 i;
    for (i = 0; i < 5; i++) {
        p = &var_plPlayers[i];
        if (p->rider_gobj != NULL && p->machine_gobj != NULL) {
            RiderGObj_StartRace(p->rider_gobj);
            MachineGObj_StartRace(p->machine_gobj);
        }
    }
}

void plGetCoursePos(s32 i, CoursePos* out) {
    PlayerData* p = &var_plPlayers[i];
    if (p->machine_gobj != NULL) {
        MachineGObj_GetCoursePos(p->machine_gobj, out);
    } else {
        Rider_GetCoursePos(p->rider_gobj, out);
    }
}

s32 plIsWrongWay(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    if (p->machine_gobj != NULL) {
        return MachineGObj_IsWrongWay(p->machine_gobj);
    }
    return 0;
}

f32 plGetBoundsDist(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return RiderGObj_GetBoundsDist(p->rider_gobj);
}

void plStoreMachinePointer(s32 i, struct HSD_GObj* machine_gobj) {
    PlayerData* p = &var_plPlayers[i];
    p->machine_gobj = machine_gobj;
}

void plGetAllStats(s32 i, PlBlk24* out) {
    PlayerData* p = &var_plPlayers[i];
    *out = p->stats;
}

void plStoreStats(int i, PlBlk24* in) {
    PlayerData* p = &var_plPlayers[i];
    p->stats = *in;
}

s32 plGetAllUpCollected(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->all_up_collected;
}

void plSetAllUpCollected(s32 i, s32 all_up_collected) {
    PlayerData* p = &var_plPlayers[i];
    p->all_up_collected = all_up_collected;
}

void plApplyStatBonus(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    PlayerData* q = p;
    s32 k;
    for (k = 0; k < 9; k++) {
        Rider_AddStat(p->stats.a, k, (s32)q->stats2.a[0]);
        q = (PlayerData*)((u8*)q + 4);
    }
}

void plGetStatBonus(s32 i, PlBlk24* out) {
    PlayerData* p = &var_plPlayers[i];
    *out = p->stats2;
}

void plSetStatBonus(s32 i, PlBlk24* in) {
    PlayerData* p = &var_plPlayers[i];
    if (p->machine_gobj != NULL) {
        MachineGObj_SetStatBonus(p->machine_gobj, in);
    }
    p->stats2 = *in;
}

void plStartAccelBonus(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    if (p->machine_gobj != NULL) {
        MachineGObj_StartAccelBonus(p->machine_gobj);
    }
}

s32 plIsRiderMarkerVisible(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return RiderGObj_IsMarkerVisible(p->rider_gobj);
}

struct HSD_GObj* plGetMachineGObj(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->machine_gobj;
}

PlState* plclearchecker_GetPlayerState(s32 i) {
    return &var_plPlayers[i].state;
}

PlState* plGetState(s32 i) {
    return &var_plPlayers[i].state;
}

void plRequestQuakeEffect(s32 i, s32 a) {
    PlayerData* p = &var_plPlayers[i];
    RiderGObj_RequestQuakeEffect(p->rider_gobj, a);
}

/* Resets the five player slots.  The slot table pointer is passed to plResetGameStats as its second
 * argument (unused there), which is what keeps its address in r4; the (u8*)
 * cast keeps the address inside the loop (without it mwcc hoists it into a callee-saved register). */
void plInitAllPlayers(void)
{
    s32 i;
    PlayerData* p;
    f32 a;
    f32 b;

    plResetAttackSerial();
    plLoadCommon();
    a = *(f32*)&STRUCT_FLOAT_COUNT_1805E2A28;
    b = *(f32*)&STRUCT_FLOAT_COUNT_1805E2A2C;
    for (i = 0; i < 5; i++) {
        p = &var_plPlayers[i];
        memset(p, 0, sizeof(PlayerData));
        p->kind = 4;
        p->rider_kind = 0;
        p->forward.x = a;
        p->forward.y = a;
        p->forward.z = b;
        p->up.x = a;
        p->up.y = b;
        p->up.z = a;
        p->rider_scale = b;
        p->machine_scale = b;
        p->stats.a[0] = a;
        p->stats.a[1] = a;
        p->stats.a[2] = a;
        p->stats.a[3] = a;
        p->stats.a[4] = a;
        p->stats.a[5] = a;
        p->stats.a[6] = a;
        p->stats.a[7] = a;
        p->stats.a[8] = a;
        p->stats2.a[0] = a;
        p->stats2.a[1] = a;
        p->stats2.a[2] = a;
        p->stats2.a[3] = a;
        p->stats2.a[4] = a;
        p->stats2.a[5] = a;
        p->stats2.a[6] = a;
        p->stats2.a[7] = a;
        p->stats2.a[8] = a;
        p->is_bike = 0;
        p->machine_kind = 0;
        p->own_lod = 0;
        p->other_lod = 0;
        p->rider_gobj = NULL;
        p->machine_gobj = NULL;
        {
            u8* slots = (u8*)var_plControllerPlayers;

            slots[0] = 5;
            slots[1] = 5;
            slots[2] = 5;
            slots[3] = 5;
            plResetGameStats(i, slots);
        }
    }
}

PlayerData var_plPlayers[5];
s8 var_plControllerPlayers[8];
s32* plCommonParam;
s32** plDataCommon;

void plLoadCommon(void) {
    s32** data;
    lbLoadArchive(0, "PlData.dat", &data, "plDataCommon", 0);
    plDataCommon = data;
    plCommonParam = *data;
}

s32 plIsKO(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return RiderGObj_IsKO(p->rider_gobj);
}

s32 plCheckIsWalking(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return RiderGObj_CheckIsWalking(p->rider_gobj);
}

s32 plIsAdhered(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    if (p->machine_gobj != NULL) {
        return MachineGObj_IsAdhered(p->machine_gobj);
    }
    return 0;
}

void plSetAirGliderDist(s32 i, f32 air_glider_dist) {
    PlayerData* p = &var_plPlayers[i];
    p->air_glider_dist = air_glider_dist;
}

void plSetPointStrikeScore(s32 i, s32 point_strike_score) {
    PlayerData* p = &var_plPlayers[i];
    p->point_strike_score = point_strike_score;
}

void fn_plSetHighJumpScore(s32 i, s32 v) {
    PlayerData* p = &var_plPlayers[i];
    p->var_high_jump_score = v;
}

s32 plGetPointStrikeScore(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->point_strike_score;
}

s32 plIsChargeMax(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    if (p->machine_gobj != NULL) {
        return MachineGObj_IsChargeMax(p->machine_gobj);
    }
    return 0;
}

s32 plIsChargeNone(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    if (p->machine_gobj != NULL) {
        return MachineGObj_IsChargeNone(p->machine_gobj);
    }
    return 0;
}

void plStartRunAmok(s32 i, s32 a) {
    PlayerData* p = &var_plPlayers[i];
    p->c1 = 1;
    if (p->machine_gobj != NULL) {
        MachineGObj_StartRunAmok(p->machine_gobj, a);
    } else {
        RiderGObj_StartRunAmok(p->rider_gobj, a);
    }
}

void plEndRunAmok(s32 i) {
    var_plPlayers[i].c1 = 0;
}

u32 plIsRunAmok(s32 i) {
    return var_plPlayers[i].c1;
}

void plSetIsBoss(s32 i) {
    var_plPlayers[i].is_boss = 1;
}

s32 plGetRiderKONum(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->rider_ko_num;
}

void plSetRiderKONum(s32 i, s32 rider_ko_num) {
    PlayerData* p = &var_plPlayers[i];
    p->rider_ko_num = rider_ko_num;
}

void plEnterLegendaryAssembly(s32 i, s32 kind) {
    PlayerData* pd = &var_plPlayers[i];
    if (kind == 0) {
        pd->dragoon_bits = 0;
    } else {
        pd->hydra_bits = 0;
    }
    if (pd->rider_gobj != NULL) {
        Rider_EnterLegendaryAssembly(pd->rider_gobj, kind);
    }
}

void plExitLegendaryAssembly(s32 i) {
    PlayerData* pd = &var_plPlayers[i];
    struct HSD_GObj* p = pd->rider_gobj;
    if (p != NULL) {
        Rider_ExitLegendaryAssembly(p);
    }
}

void fn_plAddHitIcon(s32 idx, s32 b) {
    fn_Game_AddHitIcon(idx, b);
}

void fn_plCreateHitRiderIcon(s32 a, s32 b, s32 c) {
    Game_CreateHitRiderIcon(a, b, c);
}

void plSetCpuLevel(int i, s32 cpu_level) {
    PlayerData* p = &var_plPlayers[i];
    p->cpu_level = cpu_level;
}

s32 plGetCpuLevel(s32 i) {
    PlayerData* p = &var_plPlayers[i];
    return p->cpu_level;
}

void plInitCpuWork(int i) {
    PlayerData* p = &var_plPlayers[i];
    fn_cpInitPlayerWork(i, p->cpu_level);
}

void plEndAnim(s32 i) {
    PlayerData* pd = &var_plPlayers[i];
    if (pd->rider_gobj != NULL) {
        RiderGObj_SetMotionToEnd(pd->rider_gobj);
    }
    if (pd->machine_gobj != NULL) {
        MachineGObj_SetMotionToEnd(pd->machine_gobj);
    }
}

void plStartFinishEffect(s32 i) {
    PlayerData* pd = &var_plPlayers[i];
    struct HSD_GObj* p = pd->machine_gobj;
    if (p != NULL) {
        fn_MachineGObj_StartFinishEffect(p);
    }
}

void plStartBreakShake(s32 i) {
    PlayerData* pd = &var_plPlayers[i];
    struct HSD_GObj* p = pd->rider_gobj;
    if (p != NULL) {
        fn_RiderGObj_StartBreakShake(p);
    }
}
