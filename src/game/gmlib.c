#include "types.h"
#include "msl/stdio.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/video.h"
#include "sysdolphin/baselib/hsd_3924.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "game/cmlib.h"
#include "game/gmracecommon.h"
#include "game/ifwork.h"
#include "game/plstats.h"
#include "game/plclearchecker.h"
#include "game/machine.h"
#include "game/stage.h"
#include "game/hitcoll.h"
#include "game/camera.h"
#include "game/itdata.h"
#include "game/mpcoll.h"
#include "game/lbcblist.h"
#include "game/effect.h"
#include "game/clobject.h"
#include "game/simpleshadow.h"
#include "game/lbnet.h"
#include "game/lbaudio.h"
#include "game/a2d_courseperform.h"
#include "game/gmclearchecker.h"
#include "game/axdriver.h"
#include "game/mnmenu.h"
#include "game/dbcpu.h"
#include "game/rider.h"

/* Getters and setters of the game mode. The byte tables are written out ahead of their readers. */

DispItem var_gmFrameCountText[2];

DispItem* gmGetFrameCountText(void)
{
    DispItem* const d = var_gmFrameCountText;

    d->type = 0;
    sprintf(d->content.text, "\\cffff00%2d", HSD_VIData.perf.frame_renew);
    d->next = &var_gmFrameCountText[1];
    d->next = NULL;
    return var_gmFrameCountText;
}

struct HSD_GObj* gmCreateFrameCountText(u16 class_id, u8 p_link, u8 obj_kind, u8 render_prio) {
    HSD_GObj* r = HSD_DebugText_CreateCamera(class_id, p_link, obj_kind, render_prio);
    if (r != 0) {
        HSD_DebugText_AddCallback(gmGetFrameCountText);
        HSD_DebugText_AddCallback(dbPrintRandSeed);
    }
    return r;
}

struct HSD_GObj;

void fn_gmDestroyFrameCountText(struct HSD_GObj* gobj) {
    HSD_GObjFree(gobj);
}

s8 gmGetRule(void) {
    return gmGetGlobalP()->options.rule;
}

s8 gmGetLaps(void) {
    return gmGetGlobalP()->options.laps;
}

void gmSetLaps(s8 laps) {
    gmGetGlobalP()->options.laps = laps;
}

s16 gmGetTimeLimit(void) {
    return gmGetGlobalP()->options.time_limit;
}

s8 gmGetPlayerNum(void) {
    return gmGetGlobalP()->options.player_num;
}

void gmSetPlayerNum(s8 player_num) {
    gmGetGlobalP()->options.player_num = player_num;
}

s8 gmGetHumanPlayerNum(void) {
    GmGlobalEntryAC8* p = gmGetGlobalP()->ply_desc;
    s8 n = 0;
    s8 i;
    for (i = 0; i < 5; i++) {
        if (p->p_kind == 0) {
            n++;
        }
        p++;
    }
    return n;
}

s8 gmGetPlyViewNum(void) {
    return gmGetGlobalP()->options.view_num;
}

s8 gmGetCurrentStageKind(void) {
    return gmGetGlobalP()->options.map;
}

s8 gmGetMap(void) {
    GmGlobal* p = gmGetGlobalP();
    if (gmGetCurrentMajor() == 4) {
        if (gmGetAirRideMode() == 0) {
            return (s8)p->options.map;
        }
        if (gmGetAirRideMode() == 1) {
            return p->options.map - 0x22;
        }
        if (gmGetAirRideMode() == 2) {
            return p->options.map - 0x2B;
        }
    }
    return p->options.map;
}

void gmSetMap(s8 map) {
    GmGlobal* p = gmGetGlobalP();
    if (gmGetCurrentMajor() == 4) {
        if (gmGetAirRideMode() == 0) {
            p->options.map = map;
        } else if (gmGetAirRideMode() == 1) {
            p->options.map = map + 0x22;
        } else if (gmGetAirRideMode() == 2) {
            p->options.map = map + 0x2B;
        }
    } else {
        p->options.map = map;
    }
}

void gmSetBgmOverride(s8 bgm_override) {
    gmGetGlobalP()->options.bgm_override = bgm_override;
}

void gmSetAlwaysUraBGM(s8 is_always_ura_bgm) {
    gmGetGlobalP()->options.is_always_ura_bgm = is_always_ura_bgm;
}

s8 gmGetPlyPKind(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->ply_desc[i].p_kind;
}

s8 gmGetPlyRiderKind(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->ply_desc[i].rider_kind;
}

s32 gmGetRaceLapsDone(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->race.laps_done[i];
}

s8 gmGetRaceRank(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->race.rank[i];
}

f32 gmGetRaceDist(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->race.dist[i];
}

void fn_gmRaceGetDefaultDamageScales(f32* a, f32* b) {
    fn_gmGetDefaultDamageScales(a, b);
}

s8 gmGetPlyColor(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->ply_desc[i].color;
}

u8 gmGetPlyHandicap(int i) {
    GmGlobal* p = gmGetGlobalP();
    return p->ply_desc[i].handicap;
}

s8 gmGetColorAnimFrame(s8 i)
{
    s8 arr[8] = { 0, 1, 2, 7, 3, 5, 6, 4 };
    return arr[i];
}

/* Definitions taken from the reference decompilation at refs/kar_wj (identical DOL). Attribution: that project's authors. */

void Machine_GetArrowColor(s32 idx, GXColor* out)
{
    GXColor table[8] = {
        { 0xFF, 0xAA, 0xBD, 0x00 }, { 0xFF, 0xE8, 0x52, 0x00 }, { 0x5A, 0xC9, 0xFF, 0x00 }, { 0xA8, 0xFA, 0x82, 0x00 },
        { 0xFF, 0xFF, 0xFF, 0x00 }, { 0xE2, 0x60, 0xFF, 0x00 }, { 0x5E, 0x3D, 0x25, 0x00 }, { 0xFF, 0x29, 0x36, 0x00 },
    };

    *out = table[idx];
}

