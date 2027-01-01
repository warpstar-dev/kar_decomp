#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/plclearchecker.h"
#include "game/gmracecommon.h"
#include "game/plstats.h"

static void addRandomStatBonus(s32 i) {
    GmCitySettings* g = &gmGetGlobalP()->city;
    GmGameParams* cfg = gmGetDataAll()->game_params;
    PlBlk24 v;
    s32 k;
    f32 amt;
    f32 rem;
    f32 r;

    if (plGetMachineGObj(i) == 0) {
        return;
    }
    plGetStatBonus(i, &v);
    k = plGetCpuLevel(i);
    if (k == -1) {
        return;
    }
    amt = g->cpu_stat_pool[i];
    if (amt >= 1.0f) {
        amt = cfg->ct_cpu_stat_rate[k] * HSD_Randf();
    }
    rem = amt;
    while (rem >= 1.0f) {
        k = HSD_Randi(9);
        r = HSD_Randf();
        rem -= r;
        v.a[k] += r;
    }
    if (rem >= 0.0f) {
        v.a[HSD_Randi(9)] += rem;
    }
    g->cpu_stat_pool[i] -= amt;
    plSetStatBonus(i, &v);
}

static inline void loop(void) {
    GmCitySettings* g = &gmGetGlobalP()->city;
    s32 i;
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 1 && g->cpu_stat_pool[i] > 0.0f) {
            addRandomStatBonus(i);
        }
    }
}

void CityTrial_GrowCpuStats(void) {
    GmGameParams* cfg;

    gmGetGlobalP();
    cfg = gmGetDataAll()->game_params;
    if (gmGetRaceTimer() % cfg->ct_cpu_stat_interval == 0) {
        loop();
    }
}
