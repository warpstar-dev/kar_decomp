#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/entry8000.h"
#include "game/gmracecommon.h"

GmCitySettings* gmGetCityData(void) {
    return &gmGetGlobalP()->city;
}

void gmSetCityMode(s8 mode) {
    GmCitySettings* p = &gmGetGlobalP()->city;
    p->prev_mode = p->mode;
    p->mode = mode;
}

s8 gmGetCityMode(void) {
    return gmGetGlobalP()->city.mode;
}

void gmAddCityWin(s8 player) {
    GmCitySettings* p = &gmGetGlobalP()->city;
    if ((s8)p->win_count[player] < 0x63) {
        p->win_count[player]++;
    }
}

u8 gmGetCityWinCount(s8 player) {
    GmCitySettings* p = &gmGetGlobalP()->city;
    return p->win_count[player];
}

void gmAddStadiumWin(s8 player) {
    GmCitySettings* p = &gmGetGlobalP()->city;
    if ((s8)p->stadium_win_count[player] < 0x63) {
        p->stadium_win_count[player]++;
    }
}

u8 gmGetStadiumWinCount(s8 player) {
    GmCitySettings* p = &gmGetGlobalP()->city;
    return p->stadium_win_count[player];
}

void gmSelectRandomStadium(void) {
    GmGlobal* g2;
    s32 r;
    s32 i;
    GmGlobal* g;
    s32 sel;
    GmStadiumWeights* tbl;
    Entry entries[0x18];
    s32 count;
    s32 sum;
    s32 total;
    g = gmGetGlobalP();
    g2 = gmGetGlobalP();
    tbl = gmGetDataAll()->stadium_weights;
    total = 0;
    count = 0;

    for (i = 0; i < 0x18; i++) {
        if (g->city.menu_stadium_sel != 0) {
            if (g->city.menu_stadium_sel != gmGetStadiumGroup(i) + 1) {
                continue;
            }
        } else if (i == g->city.recent_stadiums[0] || i == g->city.recent_stadiums[1] || i == g->city.recent_stadiums[2] || i == g->city.recent_stadiums[3]) {
            continue;
        }
        if (gmIsStadiumDefaultUnlocked(i) != 0 || gmIsStadiumUnlocked(i) != 0) {
            entries[count].id = i;
            count++;
            entries[count - 1].weight = tbl->weights[i];
            total += entries[count - 1].weight;
        }
    }
    r = HSD_Randi(total);
    sum = 0;
    sel = 0;
    for (i = 0; i < count; i++) {
        sum += entries[i].weight;
        if (r < sum) {
            sel = entries[i].id;
            break;
        }
    }
    g->city.recent_stadiums[3] = g->city.recent_stadiums[2];
    g->city.recent_stadiums[2] = g->city.recent_stadiums[1];
    g->city.recent_stadiums[1] = g->city.recent_stadiums[0];
    g->city.recent_stadiums[0] = sel;
    g2->stadium.kind = sel;
}
