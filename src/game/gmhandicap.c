#include "types.h"
#include "game/gmglobal.h"
#include "game/plwork.h"
#include "game/plclearchecker.h"
#include "game/machine.h"
#include "game/rider.h"
#include "game/gmracecommon.h"

void gmApplyHandicapStats(void) {
    s32 i;
    for (i = 0; i < 5; i++) {
        if (plGetMachineGObj(i) != 0) {
            PlBlk24 v;
            ThingA94* p = &gmGetGlobalP()->options;
            v.a[0] = 0.0f;
            v.a[1] = 0.0f;
            v.a[2] = 0.0f;
            v.a[3] = 0.0f;
            v.a[4] = 0.0f;
            v.a[5] = 0.0f;
            v.a[6] = 0.0f;
            v.a[7] = 0.0f;
            v.a[8] = 0.0f;
            v.a[1] = v.a[2] = p->handicap_rate[i];
            plSetStatBonus(i, &v);
        }
    }
}

void gmSetTimeAttackAccelBonus(s32 a) {
    GmGameParams* p = gmGetDataAll()->game_params;
    struct HSD_GObj* r;
    if ((r = plGetMachineGObj(a)) != 0) {
        MachineGObj_SetAccelBonus(r, p->time_attack_accel_bonus_frames, p->time_attack_accel_bonus);
    }
}

void fn_gmGetDefaultDamageScales(f32* a, f32* b) {
    GmGameParams* p = gmGetDataAll()->game_params;
    *a = p->damage_brake_scale[2];
    *b = p->damage_scale[2];
}

void gmUpdateRaceDistGaps(void) {
    GmRaceState* p = &gmGetGlobalP()->race;
    f32 cur;
    f32 f_first;
    f32 f_best;
    s32 i;
    s32 first;
    s32 best;
    s32 min;
    s32 v;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) != 4 && p->rank[i] == 0) {
            first = i;
            break;
        }
    }
    f_first = p->dist[first];
    min = 5;
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0 && p->rank[i] < min) {
            best = i;
            min = p->rank[i];
        }
    }
    f_best = p->dist[best];
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) != 4) {
            plGetMachineGObj(i);
            v = p->rank[i];
            if (v >= 1) {
                cur = p->dist[i];
                p->dist_to_leader[i] = f_first - cur;
                if (min != 5 && plGetPKind(i) == 1 && v > min) {
                    p->dist_to_human[i] = f_best - cur;
                } else {
                    p->dist_to_human[i] = 0.0f;
                }
            } else {
                p->dist_to_leader[i] = 0.0f;
                p->dist_to_human[i] = 0.0f;
            }
        }
    }
}

static s32 lvlCount(f32* t, f32 v)
{
    s32 n = 0;
    s32 j;
    for (j = 0; j < 4; j++) {
        if (t[j] < v) n++;
    }
    return n;
}

static f32 lvlFrac(f32* t, s32 n, f32 v)
{
    f32 d;
    f32 x = v;
    if (n == 4) {
        x = 4.0f;
    } else {
        f32* p = &t[n];
        d = p[0];
        if (n == 0) {
            d = d;
        } else {
            d -= p[-1];
            x -= p[-1];
        }
        x = (f32)n + x / d;
    }
    return x;
}

static f32 bonusD8(s32 i)
{
    GmGameParams* r = gmGetDataAll()->game_params;
    f32 a = 0.0f;
    if (plGetPKind(i) == 1) {
        a = r->cpu_level_bonus[plGetCpuLevel(i)];
    }
    return a;
}

static f32 getRankWindowBonus(s32 i)
{
    GmGlobal* g = gmGetGlobalP();
    GmGameParams* r = gmGetDataAll()->game_params;
    f32 b = 0.0f;
    if ((gmGetRule() == 0 || gmGetRule() == 1) && plGetPKind(i) == 1) {
        if (g->options.rule == 0) {
            s32 x = gmGetRaceLapsDone(i);
            if (x >= g->options.rank_window_start && x < g->options.rank_window_end) {
                b = r->rank_window_bonus[plGetCpuLevel(i)];
            }
        } else {
            s32 x = gmGetPlayTime();
            if (x >= g->options.rank_window_start && x < g->options.rank_window_end) {
                b = r->rank_window_bonus[plGetCpuLevel(i)];
            }
        }
    }
    return b;
}

static void setModel5D4(s32 i, s32 n)
{
    GmGameParams* r = gmGetDataAll()->game_params;
    struct HSD_GObj* m = plGetMachineGObj(i);
    struct HSD_GObj* k = plGetRiderGObj(i);
    if (m != 0) {
        MachineGObj_SetDamageBrakeScale(m, r->damage_brake_scale[n]);
        MachineGObj_SetAccelBonus(m, r->accel_bonus_frames[n], r->accel_bonus[n]);
    }
    if (k != 0) {
        RiderGObj_SetDamageScale(k, r->damage_scale[n]);
    }
}

void gmUpdateBoostLevels(void)
{
    GmGameParams* q = gmGetDataAll()->game_params;
    s32 i;
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) != 4 && plGetMachineGObj(i) != 0) {
            GmGlobal* g = gmGetGlobalP();
            ThingA94* gs = &g->options;
            f32* t = gs->level_thresholds;
            f32 v = g->race.dist_to_leader[i];
            f32 lvl = 0.0f;
            s32 n = lvlCount(t, v);
            PlBlk24 sp;
            setModel5D4(i, n);
            sp.a[0] = 0.0f;
            sp.a[1] = 0.0f;
            sp.a[2] = 0.0f;
            sp.a[3] = 0.0f;
            sp.a[4] = 0.0f;
            sp.a[5] = 0.0f;
            sp.a[6] = 0.0f;
            sp.a[7] = 0.0f;
            sp.a[8] = 0.0f;
            if (gmGetRaceRank(i) >= 1 && plIsWrongWay(i) == 0) {
                {
                    f32 x = v;
                    if (n == 4) {
                        x = 4.0f;
                    } else {
                        f32* p = &t[n];
                        f32 d = p[0];
                        if (n == 0) {
                            d = d;
                        } else {
                            d -= p[-1];
                            x -= p[-1];
                        }
                        x = (f32)n + x / d;
                    }
                    lvl = x;
                }
                if (plGetPKind(i) == 1) {
                    f32 w = g->race.dist_to_human[i];
                    f32* t2 = q->human_gap_thresholds;
                    f32 x = lvlFrac(t2, lvlCount(t2, w), w);
                    lvl += x * q->human_gap_bonus[plGetCpuLevel(i)];
                }
            }
            lvl += gs->handicap_rate[i];
            lvl += bonusD8(i);
            lvl += getRankWindowBonus(i);
            sp.a[1] = sp.a[2] = lvl;
            plSetStatBonus(i, &sp);
        }
    }
}

void gmTickBoostLevels(void) {
    GmGameParams* p = gmGetDataAll()->game_params;
    if (gmGetBoost() != 0 && gmGetRaceTimer() % p->level_interval == 0) {
        gmUpdateBoostLevels();
    }
}