f32 gmGetWarpstarIconHeight(s32 kind, s32 i) {
    f32 table1[19] = {1.87f, 1.87f, 1.87f, 1.87f, 3.6f, 4.6f, 2.2f, 2.4f, 6.0f, 8.4f,
                      1.87f, 3.0f, 1.87f, 2.912f, 1.87f, 0.0f, 0.0f, 0.0f, 0.0f};
    f32 table2[7] = {0.0f, 0.0f, 7.2f, 12.599999f, 5.2f, 0.0f, 0.0f};
    f32 value;

    if (kind == 0) {
        value = table1[i];
    } else {
        value = table2[i];
    }
    value *= 0.175f;
    return value;
}

f32 gmGetRaceCourseRate(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->race.course_rate[i];
}

s8 gmGetRaceGoal(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->race.goal[i];
}

s32 gmGetRaceTime(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    s32 v = p->race.time[i];
    if (v >= 0x57E40) {
        v = 0x57E3F;
    }
    return v;
}

s8 gmGetRaceRetired(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->race.retired[i];
}

f32 gmGetRaceSpeed(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->race.speed[i];
}

s8 plGetCameraFlag(s32 i) {
    GmGlobal* p = gmGetGlobalP();
    return p->views[i].flag;
}

s32 plIsViewOn(s32 i) {
    GmGlobal* g = gmGetGlobalP();
    return g->views[i].flag == 1;
}

s8 plGetViewIndex(s32 i) {
    GmGlobal* g = gmGetGlobalP();
    return g->views[i].view_index;
}

s32 gmGetViewPly(s32 i) {
    GmGlobalEntryBB8* e = gmGetGlobalP()->views;
    if (plIsViewOn(i)) {
        return e[i].ply;
    }
    return -1;
}

s32 gmGetPlyViewIndex(s32 x) {
    GmGlobal* g = gmGetGlobalP();
    s32 r;
    if (x == g->views[0].ply) {
        r = 0;
    } else if (x == g->views[1].ply) {
        r = 1;
    } else if (x == g->views[2].ply) {
        r = 2;
    } else if (x == g->views[3].ply) {
        r = 3;
    } else {
        r = -1;
    }
    return r;
}

s32 gmGetPlyHudView(s32 i) {
    s32 r = camGetNumberByPlayer(i);
    if (r == -1) {
        return r;
    }
    if (gmIsReplay() || gmIsTitleMode() || gmIsTimeAttackEnded()) {
        return -1;
    }
    return r;
}

void gmGetPlayTimeMinSecMs(s32* out_minutes, s32* out_seconds, s32* out_centiseconds)
{
    GmGlobal* g = gmGetGlobalP();
    u32 seconds = g->race.seconds;
    u32 frame = g->race.frame;

    if (frame + seconds * 60 >= 0x57E40U) {
        *out_minutes = 99;
        *out_seconds = 59;
        *out_centiseconds = 99;
    } else {
        s32 frame_remainder;

        *out_minutes = seconds / 60;
        *out_seconds = g->race.seconds % 60;
        frame_remainder = g->race.frame % 60;
        *out_centiseconds =
            (s32) (99.0f * (f32) frame_remainder /
                   59.0f);
    }
}

void fn_gmGetLapTimeMinSecMs(s32* out_minutes, s32* out_seconds, s32* out_centiseconds) {
    gmGetLapTime(out_minutes, out_seconds, out_centiseconds);
}

u32 gmGetPlayTime(void) {
    GmGlobal* g = gmGetGlobalP();
    return g->race.frame + g->race.seconds * 60;
}

void gmClearPlayTime(void) {
    GmGlobal* g = gmGetGlobalP();
    g->race.seconds = 0;
    g->race.frame = 0;
}

void gmGetRaceLapMinSecMs(s32 player, s32 lap, s32* out_value, s32* out_minutes,
                 s32* out_seconds, s32* out_centiseconds, s32* out_flag)
{
    GmRaceState* s = &gmGetGlobalP()->race;
    s32 frames = s->lap_time[player][lap];
    s32 frame_remainder;

    if (frames >= 0x57E40) {
        frames = 0x57E3F;
    }

    *out_value = s->lap_num[player][lap];
    *out_minutes = frames / 3600;
    *out_seconds = (frames / 60) % 60;
    frame_remainder = frames % 60;
    *out_centiseconds =
        (s32) (99.0f * (f32) frame_remainder /
               59.0f);
    *out_flag = s->lap_record[player][lap];
}

void gmSetRaceLapRecord(s32 a, s32 b, s32 w) {
    GmGlobal* g = gmGetGlobalP();
    g->race.lap_record[a][b] = w;
}

void gmGetRaceBestLapMinSecMs(s32 player, s32* out_minutes, s32* out_seconds,
                 s32* out_centiseconds)
{
    GmGlobal* g = gmGetGlobalP();
    s32 frames;

    frames = g->race.best_lap[player];
    if (frames >= 0x57E40) {
        *out_minutes = 99;
        *out_seconds = 59;
        *out_centiseconds = 99;
    } else {
        s32 frame_remainder;

        *out_minutes = frames / 3600;
        *out_seconds = (g->race.best_lap[player] / 60) % 60;
        frame_remainder = g->race.best_lap[player] % 60;
        *out_centiseconds =
            (s32) (99.0f * (f32) frame_remainder /
                   59.0f);
    }
}

s32 gmGetRaceLapTime(s32 a, s32 b) {
    GmGlobal* g = gmGetGlobalP();
    return g->race.lap_time[a][b];
}

s32 gmGetRaceLastLapTime(s32 a) {
    GmGlobal* g = gmGetGlobalP();
    s32 n = 0;
    if (g->race.lap_time[a][1] != 0) {
        n = 1;
        if (g->race.lap_time[a][2] != 0) {
            n = 2;
        }
    }
    return gmGetRaceLapTime(a, n);
}

