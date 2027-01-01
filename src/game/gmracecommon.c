#include "types.h"
#include "dolphin/os.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbarchive.h"
#include "game/lbfade.h"
#include "game/gmglobal.h"
#include "game/gmracecommon.h"
#include "game/grcoursespline.h"
#include "game/cpdata.h"
#include "game/greventgenerator.h"
#include "game/lbkdcoll.h"
#include "game/plclearcheckerlib.h"
#include "game/mnlib.h"
#include "msl/string.h"
#include "game/lbnet.h"
#include "game/gmclearchecker.h"
#include "game/stage.h"
#include "game/iflib.h"
#include "game/effect.h"
#include "game/lbaudio.h"
#include "game/ifwork.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/cmlib.h"
#include "game/grlib.h"

static GmDataAll* stc_gmDataAll;
static GmRaceUserData* gmRaceUserData; /* the race manager's user data */

void gmLoadData(void) {
    lbLoadArchive(0, "GmData.dat", &stc_gmDataAll, "gmDataAll", 0);
}

GmDataAll* gmGetDataAll(void) {
    return stc_gmDataAll;
}

/* Every pool value is a literal except 60, 11.43, 100000 (the speed formula of updateSpeeds) and the two course offsets of
   checkDistGoal. Their slots sit before their first use (ahead of Respawner_Update's 1.0f and Game_Think's 50.0f), so they
   stay named definitions placed at those points and read through (*(const f32*)&X). */

void gmGetLapTime(s32* out_minutes, s32* out_seconds,
                                   s32* out_centiseconds)
{
    GmGlobal* work;
    GmRaceUserData* counters;
    s32 player_id;
    s32 old_seconds;
    s32 current_seconds;
    s32 old_frame;
    s32 frame;
    s32 elapsed_seconds;
    s32 elapsed_frame;
    s32 total_frames;

    work = gmGetGlobalP();
    counters = gmRaceUserData;
    player_id = 0;
    for (;;) {
        if (gmGetPlyPKind(player_id) == 0) {
            break;
        }
        player_id++;
        if (player_id >= 4) {
            break;
        }
    }

    old_seconds = counters->lap_start[player_id] / 60;
    old_frame = counters->lap_start[player_id] % 60;
    current_seconds = work->race.seconds;
    frame = work->race.frame;

    elapsed_seconds = current_seconds - old_seconds;
    elapsed_frame = frame - old_frame;
    if (elapsed_frame < 0) {
        elapsed_seconds--;
        elapsed_frame += 60;
    }

    total_frames = elapsed_frame + elapsed_seconds * 60;
    if (total_frames >= 0x57E40) {
        *out_minutes = 99;
        *out_seconds = 59;
        *out_centiseconds = 99;
    } else {
        s32 frame_remainder = elapsed_frame % 60;

        *out_minutes = elapsed_seconds / 60;
        *out_seconds = elapsed_seconds % 60;
        *out_centiseconds = (s32) (99.0f *
                                   (f32) frame_remainder /
                                   59.0f);
    }
}

void gmStartRaceBgm(void) {
    GmGlobal* g = gmGetGlobalP();
    s32 id;
    s32 unlocked;
    s32 ura;
    s32 hi;

    if (gmIsTitleMode()) {
        return;
    }
    if (!g->options.is_play_music) {
        return;
    }
    if (g->options.bgm_override == 1) {
        ura = 0;
        id = stGetUraBgmUnlock(g->options.map);
        if (id != -1) {
            if (lbNetIsLinked()) {
                hi = id >> 16;
                if (hi == 0) {
                    unlocked = gmIsAirRideRewardUnlocked((s8)(u16)id);
                } else if (hi == 2) {
                    unlocked = gmIsCityRewardUnlocked((s8)(u16)id);
                }
            } else {
                unlocked = ClearChecker_CheckUnlocked(id >> 16, id);
            }
        } else {
            unlocked = 0;
        }
        if (unlocked) {
            if (g->options.is_always_ura_bgm) {
                ura = 1;
            } else {
                id = stGetCurrentUraBgmChanceRate();
                if (id > HSD_Randi(100)) {
                    ura = 1;
                }
            }
        }
        if (ura) {
            lbaudio_PlayPrimaryBGM(stGetCurrentUraBgmId());
        } else {
            lbaudio_PlayPrimaryBGM(stGetCurrentBgmId());
        }
    } else {
        lbaudio_PlayPrimaryBGM(g->options.bgm_override);
    }
}

/* Game_Think's per-frame speed update, a plain static compiled here: the original pools its 60.0f / 11.428572f /
 * 100000.0f before Respawner_Update's literals; -inline auto expands it into Game_Think. */
static void updateSpeeds(void) {
    Vec3 v;
    GmRaceState* st = &gmGetGlobalP()->race;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) != 4) {
            plGetMoveDelta(i, &v);
{ f32 b = 11.428572f; f32 a = 60.0f; f32 c = 100000.0f; st->speed[i] = a * (a * (a * (b * PSVECMag(&v)))) / c; }
        }
    }
}

