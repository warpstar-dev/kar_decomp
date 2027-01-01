#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gryakulib.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/flagbits.h"
#include "game/machine.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "game/itwork.h"
#include "game/mnmenu.h"
#include "game/greventgenerator.h"
#include "game/grlib.h"
#include "game/emwork.h"
#include "game/stage.h"
#include "game/plclearcheckerlib.h"
#include "game/cpdata.h"
#include "game/vcwork.h"
#include "game/hitcoll.h"
#include "game/rider.h"
#include "game/pltrick.h"

/* the three copy ability sequences plRecordCopyAbility looks for in the last six abilities (11 ends a sequence) */
s32 plCopySequenceTable[3][6] = {
    { 0, 8, 2, 11, 11, 11 },
    { 1, 6, 0, 11, 11, 11 },
    { 4, 0, 4, 0, 11, 11 },
};

PlKoMachinePair plKoMachinePairTable[10] = {
    { 23, 1 },
    { 21, 0 },
    { 11, 21 },
    { 0, 11 },
    { 7, 12 },
    { 6, 7 },
    { 10, 6 },
    { 12, 10 },
    { 8, 4 },
    { 4, 8 },
};

void (*plUpdateStateFuncTable[9])(s32) = {
    plUpdateLapSpeed, NULL, NULL, NULL, NULL, NULL, NULL, plUpdateFerrisWheel, NULL,
};

s32 plGetAllWalkingFrames(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x53, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->all_walking_frames;
}

s32 plGetMaxCannonNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x5d, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->max_cannon_num;
}

static inline s32 countA(void) {
    s32 i;
    s32 n = 0;
    for (i = 0; i < 4; i++) {
        if (plGetPKind(i) != 4 && plCheckIsWalking(i) != 0) {
            n++;
        }
    }
    return n;
}

static inline u32 countB(void) {
    s32 i;
    u32 n = 0;
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) != 4 && plIsMachineInCannon(i) == 1) {
            n++;
        }
    }
    return n;
}

void plUpdateWalkAndCannonStats(void) {
    s32 cnt;
    s32 i;
    PlState* pd;
    u32 cnt2;
    s32 j;
    s32 n;

    n = gmGetPlayerNum();
    if (n > 1) {
        cnt = countA();
        for (i = 0; i < 4; i++) {
            if (plGetPKind(i) != 4) {
                pd = plclearchecker_GetPlayerState(i);
                if (cnt != 0) {
                    pd->walking_frames++;
                } else {
                    pd->walking_frames = 0;
                }
                if (cnt == n) {
                    if (pd->all_walking_frames == -1 || pd->all_walking_frames > pd->walking_frames) {
                        pd->all_walking_frames = pd->walking_frames;
                    }
                }
            }
        }
        cnt2 = countB();
        for (j = 0; j < 5; j++) {
            if (plGetPKind(j) != 4) {
                pd = plclearchecker_GetPlayerState(j);
                if (pd->max_cannon_num < cnt2) {
                    pd->max_cannon_num = cnt2;
                }
            }
        }
    }
}

s32 plGetGoalSpin(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0xb5, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->goal_spin;
}

s32 plGetGoalDamaged(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0xbe, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->goal_damaged;
}

s32 plGetGoalAirborne(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0xc7, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->goal_airborne;
}

s32 plGetTimeUpRail(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0xd0, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->timeup_rail;
}

s32 plGetTimeUpWalking(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0xd9, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->timeup_walking;
}

s32 plGetGoalSleep(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0xe2, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->goal_sleep;
}

s32 plGetGoalFire(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0xeb, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->goal_fire;
}

s32 plGetGoalNeedle(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0xf4, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->goal_needle;
}

s32 plGetGoalWing(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0xfd, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->goal_wing;
}

u32 plGetSwordSwingNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x106, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->sword_swing_num;
}

u32 plGetTornadoDefeatNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x118, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->tornado_defeat_num;
}

u32 plGetInvisibleBallNumRace(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x121, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->invisible_ball_num_race;
}

s32 plGetFinalLapGain(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x12a, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->final_lap_gain;
}

static inline s32 chkA(s32 player) {
    HSD_GObj* v;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x134, "player < Gm_Player_NumMax");
    }
    v = plGetMachineGObj(player);
    if (Machine_IsMachineGObj(v) != 0) {
        return MachineGObj_IsInputQuickSpin(v);
    }
    return 0;
}

