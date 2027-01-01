#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/runtime.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "game/mnmenu.h"
#include "game/gmglobal.h"
#include "game/mnlib.h"
#include "game/lbaudio.h"
#include "game/grlib.h"
#include "game/machine.h"
#include "game/lbdvd.h"
#include "game/ifwork.h"
#include "game/wnlib.h"
#include "game/hitcoll.h"
#include "game/lbfade.h"
#include "game/lbnet.h"
#include "game/plclearchecker.h"
#include "game/cmlib.h"
#include "game/camera.h"
#include "game/cpdata.h"
#include "game/effect.h"
#include "game/grboxgenerator.h"
#include "game/greventgenerator.h"
#include "game/itdata.h"
#include "game/lbkdcoll.h"
#include "game/vcgenerator.h"
#include "game/simpleshadow.h"
#include "game/legendarymachine.h"
#include "game/gmracecommon.h"
#include "game/mpcoll.h"
#include "game/lbcblist.h"
#include "game/clobject.h"
#include "game/stage.h"
#include "game/grzgene.h"
#include "game/gh.h"
#include "game/lbbgflash.h"
#include "game/plwork.h"
#include "game/lbdebug.h"
#include "game/enemy.h"

void AirRide_CopySettingsToGame(void)
{
    GmGlobal* game = (GmGlobal*) gmGetGlobalP();

    if (gmGetCurrentMajor() != 4 &&
        gmGetCurrentMajor() != 2) {
        return;
    }
    if (gmGetAirRideMode() == 1 || gmGetAirRideMode() == 2) {
        return;
    }
    if (gmGetCurrentMajor() == 2 &&
        gmGetAutoDemoKind() != 0 &&
        gmGetAutoDemoKind() != 2) {
        return;
    }

    if (game->air_ride.from_debug_menu == 0) {
        game->options.rule = game->air_ride.rule;
        game->options.laps = game->air_ride.laps;
        game->options.time_limit = game->air_ride.time_limit;

        game->options.hitpoint = game->air_ride.hitpoint;
        game->options.perma_death = game->air_ride.hitpoint;
        game->options.boost = game->air_ride.boost;
        game->options.enemy_req = game->air_ride.enemy_req;
        game->options.game_tempo = game->air_ride.game_tempo;
    }

    if (gmIsTitleMode() != 0) {
        GmGlobalEntryAC8* slots = game->ply_desc;

        slots[0].p_kind = 1;
        slots[0].ply = 0;
        slots[0].handicap = 8;
        slots[0].cpu_level = 8;
        slots[1].p_kind = 1;
        slots[1].ply = 1;
        slots[1].handicap = 8;
        slots[1].cpu_level = 8;
        slots[2].p_kind = 1;
        slots[2].ply = 2;
        slots[2].handicap = 8;
        slots[2].cpu_level = 8;
        slots[3].p_kind = 1;
        slots[3].ply = 3;
        slots[3].handicap = 8;
        slots[3].cpu_level = 8;
        game->options.player_num = 4;
        game->options.rule = 0;
        game->options.laps = 3;
        game->options.time_limit = 0;

        game->options.hitpoint = 0;
        game->options.perma_death = 0;
        game->options.boost = 1;
        game->options.enemy_req = 1;
        game->options.game_tempo = 1;
    }
}

/* STRDEF */

void gmApplyGameTempo(void) {
    GmGlobal* game = gmGetGlobalP();
    s32 mode = game->options.game_tempo;
    s64 ticks;

    switch (mode) {
    case 0:
        ticks = (u64) (0.5f * (f32) (s64) (u64) ((1.0f / 60.0f) * (f32) (*(u32*) 0x800000F8 >> 2)));
        PadAlarm_SetReqPeriod(ticks);
        break;
    case 2:
        ticks = (u64) (1.5f * (f32) (s64) (u64) ((1.0f / 60.0f) * (f32) (*(u32*) 0x800000F8 >> 2)));
        PadAlarm_SetReqPeriod(ticks);
        break;
    default:
        ticks = (u64) (f32) (s64) (u64) ((1.0f / 60.0f) * (f32) (*(u32*) 0x800000F8 >> 2));
        PadAlarm_SetReqPeriod(ticks);
        break;
    }
}