void Respawner_Update(void) {
    GmGlobal* g = gmGetGlobalP();
    GmRaceState* race = &g->race;
    s32 i;
    HSD_CObj* r;

    if (g->race.phase == 4 && gmGetFreezeGameFlag()) {
        return;
    }
    if (gmCheckFreezeGameFlag(2)) {
        return;
    }
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 4) {
            continue;
        }
        if (gmRaceUserData->respawn_timer[i] <= 0) {
            if (plIsFallDeath(i) && !race->retired[i]) {
                gmRaceUserData->respawn_timer[i] = 150;
            }
            continue;
        }
        gmRaceUserData->respawn_timer[i]--;
        if (gmRaceUserData->respawn_timer[i] == 90) {
            s32 view;
            if ((view = gmGetPlyViewIndex(i)) != -1) {
                if (!race->retired[i]) {
                    r = camGetCObj(view);
                    if (r) {
                        gmRaceUserData->respawn_fade[i] = lbfade_Create(32);
                        if (gmRaceUserData->respawn_fade[i]) {
                            lbfade_SetGXLink(gmRaceUserData->respawn_fade[i], 1);
                            lbfade_SetCObj(gmRaceUserData->respawn_fade[i], r);
                            lbfade_FadeOutToBlack(gmRaceUserData->respawn_fade[i], 60);
                        }
                    }
                }
            } else {
                gmRaceUserData->respawn_fade[i] = 0;
            }
        } else if (gmRaceUserData->respawn_timer[i] == 30) {
            if (plCheckIsWalking(i) && gmGetRule() != 14) {
                race->retired[i] = 1;
            } else if (gmIsPermaDeathEnabled()) {
                race->retired[i] = 1;
            } else if (gmIsPermaDeathEnabled()) {
                race->retired[i] = 1;
            } else {
                race->retired[i] = 0;
                if (gmRaceUserData->respawn_fade[i]) {
                    lbfade_FadeInFromBlack(gmRaceUserData->respawn_fade[i], 30);
                }
                plSetRebirthReq(i, 1);
                if (g->options.rule == 14) {
                    plSetHp(i, 1.0f);
                }
            }
        } else if (gmRaceUserData->respawn_timer[i] == 0) {
            if (gmRaceUserData->respawn_fade[i] && !race->retired[i]) {
                lbfade_Destroy(gmRaceUserData->respawn_fade[i]);
                gmRaceUserData->respawn_fade[i] = 0;
            }
        }
    }
}

static void gmRaceCompleteLap(s32 player) {
    GmGlobal* work = gmGetGlobalP();
    GmRaceState* results;
    s32 slot;
    s32 did_update = 0;

    results = &work->race;

    if (results->laps_done[player] >= results->lap[player]) {
        return;
    }

    results->laps_done[player]++;
    switch (work->options.rule) {
    case 0:
    case 4:
    case 0xF:
        if (results->laps_done[player] == work->options.laps - 1 &&
            gmGetPlyHudView(player) != -1) {
            Game_CreateFinalLap(player);
        }
        if (results->laps_done[player] > work->options.laps) {
            return;
        }
        break;
    }

    if (results->lap_time[player][2] != 0) {
        results->lap_time[player][0] = results->lap_time[player][1];
        results->lap_num[player][0] = results->lap_num[player][1];
        results->lap_time[player][1] = results->lap_time[player][2];
        results->lap_num[player][1] = results->lap_num[player][2];
    }

    slot = 0;
    if (((s32*)results->lap_time)[player * 3] != 0) {
        slot = 1;
        if (((s32*)results->lap_time[0] + 1)[player * 3] != 0) {
            slot = 2;
        }
    }

    results->lap_time[player][slot] = results->frame + results->seconds * 0x3C;
    results->lap_time[player][slot] -= gmRaceUserData->lap_start[player];
    results->lap_num[player][slot] = results->laps_done[player];

    if (results->best_lap[player] == 0 ||
        results->lap_time[player][slot] < results->best_lap[player]) {
        results->best_lap[player] = results->lap_time[player][slot];
        OSTicksToCalendarTime(OSGetTime(), &results->cal[player]);
        results->lap_record[player][slot] = 1;
        did_update = 1;
        camApplyFlash(camGetRiderCam(player), 6, 0);
        plRequestQuakeEffect(player, 0);
    }

    gmRaceUserData->lap_start[player] = results->frame + results->seconds * 0x3C;
    cpCheerLap(player, did_update);
    if (gmGetAirRideMode() == 2) {
        ghFinishLapRecord();
    }

    if (results->goal[player] == 0) {
        plRecordLapEnd(player);
        plRecordLapStart(player);
        AirRide_CheckPlayerFreeRunLapObjectives(player);
    }

    if (work->options.rule == 0 && plIsViewOn(camGetNumberByPlayer(player)) != 0) {
        if (did_update != 0) {
            lbaudio_PlaySFXFullVolume(SFX_info_score_new);
        } else {
            lbaudio_PlaySFXFullVolume(SFX_info_score);
        }
    }
}