s32 gmGetRaceBestLap(s32 a) {
    GmGlobal* g = gmGetGlobalP();
    return g->race.best_lap[a];
}

void City_GetMinSecMs(s32* out_minutes, s32* out_seconds, s32* out_centiseconds) {
    GmGlobal* g = gmGetGlobalP();
    u32 frame = g->race.frame;
    s32 seconds = g->race.seconds;
    s32 remaining;
    s32 centisecond_frame;

    if (frame != 0) {
        seconds++;
    }

    remaining = g->options.time_limit - seconds;
    *out_minutes = remaining / 60;
    remaining = g->options.time_limit - seconds;
    *out_seconds = remaining % 60;
    centisecond_frame = (60 - g->race.frame) % 60;
    *out_centiseconds =
        (s32)(99.0f * (f32)centisecond_frame /
              59.0f);
}

s32 gmGetRaceTimeLeft(void) {
    GmGlobal* g = gmGetGlobalP();
    return (60 - g->race.frame) + (g->options.time_limit - (g->race.seconds + 1)) * 60;
}

s32 gmGetTeamBattle(void) {
    return gmGetGlobalP()->options.team_battle;
}

s32 gmGetTeamAttack(void) {
    return gmGetGlobalP()->options.team_attack;
}

s32 gmIsDamageEnabled(void) {
    return gmGetGlobalP()->options.hitpoint;
}

s32 gmIsPermaDeathEnabled(void) {
    return gmGetGlobalP()->options.perma_death;
}

s32 gmGetBoost(void) {
    return gmGetGlobalP()->options.boost;
}

s32 gmGetBodyattack(void) {
    return gmGetGlobalP()->options.body_attack;
}

s32 gmGetEnemyReq(void) {
    return gmGetGlobalP()->options.enemy_req;
}

s32 gmGetItemReq(void) {
    return gmGetGlobalP()->options.item_req;
}

s32 gmGetVehicleReq(void) {
    return gmGetGlobalP()->options.vehicle_req;
}

s32 gmGetMapDebug(void) {
    GmGlobal* g = gmGetGlobalP();
    if (g->options.map_debug) {
        OSReport("mapdebug error. ");
        __assert("gmlib.c", 0x421, "0");
    }
    return g->options.map_debug;
}

u8 gmGetGameTempo(void) {
    return gmGetGlobalP()->options.game_tempo;
}

void fn_gmRestoreGameTempo(void) {
    gmApplyGameTempo();
}

s32 gmCheckEventsEnabled(void) {
    return gmGetGlobalP()->options.is_enable_events;
}

f32 gmGetStartAnimFrame(s32 player)
{
    GmGlobal* g = gmGetGlobalP();
    s32 count = 0;
    s32 index;

    for (index = 0; index < 4; index++) {
        if (index == player) {
            break;
        }
        if (g->ply_desc[index].p_kind != 4) {
            count++;
        }
    }

    return 6.0f * (f32) ((g->options.player_num - 1) - count);
}

void gmStoreDirectionPort(s32 direction_port) {
    gmGetHSDUpdate()->direction_port = direction_port;
}

s32 gmGetDirection(void) {
    return gmGetHSDUpdate()->direction;
}

void gmStoreDirection(s32 dir) {
    gmGetHSDUpdate()->direction = dir;
}

s32 gmGetMinorFrame(void) {
    return gmGetHSDUpdate()->minor_frame;
}

s32 gmIsBeforeMinorFrame(s32 frame) {
    return gmGetHSDUpdate()->minor_frame < frame ? 1 : 0;
}

void gmCountMinorFrame(void) {
    GmHSDUpdate* p = gmGetHSDUpdate();
    if (p->minor_frame < 0) {
        p->minor_frame = 0;
    } else {
        p->minor_frame++;
    }
}

u32 gmGetMinorExitTimer(void) {
    return gmGetHSDUpdate()->minor_exit_timer;
}

void gmSetMinorExitTimer(s32 timer) {
    gmGetHSDUpdate()->minor_exit_timer = timer;
}

s32 gmTickMinorExitTimer(void) {
    GmHSDUpdate* p = gmGetHSDUpdate();
    if (p->minor_exit_timer <= 0) {
        return 1;
    }
    p->minor_exit_timer--;
    return 0;
}

s32 gmGetPlayerAtRank(s32 rank) {
    GmGlobal* g = gmGetGlobalP();
    if (g->ply_desc[0].p_kind != 4 && g->race.rank[0] == rank) {
        return 0;
    }
    if (g->ply_desc[1].p_kind != 4 && g->race.rank[1] == rank) {
        return 1;
    }
    if (g->ply_desc[2].p_kind != 4 && g->race.rank[2] == rank) {
        return 2;
    }
    if (g->ply_desc[3].p_kind != 4 && g->race.rank[3] == rank) {
        return 3;
    }
    return 5;
}