static inline s32 chkB(s32 player) {
    HSD_GObj* v;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x143, "player < Gm_Player_NumMax");
    }
    v = plGetMachineGObj(player);
    if (Machine_IsMachineGObj(v) != 0) {
        return MachineGObj_GetGroundOrAir(v);
    }
    return 0;
}

void plclearcheckerlib_SetGoalFlags(s32 player) {
    PlState* pd = plclearchecker_GetPlayerState(player);
    HitAtkRec* t;
    s32 k;
    if (chkA(player)) {
        pd->goal_spin = 1;
    }
    if (chkB(player) == 1) {
        pd->goal_airborne = 1;
    }
    t = plTrickGetAtkRec(player);
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x153, "player < Gm_Player_NumMax");
    }
    if ((u32)t->id.b.lo == 3) {
        pd->goal_damaged = 1;
    }
    k = plGetCopyKind(player);
    if (k == 2) {
        pd->goal_sleep = 1;
    }
    if (k == 0) {
        pd->goal_fire = 1;
    }
    if (k == 6) {
        pd->goal_needle = 1;
    }
    if (k == 10) {
        pd->goal_wing = 1;
    }
    pd->final_lap_gain = pd->prev_lap_rank - pd->lap_rank;
    pd->finished = 1;
}

static inline s32 check(HSD_GObj* v) {
    if (Machine_IsNonNullMachineGObj(v) != 0 && vcGObjGetAtkRec(v)->id.b.rail) {
        return 1;
    }
    return 0;
}

void plclearcheckerlib_SetTimeUpFlags(s32 player) {
    PlState* pd = plclearchecker_GetPlayerState(player);
    HSD_GObj* v = plGetMachineGObj(player);
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x161, "player < Gm_Player_NumMax");
    }
    if (check(v)) {
        pd->timeup_rail = 1;
    }
    if (plCheckIsWalking(player)) {
        pd->timeup_walking = 1;
    }
}

s32 plGetFastLap(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x1b4, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->fast_lap;
}

s32 plGetLapDigitsMatch(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x1bd, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->lap_digits_match;
}

s32 plGetMaxNoWheelLaps(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x1c7, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->max_no_wheel_laps;
}

void plRecordLapEnd(s32 i) {
    PlState* pd;
    s32 x;
    s32 t;
    if (i != 5) {
        pd = plclearchecker_GetPlayerState(i);
        if (!pd->finished) {
            switch (stGetGroundId(gmGetCurrentStageKind())) {
            case 0:
                if (pd->lap_speed_ok) {
                    pd->fast_lap = 1;
                }
                break;
            case 7:
                if (!pd->wheel_ride) {
                    pd->no_wheel_laps++;
                } else {
                    pd->no_wheel_laps = 0;
                }
                if (pd->max_no_wheel_laps < pd->no_wheel_laps) {
                    pd->max_no_wheel_laps = pd->no_wheel_laps;
                }
                break;
            }
            pd->prev_lap_rank = pd->lap_rank;
            pd->lap_rank = gmGetRaceRank(i);
            t = gmGetRaceLastLapTime(i) % 60;
            x = 99.0f * t / 59.0f;
            if (x / 10 == x % 10) {
                pd->lap_digits_match = 1;
            }
        }
    }
}

void plRecordLapStart(s32 i) {
    PlState* pd;
    s32 k;
    if (gmGetRaceGoal(i) == 0 && i != 5) {
        pd = plclearchecker_GetPlayerState(i);
        k = stGetGroundId(gmGetCurrentStageKind());
        if (k == 0) {
            pd->lap_speed_ok = 1;
        } else if (k == 7) {
            pd->wheel_ride = 0;
        }
    }
}

s32 plGetRivalHitNum(s32 player, s32 k) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x23f, "player < Gm_Player_NumMax");
    }
    if (k < 0x1B) {
        return plGetState(player)->rival_hit.c[k];
    }
    return 0;
}

s32 plGetEnemyDefeatNum(s32 player, s32 k) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x256, "player < Gm_Player_NumMax");
    }
    if (k < 0x1B) {
        return plGetState(player)->enemy_defeat.c[k];
    }
    return 0;
}

s32 plGetEnemyDefeatTotal(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x26d, "player < Gm_Player_NumMax");
    }
    return plGetState(player)->enemy_defeat.n;
}

u32 plGetEarlyRivalHit(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x2ac, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->early_rival_hit;
}