void gmRaceUpdateLaps(void)
{
    GmRaceState* results;
    CoursePos data;
    s32 i;

    results = &gmGetGlobalP()->race;
    for (i = 0; i < 5; i++) {
        f32 progress;
        u8 state;

        if (plGetPKind(i) == 4) {
            continue;
        }
        plGetCoursePos(i, &data);
        if (data.id == -1) {
            return;
        }
        if (results->finished[i] != 0) {
            continue;
        }
        if (plIsWrongWay(i) != 0 && gmGetPlyHudView(i) != -1) {
            Game_CreateWrongWay(i);
        }
        gmRaceUserData->course_id[i] = data.id;
        gmRaceUserData->course_t[i] = data.t;
        progress = data.rate;
        results->course_rate[i] = progress;

        state = results->lap_section[i];
        switch ((s8) state) {
        case 0:
            if (progress >= 0.3333f &&
                progress < 0.6666f) {
                results->lap_section[i] = state + 1;
            }
            if (progress >= 0.6666f &&
                progress < 1.0f) {
                results->lap_section[i] = 2;
                if (results->lap[i] >= 0) {
                    results->lap[i]--;
                }
            }
            break;
        case 1:
            if (progress >= 0.6666f) {
                results->lap_section[i] = state + 1;
            }
            if (progress >= 0.0f &&
                progress < 0.3333f) {
                results->lap_section[i]--;
            }
            break;
        case 2:
            if ((progress >= 0.0f &&
                 progress < 0.3333f) ||
                progress >= 1.0f) {
                results->lap_section[i] = 0;
                results->lap[i]++;
                gmRaceCompleteLap(i);
            }
            if (progress >= 0.3333f &&
                progress < 0.6666f) {
                results->lap_section[i]--;
            }
            break;
        }

        results->dist[i] =
            (f32) results->lap[i] * results->course_len +
            results->course_rate[i] * results->course_len;
        if (results->dist[i] < 0.0f) {
            results->dist[i] = 0.0f;
        }
    }
}

s32 gmRaceUpdateLapSection(s32 i) {
    GmRaceState* sub = &gmGetGlobalP()->race;
    CoursePos info;
    f32 v;

    plGetCoursePos(i, &info);
    if (info.id == -1) {
        return 0;
    }
    gmRaceUserData->course_id[i] = info.id;
    gmRaceUserData->course_t[i] = info.t;
    v = info.rate;
    sub->course_rate[i] = v;
    switch (sub->lap_section[i]) {
    case 0:
        if (v >= 0.3333f && v < 0.6666f) {
            sub->lap_section[i]++;
        }
        if (v >= 0.6666f && v < 1.0f) {
            sub->lap_section[i] = 2;
            if (sub->lap[i] >= 0) {
                sub->lap[i]--;
            }
        }
        break;
    case 1:
        if (v >= 0.6666f) {
            sub->lap_section[i]++;
        }
        if (v >= 0.0f && v < 0.3333f) {
            sub->lap_section[i]--;
        }
        break;
    case 2:
        if ((v >= 0.0f && v < 0.3333f) || v >= 1.0f) {
            sub->lap_section[i] = 0;
            return 1;
        }
        if (v >= 0.3333f && v < 0.6666f) {
            sub->lap_section[i]--;
        }
        break;
    }
    return 0;
}

static inline s32 lapOf(f32 x) {
    return x / 0.304788f;
}

void gmRaceUpdateRankByTime(void) {
    GmRaceState* sub = &gmGetGlobalP()->race;
    s32 i;
    s32 j;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 4) {
            continue;
        }
        if (sub->finished[i]) {
            continue;
        }
        sub->rank[i] = 0;
        for (j = 0; j < 5; j++) {
            if (i == j) {
                continue;
            }
            if (plGetPKind(j) == 4) {
                continue;
            }
            if (sub->finished[j]) {
                continue;
            }
            if (sub->goal[i]) {
                if (sub->goal[j] && sub->time[i] > sub->time[j]) {
                    sub->rank[i]++;
                }
            } else if (sub->goal[j]) {
                sub->rank[i]++;
            } else {
                s32 a = lapOf(sub->dist[i]);
                s32 b = lapOf(sub->dist[j]);
                if (a < b) {
                    sub->rank[i]++;
                }
            }
        }
    }
}

void gmRaceUpdateRankByScore(void) {
    GmRaceState* sub = &gmGetGlobalP()->race;
    s32 i;
    s32 j;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 4) {
            continue;
        }
        if (sub->finished[i]) {
            continue;
        }
        sub->rank[i] = 0;
        for (j = 0; j < 5; j++) {
            if (i != j && plGetPKind(j) != 4 && !sub->finished[j] && sub->score[i] < sub->score[j]) {
                sub->rank[i]++;
            }
        }
    }
}

void gmRaceUpdateRankByDistance(void) {
    GmRaceState* sub = &gmGetGlobalP()->race;
    s32 i;
    s32 j;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 4) {
            continue;
        }
        if (sub->finished[i]) {
            continue;
        }
        sub->rank[i] = 0;
        for (j = 0; j < 5; j++) {
            if (i != j && plGetPKind(j) != 4 && !sub->finished[j]) {
                s32 a = lapOf(sub->dist[i]);
                s32 b = lapOf(sub->dist[j]);
                if (a < b) {
                    sub->rank[i]++;
                }
            }
        }
    }
}