s32 gmGetMiniMapDotPly(s32 slot) {
    GmGlobal* g = gmGetGlobalP();
    GmGlobalEntryAC8* slots = g->ply_desc;
    s32 ids[4];
    s32 i;
    s32 j;

    if (gmIsInStadium() == 1) {
        switch (gmGetCurrentStadiumGroup()) {
        case 4:
        case 5:
        case 7:
            if (slots[slot].p_kind != 4) {
                return slot;
            }
            return 5;
        }
    }
    ids[0] = g->race.rank[0];
    ids[1] = g->race.rank[1];
    ids[2] = g->race.rank[2];
    ids[3] = g->race.rank[3];
    for (i = 0; i < 4; i++) {
        if (slots[i].p_kind != 4) {
            for (j = i + 1; j < 4; j++) {
                if (slots[j].p_kind != 4 && ids[i] == ids[j]) {
                    ids[j]++;
                }
            }
            for (j = i + 1; j < 4; j++) {
                if (slots[j].p_kind != 4 && ids[i] == ids[j]) {
                    ids[j]++;
                }
            }
            for (j = i + 1; j < 4; j++) {
                if (slots[j].p_kind != 4 && ids[i] == ids[j]) {
                    ids[j]++;
                }
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (slots[i].p_kind != 4 && slot == ids[i]) {
            return i;
        }
    }
    return 5;
}

s8 gmGetIntroState(void) {
    return gmGetGlobalP()->race.phase;
}

s8 gmIsTimeAttackEnded(void) {
    if (gmGetCurrentMajor() != 4) {
        return 0;
    }
    if (gmGetAirRideMode() != 1) {
        return 0;
    }
    return gmGetGlobalP()->race.phase == 5;
}

s8 gmGetPauseCursor(void) {
    return gmGetGlobalP()->race.pause_cursor;
}

s32 fn_gmIsLegendaryAssemblyFreeze(void) {
    return gmCheckFreezeGameFlag(4);
}

void gmStepFreezeAndHideUi(s32 arg0) {
    switch (arg0) {
    case 0:
        gmSetFreezeGameFlag(4);
        break;
    case 1:
        ifHideRoundUiAndSharedPanels();
        break;
    case 2:
        gmUnsetFreezeGameFlag(4);
        ifShowRoundUiAndSharedPanels();
        break;
    }
}

void gmSetReplay(s32 is_replay) {
    GmGlobal* g;
    g = gmGetGlobalP();
    g->options.is_replay = is_replay;
}

s8 gmIsReplay(void) {
    return gmGetGlobalP()->options.is_replay;
}

s8 gmGetPatchMax(void) {
    return gmGetDataAll()->game_params->patch_max;
}

s8 gmGetPatchMin(void) {
    return gmGetDataAll()->game_params->patch_min;
}

f32 plGetCityStatNum(s32 idx, s32 stat, s32 flag) {
    PlBlk24 s;
    s32 i;

    if (flag == 0) {
        plGetAllStats(idx, &s);
    } else {
        GmCitySettings* t;
        gmGetGlobalP();
        t = gmGetCityData();
        s = t->stats[idx];
    }
    switch (stat) {
    case 0:
        i = 1;
        break;
    case 1:
        i = 2;
        break;
    case 2:
        i = 3;
        break;
    case 3:
        i = 4;
        break;
    case 4:
        i = 5;
        break;
    case 5:
        i = 0;
        break;
    case 6:
        i = 6;
        break;
    case 7:
        i = 7;
        break;
    case 8:
        i = 8;
        break;
    }
    return s.a[i];
}

s32 gmGetPlyNumRange(void) {
    return gmGetDataAll()->game_params->plynum_range;
}

s32 gmGetPliconRange(void) {
    return gmGetDataAll()->game_params->plicon_range;
}

s8 gmIsInCity(void) {
    GmGlobal* g = gmGetGlobalP();
    if (gmGetGlobalP()->options.map == 9 || gmGetGlobalP()->options.map == 0x34) {
        return 1;
    }
    if (g->options.trial_flag) {
        OSReport("trialflag error.");
        __assert("gmlib.c", 0x708, "0");
    }
    if (g->options.trial_flag) {
        return 1;
    }
    return 0;
}

s8 gmIsInStadium(void) {
    switch (gmGetGlobalP()->options.rule) {
    case 7:
    case 8:
    case 9:
    case 11:
    case 13:
    case 14:
    case 15:
    case 16:
    case 18:
        return 1;
    default:
        return 0;
    }
}

s8 gmIsAirRideCourse(void) {
    switch (gmGetGlobalP()->options.map) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
    case 47:
    case 48:
    case 49:
    case 50:
    case 51:
        return 1;
    }
    return 0;
}

s8 gmGetStadiumRound(void) {
    return gmGetGlobalP()->stadium.round;
}

s8 CityTrial_GetCityMode(void) {
    return gmGetCityData()->mode;
}

s8 gmGetCurrentStadiumKind(void) {
    return gmGetGlobalP()->stadium.kind;
}

/* stadium kind -> stadium group (gmGetCurrentStadiumGroup) */
s8 gmCurrentStadiumGroupTable[24] = { 0, 0, 0, 0, 1, 2, 3, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7 };

s8 gmGetCurrentStadiumGroup(void) {
    return gmCurrentStadiumGroupTable[gmGetGlobalP()->stadium.kind];
}

s8 gmGetCurrentMajor(void) {
    return gmGetSceneData()->mode_cur;
}

s8 gmGetCurrentMinor(void) {
    return gmGetMinorData()[0];
}

s8 gmGetCurrentAirRideMode(void) {
    return gmGetAirRideData()->mode;
}

s8 gmGetCurrentTopRideMode(void) {
    return gmGetTopRideData()->mode;
}

s8 gmGetCurrentCityMode(void) {
    return gmGetCityData()->mode;
}

s8 gmIsTitleMode(void) {
    return gmGetSceneData()->mode_cur == 2;
}

s8 gmGetAutoDemoKind(void) {
    return gmGetGlobalP()->auto_demo.kind;
}

s32 fn_gmIsRace3DAutoDemo(void) {
    s8 v = gmGetGlobalP()->auto_demo.step;
    if (gmGetSceneData()->mode_cur == 2 && (v == 0 || v == 1) && gmGetGlobalP()->auto_demo.kind != 3) {
        return 1;
    }
    return 0;
}

s32 HitColl_CheckIfSamePlayer(HSD_GObj* gobj, HSD_GObj* other) {
    s32 a;
    s32 b;

    if (gobj != NULL && other != NULL) {
        if (gobj == other) {
            return 1;
        }
        switch (HSD_GObjGetId(gobj)) {
        case 17:
            a = RiderGObj_GetPly(gobj);
            break;
        case 16:
            a = MachineGObj_GetRiderPly(gobj);
            break;
        default:
            return 0;
        }
        if (a != 5) {
            switch (HSD_GObjGetId(other)) {
            case 17:
                b = RiderGObj_GetPly(other);
                break;
            case 16:
                b = MachineGObj_GetRiderPly(other);
                break;
            default:
                return 0;
            }
            if (a == b) {
                return 1;
            }
        }
    }
    return 0;
}

s32 HitColl_CheckIfSameTeam(HSD_GObj* gobj, HSD_GObj* other) {
    s32 a;
    s32 b;

    if (gobj != NULL && other != NULL) {
        if (gobj == other) {
            return 1;
        }
        switch (HSD_GObjGetId(gobj)) {
        case 17:
            a = Rider_GetTeam(gobj);
            break;
        case 16:
            a = MachineGObj_GetRiderTeam(gobj);
            break;
        default:
            return 0;
        }
        if (a != 0xFF) {
            switch (HSD_GObjGetId(other)) {
            case 17:
                b = Rider_GetTeam(other);
                break;
            case 16:
                b = MachineGObj_GetRiderTeam(other);
                break;
            default:
                return 0;
            }
            if (a == b) {
                return 1;
            }
        }
    }
    return 0;
}

s32 gmGetRaceLap(s32 player) {
    GmGlobal* g = gmGetGlobalP();
    s32* lap = g->race.lap;
    return lap[player];
}

s8 gmGetAirRideRule(void) {
    return gmGetGlobalP()->air_ride.rule;
}

s16 gmGetAirRideLaps(void) {
    return gmGetGlobalP()->air_ride.laps;
}

s16 gmGetAirRideTimeLimit(void) {
    return gmGetGlobalP()->air_ride.time_limit;
}

s32 gmGetAirRideHitpoint(void) {
    return gmGetGlobalP()->air_ride.hitpoint;
}

s8 gmGetTopRideCourse(void) {
    return gmGetGlobalP()->top_ride.course;
}

void gmSetTopRideCourse(s8 course) {
    gmGetGlobalP()->top_ride.course = course;
}

s8 gmGetTopRideLaps(void) {
    return gmGetGlobalP()->top_ride.laps;
}

void gmSetTopRideLaps(s8 laps) {
    gmGetGlobalP()->top_ride.laps = laps;
}

s8 gmGetTopRideItemAmount(void) {
    return gmGetGlobalP()->top_ride.item_amount;
}

void gmSetTopRideItemAmount(s8 item_amount) {
    gmGetGlobalP()->top_ride.item_amount = item_amount;
}

s8 gmGetTopRideItemKind(void) {
    return gmGetGlobalP()->top_ride.item_kind;
}

void gmSetTopRideItemKind(s8 item_kind) {
    gmGetGlobalP()->top_ride.item_kind = item_kind;
}

s8 gmGetTopRideYakumono(void) {
    return gmGetGlobalP()->top_ride.yakumono;
}

void gmSetTopRideYakumono(s8 yakumono) {
    gmGetGlobalP()->top_ride.yakumono = yakumono;
}

s8 gmGetTopRideBoostMode(void) {
    return gmGetGlobalP()->top_ride.boost_mode;
}

void gmSetTopRideBoostMode(s8 boost_mode) {
    gmGetGlobalP()->top_ride.boost_mode = boost_mode;
}

s8 gmGetTopRideCameraKind(void) {
    return gmGetGlobalP()->top_ride.camera_kind;
}

void gmSetTopRideCameraKind(s8 camera_kind) {
    gmGetGlobalP()->top_ride.camera_kind = camera_kind;
}

s8 gmGetTopRideCameraAngle(void) {
    return gmGetGlobalP()->top_ride.camera_angle;
}

void gmSetTopRideCameraAngle(s8 camera_angle) {
    gmGetGlobalP()->top_ride.camera_angle = camera_angle;
}

s8 gmGetTopRideGameTempo(void) {
    return gmGetGlobalP()->top_ride.game_tempo;
}

void gmSetTopRideGameTempo(s8 game_tempo) {
    gmGetGlobalP()->top_ride.game_tempo = game_tempo;
}

void gmSetTopRideUraBGM(s8 ura_bgm) {
    gmGetGlobalP()->top_ride.ura_bgm = ura_bgm;
}

void gmSetTopRideUnlockedItems(s8 piyorin_on, s8 dareyanen_on, s8 lantern_on) {
    GmGlobal* p = gmGetGlobalP();
    p->top_ride.piyorin_on = piyorin_on;
    p->top_ride.dareyanen_on = dareyanen_on;
    p->top_ride.lantern_on = lantern_on;
}

s16 gmGetCityTimer(void) {
    return gmGetGlobalP()->city.timer;
}

s8 gmGetMenuStadiumSelection(void) {
    return gmGetGlobalP()->city.menu_stadium_sel;
}

s8 plGetStadiumRacePlacement(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    return g->race_result.rank[player];
}

s32 plGetStadiumRaceTime(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    return g->race_result.time[player];
}

s32 gmGetRaceResultLap(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    return g->race_result.lap[player];
}

s8 gmGetRaceResultFinished(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    return g->race_result.finished[player];
}

s32 plGetStadiumPoints(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    return g->race_result.score[player];
}

f32 plGetStadiumDistance(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    return g->race_result.dist[player];
}

void gmInitMenuObjects(void) {
    gmLoadData();
    SimpleShadow_CreateManager();
    lbCbListInit();
    clobject_Init();
    mpInit();
    efInitMenu();
    plInitAllPlayers();
    camInit();
    Item_Setup();
    stLoadData();
    stInit();
    stLoadStageKind(St_Kind_Dummy);
    Rider_InitPools();
    vcInit();
}

void fn_gmInitTitleObjects(void) {
    gmLoadData();
    SimpleShadow_CreateManager();
    lbCbListInit();
    clobject_Init();
    mpInit();
    efInitVehicle();
    plInitAllPlayers();
    camInit();
    Item_Setup();
    stLoadData();
    stInit();
    stLoadStageKind(St_Kind_Dummy);
    Rider_InitPools();
    vcInit();
}

void gmFreeShadowsAndStage(void) {
    SimpleShadow_DestroyAll();
    stFree();
}

s8 var_AirRideSelect_CourseKindTable[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, -1 };

s8 AirRideSelect_GetCourseKind(s8 idx) {
    return var_AirRideSelect_CourseKindTable[idx];
}

s8 AirRideSelect_GetCourseIndex(s8 kind) {
    s8 r;
    if (kind == var_AirRideSelect_CourseKindTable[0]) r = 0;
    else if (kind == var_AirRideSelect_CourseKindTable[1]) r = 1;
    else if (kind == var_AirRideSelect_CourseKindTable[2]) r = 2;
    else if (kind == var_AirRideSelect_CourseKindTable[3]) r = 3;
    else if (kind == var_AirRideSelect_CourseKindTable[4]) r = 4;
    else if (kind == var_AirRideSelect_CourseKindTable[5]) r = 5;
    else if (kind == var_AirRideSelect_CourseKindTable[6]) r = 6;
    else if (kind == var_AirRideSelect_CourseKindTable[7]) r = 7;
    else if (kind == var_AirRideSelect_CourseKindTable[8]) r = 8;
    else r = 0;
    return r;
}

s8 Icon_CKindLinearTable[20] = { 18, 15, 10, 11, 2, 7, 3, 9, 1, 0, 17, 8, 6, 5, 4, 13, 12, 14, 16, 19 };

s8 Icon_GetCKindLinear(s8 idx) {
    return Icon_CKindLinearTable[idx];
}

/* the icon rows of the machine select (Icon_GetCKind(row, col)): two rows of 10 */
s8 Icon_CKindTable[2][10] = {
    { 15, 3, 9, 1, 0, 17, 8, 6, 5, 16 },
    { 18, 10, 11, 2, 7, 4, 13, 12, 14, 19 },
};

s8 Icon_GetCKind(s8 row, s8 col) {
    return Icon_CKindTable[row][col];
}

CharacterDesc Character_DescTable[20] = {
    { 0, 0, 1 }, { 0, 0, 0 }, { 0, 0, 12 }, { 0, 0, 7 }, { 0, 0, 6 }, { 0, 0, 11 }, { 0, 0, 9 }, { 0, 0, 5 }, { 0, 0, 3 }, { 0, 0, 2 },
    { 0, 0, 13 }, { 0, 0, 10 }, { 0, 1, 4 }, { 0, 1, 2 }, { 0, 1, 3 }, { 0, 0, 8 }, { 0, 0, 4 }, { 0, 0, 14 }, { 1, 1, 5 }, { 2, 0, 18 },
};

CharacterDesc* Character_GetDesc(s8 kind) {
    return &Character_DescTable[kind];
}

s8 Machine_StarCKindTable[20] = { 1, 0, 9, 8, 16, 7, 4, 3, 15, 6, 11, 5, 2, 10, 17, 1, 1, 1, 1, 0 };
s8 Machine_BikeCKindTable[8] = { 12, 12, 13, 14, 12, 12, 12, 12 };

s8 Machine_GetCKind(s8 is_bike, s8 kind) {
    if (is_bike == 0) {
        return Machine_StarCKindTable[kind];
    }
    return Machine_BikeCKindTable[kind];
}

s8 gmStadiumGroupTable[24] = { 0, 0, 0, 0, 1, 2, 3, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7 };

s8 gmGetStadiumGroup(s8 kind) {
    return gmStadiumGroupTable[kind];
}

s8 var_gmResultBoardCtKindTable[24] = { -1, -1, -1, -1, -1, -1, -1, 0, 1, 2, 5, 3, 7, 5, 6, 7, 7, 7, 9, 9, 7, 7 };

s8 gmGetResultBoardCtKind(s8 rule) {
    return var_gmResultBoardCtKindTable[rule];
}

s8 var_gmMenuStadiumGroupTable[24] = { 0, 0, 0, 0, 1, 2, 3, 5, 5, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 9 };

s8 gmGetMenuStadiumGroup(s8 idx) {
    return var_gmMenuStadiumGroupTable[idx];
}

s8 var_StadiumSelect_KindTable[24] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23 };

