#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/gmscene.h"
#include "game/entry8000.h"

void TitleScreen_MajorEnter(void) {
    GmGlobal* g = gmGetGlobalP();
    g->auto_demo.step = 0;
    if (TitleScreen_CheckToSkipOpMovie() == 0) {
        g->auto_demo.kind = 0;
        TitleScreen_SetSkipOpMovieFlag(0);
        gmSetNextMinor(0);
        return;
    }
    TitleScreen_SetSkipOpMovieFlag(1);
    gmSetNextMinor(0);
}

s8 TitleScreen_SelectRandomMachine(void) {
    Entry entries[18];
    Entry* e;
    Entry* p;
    s32 i;
    GmGlobal* g;
    s32 count;
    s32 total;
    s32 r;
    s32 j;
    s32 result;
    s32 sum;
    CharacterDesc* info;

    g = gmGetGlobalP();
    (void*)gmGetGlobalP();
    p = entries;
    total = 0;
    e = p;
    count = 0;
    i = 0;
    do {
        if (i == g->auto_demo.air_machine_history[0] || i == g->auto_demo.air_machine_history[1] || i == g->auto_demo.air_machine_history[2] || i == g->auto_demo.air_machine_history[3]) {
            goto next;
        }
        if (i != 1) {
            info = Character_GetDesc(i);
            if (!TitleScreen_CheckMachineUnlocked(info->is_bike, info->machine_kind)) {
                goto next;
            }
        }
        e->id = i;
        count++;
        e->weight = 1;
        total += e->weight;
        e++;
    next:
        i++;
    } while (i < 18);
    r = HSD_Randi(total);
    sum = 0;
    result = 1;
    for (j = 0; j < count; j++) {
        sum += p->weight;
        if (r < sum) {
            result = entries[j].id;
            break;
        }
        p++;
    }
    g->auto_demo.air_machine_history[3] = g->auto_demo.air_machine_history[2];
    g->auto_demo.air_machine_history[2] = g->auto_demo.air_machine_history[1];
    g->auto_demo.air_machine_history[1] = g->auto_demo.air_machine_history[0];
    g->auto_demo.air_machine_history[0] = result;
    return result;
}

void TitleScreen_SetupDemoMachines(void) {
    s8 used[4];
    s32 a;
    GmGlobalEntryAC8* s;
    GmGlobal* g;
    s8* u;
    GmGlobalEntryAC8* slots;
    s32 b;
    s32 i;
    CharacterDesc* info;

    g = gmGetGlobalP();
    used[0] = 0;
    slots = g->ply_desc;
    u = used;
    used[1] = 0;
    used[2] = 0;
    used[3] = 0;
    if (gmIsRiderUnlocked(1)) {
        a = HSD_Randi(4);
        b = HSD_Randi(3);
        if (b >= a) {
            b++;
        }
        used[a] = 1;
        slots[a].rider_kind = 1;
        slots[a].is_bike = 1;
        slots[a].machine_kind = 5;
        slots[a].color = 0;
    } else {
        b = HSD_Randi(4);
    }
    if (gmIsRiderUnlocked(2) && HSD_Randi(3) == 0) {
        used[b] = 1;
        slots[b].rider_kind = 2;
        slots[b].is_bike = 0;
        slots[b].machine_kind = 0x12;
        slots[b].color = 0;
    }
    s = slots;
    i = 0;
    do {
        if (*u == 0) {
            s8 x, y;
            info = Character_GetDesc(TitleScreen_SelectRandomMachine());
            x = info->is_bike;
            y = info->machine_kind;
            s->rider_kind = 0;
            s->is_bike = x;
            s->machine_kind = y;
            s->color = i;
        }
        i++;
        u++;
        s++;
    } while (i < 4);
    g->options.player_num = 4;
}

void AirRide_RandomStageSelect(void) {
    Entry entries[9];
    Entry* e;
    Entry* p;
    s32 i;
    GmGlobal* g;
    GmGlobal* g2;
    s32 count;
    s32 total;
    s32 r;
    s32 j;
    s32 result;
    s32 sum;

    g = gmGetGlobalP();
    g2 = gmGetGlobalP();
    p = entries;
    e = p;
    total = 0;
    count = 0;
    i = 0;
    do {
        if (i == g->auto_demo.air_course_history[0] || i == g->auto_demo.air_course_history[1] || i == g->auto_demo.air_course_history[2] || i == g->auto_demo.air_course_history[3]) {
            goto next;
        }
        if (i == 8) {
            if (!gmIsAirRideCourseUnlocked(8)) {
                goto next;
            }
        }
        e->id = i;
        count++;
        e->weight = 1;
        total += e->weight;
        e++;
    next:
        i++;
    } while (i < 9);
    r = HSD_Randi(total);
    sum = 0;
    result = 0;
    for (j = 0; j < count; j++) {
        sum += p->weight;
        if (r < sum) {
            result = entries[j].id;
            break;
        }
        p++;
    }
    g->auto_demo.air_course_history[3] = g->auto_demo.air_course_history[2];
    g->auto_demo.air_course_history[2] = g->auto_demo.air_course_history[1];
    g->auto_demo.air_course_history[1] = g->auto_demo.air_course_history[0];
    g->auto_demo.air_course_history[0] = result;
    g2->options.map = result;
}