s32 gmCheckRaceGoal(s32 player) {
    GmGlobal* work = gmGetGlobalP();
    GmRaceState* results = &work->race;
    s32 ret = 0;

    if (plGetPKind(player) != 4) {
        if (results->goal[player] != 0) {
            ret = 1;
        } else if (results->lap[player] >= work->options.laps) {
            results->goal[player] = 1;
            results->time[player] = results->frame + results->seconds * 0x3C;
            OSTicksToCalendarTime(OSGetTime(), &results->cal[player]);

            if (plGetPKind(player) == 1) {
                ifCreateOpponentFinishElement(player);
                lbaudio_PlayFanfareSFX(SFX_fanf_goal_cpu);
                plRequestQuakeEffect(player, 0);
            } else {
                if (camGetNumberByPlayer(player) != -1) {
                    results = (GmRaceState*)((u8*)results + player);
                    work = (GmGlobal*)(s32)results->rank[0];

                    if (gmGetGlobalP()->options.is_play_music) {
                        if ((s32)work == 0) {
                            gmRaceUserData->bgm_timer = 0x12C;
                            fn_lbaudio_DuckBGMVolume(0x19, 1);
                            lbaudio_PlayFanfareSFX(SFX_fanf_goal_1st);
                        } else {
                            lbaudio_PlayFanfareSFX(SFX_fanf_goal_other);
                        }
                    }

                    cpCheerGoal(player, results->rank[0]);
                    camApplyFlash(camGetRiderCam(player), 7, 0);
                    plRequestQuakeEffect(player, 1);
                    plStartFinishEffect(player);
                }
            }

            if (plGetPKind(player) == 0 && gmGetPlyHudView(player) != -1) {
                ifCreateFinish(player);
            }

            plclearcheckerlib_SetGoalFlags(player);
            AirRide_CheckPlayerFinishObjectives(player);
            ret = 1;
        } else if (plGetPKind(player) == 1) {
            ret = 1;
        }
    }

    return ret;
}

s32 gmUpdateAirGlider(s32 idx) {
    Vec3 v;
    GmRaceState* g = &gmGetGlobalP()->race;

    plGetPosition(idx, &v);
    switch (gmRaceUserData->phase[idx]) {
    case 0:
        if (grGetAirGliderDistance(&v) >= 0.0f) {
            gmRaceUserData->phase[idx] = 1;
            Game_CreateFlightDistanceMachineIconElement(idx);
        }
        break;
    case 1:
        g->dist[idx] = 11.428572f * grGetAirGliderDistance(&v) / 100.0f;
        if (g->dist[idx] < 0.0f) {
            g->dist[idx] = 0.0f;
        }
        if (plIsAdhered(idx) != 0) {
            if (v.x < 0.0f) {
                v.x += 2.0f;
            } else {
                v.x -= 2.0f;
            }
            switch (plGetVcKind(idx)) {
            case 8:
                v.y -= 1.8f;
                break;
            case 9:
                v.y -= 3.0f;
                break;
            case 21:
            case 23:
                v.y -= 2.6f;
                break;
            case 22:
                v.y -= 4.0f;
                break;
            default:
                v.y -= 1.2f;
                break;
            }
            fn_grCreateAirGliderMarker(&v);
            g->goal[idx] = 1;
            gmRaceUserData->phase[idx] = 2;
            Game_CreateScoreAg(idx);
            OSTicksToCalendarTime(OSGetTime(), &g->cal[idx]);
        }
        break;
    default:
        return 1;
    }
    return 0;
}

void fn_80010FA8(struct HitObject* victim, struct HitObject* attacker) {
}

void Game_CreateHitRiderIcon(s32 a, s32 b, s32 c) {
    Game_CreateHitIconElement(a, 0, c + b * 10);
}

void fn_Game_AddHitIcon(s32 idx, s32 b) {
    Game_CreateHitIconElement(idx, 1, b);
    gmRaceUserData->count[idx]++;
}

static inline void tickBgmFade(void) {
    gmGetGlobalP();
    if (gmRaceUserData->bgm_timer > 0) {
        gmRaceUserData->bgm_timer--;
        if (gmRaceUserData->bgm_timer == 0) {
            fn_lbaudio_DuckBGMVolume(0xFF, 1);
        } else if (gmRaceUserData->bgm_timer == 0x78) {
            fn_lbaudio_DuckBGMVolume(0xFF, 0x78);
        }
    }
}

static inline void tickClock(void) {
    GmGlobal* gm = gmGetGlobalP();
    gm->race.frame++;
    if (gm->race.frame >= 60) {
        gm->race.seconds++;
        gm->race.frame -= 60;
    }
}

static inline s32 checkGoal(s32 i) {
    GmRaceState* st = &gmGetGlobalP()->race;
    s32 n;
    s32 k;

    if (st->finished[i]) {
        return 1;
    }
    if (st->goal[i]) {
        return 0;
    }
    if (plIsKO(i) || st->retired[i]) {
        n = 0;
        for (k = 0; k < 4; k++) {
            if (st->finished[k]) {
                n++;
            }
        }
        st->rank[i] = gmRaceUserData->numPlayers - n - 1;
        if (gmGetPlyHudView(i) != -1) {
            Game_CreateRetire(i);
        }
        st->finished[i] = 1;
        return 1;
    }
    return 0;
}

static inline s32 checkTimeUp(s32 i) {
    GmGlobal* gm = gmGetGlobalP();
    GmRaceState* st = &gm->race;

    if (st->seconds >= gm->options.time_limit) {
        lbaudio_PlaySFXFullVolume(SFX_city_info_timeup);
        cpCheerTimeUp();
        if (gmGetPlyHudView(i) != -1) {
            ifCreateTimeUp(i);
        }
        OSTicksToCalendarTime(OSGetTime(), &st->cal[i]);
        return 1;
    }
    return 0;
}