s32 plGetDamagedRivalNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x2b6, "player < Gm_Player_NumMax");
    }
    return plCountDamagedRivals(player);
}

void plRecordRivalHit(s32 i, s32 j) {
    PlState* p;
    if (i < 5 && j < 5 && i != j) {
        p = plclearchecker_GetPlayerState(i);
        if (p->early_hit_timer != 0) {
            p->early_rival_hit = 1;
        }
    }
}

void plIncrementSwordSwingNum(s32 i) {
    PlState* p;
    if (i < 5) {
        p = plclearchecker_GetPlayerState(i);
        if (!p->finished) {
            p->sword_swing_num++;
        }
    }
}

void plIncrementTornadoDefeatNum(s32 i) {
    PlState* p = plclearchecker_GetPlayerState(i);
    if (!p->finished) {
        p->tornado_defeat_num++;
    }
}

s32 plGetWheelCopyBomb(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x30d, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->wheel_copy.b.bomb;
}

s32 plGetWheelCopySleep(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x316, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->wheel_copy.b.sleep;
}

static inline s32 match(s32* hist, s32* tbl) {
    s32 j;
    s32 m = 0;
    for (j = 0; j < 6; j++) {
        if (hist[j] == tbl[m]) {
            m++;
        } else if (tbl[m] != 11) {
            m = 0;
        }
    }
    return m;
}

void plRecordCopyAbility(s32 i, s32 v) {
    PlState* p;
    s32 j;
    s32 m;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        if (p->copy_hist.n == 6) {
            for (j = 0; j < p->copy_hist.n - 1; j++) {
                p->copy_history[j] = p->copy_history[j + 1];
            }
            p->copy_history[p->copy_hist.n - 1] = v;
        } else {
            p->copy_history[p->copy_hist.n] = v;
            p->copy_hist.n++;
        }
        if (plCopySequenceTable[0][match(p->copy_history, plCopySequenceTable[0])] == 11) {
            p->copy_hist.a = 1;
        }
        if (plCopySequenceTable[1][match(p->copy_history, plCopySequenceTable[1])] == 11) {
            p->copy_hist.b = 1;
        }
        if (plCopySequenceTable[2][match(p->copy_history, plCopySequenceTable[2])] == 11) {
            p->copy_hist.c = 1;
        }
        p->copy_num[v]++;
        if (!p->finished && v == 2) {
            p->sleep_copy_num_race++;
        }
    }
}

void plRecordWheelCopy(s32 i, s32 b) {
    PlState* p;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        p->wheel_copy.h |= 1 << (15 - b);
    }
}

static inline s32 get(s32 player, s32 item_kind) {
    if (item_kind >= It_Kind_Terminate) {
        __assert("plclearcheckerlib.c", 0x46a, "item_kind < It_Kind_Terminate");
    }
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x46b, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->item_collect_num[item_kind];
}

static inline s32 getOnMachineNum(s32 player, s32 type) {
    if (type >= Vc_Type_All_Max) {
        __assert("plclearcheckerlib.c", 0x368, "type < Vc_Type_All_Max");
    }
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x369, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->get_on_machine_num[type];
}

u32 plGetGetOnMachineNum(s32 player) {
    s32 sum = 0;
    s32 k;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x38e, "player < Gm_Player_NumMax");
    }
    for (k = 0; k < 0x1a; k++) {
        if (k < 0x13) {
            sum += getOnMachineNum(player, k);
        } else {
            sum += getOnMachineNum(player, k);
        }
    }
    return sum;
}

static inline s32 koNum(s32 player, s32 type) {
    if (type >= Vc_Type_All_Max) {
        __assert("plclearcheckerlib.c", 0x374, "type < Vc_Type_All_Max");
    }
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x375, "player < Gm_Player_NumMax");
    }
    return ((s32*)plclearchecker_GetPlayerState(player))[type + 0xf9];
}

s32 plGetKONum(s32 player) {
    s32 sum = 0;
    s32 k;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x3a1, "player < Gm_Player_NumMax");
    }
    for (k = 0; k < 0x1a; k++) {
        if (k < 0x13) {
            sum += koNum(player, k);
        } else {
            sum += koNum(player, k);
        }
    }
    return sum;
}

u16 plGetKOMachinePairBit(s32 player, s32 b) {
    PlState* p = plclearchecker_GetPlayerState(player);
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x3d0, "player < Gm_Player_NumMax");
    }
    return p->ko_machine_pair_bits & (1 << (15 - b));
}