extern u8 HSD_PadState[];

void gmCreateRacePlayer(s8 player)
{
    GmCitySettings* city;
    GmGameParams* game_params;
    PlBlk24* prm;
    GmGlobalEntryAC8* slots;
    s8 route_index;
    GmGlobalEntryAC8* slot;
    ThingA94* options;
    u8 shadow_player;
    s32 start_pos;
    s32 shadow_offset;
    GmRaceState* race;
    GmGlobal* game;
    s8 start_pos_index;
    f32 speed;
    Vec3 pos;
    Vec3 dir;
    Vec3 scale;
    s32 count;
    s32 replay_index;

    gmGetGlobalP();
    game = gmGetGlobalP();
    slots =  game->ply_desc;
    race = &game->race;
    game_params = gmGetDataAll()->game_params;

    if (gmIsInCity() == 1) {
        start_pos_index =
            race->city_start_pos[player];
    } else if (gmIsInStadium() == 1) {
        start_pos_index =
            race->city_start_pos[player];
    } else {
        start_pos_index = race->start_pos[player];
    }

    start_pos = start_pos_index;
    grGetStartpos(start_pos, &pos, &dir, &scale);
    route_index = (s8) stGetCurrentStartAnim(start_pos);
    speed = gmGetStartAnimFrame(player);
    if (gmIsTitleMode() != 0) {
        speed = 0.0f;
        route_index = 3;
    } else if (gmIsInStadium() == 1 &&
               gmGetStadiumRound() >= 1) {
        route_index = 3;
        speed = 0.0f;
    }

    plStorePosition(player, &pos);
    plStoreForwardAndUpVector(player, &dir, &scale);
    plSetControllerIndex(player, slots[player].ply);
    plSetPKind(player, slots[player].p_kind);
    plSetRiderKind(player, slots[player].rider_kind);
    plSetIsBike(player, slots[player].is_bike);
    plSetMachineKind(player, slots[player].machine_kind);
    plSetColor(player, slots[player].color);

    if (lbNetIsLinked() != 0) {
        shadow_offset = (s32)player * 2;
        shadow_player = HSD_PadState[shadow_offset + 0x12];

        if ((s8)shadow_player == lbNetGetGcIndex()) {
            s32 source_slot = (s8) HSD_PadState[shadow_offset + 0x13];
            plSetRumble(player,
                                                 slots[source_slot].rumble);
        } else {
            plSetRumble(player, 0);
        }
    } else {
        plSetRumble(player, slots[player].rumble);
    }

    plSetTeam(player, player);
    plSetStartAnim(player, (s8) route_index);
    plSetStartFrame(player, (s32) speed);
    plSetCpuLevel(player, slots[player].cpu_level);

    if (gmIsInStadium() == 1 &&
        gmGetCurrentStadiumKind() == 0x17 && player == 4) {
        plSetScale(4,
                                                      game_params->dedede_scale);
        plSetIsBoss(4);
    }

    count = game->options.view_num;
    if (count > 2) {
        plSetOwnLod(player, 1);
        plSetOtherLod(player, 2);
    } else if (count > 1) {
        plSetOwnLod(player, 0);
        plSetOtherLod(player, 1);
    } else {
        plSetOwnLod(player, 0);
        plSetOtherLod(player, 0);
    }

    slot =  gmGetGlobalP()->ply_desc;
    gmGetDataAll();
    prm = &slot[player].stats;
    prm->a[0] = 0.0f;
    prm->a[1] = 0.0f;
    prm->a[2] = 0.0f;
    prm->a[3] = 0.0f;
    prm->a[4] = 0.0f;
    prm->a[5] = 0.0f;
    prm->a[6] = 0.0f;
    prm->a[7] = 0.0f;
    prm->a[8] = 0.0f;

    if (gmIsInCity() == 1 || gmIsInStadium() == 1) {
        city = &gmGetGlobalP()->city;
        slot[player].stats = city->stats[player];
        plSetIsBike(player, city->is_bike[player]);
        plSetMachineKind(player, city->machine_kind[player]);
    }

    plStoreStats(player, prm);

    options = &gmGetGlobalP()->options;
    game_params = gmGetDataAll()->game_params;
    if ((gmGetCurrentMajor() == 4 &&
         gmGetAirRideMode() == 0) ||
        (gmGetCurrentMajor() == 6 &&
         gmGetCityMode() == 1)) {
        replay_index = (s8) gmGetPlyHandicap(player);
        options->handicap_rate[player] =
            game_params->handicap_rate[replay_index];
    } else {
        options->handicap_rate[player] = game_params->handicap_rate[8];
    }

    plStoreHp(player, 0.0f);
    plSetHpMax(player, 0.0f);

    if (gmIsTitleMode() != 0) {
        plCreateReadyPlayer(player);
    } else if (gmIsInStadium() == 1 &&
               gmGetStadiumRound() >= 1) {
        plCreateReadyPlayer(player);
    } else {
        plCreateBoardingPlayer(player);
    }

    if (slots[player].p_kind == 1) {
        plSetRumble(player, 0);
        plInitCpuWork(player);
    }
}