s8 StadiumSelect_GetStadiumKind(s8 idx) {
    return var_StadiumSelect_KindTable[idx];
}

s8 StadiumSelect_GetStadiumIndex(s8 kind) {
    s32 i;
    for (i = 0; i < 24; i++) {
        if (kind == (s8)var_StadiumSelect_KindTable[i]) {
            return i;
        }
    }
    return -1;
}

s8 Menu_StadiumGroupResultKindTable[12] = { 0, 2, 4, 3, -1, 6, 5, 0, 4, 0, -1, -1 };

s8 Menu_StadiumGroupToResultKind(s8 group) {
    return Menu_StadiumGroupResultKindTable[group];
}

s8 var_gmStadiumResultKindTable[24] = { 0, 0, 0, 0, 2, 4, 3, 6, 6, 5, 5, 5, 5, 5 };

s8 gmGetStadiumResultKind(s8 idx) {
    return var_gmStadiumResultKindTable[idx];
}

void MainMenu_PlayBGM(void) {
    if (MainMenu_GetSoundTestSong() == -1 || (s32)lbNetIsLinked() != 0) {
        lbaudio_PlayPrimaryBGM(0x3C);
    } else {
        lbaudio_PlayPrimaryBGM(MainMenu_GetSoundTestSong());
    }
}