s32 plGetCPUKONum(s32 player) {
    PlState* p = plclearchecker_GetPlayerState(player);
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x3dd, "player < Gm_Player_NumMax");
    }
    return p->cpu_ko_num;
}

s32 plGetFireworkKONum(s32 player) {
    PlState* p = plclearchecker_GetPlayerState(player);
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x3e8, "player < Gm_Player_NumMax");
    }
    return p->firework_ko_num;
}

s32 plGetGoldSpikeKONum(s32 player) {
    PlState* p = plclearchecker_GetPlayerState(player);
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x3f3, "player < Gm_Player_NumMax");
    }
    return p->gold_spike_ko_num;
}

s32 plGetSensorBombKONum(s32 player) {
    PlState* p = plclearchecker_GetPlayerState(player);
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x3fe, "player < Gm_Player_NumMax");
    }
    return p->sensor_bomb_ko_num;
}

s32 plGetBossKOTime(s32 player) {
    PlState* p = plclearchecker_GetPlayerState(player);
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x409, "player < Gm_Player_NumMax");
    }
    return p->boss_ko_time;
}

void plIncrementGetOnMachineNum(s32 i, HSD_GObj* x) {
    s32 bike = MachineGObj_GetKind(x);
    s32 id = MachineGObj_GetMachineKind(x);
    s32 k;
    k = id + 0x13;
    if (bike == 0) {
        k = id;
    }
    if (i != 5) {
        plclearchecker_GetPlayerState(i);
        plclearchecker_GetPlayerState(i)->get_on_machine_num[k]++;
    }
}

static inline s32 idx(s32 bike, s32 id) {
    s32 r = id + 0x13;
    if (bike == 0) {
        r = id;
    }
    return r;
}

void plRecordKO(s32 i, HitAtkRec* obj, s32 c, s32 d) {
    s32 o = obj->port; /* obj: the victim machine's atk_rec (vcdamage.c) */
    s32 bike;
    PlState* p;
    s32 k;
    s32 j;
    s32 kind;
    s32 m;
    k = d + 0x13;
    if (c == 0) {
        k = d;
    }
    if (i != o) {
        if (i < 5) {
            p = plclearchecker_GetPlayerState(i);
            p->death_num[k]++;
        }
        if (o < 5) {
            p = plclearchecker_GetPlayerState(o);
            kind = obj->last_attacker.b.kind;
            bike = plGetIsBike(o);
            m = plGetMachineKind(o);
            j = idx(bike, m);
            p->ko_num[k]++;
            {
                s32 n;
                for (n = 0; n < 10; n++) {
                    if (k == plKoMachinePairTable[n].victim_machine && j == plKoMachinePairTable[n].attacker_machine) {
                        p->ko_machine_pair_bits |= 1 << (15 - n);
                    }
                }
            }
            if (i < 5) {
                if (plGetPKind(i) == 1) {
                    p->cpu_ko_num++;
                }
                if (i == 4 && p->boss_ko_time == 0) {
                    p->boss_ko_time = gmGetPlayTime();
                }
                if (kind == 0x11) {
                    p->firework_ko_num++;
                }
                if (kind == 0x13) {
                    p->gold_spike_ko_num++;
                }
                if (kind == 0x12) {
                    p->sensor_bomb_ko_num++;
                }
            }
        }
    }
}

s32 plGetItemCollectNum(s32 i, s32 k) {
    return get(i, k);
}

s32 plGetItemCollectTotal(s32 i) {
    s32 sum = 0;
    s32 k;
    for (k = 3; k < 0x44; k++) {
        sum += get(i, k);
    }
    return sum;
}

s32 plGetBoxCollectTotal(s32 i) {
    s32 sum = 0;
    s32 k;
    for (k = 0; k < 3; k++) {
        sum += get(i, k);
    }
    return sum;
}

u32 plGetTacItemNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x4a8, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->tac_item_num;
}

u32 plGetEarlyItemNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x4b1, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->early_item_num;
}

void plIncrementBoxCollectNum(s32 i, s32 k) {
    PlState* p;
    if (i < 5 && k != -1 && k <= 2) {
        p = plclearchecker_GetPlayerState(i);
        p->item_collect_num[k]++;
    }
}