static inline s32 distRank(f32 d) {
    return d / 0.304788f;
}

static inline void calcRanksByDist(void) {
    GmRaceState* st = &gmGetGlobalP()->race;
    s32 i;
    s32 j;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) != 4) {
            if (!st->finished[i]) {
                st->rank[i] = 0;
                for (j = 0; j < 5; j++) {
                    if (i != j && plGetPKind(j) != 4 && !st->finished[j]) {
                        if (st->goal[i]) {
                            if (st->goal[j] && st->time[i] > st->time[j]) {
                                st->rank[i]++;
                            }
                        } else if (st->goal[j]) {
                            st->rank[i]++;
                        } else if (distRank(st->dist[i]) < (s32)(st->dist[j] / 0.304788f)) {
                            st->rank[i]++;
                        }
                    }
                }
            }
        }
    }
}

static inline void calcRanksByDist2(void) {
    GmRaceState* st = &gmGetGlobalP()->race;
    s32 i;
    s32 j;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) != 4) {
            if (!st->finished[i]) {
                for (st->rank[i] = j = 0; j < 5; j++) {
                    if (i != j && plGetPKind(j) != 4 && !st->finished[j]) {
                        if (st->goal[i]) {
                            if (st->goal[j] && st->time[i] > st->time[j]) {
                                st->rank[i]++;
                            }
                        } else if (st->goal[j]) {
                            st->rank[i]++;
                        } else if (distRank(st->dist[i]) < (s32)(st->dist[j] / 0.304788f)) {
                            st->rank[i]++;
                        }
                    }
                }
            }
        }
    }
}

/* a plain static: the original pools its -1851.5f / -14.8f before Game_Think's own literals */
static s32 checkDistGoal(s32 i) {
    Vec3 v;
    GmRaceState* st = &gmGetGlobalP()->race;
    f32 d;

    plGetPosition(i, &v);
    switch (gmRaceUserData->phase[i]) {
    case 0:
        if (v.x >= -1851.5f) {
            gmRaceUserData->phase[i] = 1;
            Game_CreateHighJumpOpponentHeightElement(i);
        }
        break;
    case 1:
        if (st->dist[i] < -14.8f + v.y) {
            st->dist[i] = -14.8f + v.y;
        }
        if (plIsAdhered(i)) {
            st->goal[i] = 1;
            gmRaceUserData->phase[i] = 2;
            Game_CreateScoreHj(i);
            OSTicksToCalendarTime(OSGetTime(), &st->cal[i]);
        }
        break;
    default:
        return 1;
    }
    return 0;
}

static inline void startFade(s32 len) {
    gmGetGlobalP();
    if (gmRaceUserData->fade == 0 && lbfade_IsFinished(1)) {
        lbfade_FadeOutToWhite(1, len - 1);
        gmRaceUserData->fade = len;
    }
}

static inline void tickFade(void) {
    GmGlobal* gm = gmGetGlobalP();
    if (gmRaceUserData->fade > 0) {
        gmRaceUserData->fade--;
        if (gmRaceUserData->fade == 0) {
            gmRaceUserData->fade = -1;
            gm->race.phase = 6;
            gmStoreDirection(0x100);
            gmExitMinor();
            lbaudio_StopBGM();
            lbaudio_StopAllFGM();
            lbStopRumbleAll();
        }
    }
}