void gmSetSoundTestSong(s8 v) {
    MainMenu_SetSoundTestSong(v);
}

void gmClearSoundTestSong(void) {
    MainMenu_ClearSoundTestSong();
}

/* fills race_info.setting for a Top Ride race of `mode` from GmGlobal.top_ride: the course, the music and the piyorin /
 * dareyanen / lantern switches always; the laps (<= 0: the course's own number), items, boost, yakumono, camera and
 * tempo only in mode 0, fixed values in the others */
void gmInitTopRideRaceInfo(s8 mode) {
    GmGlobal* src = gmGetGlobalP();
    GmGlobal* dst = gmGetGlobalP();

    dst->race_info.setting.mode = mode;
    dst->race_info.setting.course = src->top_ride.course;
    if (dst->race_info.setting.mode == 0) {
        if (src->top_ride.laps <= 0) {
            dst->race_info.setting.lapNum = CourseBgDesc_GetLapNum(dst->race_info.setting.course);
        } else {
            dst->race_info.setting.lapNum = src->top_ride.laps;
        }
        dst->race_info.setting.itemAmount = src->top_ride.item_amount;
        dst->race_info.setting.boostMode = src->top_ride.boost_mode;
        dst->race_info.setting.itemKind = src->top_ride.item_kind;
        dst->race_info.setting.yakumono = src->top_ride.yakumono;
        dst->race_info.setting.cameraKind = src->top_ride.camera_kind;
        dst->race_info.setting.cameraAngle = src->top_ride.camera_angle;
        dst->race_info.setting.gameTempo = src->top_ride.game_tempo;
        dst->race_info.setting.piyorinOn = src->top_ride.piyorin_on;
        dst->race_info.setting.dareyanenOn = src->top_ride.dareyanen_on;
        dst->race_info.setting.lanternOn = src->top_ride.lantern_on;
    } else {
        dst->race_info.setting.lapNum = 5;
        dst->race_info.setting.itemAmount = 0;
        dst->race_info.setting.boostMode = 1;
        dst->race_info.setting.itemKind = 0;
        dst->race_info.setting.yakumono = 1;
        dst->race_info.setting.cameraKind = 0;
        dst->race_info.setting.cameraAngle = 0;
        dst->race_info.setting.gameTempo = 1;
        dst->race_info.setting.piyorinOn = src->top_ride.piyorin_on;
        dst->race_info.setting.dareyanenOn = src->top_ride.dareyanen_on;
        dst->race_info.setting.lanternOn = src->top_ride.lantern_on;
    }
    dst->race_info.setting.demoFrames = 0x3C0;
    dst->race_info.setting.altBgm = src->top_ride.ura_bgm;
}