void plDecrementItemCollectNum(s32 i, s32 k) {
    PlState* p;
    if (i < 5 && i < 5 && k != -1) {
        p = plclearchecker_GetPlayerState(i);
        p->item_collect_num[k]--;
        if (k > 2 && p->early_item_timer != 0) {
            p->early_item_num--;
        }
    }
}

void plIncrementItemCollectNum(s32 i, s32 k, s32 m) {
    PlState* p;
    if (i < 5 && i < 5 && k != -1) {
        p = plclearchecker_GetPlayerState(i);
        p->item_collect_num[k]++;
        if (m == 4) {
            p->tac_item_num++;
        }
        if (k > 2 && p->early_item_timer != 0) {
            p->early_item_num++;
        }
    }
}

void plRecordRiderDamage(s32 i, f32 rider_damage_max, f32 b) {
    PlState* p;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        p->rider_damage_total += b;
        if (p->rider_damage_max < rider_damage_max) {
            p->rider_damage_max = rider_damage_max;
        }
    }
}

u32 plGetYakuBreakNumKind(s32 player, s32 k) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x54a, "player < Gm_Player_NumMax");
    }
    if (k < 0x15 || k >= 0x29) {
        return 0;
    }
    return plclearchecker_GetPlayerState(player)->yaku_break_num_kind[k - 0x15];
}

u32 plCheckAllCoralBroken(s32 player) {
    u32 v;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x559, "player < Gm_Player_NumMax");
    }
    v = plclearchecker_GetPlayerState(player)->yaku_break_num_kind[3];
    if (v == gryakulib_GetStageYakuNum(0x18) && v != 0) {
        return 1;
    }
    return 0;
}

s32 plGetFastestPillarBreakTime(s32 player) {
    PlState* p;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x56d, "player < Gm_Player_NumMax");
    }
    p = plclearchecker_GetPlayerState(player);
    if (p->yaku_break_num_kind[19] != 0) {
        return p->pillar_break_time;
    }
    return -1;
}

u32 plGetUsedRecoveryZone(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x57d, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->used_recovery_zone;
}

u32 plGetCastleChamber(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x587, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->castle_chamber;
}

void plIncrementYakuBreakNumKind(s32 i, s32 k) {
    PlState* p;
    u32 t;
    if (!(k >= 0x15 && k < 0x29)) {
        return;
    }
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        if (!p->finished) {
            p->yaku_break_num_kind[k - 0x15]++;
            if (gmGetCurrentMajor() == 6) {
                cpCheerYakuBreak(i, k);
                if (k == 0x28 && CityEvent_GetActiveKind() == 3) {
                    t = CityEvent_GetActiveElapsedFrames();
                    if (p->pillar_break_time == 0 || p->pillar_break_time > t) {
                        p->pillar_break_time = t;
                    }
                    plStartBreakShake(i);
                }
            }
        }
    }
}

void plSetUsedRecoveryZone(s32 i) {
    PlState* p;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        p->used_recovery_zone = 1;
        cpCheerRecoveryZone(i);
    }
}

void plSetCastleChamber(s32 i) {
    PlState* p;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        p->castle_chamber = 1;
    }
}

s32 plGetRailBit(s32 player, s32 k) {
    PlState* p;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x5d4, "player < Gm_Player_NumMax");
    }
    p = plclearchecker_GetPlayerState(player);
    return (p->rail_bits[k / 8] >> (k % 8)) & 1;
}

s32 plCheckAllRails(s32 player) {
    u8* p;
    s32 r = 1;
    u8* t;
    s32 j;
    s32 k;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x5d4, "player < Gm_Player_NumMax");
    }
    p = plclearchecker_GetPlayerState(player)->rail_bits;
    t = grGetHeat2RailBits();
    for (j = 0; j < 13; j++) {
        if (*t != 0) {
            for (k = 0; k < 8; k++) {
                if ((*t & (1 << k)) && !(*p & (1 << k))) {
                    r = 0;
                }
            }
        }
        t++;
        p++;
    }
    return r;
}

s32 plGetCraterRail(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x615, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->crater_rail;
}

s32 plCheckAllLifts(s32 player) {
    u8* p;
    s32 r = 1;
    u8* t;
    s32 j;
    s32 k;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x5e0, "player < Gm_Player_NumMax");
    }
    p = plclearchecker_GetPlayerState(player)->lift_bits;
    t = grGetHeat2LiftBits();
    for (j = 0; j < 63; j++) {
        if (*t != 0) {
            for (k = 0; k < 8; k++) {
                if ((*t & (1 << k)) && !(*p & (1 << k))) {
                    r = 0;
                }
            }
        }
        t++;
        p++;
    }
    return r;
}