void Game_Think(HSD_GObj* gobj) {
    GmGlobal* gm;
    s32 j;
    s32 i;
    GmRaceState* st;
    GmGameParams* data;
    GmStadiumState* rec;
    s32 count;
    s32 other;

    gm = gmGetGlobalP();
    st = &gm->race;
    rec = &gm->stadium;
    data = stc_gmDataAll->game_params;
    count = 0;
    other = 0;

    gmRaceUserData->timer++;
    tickBgmFade();
    updateSpeeds();
    Respawner_Update();
    AirRide_CheckObjectivesPerFrame();

    switch (st->phase) {
    case 1:
        st->phase = 2;
        gmStartRaceBgm();
        if (grIsCourse()) {
            st->course_len = 11.428572f * grGetCourseLength() / 100.0f;
        } else {
            st->course_len = 0.0f;
        }
        break;
    case 2:
        if (gmIsTitleMode()) {
            gmRaceUserData->timer = 0;
            st->phase = 3;
            ifShowAllPlayerPanels();
        } else if (gmIsInStadium() == 1 && gmGetStadiumRound() >= 1) {
            if (gmRaceUserData->timer >= 20) {
                gmRaceUserData->timer = 0;
                st->phase = 3;
                ifShowAllPlayerPanels();
                if (gm->options.rule == 9 || gm->options.rule == 11) {
                    Game_CreateRound(rec->round);
                }
            }
        } else if (gmRaceUserData->timer >= data->startDelay) {
            for (i = 0; i < 4; i++) {
                if (plIsViewOn(i)) {
                    if (gmIsInStadium()) {
                        Game_CreateSignalGoElement(i);
                    } else {
                        Game_CreateReadyGoElement(i);
                    }
                }
            }
            if (gm->options.rule == 9 || gm->options.rule == 11) {
                Game_CreateRound(rec->round);
            }
            ifShowAllPlayerPanels();
            gmRaceUserData->timer = 0;
            st->phase = 3;
        }
        break;
    case 3:
        gmApplyHandicapStats();
        if (gmIsTitleMode()) {
            st->phase = 0;
            plStartRace();
            mnDestroyLoadingCObj();
        } else if (gmIsInStadium() == 1 && gmGetStadiumRound() >= 1) {
            if (gmRaceUserData->timer >= 40) {
                gmRaceUserData->timer = 0;
                st->phase = 0;
                plStartRace();
                mnDestroyLoadingCObj();
                lbaudio_PlaySFXFullVolume(SFX_info_timecount2);
            }
        } else {
            if (gmRaceUserData->timer == (s32)(50.0f / data->cue_rate) ||
                gmRaceUserData->timer == (s32)(30.0f / data->cue_rate) ||
                gmRaceUserData->timer == (s32)(10.0f / data->cue_rate)) {
                if (gmIsInStadium()) {
                    lbaudio_PlaySFXFullVolume(SFX_info_timecount1);
                } else {
                    lbaudio_PlaySFXFullVolume(SFX_info_startcount1);
                }
            }
            if ((f32)gmRaceUserData->timer >= 70.0f / data->cue_rate) {
                st->phase = 0;
                plStartRace();
                mnDestroyLoadingCObj();
                if (gm->options.rule == 13 || gm->options.rule == 14) {
                    lbaudio_PlaySFXFullVolume(SFX_info_gong);
                } else if (gmIsInStadium()) {
                    lbaudio_PlaySFXFullVolume(SFX_info_timecount2);
                } else {
                    lbaudio_PlaySFXFullVolume(SFX_info_startcount2);
                }
            }
        }
        break;
    case 0:
        tickClock();
        if (st->frame == 2 && st->seconds == 0) {
            Game_SetMapkirby4RateLimits();
        }
        plUpdateWalkAndCannonStats();
        switch (gm->options.rule) {
        case 0:
        case 4:
        case 7:
        case 15:
            gmRaceUpdateLaps();
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkGoal(i)) {
                        count++;
                    } else if (gmCheckRaceGoal(i)) {
                        count++;
                    }
                }
                if (gm->options.rule == 0 && gm->options.hitpoint && st->finished[i]) {
                    other++;
                }
            }
            calcRanksByDist2();
            gmUpdateRaceDistGaps();
            gmTickBoostLevels();
            if (gmGetAirRideMode() == 2) {
                ghRecordPos();
            }
            break;
        case 3:
            gmRaceUpdateLaps();
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkGoal(i)) {
                        count++;
                    }
                }
            }
            calcRanksByDist();
            ghRecordPos();
            break;
        case 1:
            gmRaceUpdateLaps();
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkGoal(i)) {
                        count++;
                    } else if (checkTimeUp(i)) {
                        count++;
                    } else if (plGetPKind(i) == 1) {
                        count++;
                    }
                }
                if (gm->options.hitpoint && st->finished[i]) {
                    other++;
                }
            }
            calcRanksByDist();
            gmUpdateRaceDistGaps();
            gmTickBoostLevels();
            break;
        case 13:
            CityTrial_CheckStadiumKOObjectives();
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkGoal(i)) {
                        count++;
                    } else if (checkTimeUp(i)) {
                        count++;
                    } else {
                        st->score[i] = gmRaceUserData->count[i];
                    }
                }
            }
            gmRaceUpdateRankByScore();
            break;
        case 5:
            if (gmGetRaceTimeLeft() == 1800) {
                lbaudio_PlayCityIsogiBGM();
                if (CityEvent_GetActiveKind() == -1) {
                    lbaudio_PlaySFXFullVolume(SFX_info_time_warning);
                }
            }
            fn_8004E5B8();
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkTimeUp(i)) {
                        count++;
                        plclearcheckerlib_SetTimeUpFlags(i);
                    }
                }
            }
            CityTrial_GrowCpuStats();
            break;
        case 6:
            CityTrial_CheckFreeRunObjectives();
            break;
        case 8:
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkGoal(i)) {
                        count++;
                    } else if (gmUpdateAirGlider(i)) {
                        count++;
                    }
                }
            }
            break;
        case 11:
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkGoal(i)) {
                        count++;
                    } else if (checkDistGoal(i)) {
                        count++;
                    }
                }
            }
            break;
        case 9:
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkGoal(i)) {
                        count++;
                    } else if (gmRaceUserData->phase[i]) {
                        count++;
                    } else if (plIsAdhered(i)) {
                        st->goal[i] = 1;
                        gmRaceUserData->phase[i] = 1;
                        st->score[i] = plGetPointStrikeScore(i);
                        Game_CreateTargetFlightPointsElement(i);
                        OSTicksToCalendarTime(OSGetTime(), &st->cal[i]);
                    }
                }
            }
            break;
        case 14:
            CityTrial_CheckStadiumKOObjectives();
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkTimeUp(i)) {
                        count++;
                    } else {
                        st->score[i] = plGetKONum(i);
                    }
                }
            }
            gmRaceUpdateRankByScore();
            break;
        case 18:
            for (i = 0; i < 4; i++) {
                if (plGetPKind(i) != 4) {
                    if (checkTimeUp(i)) {
                        count++;
                    } else if (st->finished[i]) {
                        count++;
                    } else {
                        if (plGetPKind(i) == 1) {
                            count++;
                        }
                        if (plGetRiderKONum(i)) {
                            s32 n = 0;
                            s32 k;
                            for (k = 0; k < 4; k++) {
                                if (st->finished[k]) {
                                    n++;
                                }
                            }
                            st->rank[i] = (u8)gm->options.player_num - n - 1;
                            if (!st->finished[i] && gmGetPlyHudView(i) != -1) {
                                Game_CreateRetire(i);
                            }
                            st->finished[i] = 1;
                        }
                    }
                }
            }
            if (plGetRiderKONum(4)) {
                for (i = 0; i < 4; i++) {
                    if (!st->finished[i]) {
                        st->rank[i] = 0;
                        st->goal[i] = 1;
                        st->time[i] = st->frame + st->seconds * 60;
                        OSTicksToCalendarTime(OSGetTime(), &st->cal[i]);
                    }
                }
                count = gmRaceUserData->numPlayers;
                cpCheerRequest(Cp_Cheer_appl_l, 0);
                cpCheerRequest(Cp_Cheer_kansei_l, 0);
            } else if (count >= gm->options.player_num) {
                count = gmRaceUserData->numPlayers;
                for (j = 0; j < 4; j++) {
                    if (!st->goal[j]) {
                        st->finished[j] = 1;
                    }
                }
            }
            gmUpdateDededeCheat();
            break;
        }
        if (!gmIsTitleMode()) {
            if (other != 0 && other == gmRaceUserData->numPlayers - 1) {
                count = gmRaceUserData->numPlayers;
                if (!st->finished[0]) {
                    st->time[0] = st->frame + st->seconds * 60;
                }
                if (!st->finished[1]) {
                    st->time[1] = st->frame + st->seconds * 60;
                }
                if (!st->finished[2]) {
                    st->time[2] = st->frame + st->seconds * 60;
                }
                if (!st->finished[3]) {
                    st->time[3] = st->frame + st->seconds * 60;
                }
            }
            if (count >= gmRaceUserData->numPlayers && !fn_gmIsLegendaryAssemblyFreeze()) {
                gmRaceUserData->endTimer = gmRaceUserData->timer;
                switch (gm->options.rule) {
                case 0:
                case 7:
                case 15:
                    st->phase = 4;
                    lbaudio_PlaySFXFullVolume(SFX_info_lastgoal);
                    break;
                case 1:
                case 13:
                case 18:
                    if (st->seconds < gm->options.time_limit) {
                        st->phase = 4;
                        lbaudio_PlaySFXFullVolume(SFX_info_lastgoal);
                        lbStopRumbleAll();
                        break;
                    }
                case 5:
                case 14:
                    st->phase = 4;
                    gmSetFreezeGameFlag(3);
                    ifStopAllHpSfx();
                    lbaudio_PauseGroupSFX();
                    lbStopRumbleAll();
                    break;
                case 4:
                    st->phase = 5;
                    lbStopRumbleAll();
                    break;
                default:
                    st->phase = 4;
                    break;
                }
                fn_CityTrial_CheckFlightObjectives();
                for (i = 0; i < 5; i++) {
                    if (plGetPKind(i) != 4) {
                        if (gm->options.rule == 9) {
                            rec->score[i][1] = rec->score[i][0];
                            rec->score[i][0] = st->score[i];
                        }
                        if (gm->options.rule == 11) {
                            if (st->finished[i]) {
                                st->dist[i] = 0.0f;
                            }
                            rec->dist[i][1] = rec->dist[i][0];
                            rec->cal[i][1] = rec->cal[i][0];
                            rec->dist[i][0] = st->dist[i];
                            rec->cal[i][0] = st->cal[i];
                        }
                    }
                    if (plGetPKind(i) == 0 && gm->options.rule == 4) {
                        GmGlobalEntryBB8* slot;
                        GmGlobalEntryAC8* chars;
                        s32 k;
                        plEnableCPU(i);
                        plSetRumble(i, 0);
                        plSetPKind(i, 1);
                        chars = gm->ply_desc;
                        slot = gm->views;
                        for (k = 0; k < 4; k++, slot++) {
                            s32 id = slot->ply;
                            if (id != -1) {
                                camCreateReplayInView(1, id, chars[id].ply, 0);
                            }
                        }
                    }
                }
            }
        }
        break;
    case 4:
        switch (gm->options.rule) {
        case 0:
        case 7:
        case 15:
            tickClock();
            gmRaceUpdateLaps();
            for (i = 0; i < 5; i++) {
                if (plGetPKind(i) == 1) {
                    if (!checkGoal(i)) {
                        gmCheckRaceGoal(i);
                    }
                }
            }
            break;
        }
        if (gmRaceUserData->timer == gmRaceUserData->endTimer + data->endDelay) {
            startFade(data->fadeLen);
        }
        if (gmRaceUserData->timer == gmRaceUserData->endTimer + 60) {
            switch (gm->options.rule) {
            case 1:
            case 5:
            case 13:
            case 14:
            case 18:
                cpCheerRequest(Cp_Cheer_kansei_l, 0);
                break;
            }
        }
        tickFade();
        break;
    case 5:
        if (gmRaceUserData->timer >= gmRaceUserData->endTimer + data->endDelay) {
            s32 go = 0;
            for (i = 0; i < 4; i++) {
                if (HSD_PadCopyStatus[(u8)i].trigger & 0x1360) {
                    go = 1;
                }
                if (plGetPKind(i) != 4 && gmRaceUpdateLapSection(i)) {
                    go = 1;
                }
            }
            if (gmRaceUserData->timer >= gmRaceUserData->endTimer + 18000) {
                go = 1;
            }
            if (go) {
                startFade(data->fadeLen);
            }
        }
        tickFade();
        break;
    case 6:
        break;
    }
}