static inline void rpcCamInit(s32 cam, s8 ply) {
    GmGlobal* g = gmGetGlobalP();
    camCreatePlayerView(cam, ply, g->ply_desc[ply].ply);
}

static inline void rpcCamSpawn(s32 cam, s8 ply) {
    GmGlobal* g;
    GmGlobalEntryAC8* pd;
    GmRaceState* st;
    s32 n;
    s32 stage;
    s32 kind;
    Vec3 a;
    Vec3 c;
    Vec3 b;

    g = gmGetGlobalP();
    pd = g->ply_desc;
    st = &g->race;

    if (gmIsTitleMode() != 0) {
        return;
    }
    if (gmIsInStadium() == 1 && gmGetStadiumRound() >= 1) {
        return;
    }
    if (gmIsInCity() == 1) {
        stage = st->city_start_pos[ply];
    } else if (gmIsInStadium() == 1) {
        stage = st->city_start_pos[ply];
    } else if (gmGetAirRideMode() == 1 || gmGetAirRideMode() == 2) {
        stage = 0;
    } else {
        stage = st->start_pos[ply];
    }
    if (stGetCurrentStartposNum() > stage) {
        n = gmGetStartAnimFrame(ply);
        grGetStartpos(stage, &a, &b, &c);
        if (pd[ply].is_bike == 0) {
            kind = stGetCurrentStarCamAnim(stage);
        } else {
            kind = stGetCurrentWheelCamAnim(stage);
        }
        camStartIntroAnim(cam, kind, n, &a, &c, &b);
    }
}

static inline void rpcCamView(s32 cam, s32 vm, s8 view) {
    if (vm == 1) {
        camSetFullScreenView(cam);
    } else if (vm == 2) {
        camSetHalfScreenView(cam, view);
    } else {
        camSetQuarterScreenView(cam, view);
    }
}

static inline void rpcCamInitM(s8 cam, s32 ply) {
    GmGlobal* g = gmGetGlobalP();
    camCreatePlayerView(cam, ply, g->ply_desc[ply].ply);
}

static inline void rpcCamSpawnM(s8 cam, s32 ply) {
    GmGlobal* g;
    GmGlobalEntryAC8* pd;
    GmRaceState* st;
    s32 n;
    s32 stage;
    s32 kind;
    Vec3 a;
    Vec3 c;
    Vec3 b;

    g = gmGetGlobalP();
    pd = g->ply_desc;
    st = &g->race;

    if (gmIsTitleMode() != 0) {
        return;
    }
    if (gmIsInStadium() == 1 && gmGetStadiumRound() >= 1) {
        return;
    }
    if (gmIsInCity() == 1) {
        stage = st->city_start_pos[ply];
    } else if (gmIsInStadium() == 1) {
        stage = st->city_start_pos[ply];
    } else if (gmGetAirRideMode() == 1 || gmGetAirRideMode() == 2) {
        stage = 0;
    } else {
        stage = st->start_pos[ply];
    }
    if (stGetCurrentStartposNum() > stage) {
        n = gmGetStartAnimFrame(ply);
        grGetStartpos(stage, &a, &b, &c);
        if (pd[ply].is_bike == 0) {
            kind = stGetCurrentStarCamAnim(stage);
        } else {
            kind = stGetCurrentWheelCamAnim(stage);
        }
        camStartIntroAnim(cam, kind, n, &a, &c, &b);
    }
}

