#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/dvd.h"
#include "msl/string.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmclearchecker.h"
#include "game/gmglobal.h"
#include "game/lbnet.h"

static GmGlobal gmGlobal;

/* .sdata: "0" assert condition string (object padded to the next file's 8-byte alignment) */

GmGlobal* gmGetGlobalP(void) {
    return &gmGlobal;
}

GmClearchecker* gmGetClearcheckerP(void) {
    return &gmGlobal.clearchecker;
}

int Memcard_GetSaveFileSize(void) {
    return sizeof(GmClearchecker);
}

RaceInfo* gmGetRaceInfo(void) {
    return &gmGlobal.race_info;
}

/* stays a call in gmInitData */
void gmInitOptions(void) {
    GmGlobal* g = &gmGlobal;
    ThingA94* p = &g->options;
    memset(p, 0, sizeof(ThingA94));
    p->xAA6_80 = 1;
    p->hitpoint = 0;
    p->player_num = 1;
    p->perma_death = 0;
    p->view_num = 1;
    p->boost = 1;
    p->map = 0;
    p->enemy_req = 1;
    p->body_attack = 0;
    p->bgm_override = 0;
    p->is_always_ura_bgm = 0;
    p->item_req = 1;
    p->vehicle_req = 1;
    p->trial_flag = 0;
    p->rule = 0;
    p->laps = 0;
    p->time_limit = 0x78;
    p->game_tempo = 1;
    p->xAA7_C0 = 0;
    p->rand_seed = 0;
    p->is_play_music = 1;
    p->level_thresholds = 0;
    p->vehicle_req = 0;
    p->is_enable_events = 1;
    p->is_replay = 0;
    p->intro_fade = 1;
    p->map_debug = 0;
}

void PlayerDesc_Init(s8 idx) {
    GmGlobalEntryAC8* arr = gmGlobal.ply_desc;
    memset(&arr[idx], 0, 0x30);
    arr[idx].p_kind = 4;
    arr[idx].rider_kind = 0;
    arr[idx].machine_kind = 0;
    arr[idx].color = idx;
    arr[idx].rumble = 1;
    arr[idx].ply = idx;
    arr[idx].x7 = -1;
    arr[idx].handicap = 8;
    arr[idx].cpu_level = 0;
    arr[idx].stats.a[0] = 0.0f;
    arr[idx].stats.a[1] = 0.0f;
    arr[idx].stats.a[2] = 0.0f;
    arr[idx].stats.a[3] = 0.0f;
    arr[idx].stats.a[4] = 0.0f;
    arr[idx].stats.a[5] = 0.0f;
    arr[idx].stats.a[6] = 0.0f;
    arr[idx].stats.a[7] = 0.0f;
    arr[idx].stats.a[8] = 0.0f;
}

void PlyViewDesc_Init(s8 idx) {
    GmGlobalEntryBB8* arr = gmGlobal.views;
    memset(&arr[idx], 0, 3);
    arr[idx].ply = -1;
    arr[idx].flag = 0;
    arr[idx].view_index = -1;
}

void gmClearRaceResult(void) {
    memset(&gmGlobal.race_result, 0, 0x100);
}

static inline void gmInitAirRideSettings(void) {
    GmSettings354* a;
    a = &gmGlobal.air_ride;
    memset(a, 0, 0x20);
    a->rule = 0;
    a->laps = 0;
    a->time_limit = 0x78;
    a->boost = 1;
    a->hitpoint = 0;
    a->enemy_req = 1;
    a->game_tempo = 1;
    a->from_debug_menu = 0;
    a->mode = -1;
    a->course_select = 0;
    a->loser_port = -1;
    a->win_count[0] = 0;
    a->win_count[1] = 0;
    a->win_count[2] = 0;
    a->win_count[3] = 0;
}