s32 plGetPlainsHoleNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x63b, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->plains_hole_num;
}

s32 plGetLiftNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x645, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->lift_num;
}

void plRecordRail(s32 i, s32 k) {
    s32 g;
    PlState* p;
    if (i != 5) {
        g = stGetGroundId(gmGetCurrentStageKind());
        p = plclearchecker_GetPlayerState(i);
        p->rail_bits[k / 8] |= 1 << (k % 8);
        if (g == 9) {
            if ((grGetCraterRailBits()[k / 8] >> (k % 8)) & 1) {
                p->crater_rail = 1;
            }
            if (CityEvent_GetActiveKind() == 6 && ((grGetStationFireRailBits()[k / 8] >> (k % 8)) & 1)) {
                cpCheerStationFireRail(i);
            }
        }
    }
}

void plRecordLift(s32 i, s32 k) {
    s32 g;
    PlState* p;
    if (i != 5) {
        g = stGetGroundId(gmGetCurrentStageKind());
        p = plclearchecker_GetPlayerState(i);
        p->lift_bits[k / 8] |= 1 << (k % 8);
        if (g == 9) {
            if ((grGetLiftBits()[k / 8] >> (k % 8)) & 1) {
                p->lift_num++;
            }
            if ((grGetPlainsHoleBits()[k / 8] >> (k % 8)) & 1) {
                p->plains_hole_num++;
                cpCheerPlainsHole(i);
            }
            if ((grGetDoyoLiftBits()[k / 8] >> (k % 8)) & 1) {
                cpCheerDoyoLift(i);
            }
            if ((grGetKanseiLiftBits()[k / 8] >> (k % 8)) & 1) {
                cpCheerKanseiLift(i);
            }
        }
    }
}

s32 plGetSwallowNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x69b, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->swallow_num;
}

u32 plGetSwallowNumRace(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x6a4, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->swallow_num_race;
}

s32 plGetSwallowNumKind(s32 player, s32 k) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x6b6, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->swallow_num_kind[k];
}

s32 plGetMaxNoCopySwallowStreak(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x6bf, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->max_nocopy_swallow_streak;
}

u32 plGetSkyRingNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x6e3, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->sky_ring_num;
}

u32 plGetCopyWheelZoneNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x6ec, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->copy_wheel_zone_num;
}

u32 plGetSpinPanelNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x6f5, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->spin_panel_num;
}

u32 plGetSkyGarden(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x707, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->sky_garden;
}

u32 plGetYakuBreakNumTotal(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x710, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->yaku_break_num_total;
}

s32 plGetFallDeathNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x719, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->fall_death_num;
}

u32 plGetDownforceZoneNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x722, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->downforce_zone_num;
}

u32 plGetGotWallStuck(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x72b, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->got_wall_stuck;
}

u32 plGetDragonBumped(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x734, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->dragon_bumped;
}

u32 plGetDynaBladeTrampled(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x73f, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->dyna_blade_trampled;
}

u32 plGetDynaBladeDamaged(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x74c, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->dyna_blade_damaged;
}

s32 plGetWaterwheelNum(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x757, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->waterwheel_num;
}

s32 plGetHydraAssembled(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x760, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->hydra_assembled;
}

s32 plGetDragoonAssembled(s32 player) {
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x769, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->dragoon_assembled;
}

void plRecordEnemySwallow(s32 i, HSD_GObj* o) {
    HSD_GObj* v;
    PlState* p;
    s32 n;
    if (fn_EnemyGObj_IsCountedKind(o) != 0 && i != 5) {
        v = plGetMachineGObj(i);
        p = plclearchecker_GetPlayerState(i);
        n = Enemy_GetKind(o);
        p->swallow_num++;
        if (!p->finished) {
            p->swallow_num_race++;
            if (n < 0x48) {
                p->swallow_num_kind[n]++;
            }
            if (Enemy_GetCopyKind(o) == -1) {
                p->nocopy_swallow_streak++;
                if ((u32)p->max_nocopy_swallow_streak < (u32)p->nocopy_swallow_streak) {
                    p->max_nocopy_swallow_streak = p->nocopy_swallow_streak;
                }
            } else {
                p->nocopy_swallow_streak = 0;
            }
        }
        if (Machine_IsNonNullMachineGObj(v) != 0 && vcGObjGetAtkRec(v)->id.b.rail) {
            p->swallow_num_rail++;
        }
    }
}