void TopRide_RandomStageSelect(void) {
    Entry entries[7];
    Entry* e;
    s32 count;
    GmGlobal* g;
    Entry* p;
    s32 i;
    s32 total;
    s32 r;
    s32 j;
    s32 result;
    s32 sum;

    g = gmGetGlobalP();
    (void*)gmGetGlobalP();
    p = entries;
    e = p;
    total = 0;
    count = 0;
    for (i = 0; i < 7; i++) {
        if (i == g->auto_demo.top_course_history[0] || i == g->auto_demo.top_course_history[1] || i == g->auto_demo.top_course_history[2] || i == g->auto_demo.top_course_history[3]) {
            continue;
        }
        e->id = i;
        count++;
        e->weight = 1;
        total += e->weight;
        e++;
    }
    r = HSD_Randi(total);
    sum = 0;
    result = 0;
    for (j = 0; j < count; j++) {
        sum += p->weight;
        if (r < sum) {
            result = entries[j].id;
            break;
        }
        p++;
    }
    g->auto_demo.top_course_history[3] = g->auto_demo.top_course_history[2];
    g->auto_demo.top_course_history[2] = g->auto_demo.top_course_history[1];
    g->auto_demo.top_course_history[1] = g->auto_demo.top_course_history[0];
    g->auto_demo.top_course_history[0] = result;
    gmSetTopRideCourse(result);
}

s8 TitleScreen_SelectRandomCityMachine(void) {
    Entry entries[18];
    GmGlobal* g;
    s32 count;
    Entry* e;
    Entry* p;
    s32 i;
    s32 total;
    s32 r;
    s32 j;
    s32 result;
    s32 sum;
    CharacterDesc* info;

    g = gmGetGlobalP();
    (void*)gmGetGlobalP();
    p = entries;
    total = 0;
    e = p;
    count = 0;
    i = 0;
    do {
        if (i == g->auto_demo.city_machine_history[0] || i == g->auto_demo.city_machine_history[1] || i == g->auto_demo.city_machine_history[2] || i == g->auto_demo.city_machine_history[3]) {
            goto next;
        }
        if (i == 0x11) {
            goto next;
        }
        if (i == 0x10 || i == 0xF) {
            info = Character_GetDesc(i);
            if (!CityTrial_CheckLegendaryMachineUnlocked(info->machine_kind)) {
                goto next;
            }
        }
        e->id = i;
        count++;
        e->weight = 1;
        total += e->weight;
        e++;
    next:
        i++;
    } while (i < 18);
    r = HSD_Randi(total);
    sum = 0;
    result = 1;
    for (j = 0; j < count; j++) {
        sum += p->weight;
        if (r < sum) {
            result = entries[j].id;
            break;
        }
        p++;
    }
    g->auto_demo.city_machine_history[3] = g->auto_demo.city_machine_history[2];
    g->auto_demo.city_machine_history[2] = g->auto_demo.city_machine_history[1];
    g->auto_demo.city_machine_history[1] = g->auto_demo.city_machine_history[0];
    g->auto_demo.city_machine_history[0] = result;
    return result;
}

void TitleScreen_SetupCityDemoMachines(void)
{
    GmGlobal* work = gmGetGlobalP();
    GmGlobalEntryAC8* slots = work->ply_desc;
    GmCitySettings* city;
    s8 used[3];
    s32 i;
    s8 is_bike;
    s8 machine_kind;

    city = gmGetCityData();
    for (i = 0; i < 3; i++) {
        slots[i].p_kind = 4;
        used[i] = 0;
    }
    slots[3].p_kind = 4;
    for (i = 0; i < 3; i++) {
        if (used[i] == 0) {
            CharacterDesc* entry = Character_GetDesc(TitleScreen_SelectRandomCityMachine());
            is_bike = entry->is_bike;
            machine_kind = entry->machine_kind;
            slots[i].p_kind = 1;
            slots[i].rider_kind = 0;
            city->is_bike[i] = is_bike;
            city->machine_kind[i] = machine_kind;
            slots[i].is_bike = city->is_bike[i];
            slots[i].machine_kind = city->machine_kind[i];
            slots[i].color = i;
        }
    }
    work->options.player_num = 3;
}
