#include "types.h"
#include "msl/string.h"
#include "game/flagbits.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/plclearcheckerlib.h"

extern s32* plCommonParam;

void plResetGameStats(s32 i, u8* slots) {
    PlState* pd;
    int j;

    pd = plclearchecker_GetPlayerState(i);
    plClearAttackRecords(i);
    for (j = 0; j < 6; j++) {
        pd->copy_history[j] = 11;
    }
    for (j = 0; j < 11; j++) {
        pd->copy_num[j] = 0;
    }
    pd->copy_hist.n = 0;
    pd->copy_hist.a = 0;
    pd->copy_hist.b = 0;
    pd->copy_hist.c = 0;
    pd->wheel_copy.h = 0;
    for (j = 0; j < 26; j++) {
        pd->get_on_machine_num[j] = 0;
        pd->ko_num[j] = 0;
        pd->death_num[j] = 0;
    }
    pd->cpu_ko_num = 0;
    pd->firework_ko_num = 0;
    pd->gold_spike_ko_num = 0;
    pd->sensor_bomb_ko_num = 0;
    pd->ko_machine_pair_bits = 0;
    for (j = 0; j < 8; j++) {
        pd->x5DC[j] = 0;
    }
    for (j = 0; j < 0x45; j++) {
        pd->item_collect_num[j] = 0;
    }
    pd->total_time_spent_grounded = 0;
    pd->total_time_spent_airborne = 0;
    pd->total_time_spent_rail = 0;
    pd->total_time_spent_wrong_way = 0;
    pd->max_time_spent_airborne = 0;
    pd->current_time_spent_airborne = 0;
    pd->current_time_spent_moving = 0;
    pd->max_time_spent_moving = 0;
    pd->early_item_timer = plCommonParam[0];
    pd->early_hit_timer = plCommonParam[1];
    pd->total_distance_grounded = 0.0f;
    pd->total_distance_airborne = 0.0f;
    pd->total_distance_rail = 0.0f;
    pd->max_speed = 0.0f;
    pd->rider_damage_total = 0.0f;
    pd->rider_damage_max = 0.0f;
    pd->x638 = 0.0f;
    pd->x63C = 0.0f;
    pd->x624 = 0.0f;
    pd->x628 = 0.0f;
    pd->x62C = 0.0f;
    pd->x630 = 0.0f;
    pd->x634 = 0.0f;
    for (j = 0; j < 20; j++) {
        pd->yaku_break_num_kind[j] = 0;
    }
    memset(pd->rail_bits, 0, 0xD);
    memset(pd->lift_bits, 0, 0x3F);
    pd->swallow_num = 0;
    pd->swallow_num_rail = 0;
    for (j = 0; j < 72; j++) {
        pd->swallow_num_kind[j] = 0;
    }
    pd->max_nocopy_swallow_streak = 0;
    pd->nocopy_swallow_streak = 0;
    pd->swallow_num_race = 0;
    pd->bump_num = 0;
    pd->sword_swing_num = 0;
    pd->tornado_defeat_num = 0;
    pd->sleep_copy_num_race = 0;
    pd->dash_panel_num = 0;
    pd->dash_zone_num = 0;
    pd->sky_ring_num = 0;
    pd->b80 = 0;
    pd->copy_wheel_zone_num = 0;
    pd->spin_panel_num = 0;
    pd->invisible_ball_num = 0;
    pd->invisible_ball_num_race = 0;
    pd->yaku_break_num_total = 0;
    pd->early_item_num = 0;
    pd->tac_item_num = 0;
    pd->x80C = 0;
    pd->fall_death_num = 0;
    pd->downforce_zone_num = 0;
    pd->no_wheel_laps = 0;
    pd->max_no_wheel_laps = 0;
    pd->waterwheel_num = 0;
    pd->lap_rank = 0;
    pd->prev_lap_rank = 0;
    pd->final_lap_gain = 0;
    pd->pillar_break_time = 0;
    pd->plains_hole_num = 0;
    pd->lift_num = 0;
    pd->walking_frames = 0;
    pd->all_walking_frames = -1;
    pd->boss_ko_time = 0;
    pd->early_rival_hit = 0;
    pd->got_wall_stuck = 0;
    pd->fast_lap = 0;
    pd->lap_speed_ok = 1;
    pd->wheel_ride = 0;
    pd->dragon_bumped = 0;
    pd->dyna_blade_trampled = 0;
    pd->dyna_blade_damaged = 0;
    pd->max_cannon_num = 0;
    pd->lap_digits_match = 0;
    pd->used_recovery_zone = 0;
    pd->castle_chamber = 0;
    pd->hydra_assembled = 0;
    pd->dragoon_assembled = 0;
    pd->sky_garden = 0;
    pd->crater_rail = 0;
    pd->goal_spin = 0;
    pd->goal_airborne = 0;
    pd->goal_damaged = 0;
    pd->timeup_rail = 0;
    pd->timeup_walking = 0;
    pd->goal_sleep = 0;
    pd->goal_fire = 0;
    pd->goal_needle = 0;
    pd->goal_wing = 0;
    pd->finished = 0;
}
