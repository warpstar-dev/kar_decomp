#include "types.h"
#include "game/gmglobal.h"
#include "game/gmracecommon.h"

void gmInitCityOptions(void) {
    GmGlobal* g = gmGetGlobalP();
    gmGetDataAll();
    if (gmGetCurrentMajor() != 6 && gmGetCurrentMajor() != 2) {
        return;
    }
    if (g->city.mode == 1) {
        return;
    }
    if (gmGetCurrentMajor() == 2 && gmGetAutoDemoKind() != 1) {
        return;
    }
    if (!gmIsInCity()) {
        return;
    }
    if (g->city.mode != 0) {
        return;
    }
    if (g->city.from_debug_menu == 0) {
        g->options.time_limit = g->city.timer;
        g->options.item_req = 1;
        g->options.vehicle_req = 1;
        g->options.game_tempo = g->city.game_tempo;
        g->options.is_enable_events = g->city.events_enable;
    }
    if (gmIsTitleMode()) {
        gmGetCityData();
        g->ply_desc[0].ply = 0;
        g->ply_desc[0].handicap = 8;
        g->ply_desc[0].cpu_level = 4;
        g->ply_desc[1].ply = 1;
        g->ply_desc[1].handicap = 8;
        g->ply_desc[1].cpu_level = 4;
        g->ply_desc[2].ply = 2;
        g->ply_desc[2].handicap = 8;
        g->ply_desc[2].cpu_level = 4;
        g->ply_desc[3].ply = 3;
        g->ply_desc[3].handicap = 8;
        g->ply_desc[3].cpu_level = 4;
        g->options.player_num = 4;
        g->options.map = 9;
        g->options.time_limit = 0xB4;
        g->options.game_tempo = 1;
        g->options.is_enable_events = 0;
    }
}

void gmInitDededePlayer(void) {
    GmGlobal* g = gmGetGlobalP();
    g->ply_desc[4].p_kind = 4;
    if (gmIsInStadium() == 1 && gmGetCurrentStadiumKind() == 0x17) {
        g->ply_desc[4].p_kind = 1;
        g->ply_desc[4].rider_kind = 1;
        g->ply_desc[4].is_bike = 1;
        g->ply_desc[4].machine_kind = 6;
        g->ply_desc[4].color = 0;
        g->ply_desc[4].ply = 4;
        g->ply_desc[4].handicap = 8;
        g->ply_desc[4].cpu_level = 4;
        g->ply_desc[4].rumble = 0;
        g->city.is_bike[4] = g->ply_desc[4].is_bike;
        g->city.machine_kind[4] = g->ply_desc[4].machine_kind;
    }
    if (gmIsInStadium() != 0) {
        g->options.laps = 0;
    }
}