static inline void rpcCamMulti(s8 view, s8 ply, s32 mode) {
    s32 vm;
    GmGlobalEntryBB8* e;
    s8 care_num;
    s8 used[5];
    s8 i;
    GmGlobal* g;
    GmGlobalEntryAC8* pd;

    g = gmGetGlobalP();
    e = g->views;
    care_num = -1;
    pd = g->ply_desc;
    vm = g->options.view_num;
    i = 0;
    used[0] = i;
    used[1] = i;
    used[2] = i;
    used[3] = i;
    used[4] = i;
    for (; i < 4; e++, i++) {
        s8 p = e->ply;
        s8 no;
        if (p != -1 && used[p] == 0) {
            used[p] = 1;
            no = camFindFreeNumber();
            rpcCamInitM(no, p);
            rpcCamView(no, vm, view);
            rpcCamSpawnM(no, p);
            camSetRenderCamera(no, gmGetPlyViewIndex((s16)p));
            care_num = no;
        }
    }
    if (care_num == -1) {
        __assert("gmracenormal.c", 0x3D7, "care_num!=-1");
    }
    camCreateReplayInView(care_num, ply, pd[ply].ply, mode);
}

void gmCreateRaceCameras(void) {
    s8 mode;
    GmGlobal* g = gmGetGlobalP();
    s8 p;
    s8 i;
    s32 vm = g->options.view_num;
    GmGlobalEntryBB8* e = g->views;

    for (i = 0; i < 4; e++, i++) {
        p = e->ply;
        if (p != -1) {
            mode = e->flag;
            rpcCamInit(i, p);
            rpcCamSpawn(i, p);
            if (mode == 1) {
                rpcCamView(i, vm, e->view_index);
            } else if (mode == 2) {
                rpcCamMulti(e->view_index, p, 0);
            } else if (mode == 3) {
                rpcCamMulti(e->view_index, p, 1);
            } else if (mode == 4) {
                rpcCamMulti(e->view_index, p, 2);
            }
        }
    }
}

static inline void assignCityStartPos(s8 idx) {
    GmRaceState* p = &gmGetGlobalP()->race;
    s8 buf[0x80];
    s8 j;
    s8 cnt;
    s32 n;

    if (p->city_start_pos[idx] == -1) {
        if (gmGetCityMode() == 2) {
            p->city_start_pos[idx] = idx;
        } else {
            n = (s8) stGetCurrentStartposNum();
            if (n <= 0) {
                p->city_start_pos[idx] = idx;
            } else {
                if (n == 5) {
                    n = 4;
                }
                cnt = 0;
                for (j = 0; j < (s8) n; j++) {
                    if (j != p->city_start_pos[0] && j != p->city_start_pos[1] && j != p->city_start_pos[2] && j != p->city_start_pos[3]) {
                        buf[cnt] = j;
                        cnt++;
                    }
                }
                p->city_start_pos[idx] = buf[HSD_Randi(cnt)];
            }
        }
    }
}

static inline void initRumble(GmGlobalEntryAC8** pp, GmGlobal* g2) {
    s32 i;
    if (!g2->city.from_debug_menu && !g2->air_ride.from_debug_menu) {
        for (i = 0; i < 4; i++, (*pp)++) {
            if (gmIsReplay()) {
                (*pp)->rumble = 0;
            } else if (gmIsTitleMode()) {
                (*pp)->rumble = 0;
            } else {
                { u8* q = gmGetSavedOptions(); (*pp)->rumble = q[i]; }
            }
        }
    }
}