void plIncrementBumpNum(s32 i) {
    if (i != 5) {
        plclearchecker_GetPlayerState(i)->bump_num++;
    }
}

void plIncrementDashPanelNum(s32 i) {
    if (i != 5) {
        plclearchecker_GetPlayerState(i)->dash_panel_num++;
    }
}

void plRecordDashZone(s32 i, s32 id) {
    PlState* p;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        p->dash_zone_num++;
        if (grIsDashRingZone(id) == 1) {
            p->sky_ring_num++;
        }
    }
}

void plSetSkyGarden(s32 i) {
    PlState* p;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        p->sky_garden = 1;
    }
}

void plIncrementCopyWheelZoneNum(s32 i) {
    if (i != 5) {
        plclearchecker_GetPlayerState(i)->copy_wheel_zone_num++;
    }
}

void plIncrementSpinPanelNum(s32 i) {
    if (i != 5 && !plclearchecker_GetPlayerState(i)->finished) {
        plclearchecker_GetPlayerState(i)->spin_panel_num++;
    }
}

void plIncrementInvisibleBallNum(s32 i) {
    PlState* p;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        p->invisible_ball_num++;
        if (!p->finished) {
            p->invisible_ball_num_race++;
        }
    }
}

void plIncrementYakuBreakNumTotal(s32 i) {
    if (i != 5) {
        plclearchecker_GetPlayerState(i)->yaku_break_num_total++;
    }
}

void plIncrementFallDeathNum(s32 i) {
    if (i != 5) {
        plclearchecker_GetPlayerState(i)->fall_death_num++;
    }
}

void plIncrementDownforceZoneNum(s32 i) {
    if (i != 5) {
        plclearchecker_GetPlayerState(i)->downforce_zone_num++;
    }
}

void plSetGotWallStuck(s32 i) {
    if (i != 5 && !plclearchecker_GetPlayerState(i)->finished) {
        plclearchecker_GetPlayerState(i)->got_wall_stuck = 1;
    }
}

void plSetDragonBumped(s32 i) {
    if (i != 5) {
        plclearchecker_GetPlayerState(i)->dragon_bumped = 1;
    }
}

void plSetDynaBladeTrampled(s32 i) {
    if (i != 5) {
        plclearchecker_GetPlayerState(i)->dyna_blade_trampled = 1;
    }
}

void plSetDynaBladeDamaged(s32 i) {
    PlState* p;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        p->dyna_blade_damaged = 1;
    }
}

void plMarkLegendaryMachineAssembled(s32 i, s32 k) {
    PlState* p;
    if (i != 5) {
        p = plclearchecker_GetPlayerState(i);
        if (k == 0) {
            p->dragoon_assembled = 1;
        } else if (k == 1) {
            p->hydra_assembled = 1;
        }
    }
}

static void countMoving(PlState* p, f32 b) {
    if (p->max_speed < b) {
        p->max_speed = b;
    }
    if (b) {
        p->current_time_spent_moving++;
        if (p->max_time_spent_moving < p->current_time_spent_moving) {
            p->max_time_spent_moving = p->current_time_spent_moving;
        }
    } else {
        p->current_time_spent_moving = 0;
    }
}

#pragma push
#pragma auto_inline off
static void plUpdateTimeSpent(s32 i) {
    PlState* p;
    HSD_GObj* g;
    HitAtkRec* d;
    HSD_GObj* o;

    p = plclearchecker_GetPlayerState(i);
    if (p->early_item_timer != 0) {
        p->early_item_timer = p->early_item_timer - 1;
    }
    if (p->early_hit_timer != 0) {
        p->early_hit_timer = p->early_hit_timer - 1;
    }
    g = plGetMachineGObj(i);
    if (g != NULL) {
        d = vcGObjGetAtkRec(g);
        if (PSVECMag(&((VcWork*)g->user_data)->move_delta) >= 0.02025) {
            if (MachineGObj_GetGroundOrAir(g) == 0) {
                p->total_time_spent_grounded++;
                p->current_time_spent_airborne = 0;
            } else {
                p->total_time_spent_airborne++;
                p->current_time_spent_airborne++;
                if (p->current_time_spent_airborne > p->max_time_spent_airborne) {
                    p->max_time_spent_airborne = p->current_time_spent_airborne;
                }
            }
            if (d->id.b.rail) {
                p->total_time_spent_rail++;
            }
            if (MachineGObj_IsWrongWay(g) != 0) {
                p->total_time_spent_wrong_way++;
            }
        }
    }
    o = plGetRiderGObj(i);
    if (o != NULL) {
        rdGetAtkRec(o);
    }
}
#pragma pop