void Game_UpdatePause(void) {
    gmPauseThink();
}

HSD_ObjAllocData gmracecommon_userdata_objalloc_data; 

void gmFreeRaceUserData(void* gp) {
    GmRaceUserData* grcp = gmRaceUserData;

    if (grcp != gp) {
        OSReport("Race User Data Free Error!\n");
        __assert("gmracecommon.c", 0x766, "grcp == gp");
    }
    HSD_ObjFree(&gmracecommon_userdata_objalloc_data, gp);
    gmRaceUserData = NULL;
}

void gmInitViews(void) {
    GmGlobal* g = gmGetGlobalP();
    GmGlobalEntryAC8* slots = g->ply_desc;
    GmGlobalEntryBB8* ents = g->views;
    s8 i;
    s8 n;
    s8 n2;
    s8 found;

    for (i = 0; i < 5; i++) {
        if (slots[i].p_kind != 4) {
            found = i;
            break;
        }
    }

    n = 0;
    for (i = 0; i < 4; i++) {
        if (ents[i].flag) {
            n++;
        }
    }
    g->options.view_num = n;

    n2 = 0;
    for (i = 0; i < 4; i++) {
        if (ents[i].flag) {
            if (g->options.view_num <= 2) {
                ents[i].view_index = n2;
            } else {
                ents[i].view_index = i;
            }
            n2++;
        } else {
            ents[i].view_index = -1;
        }
    }

    for (i = 0; i < 4; i++) {
        if (ents[i].flag) {
            ents[i].ply = i;
            if (slots[i].p_kind == 4) {
                ents[i].ply = found;
            }
        } else if (slots[i].p_kind == 0 || slots[i].p_kind == 1) {
            ents[i].ply = i;
        } else {
            ents[i].ply = -1;
        }
    }

    for (i = 0; i < 5; i++) {
        if (slots[i].p_kind != 4) {
            gmRaceUserData->numPlayers++;
        }
    }
}