static inline s32 __bi1(GmGlobal* g3) {
    GmRaceState* psa;
    s32 i;
    GmGlobalEntryAC8* pea;
    psa = &g3->race;
        pea = g3->ply_desc;
        for (i = 0; i < 4; i++) {
            if (pea[i].p_kind != 4) {
                if (gmIsInCity() == 1 || gmIsInStadium() == 1) {
                    assignCityStartPos(i);
                }
                if (gmGetCurrentMajor() == 4 && (gmGetAirRideMode() == 1 || gmGetAirRideMode() == 2)) {
                    psa->start_pos[i] = 0;
                }
            }
        }
        psa->city_start_pos[i] = i;
    return i;
}
static inline void __bi2(void) {
    s32 flag;
    s64 ticks;
    flag = 0;
        if (gmGetCurrentMajor() == 4 && (gmGetAirRideMode() == 1 || gmGetAirRideMode() == 2)) {
            flag = 1;
        }
        if (gmGetCurrentMajor() == 6 && (gmGetCityMode() == 1 || gmGetCityMode() == 2)) {
            flag = 1;
        }
        if (flag) {
            ticks = (u64) (f32) (s64) (u64) ((1.0f / 60.0f) * (f32) (*(u32*) 0x800000F8 >> 2));
            PadAlarm_SetReqPeriod(ticks);
        } else {
            gmApplyGameTempo();
        }
}
static inline GmGameParams* __ir1(GmGameParams* v) { return v; }
static inline void setCpuStatPool(void) {
    GmGlobal* g5 = gmGetGlobalP();
    GmGameParams* t = gmGetDataAll()->game_params;
    GmGlobalEntryAC8* pec = g5->ply_desc;
    GmCitySettings* f = &g5->city;
    s32 i;
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 1) {
            f->cpu_stat_pool[i] = t->ct_cpu_stat_seed[pec[i].cpu_level];
        } else {
            f->cpu_stat_pool[i] = 0.0f;
        }
    }
}
static inline void createGhost(GhSpawnDesc* sp) {
    GmRaceState* psb = &gmGetGlobalP()->race;
    s32 i;
    if (!gmIsInCity() && !gmIsInStadium() && !gmIsTitleMode() && gmGetAirRideMode() == 2) {
        ghInit();
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0) {
                sp->player = i;
                break;
            }
        }
        grGetStartpos(psb->start_pos[i], &sp->pos, &sp->forward, &sp->up);
        sp->stage = gmGetCurrentStageKind();
        ghCreate(sp);
    }
}
static inline void setAccelBonuses(void) {
    s32 i;
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0) {
            gmSetTimeAttackAccelBonus(i);
        }
    }
}
void Game_MinorLoad(void) {
    GmGlobalEntryAC8* pea5;
    GhSpawnDesc sp;
    GmGlobal* g = gmGetGlobalP();
    GmGlobalEntryAC8* peb;
    GmGlobal* g1;
    
    
    
    GmGlobal* g3;
    
    
    s32 i;
    GmGlobal* g4;
    GmGameParams* baseb;
    s8 mode;
    s32 na;
    s32 nb;
    GmGlobal* g5;
    GmGameParams* t;
    GmGlobalEntryAC8* pec;
    GmCitySettings* f;
    GmRaceState* psb;
    GmGlobal* g6;
    GmGlobal* gga;
    GmGlobal* ggb;

    if (lbNetIsLinked() && gmGetCurrentMajor() == 6) {
        gmRequestSingleFrame();
    }
    {
        g1 = gmGetGlobalP();
        if (gmIsReplay()) {
            *HSD_RandSeedPtr = g1->options.rand_seed;
        } else {
            g1->options.rand_seed = *HSD_RandSeedPtr;
        }
    }
    gmLoadData();
    gmSetGameFreezeCallbacks();
    db_Setup();
    camInit();
    lbaudio_LoadFilesAndCreateManager();
    if (gmIsReplay()) {
        lbaudio_LowerSpatialVolume();
    }
    AirRide_CopySettingsToGame();
    gmInitCityOptions();
    gmInitDededePlayer();
    gmCreateManagerGObj();
    {
        (void*)gmGetGlobalP();
        __bi2();
    }
    {
        GmGlobal* g2 = gmGetGlobalP();
        pea5 = g2->ply_desc;
        initRumble(&pea5, g2);
    }
    SimpleShadow_CreateManager();
    lbCbListInit();
    clobject_Init();
    mpInit();
    efInit();
    if (!gmIsInCity()) {
        efInitEnemy();
    }
    plInitAllPlayers();
    Enemy_Setup();
    Item_Setup();
    wnInitPools();
    ifInit();
    ifLoadHUDFile();
    if (fn_gmIsDebugMode()) {
        stLoadData();
    }
    stInit();
    stLoadStageKind(g->options.map);
    mnInitLoading();
    fn_cpInitCourseJumpZones();
    Rider_InitPools();
    vcInit();
    fn_cpCheerSetup();
    {
        (void*)gmGetGlobalP();
        g3 = gmGetGlobalP();
        i = __bi1(g3);
    }
    {
        GmGlobal* gp = gmGetGlobalP();
        i = 0;
        peb = gp->ply_desc;
        for (; i < 5; i++, peb++) {
            if (peb->p_kind == 0 || peb->p_kind == 1) {
                gmCreateRacePlayer(i);
            } else {
                plSetPKind(i, 4);
            }
        }
    }
    {
        g4 = gmGetGlobalP();
        baseb = __ir1(gmGetDataAll()->game_params);
        if (gmGetBoost()) {
            g4->options.level_thresholds = (g4->options.boost == 1) ? baseb->level_thresholds : baseb->level_thresholds_alt;
        }
        mode = g4->options.rule;
        if (mode == 0 || mode == 1) {
            if (mode == 0) {
                na = gmGetLaps() / 3;
                g4->options.rank_window_start = na - 1;
                g4->options.rank_window_end = na * 2 - 1;
            } else {
                nb = gmGetTimeLimit() * 60 / 3;
                g4->options.rank_window_start = nb;
                g4->options.rank_window_end = nb * 2;
            }
        } else {
            g4->options.rank_window_end = -1;
            g4->options.rank_window_start = -1;
        }
    }
    if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 1) {
        setAccelBonuses();
    }
    if (gmIsInStadium() == 1 && gmGetCurrentStadiumKind() == 0x17) {
        gmInitDededeStats();
    }
    if (gmGetCurrentMajor() == 6 && !gmGetCurrentCityMode()) {
        setCpuStatPool();
    }
    {
        createGhost(&sp);
    }
    if (!gmIsInCity() && !gmIsInStadium() && !gmIsTitleMode() && !gmGetAirRideMode()) {
        cpInitInputSampleBuffer();
    }
    CityTrial_VehicleSpawnCreate();
    gmCreateRaceCameras();
    ifCreateRoundUiForRule();
    lbBgFlashInit();
    {
        g6 = gmGetGlobalP();
        if (gmIsReplay()) {
            lbfade_FadeInFromWhite(1, 30);
        } else if (gmIsTitleMode()) {
            lbfade_FadeInFromBlack(1, 30);
        } else if (gmIsInStadium() == 1 && gmGetStadiumRound() >= 1) {
            lbfade_FadeInFromWhite(1, 30);
        } else if ((s32)g6->options.intro_fade == 1) {
            if (gmIsInCity()) {
                MnLoading_CreateLeaveAnim(9, -1, 2);
            } else if (gmIsInStadium()) {
                MnLoading_CreateLeaveAnim(10, gmGetCurrentStadiumKind(), 2);
                mnCreateLoadingStadiumInfo(gmGetCurrentStadiumKind(), 2);
            } else {
                MnLoading_CreateLeaveAnim(7, gmGetMap(), 2);
            }
        }
    }
    ifHideAllPlayerPanels();
    grZGeneCreateGObj();
    CityItemSpawn_Create();
    CityEvent_AddThinkProc();
    if (gmGetCurrentMajor() == 6 && !gmGetCurrentCityMode()) {
        gga = gmGetGlobalP();
        gga->race.legendary_assembly_gobj = NULL;
        fn_LegendaryMachine_Init();
    }
    {
        ggb = gmGetGlobalP();
        ggb->race.hitstop_gobj = NULL;
    }
    fn_LegendaryPiece_Init();
    if (g->options.trial_flag) {
        OSReport("trialflag error. ");
        __assert("gmracenormal.c", 0x525, "0");
    }
    if (g->options.map_debug) {
        OSReport("mapdebug error. ");
        __assert("gmracenormal.c", 0x527, "0");
    }
}