void plUpdateState(s32 i) {
    s32 kind;
    s32 r;
    u32 ur;
    PlState* p;
    HitAtkRec* d;
    VcWork* ud;
    HSD_GObj* g;
    HSD_GObj* o;
    f32 a;
    f32 b;
    void (*fn)(s32);

    kind = stGetGroundId(gmGetCurrentStageKind());
    r = gmGetIntroState() == 0 || gmGetIntroState() == 4 ? 1 : 0;
    ur = r != 0;
    if (ur && plIsKO(i) == 0) {
        if (plIsFallDeath(i) == 0 && gmIsTimeAttackEnded() == 0) {
            plUpdateTimeSpent(i);
            p = plclearchecker_GetPlayerState(i);
            g = plGetMachineGObj(i);
            if (g != NULL) {
                ud = g->user_data;
                d = vcGObjGetAtkRec(g);
                a = PSVECMag(&ud->pos_delta);
                b = PSVECMag(&ud->move_delta);
                countMoving(p, b);
                if (ud->ground_or_air == 0) {
                    p->total_distance_grounded += a;
                } else {
                    p->total_distance_airborne += a;
                }
                if (d->id.b.rail) {
                    p->total_distance_rail += a;
                }
            }
            o = plGetRiderGObj(i);
            if (o != NULL) {
                rdGetAtkRec(o);
            }
            if (kind <= 8) {
                fn = plUpdateStateFuncTable[kind];
                if (fn != NULL) {
                    fn(i);
                }
            } else if (kind == 9) {
                plUpdateWaterwheel(i);
            }
        }
    }
}

s32 plGetTotalTimeSpentMoving(s32 player) {
    PlState* p;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x8eb, "player < Gm_Player_NumMax");
    }
    p = plclearchecker_GetPlayerState(player); return p->total_time_spent_grounded + p->total_time_spent_airborne;
}

s32 plGetTotalTimeSpentAirborne(s32 player) {
    u8* p;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x8f6, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->total_time_spent_airborne;
}

s32 plGetMaxTimeSpentAirborne(s32 player) {
    u8* p;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x911, "player < Gm_Player_NumMax");
    }
    return plclearchecker_GetPlayerState(player)->max_time_spent_airborne;
}

f32 plGetTotalDistance(s32 player) {
    PlState* p;
    if (player >= Gm_Player_NumMax) {
        __assert("plclearcheckerlib.c", 0x926, "player < Gm_Player_NumMax");
    }
    { f32 a; p = plclearchecker_GetPlayerState(player); a = p->total_distance_grounded; a += p->total_distance_airborne; return a; }
}

void plUpdateLapSpeed(s32 i) {
    struct HSD_GObj* g;
    Vec3 v;

    g = plGetMachineGObj(i);
    if (g != NULL) {
        MachineGObj_GetPosDelta(g, &v);
        if ((f32)(PSVECMag(&v) / 1.609344) < 0.81018513f) {
            plclearchecker_GetPlayerState(i)->lap_speed_ok = 0;
        }
    } else {
        plclearchecker_GetPlayerState(i)->lap_speed_ok = 0;
    }
}

void plUpdateFerrisWheel(s32 i) {
    HSD_GObj* g;
    PlState* p;

    g = plGetMachineGObj(i);
    p = plclearchecker_GetPlayerState(i);
    if (g != NULL && vcGObjGetAtkRec(g)->id.b.kind == 0x26 && !p->wheel_ride) {
        p->wheel_ride = 1;
    }
}

void plUpdateWaterwheel(s32 i) {
    HSD_GObj* g;
    PlState* p;

    g = plGetMachineGObj(i);
    p = plclearchecker_GetPlayerState(i);
    if (g != NULL) {
        if (vcGObjGetAtkRec(g)->id.b.kind == 0x26) {
            if (!p->wheel_ride) {
                p->wheel_ride = 1;
                p->waterwheel_num++;
            }
        } else {
            p->wheel_ride = 0;
        }
    }
}
