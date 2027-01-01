#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/plclearchecker.h"
#include "game/gmracecommon.h"
#include "game/machine.h"

extern const f32 STRUCT_FLOAT_COUNT_1805DE898;
void gmInitDededeStats(void)
{
    PlBlk24 v;
    GmGlobal* g3;
    f32 sum;
    s32 cnt;
    f32 r;
    s32 i;
    GmGlobal* g;
    GmGlobal* g2;
    PlBlk24 w;
    u32 j;
    s8 lv;
    GmGameParams* cfg;
    s32 k;

    g = gmGetGlobalP();
    cfg = gmGetDataAll()->game_params;
    if ((u32)plGetMachineGObj(4) == 0) {
        return;
    }
    plGetAllStats(4, &v);
    g->stadium.stats = v;
    lv = gmGetPlayerNum();
    v.a[6] = lv * cfg->dedede_stat6_scale;
    v.a[7] = lv * cfg->dedede_stat7_scale;
    v.a[8] = lv * cfg->dedede_stat8_scale;
    g2 = gmGetGlobalP();
    cnt = sum = i = 0;
    for (; i < 5; i++) {
        if (i == 4) {
            continue;
        }
        if (plGetPKind(i) == 4) {
            continue;
        }
        plGetAllStats(i, &w);
        cnt++;
        for (j = 0; j < 9; j++) {
            sum += w.a[j] - g2->stadium.var_stat_ofs;
        }
    }
    if (sum && cnt != 0) {
        sum /= cnt;
    }
    while (sum >= STRUCT_FLOAT_COUNT_1805DE898) {
        k = HSD_Randi(9);
        r = HSD_Randf();
        sum -= r;
        v.a[k] += r;
    }
    if (sum >= 0.0f) {
        v.a[HSD_Randi(9)] += sum;
    }
    g3 = gmGetGlobalP();
    g3->stadium.dedede_hp_start = gmGetDededeHp();
    g3->stadium.player_hp_start = gmGetPlayersHpTotal();
    g3->stadium.hp_ratio_gap = 0.0f;
    plSetStatBonus(4, &v);
    g->stadium.stats = v;
}
/* POOL: this file's pool is 0.0f, pad, the int-to-float magic 0x4330000080000000, 1.0f. mwcc creates the magic while
 * generating gmInitDededeStats, after the function's literals, so a literal 1.0f in the while compare is pooled before it
 * (also with a `one` local). The compare reads this word by name and the 1.0f defined here lands after the magic. */
__declspec(section ".sdata2") const f32 STRUCT_FLOAT_COUNT_1805DE898 = 1.0f;
/* END POOL */

f32 gmGetDededeHp(void) {
    f32 v = 0.0f;
    struct HSD_GObj* g;
    if ((g = plGetMachineGObj(4)) != NULL) {
        v = MachineGObj_GetHp(g);
    }
    return v;
}

f32 gmGetPlayersHpTotal(void) {
    f32 v = 0.0f;
    s32 i;
    struct HSD_GObj* g;
    for (i = 0; i < 5; i++) {
        if (i != 4 && plGetPKind(i) != 4 && (g = plGetMachineGObj(i)) != NULL) {
            v += MachineGObj_GetHp(g);
        }
    }
    return v;
}

static inline void applyParams(f32 d) {
    PlBlk24 p = gmGetGlobalP()->stadium.stats;
    if ((u32)plGetMachineGObj(4) != 0) {
        s32 i;
        for (i = 0; i < 8; i++) {
            p.a[i] += d;
        }
        plSetStatBonus(4, &p);
    }
}

static inline f32 getCpuR(GmStadiumState* g) { return gmGetDededeHp() / g->dedede_hp_start; }
static inline f32 getPlR(GmStadiumState* g) { return gmGetPlayersHpTotal() / g->player_hp_start; }

static inline void update(void) {
    GmGameParams* cfg = gmGetDataAll()->game_params;
    GmStadiumState* g = &gmGetGlobalP()->stadium;
    f32 cpu = getCpuR(g);
    f32 pl = getPlR(g);
    g->hp_ratio_gap = cpu - pl;
    pl = pl - cpu;
    applyParams(cfg->hp_gap_scale * pl);
}

void gmUpdateDededeCheat(void) {
    GmGlobal* g2 = gmGetGlobalP();
    GmGameParams* c = gmGetDataAll()->game_params;
    if (g2->race.frame % c->cheat_interval == 0) {
        update();
    }
}