#define ADD_SCORE(p, v) \
    if (*(p) < 0) {        \
        *(p) = (v);        \
    } else {               \
        *(p) += (v);       \
    }

static inline void storeRaceResults(void) {
    s32 i;

    GmGlobal* g2 = gmGetGlobalP();
    GmRaceState* p2 = &g2->race;
    GmRaceResult* out = &g2->race_result;

    if (!gmIsReplay() && !gmIsTitleMode()) {
        out->play_time = gmGetPlayTime();
        for (i = 0; i < 4; i++) {
            out->rank[i] = p2->rank[i];
            out->goal[i] = p2->goal[i];
            out->time[i] = p2->time[i];
            out->best_lap[i] = p2->best_lap[i];
            out->lap[i] = p2->lap[i];
            out->finished[i] = p2->finished[i];
            out->score[i] = p2->score[i];
            out->dist[i] = p2->dist[i];
            out->cal[i] = p2->cal[i];
        }
    }
}

void Game_MinorExit(void) {
    GmGlobal* g = gmGetGlobalP();
    GmRaceState* ps = &g->race;
    GmStadiumState* rs = &g->stadium;
    s32 i;

    (void*)gmGetGlobalP();
    lbaudio_StopBGM();
    lbaudio_StopAllFGM();
    lbaudio_RaiseSpatialVolume();
    ifDestroyAllStadiumHUD();
    mnExitLoading();
    SimpleShadow_DestroyAll();

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 4) {
            continue;
        }
        if (ps->goal[i]) {
            ps->finished[i] = 0;
        }
        switch (g->options.rule) {
        case 0:
        case 7:
        case 15:
            if (plGetPKind(i) == 1 && !ps->goal[i]) {
                ps->time[i] = 0;
                if (!ps->finished[i]) {
                    f32 t = ps->dist[i];
                    if (t) {
                        if (t) {
                            ps->time[i] = (f32) (ps->frame + ps->seconds * 60) * ((ps->course_len * (f32) g->options.laps) / t);
                        } else {
                            ps->time[i] = 0;
                        }
                        ps->goal[i] = 1;
                    }
                }
            }
            break;
        case 1:
        case 16:
            if (plGetPKind(i) == 1 && !ps->goal[i] && !ps->finished[i]) {
                f32 d = (f32) (ps->frame + ps->seconds * 60);
                if (d) {
                    ps->dist[i] = ps->dist[i] * ((f32) (g->options.time_limit * 60) / d);
                } else {
                    ps->dist[i] = 0.0f;
                }
                ps->goal[i] = 1;
            }
            break;
        case 9:
            ps->score[i] = -1;
            ADD_SCORE(&ps->score[i], rs->score[i][0])
            ADD_SCORE(&ps->score[i], rs->score[i][1])
            if (ps->score[i] >= 0) {
                ps->finished[i] = 0;
                ps->goal[i] = 1;
            }
            break;
        case 11:
            ps->dist[i] = -1.0f;
            if (ps->dist[i] < rs->dist[i][0]) {
                ps->dist[i] = rs->dist[i][0];
                ps->cal[i] = rs->cal[i][0];
            }
            if (ps->dist[i] < rs->dist[i][1]) {
                ps->dist[i] = rs->dist[i][1];
                ps->cal[i] = rs->cal[i][1];
            }
            if (ps->dist[i] >= 0.0f) {
                ps->finished[i] = 0;
                ps->goal[i] = 1;
            }
            break;
        }
    }

    switch (g->options.rule) {
    case 0:
    case 7:
    case 15:
        gmRaceUpdateRankByTime();
        break;
    case 9:
        gmRaceUpdateRankByScore();
        break;
    case 1:
    case 8:
    case 11:
    case 16:
        gmRaceUpdateRankByDistance();
        break;
    }

    storeRaceResults();

    if (fn_gmShouldResetGameCache()) {
        PreloadScene* p = lbDvd_GetPreloadCacheScene();
        GameCache saved = p->game_cache;
        lbDvd_ResetSceneGameCache();
        p->game_cache.var_load_input_samples = saved.var_load_input_samples;
        p->game_cache.var_load_ghost_data = saved.var_load_ghost_data;
        lbDvd_PreloadUpdate();
        lbDvd_FreeUnusedEntriesAndWait(4);
    }
}