s8 gmGetTopRidePlayerKind(s8 player) {
    return gmGetGlobalP()->race_info.setting.players[player].kind;
}

void gmSetTopRidePlayerKind(s8 player, s8 kind) {
    gmGetGlobalP()->race_info.setting.players[player].kind = kind;
}

s8 gmGetTopRideColor(s8 player) {
    return gmGetGlobalP()->race_info.setting.players[player].color;
}

void gmSetTopRideColor(s8 player, s8 color) {
    gmGetGlobalP()->race_info.setting.players[player].color = color;
}

void gmSetTopRideHandicap(s8 player, s8 handicap) {
    GmGlobal* gp = gmGetGlobalP();
    RacePlayerInfo* p = &gp->race_info.setting.players[player];

    p->handicap = handicap;
}

void gmSetTopRidePort(s8 player, s8 port) {
    gmGetGlobalP()->race_info.setting.players[player].var_port = port;
}

void gmSetTopRideCpuLevel(s8 player, s8 cpu_level) {
    gmGetGlobalP()->race_info.setting.players[player].cpu_level = cpu_level;
}

s8 gmGetTopRideMachine(s8 player) {
    return gmGetGlobalP()->race_info.setting.players[player].radioControl;
}

void gmSetTopRideMachine(s8 player, s8 machine) {
    GmGlobal* gp = gmGetGlobalP();
    RacePlayerInfo* p = &gp->race_info.setting.players[player];

    p->radioControl = machine;
}

void gmSetTopRideRumble(s8 player, s8 rumble) {
    gmGetGlobalP()->race_info.setting.players[player].rumble = rumble;
}

u8 gmGetTopRideResultRank(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    return g->race_info.result.resultRank[player];
}

s32 gmGetTopRideRaceFrames(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    return g->race_info.result.raceFrames[player];
}

s32 gmGetTopRideCourseRecord(void) {
    return gmGetGlobalP()->race_info.result.courseRecord;
}

s64 gmGetTopRideRecordDate(void) {
    return gmGetGlobalP()->race_info.result.recordDate;
}

s8 gmIsAirRideCourseUnlocked(s8 course) {
    gmGetGlobalP();
    if (course != 8) {
        return 0;
    }
    if ((s32)lbNetIsLinked() != 0) {
        return gmIsAirRideRewardUnlocked(0x22);
    }
    return ClearChecker_CheckUnlocked(0, 0x22);
}

s8 gmIsStadiumDefaultUnlocked(s8 kind) {
    switch (kind) {
    case 0:
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 23:
        return 1;
    }
    return 0;
}

s8 gmIsStadiumUnlocked(s8 kind) {
    s32 id;

    switch (kind) {
    case 3:
        id = 0x25;
        break;
    case 8:
        id = 0x26;
        break;
    case 11:
        id = 0x27;
        break;
    case 12:
        id = 0x28;
        break;
    case 13:
        id = 0x29;
        break;
    case 22:
        id = 0x2A;
        break;
    default:
        return 0;
    }
    if ((s32)lbNetIsLinked() != 0) {
        return gmIsCityRewardUnlocked(id);
    }
    return ClearChecker_CheckUnlocked(2, id);
}

/* Ported from the recovered C in refs/kar_wj (identical DOL); attribution: that project's authors. */

static inline s8 isDefaultStadiumOpen(s8 kind)
{
    if (gmIsStadiumDefaultUnlocked(kind) != 0) {
        if (gmIsStadiumOpen(kind) != 0) {
            return TRUE;
        } else {
            return FALSE;
        }
    } else {
        return FALSE;
    }
}