static inline void gmInitTopRideSettings(void) {
    GmSettings374* b;
    b = &gmGlobal.top_ride;
    memset(b, 0, 0x1E);
    memset(b, 0, 0xD);
    b->course = 0;
    b->laps = 0;
    b->item_amount = 0;
    b->item_kind = 0;
    b->yakumono = 1;
    b->boost_mode = 1;
    b->camera_kind = 0;
    b->camera_angle = 0;
    b->game_tempo = 1;
    b->ura_bgm = 0;
    b->piyorin_on = 0;
    b->dareyanen_on = 0;
    b->lantern_on = 0;
    b->mode = -1;
    b->course_select = 0;
    b->loser_port = -1;
    b->win_count[0] = 0;
    b->win_count[1] = 0;
    b->win_count[2] = 0;
    b->win_count[3] = 0;
}

static inline void gmInitRaceSettings(void) {
    gmInitAirRideSettings();
    gmInitTopRideSettings();
}

static inline void gmInitCitySettings(void) {
    GmCitySettings* c;
    int i;
    c = &gmGlobal.city;
    memset(c, 0, 0xF0);
    c->timer = 0x12C;
    c->menu_stadium_sel = 0;
    c->game_tempo = 1;
    c->events_enable = 1;
    c->from_debug_menu = 0;
    c->mode = -1;
    for (i = 0; i < 4; i++) {
        c->recent_stadiums[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        c->win_count[i] = 0;
        c->stadium_win_count[i] = 0;
    }
}

void gmInitSaveData(void) {
    GmGlobalBlock1504* p;

    memset(gmGetClearcheckerAirRideP(), 0, 0x118);
    ClearChecker_ShuffleRewardSlots(0);
    memset(gmGetClearcheckerTopRideP(), 0, 0x128);
    ClearChecker_ShuffleRewardSlots(1);
    memset(gmGetClearcheckerCityP(), 0, 0x114);
    ClearChecker_ShuffleRewardSlots(2);
    gmClearAirRideRecords();
    gmClearTopRideRecords();
    gmClearStadiumRecords();

    p = gmGetSavedOptions();
    memset(p, 0, 0x14);
    p->rumble[0] = 1;
    p->rumble[1] = 1;
    p->rumble[2] = 1;
    p->rumble[3] = 1;
    p->bgm_balance = 0.0f;
    p->tutorial_air = 0;
    p->tutorial_top = 0;
    p->tutorial_city = 0;
    p->stadium_open = 0x221;
    p->stadium_new = 0x221;

    gmInitAirRideSettings();
    gmInitTopRideSettings();
    gmInitCitySettings();
}

/* RaceInfo's settings (0x38..0x58, before the players): cleared with one memset and filled through their own pointer
 * (through the RaceInfo the stores go straight to gmGlobal) */

static inline void gmInitP14(void) {
    GmGlobalBlock14* p14;
    int i;
    p14 = &gmGlobal.auto_demo;
    memset(p14, 0, 0x17);
    p14->skip_op_movie = 0;
    p14->step = 0;
    p14->kind = 0;
    p14->x4 = 0;
    p14->x11 = 0;
    p14->tutorial_air_shown = 0;
    p14->tutorial_top_shown = 0;
    p14->tutorial_city_shown = 0;
    for (i = 0; i < 4; i++) {
        p14->air_course_history[i] = -1;
        p14->air_machine_history[i] = -1;
        p14->top_course_history[i] = -1;
        p14->city_machine_history[i] = -1;
    }
    switch (HSD_Randi(2)) {
    case 0:
        p14->kind = 0;
        break;
    case 1:
    default:
        p14->kind = 2;
        break;
    }
}

static inline void gmInitD00(void) {
    RaceInfoSetting* d;
    d = &gmGlobal.race_info.setting;
    memset(d, 0, 0x20);     /* up to the players */
    d->var_playerNum = 4;
    d->course = 0;
    d->x3C = 0;
    d->lapNum = 5;
    d->x3E = 0x3C;
    d->itemAmount = 0;
    d->itemKind = 0;
    d->yakumono = 1;
    d->cameraKind = 0;
    d->boostMode = 1;
    d->cameraAngle = 0;
    d->x48 = 0;
    d->boostMode = 0;
}

static inline void gmInitD20(s8 i) {
    RacePlayerInfo* e = gmGlobal.race_info.setting.players;
    e += i;
    memset(e, 0, sizeof(RacePlayerInfo));
    if (HSD_PadCopyStatus[(u8)i].err == 0) {
        e->kind = 0;
    } else {
        e->kind = 1;
    }
    e->color = i;
    e->rumble = 1;
    e->var_port = i;
    e->x7 = i;
    e->cpu_level = 0;
}

void gmInitData(void) {
    int i;
    int j;

    memset(&gmGlobal, 0, sizeof(GmGlobal));
    if (DVDConvertPathToEntrynum("/dist_us.ini") != -1) {
        gmSetDist(1);
        gmSetLanguage(1);
    } else if (DVDConvertPathToEntrynum("/dist_jp.ini") != -1) {
        gmSetDist(0);
        gmSetLanguage(0);
    } else {
        __assert("gmglobal.c", 0x24F, "0");
    }
    gmInitP14();
    gmInitOptions();
    for (i = 0; i < 5; i++) {
        PlayerDesc_Init(i);
    }
    for (j = 0; j < 4; j++) {
        PlyViewDesc_Init(j);
    }
    gmInitRaceSettings();
    gmInitD00();
    for (i = 0; i < 4; i++) {
        gmInitD20(i);
    }
    gmInitCitySettings();
    MainMenu_InitSelectData();
    AirRideSettings_InitSelectData();
    TopRideSettings_InitSelectData();
    CitySettings_InitSelectData();
    gmClearUnlockBits();
    gmInitSaveData();
}

void gmLoadSavedOptions(void) {
    MainMenu_LoadSavedOptions();
}

unsigned char gmGetDist(void) {
    return gmGlobal.dist;
}

void gmSetDist(unsigned char value) {
    gmGlobal.dist = value;
}

unsigned char gmGetLanguage(void) {
    return gmGlobal.language;
}

void gmSetLanguage(unsigned char value) {
    gmGlobal.language = value;
}

GmClearcheckerType* gmGetClearcheckerTypeP(unsigned char type) {
    GmClearchecker* p = &gmGlobal.clearchecker;
    if (type == 0) {
        return &p->cc0.head;
    } else if (type == 1) {
        return &p->cc1.head;
    } else if (type == 2) {
        return &p->cc2.head;
    }
    OSReport("error Clearchecker Type %d\n", type);
    __assert("gmglobal.c", 0x2c7, "0");
    return 0;
}

struct GmClearChecker0* gmGetClearcheckerAirRideP(void) {
    return &gmGlobal.clearchecker.cc0;
}

GmClearChecker1* gmGetClearcheckerTopRideP(void) {
    return &gmGlobal.clearchecker.cc1;
}

GmTopRideCounters* gmGetClearcheckerTopRideCounters(void) {
    return &gmGlobal.clearchecker.cc1.counters;
}

struct GmClearChecker2* gmGetClearcheckerCityP(void) {
    return &gmGlobal.clearchecker.cc2;
}

signed char gmIsClearcheckerComplete(unsigned char type) {
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    return (signed char)p->complete;
}

/* .sdata2 is 8 bytes in the target (0.0f + 4 zero bytes before the next
   file's 8-aligned constants); this unreferenced constant reproduces it. */

void* gmGetSavedOptions(void) {
    return &gmGlobal.clearchecker.var_saved_options;
}

s8 gmGetRumble(s8 port) {
    GmGlobal* g = &gmGlobal;
    return g->clearchecker.var_saved_options.rumble[port];
}

void MainMenu_InitAllVariables(void) {
    MainMenu_InitCursor();
    CSS_airRide_InitSelectData();
    CSS_topRide_InitSelectData();
    CitySelect_InitSelectData();
    AirRideSelect_InitSelectData();
    TopRideSelect_InitSelectData();
    StadiumSelect_InitSelectData();
}

void gmEraseAirRideChecklist(void) {
    memset(&gmGlobal.clearchecker.cc0, 0, sizeof(GmClearChecker0));
    ClearChecker_ShuffleRewardSlots(0);
    CSS_airRide_InitSelectData();
    AirRideSelect_InitSelectData();
}

void gmEraseTopRideChecklist(void) {
    memset(&gmGlobal.clearchecker.cc1, 0, sizeof(GmClearChecker1));
    ClearChecker_ShuffleRewardSlots(1);
    CSS_topRide_InitSelectData();
    TopRideSelect_InitSelectData();
    {
        GmSettings374* q = &gmGlobal.top_ride;
        q->camera_angle = 0;
        q->item_kind = 0;
        q->yakumono = 1;
    }
}

void gmEraseCityChecklist(void) {
    int i;

    memset(&gmGlobal.clearchecker.cc2, 0, sizeof(GmClearChecker2));
    ClearChecker_ShuffleRewardSlots(2);
    for (i = 0; i < 0x18; i++) {
        if (gmIsStadiumDefaultUnlocked(i) == 0) {
            gmSetStadiumOpen(i, 0);
            gmSetStadiumNew(i, 0);
        }
    }
    CitySelect_InitSelectData();
    StadiumSelect_InitSelectData();
}

void gmEraseAirRideRecords(void) {
    gmClearAirRideRecords();
}

void gmEraseStadiumRecords(void) {
    gmClearStadiumRecords();
}

void gmEraseAllData(void) {
    int i;
    GmClearchecker* p = &gmGlobal.clearchecker;

    memset(&p->cc0, 0, sizeof(GmClearChecker0));
    ClearChecker_ShuffleRewardSlots(0);
    CSS_airRide_InitSelectData();
    AirRideSelect_InitSelectData();

    memset(&p->cc1, 0, sizeof(GmClearChecker1));
    ClearChecker_ShuffleRewardSlots(1);
    CSS_topRide_InitSelectData();
    TopRideSelect_InitSelectData();
    {
        GmSettings374* q = &gmGlobal.top_ride;
        q->camera_angle = 0;
        q->item_kind = 0;
        q->yakumono = 1;
    }

    memset(&p->cc2, 0, sizeof(GmClearChecker2));
    ClearChecker_ShuffleRewardSlots(2);
    for (i = 0; i < 0x18; i++) {
        if (gmIsStadiumDefaultUnlocked(i) == 0) {
            gmSetStadiumOpen(i, 0);
            gmSetStadiumNew(i, 0);
        }
    }
    CitySelect_InitSelectData();
    StadiumSelect_InitSelectData();

    gmClearAirRideRecords();
    gmClearTopRideRecords();
    gmClearStadiumRecords();
    p->var_saved_options.stadium_open = 0x221;
    p->var_saved_options.stadium_new = 0x221;
}

GmUnlockBits* gmGetUnlockBits(void) {
    return &gmGlobal.unlock;
}

void gmClearUnlockBits(void) {
    memset(&gmGlobal.unlock, 0, 0x17);
}

static inline void bsClear(u32* bits) {
    bits[0] = 0;
    bits[1] = 0;
}

static inline void bsSet(u32* bits, int i) {
    bits[i / 32] |= 1 << (i % 32);
}

void Checklist_BuildUnlockBitfields(void) {
    GmGlobal* g = &gmGlobal;
    GmUnlockBits* p = &g->unlock;
    int i;

    bsClear(p->cat0);
    for (i = 0; i < 0x2E; i++) {
        if (ClearChecker_CheckUnlocked(0, i) != 0) {
            bsSet(p->cat0, i);
        }
    }
    bsClear(p->cat2);
    for (i = 0; i < 0x2C; i++) {
        if (ClearChecker_CheckUnlocked(2, i) != 0) {
            bsSet(p->cat2, i);
        }
    }
    {
        u32 t = g->clearchecker.var_saved_options.stadium_open;
        p->stadium_new = 0;
        p->stadium_open = t;
    }
}

void gmMergeLinkUnlockBits(void) {
    GmGlobal* p = &gmGlobal;
    int i;
    u32* src;

    p->unlock.cat0[0] = 0;
    p->unlock.cat0[1] = 0;
    p->unlock.cat2[0] = 0;
    p->unlock.cat2[1] = 0;
    p->unlock.stadium_open = 0;
    p->unlock.stadium_new = 0;
    for (i = 0; i < lbNetGetGcCount(); i++) {
        src = lbNetGetUnlockBits(i);
        p->unlock.cat0[0] |= src[0];
        p->unlock.cat0[1] |= src[1];
        p->unlock.cat2[0] |= src[2];
        p->unlock.cat2[1] |= src[3];
        p->unlock.stadium_open |= src[4];
        p->unlock.stadium_new |= src[5];
    }
}

void gmInitSettings(void) {
    GmSettings354* a;
    GmCitySettings* b;
    int i;

    a = &gmGlobal.air_ride;
    memset(a, 0, sizeof(GmSettings354));
    a->rule = 0;
    a->laps = 0;
    a->time_limit = 120;
    a->boost = 1;
    a->hitpoint = 0;
    a->enemy_req = 1;
    a->game_tempo = 1;
    a->from_debug_menu = 0;
    a->mode = -1;
    a->course_select = 0;
    a->loser_port = -1;
    a->win_count[0] = 0;
    a->win_count[1] = 0;
    a->win_count[2] = 0;
    a->win_count[3] = 0;

    b = &gmGlobal.city;
    memset(b, 0, sizeof(GmCitySettings));
    b->timer = 300;
    b->menu_stadium_sel = 0;
    b->game_tempo = 1;
    b->events_enable = 1;
    b->from_debug_menu = 0;
    b->mode = -1;
    for (i = 0; i < 4; i++) {
        b->recent_stadiums[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        b->win_count[i] = 0;
        b->stadium_win_count[i] = 0;
    }
    AirRideSettings_InitSelectData();
    CitySettings_InitSelectData();
    CSS_airRide_InitSelectData();
    CitySelect_InitSelectData();
    AirRideSelect_InitSelectData();
    StadiumSelect_InitSelectData();
}

s8 gmIsAirRideRewardUnlocked(s8 id) {
    GmGlobal* p = &gmGlobal;
    if ((1 << (id % 32)) & p->unlock.cat0[id / 32]) {
        return TRUE;
    }
    return FALSE;
}

s8 gmIsCityRewardUnlocked(s8 id) {
    GmGlobal* p = &gmGlobal;
    if (p->unlock.cat2[id / 32] & (1 << (id % 32))) {
        return TRUE;
    }
    return FALSE;
}

s8 gmIsStadiumOpen(s8 kind) {
    GmGlobal* p = &gmGlobal;

    if ((s32)lbNetIsLinked() != 0) {
        if (p->unlock.stadium_open & (1 << kind)) {
            return TRUE;
        }
    } else {
        if (p->clearchecker.var_saved_options.stadium_open & (1 << kind)) {
            return TRUE;
        }
    }
    return FALSE;
}

void gmSetStadiumOpen(s8 kind, s8 on) {
    GmGlobal* p = &gmGlobal;

    if ((s32)lbNetIsLinked() != 0) {
        if (on != 0) {
            p->unlock.stadium_open |= (1 << kind);
        } else {
            p->unlock.stadium_open &= ~(1 << kind);
        }
    } else {
        if (on != 0) {
            p->clearchecker.var_saved_options.stadium_open |= (1 << kind);
        } else {
            p->clearchecker.var_saved_options.stadium_open &= ~(1 << kind);
        }
    }
}

s8 gmIsStadiumNew(s8 kind) {
    GmGlobal* p = &gmGlobal;

    if ((s32)lbNetIsLinked() != 0) {
        if (p->unlock.stadium_new & (1 << kind)) {
            return TRUE;
        }
    } else {
        if (p->clearchecker.var_saved_options.stadium_new & (1 << kind)) {
            return TRUE;
        }
    }
    return FALSE;
}

void gmSetStadiumNew(s8 kind, s8 on) {
    GmGlobal* p = &gmGlobal;

    if ((s32)lbNetIsLinked() != 0) {
        if (on != 0) {
            p->unlock.stadium_new |= (1 << kind);
        } else {
            p->unlock.stadium_new &= ~(1 << kind);
        }
    } else {
        if (on != 0) {
            p->clearchecker.var_saved_options.stadium_new |= (1 << kind);
        } else {
            p->clearchecker.var_saved_options.stadium_new &= ~(1 << kind);
        }
    }
}

BOOL fn_gmIsDebugMode(void) {
    switch (gmGetSceneData()->mode_cur) {
    case 7:
    case 16:
        return TRUE;
    case 6:
        if (gmGetCityData()->from_debug_menu != 0) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}