void gmCreateManagerGObj(void) {
    GmGlobal* g = gmGetGlobalP();
    GmRaceState* s = &g->race;
    HSD_GObj* gobj;
    s32 i;
    s32 j;

    memset(s, 0, sizeof(GmRaceState));
    gobj = (void*)GObj_Create(0x1A, 0x19, 0);
    HSD_GObj_SetupProc(gobj, Game_Think, 0x13);
    HSD_ObjAllocInit(&gmracecommon_userdata_objalloc_data, 0xE4, 4);
    gmRaceUserData = HSD_ObjAlloc(&gmracecommon_userdata_objalloc_data);
    GObj_InitUserData(gobj, 0x1A, gmFreeRaceUserData, gmRaceUserData);

    s->phase = 1;
    s->frame = 0;
    s->seconds = 0;
    gmRaceUserData->timer = 0;
    gmRaceUserData->endTimer = 0;
    gmRaceUserData->bgm_timer = 0;
    gmRaceUserData->fade = 0;
    s->pause_port = 0;
    s->pause_cursor = -1;
    s->pause_wait = 60;
    s->replay_exit_timer = -1;
    s->title_exit_timer = -1;
    s->course_len = 0.0f;
    gmRaceUserData->numPlayers = 0;

    for (i = 0; i < 5; i++) {
        s->rank[i] = 0;
        s->lap[i] = 0;
        s->laps_done[i] = 0;
        s->lap_section[i] = 0;
        s->goal[i] = 0;
        s->retired[i] = 0;
        s->start_pos[i] = i;
        s->city_start_pos[i] = -1;
        s->speed[i] = 0.0f;
        s->course_rate[i] = 0.0f;
        s->time[i] = 0;
        s->best_lap[i] = 0;
        s->finished[i] = 0;
        s->score[i] = 0;
        s->dist[i] = 0.0f;
        s->dist_to_leader[i] = 0.0f;
        s->dist_to_human[i] = 0.0f;
        for (j = 0; j < 3; j++) {
            s->lap_time[i][j] = 0;
            s->lap_num[i][j] = 0;
            s->lap_record[i][j] = 0;
        }
        gmRaceUserData->course_id[i] = 0;
        gmRaceUserData->course_t[i] = 0.0f;
        gmRaceUserData->x10[i] = 0;
        gmRaceUserData->respawn_timer[i] = 0;
        gmRaceUserData->lap_start[i] = 0;
        gmRaceUserData->phase[i] = 0;
        gmRaceUserData->count[i] = 0;
    }
    s->clearchecker_index = 0;
    s->legendary_assembly_gobj = NULL;
    s->hitstop_gobj = NULL;
    gmInitViews();
    ClearChecker_MarkUnlockSfxPlayedThisFrame();
}

s32 gmGetRaceTimer(void) {
    return gmRaceUserData->timer;
}