s8 gmIsStadiumAvailable(s8 kind)
{
    s8 unlocked;

    if (gmIsStadiumDefaultUnlocked(kind) != 0) {
        unlocked = isDefaultStadiumOpen(kind);
    } else {
        unlocked = gmIsStadiumUnlocked(kind);
    }
    return unlocked;
}

s8 TitleScreen_CheckMachineUnlocked(s8 is_bike, s8 machine_kind) {
    s32 id;

    if (is_bike == 0) {
        switch (machine_kind) {
        case 2:
            id = 0x13;
            break;
        case 3:
            id = 0x1A;
            break;
        case 5:
            id = 0x16;
            break;
        case 6:
            id = 0x18;
            break;
        case 7:
            id = 0x19;
            break;
        case 9:
            id = 0x14;
            break;
        case 10:
            id = 0x1C;
            break;
        case 11:
            id = 0x15;
            break;
        case 12:
            id = 0x1D;
            break;
        case 13:
            id = 0x1E;
            break;
        default:
            return 0;
        }
    } else if (is_bike == 1) {
        switch (machine_kind) {
        case 2:
            id = 0x17;
            break;
        case 4:
            id = 0x1B;
            break;
        case 3:
            id = 0x1F;
            break;
        default:
            return 0;
        }
    }
    if ((s32)lbNetIsLinked() != 0) {
        return gmIsAirRideRewardUnlocked(id);
    }
    return ClearChecker_CheckUnlocked(0, id);
}

s8 gmIsRiderUnlocked(s8 kind) {
    s32 id;

    switch (kind) {
    case 1:
        id = 0x20;
        break;
    case 2:
        id = 0x21;
        break;
    default:
        return 0;
    }
    if ((s32)lbNetIsLinked() != 0) {
        return gmIsAirRideRewardUnlocked(id);
    }
    return ClearChecker_CheckUnlocked(0, id);
}

s8 CityTrial_CheckLegendaryMachineUnlocked(s32 machine_kind) {
    s32 id;

    switch (machine_kind) {
    case 4:
        id = 0x22;
        break;
    case 8:
        id = 0x1E;
        break;
    default:
        return 0;
    }
    if ((s32)lbNetIsLinked() != 0) {
        return gmIsCityRewardUnlocked(id);
    }
    return ClearChecker_CheckUnlocked(2, id);
}

s8 fn_gmIsAirRideMovieUnlocked(s8 movie) {
    s32 id;

    switch (movie) {
    case 1:
        id = 0x23;
        break;
    case 2:
        id = 0x24;
        break;
    default:
        return 0;
    }
    if ((s32)lbNetIsLinked() != 0) {
        return gmIsAirRideRewardUnlocked(id);
    }
    return ClearChecker_CheckUnlocked(0, id);
}

void gmSetAllClearcheckerFlags(void) {
    GmClearChecker0* p0;
    GmClearChecker1* p1;
    GmClearChecker2* p2;
    s32 i;

    gmGetClearcheckerP();
    p0 = gmGetClearcheckerAirRideP();
    p1 = gmGetClearcheckerTopRideP();
    p2 = gmGetClearcheckerCityP();
                for (i = 0; i < 0x78; i++) {
        p0->head.flags[i] = 4;
        p1->head.flags[i] = 4;
        p2->head.flags[i] = 4;
    }
    p0->head.complete = 1;
    p1->head.complete = 1;
    p2->head.complete = 1;
}

s32 gmIsEndingPending(u8 type) {
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    if (p->ending_shown != 0) {
        return FALSE;
    }
    return p->ending_unlocked != 0;
}

void gmSetEndingShown(u8 type) {
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    p->ending_shown |= 1;
}

s8 Pause_CheckStatsUnlocked(void) {
    if ((s32)lbNetIsLinked() != 0) {
        return gmIsCityRewardUnlocked(0x2B);
    }
    return ClearChecker_CheckUnlocked(2, 0x2B);
}

static inline s8 fn_inline_bit(void) {
    return gmGetGlobalP()->options.is_replay;
}

BOOL fn_gmShouldResetGameCache(void) {
    u32 flags = gmGetHSDUpdate()->direction;
    GmGlobal* gp;

    switch (gmGetSceneData()->mode_cur) {
    case 4:
        if (fn_inline_bit()) {
            return TRUE;
        }
        if (flags & 0x10) {
            OSReport("air z \n");
            return FALSE;
        }
        if (gmGetAirRideData()->mode == 0 && (flags & 0x100)) {
            return FALSE;
        }
        break;
    case 6:
        if (gmGetCityData()->mode != 0 && (flags & 0x10)) {
            return FALSE;
        }
        if (gmIsInStadium()) {
            gmGetCityData();
            gp = gmGetGlobalP();
            switch (gmGetGlobalP()->options.rule) {
            case 9:
                return gp->stadium.round == 1;
            case 11:
                return gp->stadium.round == 1;
            }
        }
        break;
    }
    return TRUE;
}

BOOL gmIsLegendaryAssembling(void) {
    return gmGetGlobalP()->race.legendary_assembly_gobj != NULL;
}

void gmSetLegendaryAssemblyGObj(struct HSD_GObj* gobj) {
    gmGetGlobalP()->race.legendary_assembly_gobj = gobj;
}

BOOL gmIsLegendaryHitstopActive(void) {
    return gmGetGlobalP()->race.hitstop_gobj != NULL;
}

void gmSetLegendaryHitstopGObj(struct HSD_GObj* gobj) {
    gmGetGlobalP()->race.hitstop_gobj = gobj;
}

struct HSD_GObj* gmGetLegendaryHitstopGObj(void) {
    return gmGetGlobalP()->race.hitstop_gobj;
}

f32 gmGetStadiumHpRatioGap(void) {
    return gmGetGlobalP()->stadium.hp_ratio_gap;
}
