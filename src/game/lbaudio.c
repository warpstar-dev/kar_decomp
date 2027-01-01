#include "types.h"
#include "msl/string.h"
#include "dolphin/os.h"
#include "dolphin/os/OSError.h"
#include "dolphin/ai.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/dvd.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/axfx.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/synth.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/lbaudio.h"
#include "game/axdriver.h"
#include "game/lbvector.h"
#include "game/cmlib.h"
#include "game/grlib.h"
#include "game/lbspline.h"
#include "game/vecinline.h"
#include "game/lbdvd.h"
#include "game/sfxid.h"

void* lbaudio_HeapAlloc(u32 size)
{
    return OSAllocFromHeap(lbaudio_heap, size);
}

void lbaudio_HeapFree(void* p)
{
    OSFreeToHeap(lbaudio_heap, p);
}

/* The game's audio layer: heap, file slots, tracks, BGM / FGM control */

/* the file tables */

LbAudioFilePath lbAudioStreamFiles[0x45] = {
    { 0x0, 0x0, "none", 0x0 },
    { 0x1, 0x0, "stageauto", 0x0 },
    { 0x2, 0x1, "jp/menu.hps", 0x1 },
    { 0x3, 0x1, "jp/2d_desert.hps", 0x1 },
    { 0x4, 0x1, "jp/2d_desert_ura.hps", 0x1 },
    { 0x5, 0x1, "jp/2d_kazan.hps", 0x1 },
    { 0x6, 0x1, "jp/2d_kazan_ura.hps", 0x1 },
    { 0x7, 0x1, "jp/2d_kekka.hps", 0x1 },
    { 0x8, 0x1, "jp/2d_light.hps", 0x1 },
    { 0x9, 0x1, "jp/2d_light_ura.hps", 0x1 },
    { 0xA, 0x1, "jp/2d_machine.hps", 0x1 },
    { 0xB, 0x1, "jp/2d_machine_ura.hps", 0x1 },
    { 0xC, 0x1, "jp/2d_plants.hps", 0x1 },
    { 0xD, 0x1, "jp/2d_plants_ura.hps", 0x1 },
    { 0xE, 0x1, "jp/2d_sky.hps", 0x1 },
    { 0xF, 0x1, "jp/2d_sky_ura.hps", 0x1 },
    { 0x10, 0x1, "jp/2d_water.hps", 0x1 },
    { 0x11, 0x1, "jp/2d_water_ura.hps", 0x1 },
    { 0x12, 0x1, "jp/3d_check.hps", 0x1 },
    { 0x13, 0x1, "jp/3d_check_ura.hps", 0x1 },
    { 0x14, 0x1, "jp/3d_desert.hps", 0x1 },
    { 0x15, 0x1, "jp/3d_desert_ura.hps", 0x1 },
    { 0x16, 0x1, "jp/3d_ice.hps", 0x1 },
    { 0x17, 0x1, "jp/3d_ice_ura.hps", 0x1 },
    { 0x18, 0x1, "jp/3d_kazan.hps", 0x1 },
    { 0x19, 0x1, "jp/3d_kazan_ura.hps", 0x1 },
    { 0x1A, 0x1, "jp/3d_kekka.hps", 0x1 },
    { 0x1B, 0x1, "jp/3d_machine.hps", 0x1 },
    { 0x1C, 0x1, "jp/3d_machine_ura.hps", 0x1 },
    { 0x1D, 0x1, "jp/3d_plants.hps", 0x1 },
    { 0x1E, 0x1, "jp/3d_plants_ura.hps", 0x1 },
    { 0x1F, 0x1, "jp/3d_sky.hps", 0x1 },
    { 0x20, 0x1, "jp/3d_sky_ura.hps", 0x1 },
    { 0x21, 0x1, "jp/3d_space.hps", 0x1 },
    { 0x22, 0x1, "jp/3d_space_ura.hps", 0x1 },
    { 0x23, 0x1, "jp/3d_valley.hps", 0x1 },
    { 0x24, 0x1, "jp/3d_valley_ura.hps", 0x1 },
    { 0x25, 0x1, "jp/stadiumintro.hps", 0x1 },
    { 0x26, 0x1, "jp/city.hps", 0x1 },
    { 0x27, 0x1, "jp/city_isogi.hps", 0x1 },
    { 0x28, 0x1, "jp/city_ura.hps", 0x1 },
    { 0x29, 0x1, "jp/clearchecker.hps", 0x1 },
    { 0x2A, 0x1, "jp/dragoon.hps", 0x1 },
    { 0x2B, 0x1, "jp/ending.hps", 0x1 },
    { 0x2C, 0x1, "jp/ending_city_us.hps", 0x1 },
    { 0x2D, 0x1, "jp/event_fog.hps", 0x1 },
    { 0x2E, 0x1, "jp/event_gordo.hps", 0x1 },
    { 0x2F, 0x1, "jp/event_itembound.hps", 0x1 },
    { 0x30, 0x1, "jp/event_kyoseki.hps", 0x1 },
    { 0x31, 0x1, "jp/event_meteo.hps", 0x1 },
    { 0x32, 0x1, "jp/event_monster.hps", 0x1 },
    { 0x33, 0x1, "jp/event_stationfire.hps", 0x1 },
    { 0x34, 0x1, "jp/event_supercharge.hps", 0x1 },
    { 0x35, 0x1, "jp/event_syoukinkubi.hps", 0x1 },
    { 0x36, 0x1, "jp/event_toudai.hps", 0x1 },
    { 0x37, 0x1, "jp/finish_1.hps", 0x1 },
    { 0x38, 0x1, "jp/finish_2.hps", 0x1 },
    { 0x39, 0x1, "jp/finish_cp.hps", 0x1 },
    { 0x3A, 0x1, "jp/graph.hps", 0x1 },
    { 0x3B, 0x1, "jp/howto.hps", 0x1 },
    { 0x3C, 0x1, "jp/menu.hps", 0x1 },
    { 0x3D, 0x1, "jp/opening.hps", 0x1 },
    { 0x3E, 0x1, "jp/retire.hps", 0x1 },
    { 0x3F, 0x1, "jp/studium_04.hps", 0x1 },
    { 0x40, 0x1, "jp/studium_airgrider.hps", 0x1 },
    { 0x41, 0x1, "jp/studium_battle.hps", 0x1 },
    { 0x42, 0x1, "jp/studium_dedede.hps", 0x1 },
    { 0x43, 0x1, "jp/studium_point.hps", 0x1 },
    { 0x44, 0x0, "", 0x0 },
};

/* the SSM files: (group, lang) -> size, name (lbaudio_GetLargestSSMSizeInGroup takes the largest size) */
typedef struct LbAudioSsmFile {
    s32 file;   /* the file id (LbAudioSlot.file) */
    s32 lang;   /* lbAudioGlobal.lang */
    u32 size;   /* lbaudio_GetLargestSSMSizeInGroup takes the largest */
    char* name;
} LbAudioSsmFile;

LbAudioSsmFile lbAudioSsmFiles[0x16] = {
    { 0x3, 0x1, 0x8664, "jp/airride.sem" },
    { 0x0, 0x1, 0x7F180, "jp/2d_item.ssm" },
    { 0x1, 0x1, 0x13FDE0, "jp/2d_main.ssm" },
    { 0x2, 0x1, 0x18BCE0, "jp/2d_stage.ssm" },
    { 0x4, 0x1, 0x119D00, "jp/city.ssm" },
    { 0x5, 0x1, 0x90CE0, "jp/ground.ssm" },
    { 0x6, 0x1, 0x2FC640, "jp/main.ssm" },
    { 0x7, 0x1, 0x70C80, "jp/map_chk2.ssm" },
    { 0x8, 0x1, 0x13DE00, "jp/map_city1.ssm" },
    { 0x9, 0x1, 0x1DAC0, "jp/map_desert.ssm" },
    { 0xA, 0x1, 0x71EE0, "jp/map_heat.ssm" },
    { 0xB, 0x1, 0x2C7A0, "jp/map_ice.ssm" },
    { 0xC, 0x1, 0x44440, "jp/map_machine.ssm" },
    { 0xD, 0x1, 0x2FA80, "jp/map_plants.ssm" },
    { 0xE, 0x1, 0x419C0, "jp/map_sky.ssm" },
    { 0xF, 0x1, 0x23100, "jp/map_space.ssm" },
    { 0x10, 0x1, 0x39580, "jp/map_valley.ssm" },
    { 0x11, 0x1, 0x634A0, "jp/menu.ssm" },
    { 0x12, 0x1, 0xB2AA0, "jp/pinfo.ssm" },
    { 0x13, 0x1, 0x17EAE0, "jp/star.ssm" },
    { 0x14, 0x1, 0x7C7C0, "jp/zako.ssm" },
    { 0x15, 0x0, 0x0, "" },
};

/* the SSM banks of each sound group key (lbaudio_GetLargestSSMSizeInGroup) */
typedef struct LbAudioSsmGroup {
    s16 ssm;
    s16 key;
} LbAudioSsmGroup;

LbAudioSsmGroup var_lbAudioSsmGroups[20] = {
    { 17, 0 },
    { 6, 1 },
    { 1, 2 },
    { 18, 3 },
    { 4, 4 },
    { 0, 4 },
    { 7, 5 },
    { 8, 5 },
    { 9, 5 },
    { 10, 5 },
    { 11, 5 },
    { 12, 5 },
    { 13, 5 },
    { 14, 5 },
    { 15, 5 },
    { 16, 5 },
    { 2, 5 },
    { 5, 6 },
    { 19, 7 },
    { 20, 8 },
};

LbAudioStageFGM lbAudioStageFGMs[21] = {
    { 3, 7, 1 },
    { 0, 13, 1 },
    { 5, 12, 1 },
    { 2, 9, 1 },
    { 1, 10, 1 },
    { 8, 11, 1 },
    { 7, 14, 1 },
    { 6, 15, 1 },
    { 4, 16, 1 },
    { 9, 8, 1 },
    { 10, 8, 1 },
    { 11, 8, 1 },
    { 12, 8, 1 },
    { 13, 8, 1 },
    { 14, 8, 1 },
    { 15, 8, 1 },
    { 16, 8, 1 },
    { 18, 8, 1 },
    { 19, 8, 1 },
    { 20, 8, 1 },
    { 21, 8, 1 },
};

s32 lbaudio_heap = -1;

void lbaudio_CreateHeap(void)
{
    u8* lo = OSAllocFromArenaLo(0x80000, 0x20);

    if (lo == NULL) {
        OSReport("Can not allocate memory for audio.\n");
        __assert("lbaudio.c", 0x13A, "0");
    }
    lbaudio_heap = OSCreateHeap(lo, lo + 0x80000);
    if (lbaudio_heap == -1) {
        OSReport("Can not create audio heap.\n");
        __assert("lbaudio.c", 0x13E, "0");
    }
    AIInit(NULL);
}

void lbaudio_Init(void)
{
    u32 i;

    HSD_AudioSetMallocFreeProc(lbaudio_HeapAlloc, lbaudio_HeapFree);
    HSD_SynthInitPantable(1);
    hsd_SynthDBxMin = -480 << 16;
    fn_axdriver_Initialize(0xC00000, 0x100, 0x180, 2, 1);
    axdriver_SetAnglePanCurve(0x5A, 0x5B, 0x10D, 0x10E);
    lbAudioGlobal.lang = 0;
    lbAudioGlobal.playlist = NULL;
    for (i = 0; i < 16; i++) {
        lbAudioGlobal.slots[i].file = -1;
        lbAudioGlobal.slots[i].state = 0;
    }
    for (i = 0; i < 9; i++) {
        lbAudioGlobal.largest_ssm_sizes[i] = 0;
    }
    lbAudioGlobal.stream_volume = -1;
    lbAudioGlobal.fgm_master = -1;
    lbAudioGlobal.bgm_master = -1;
    lbAudioGlobal.bgm1_volume = 0xFF;
    lbAudioGlobal.bgm2_volume = 0xFF;
    lbAudioGlobal.spatial_volume = 0xFF;
    lbAudioGlobal.fgm_volume = 0xFF;
    lbAudioGlobal.bgm_volume = 0xFF;
    lbAudioGlobal.fgm_on = 1;
    lbAudioGlobal.bgm_on = 1;
    lbAudioGlobal.bgm1_paused = 0;
    lbAudioGlobal.bgm1_id = 0;
    lbAudioGlobal.bgm2_id = 0;
    lbAudioGlobal.legendary_bgm = 0;
    FGM_IndexLargestSSMSize((lbaudio_GetLargestSSMSizeInGroup(0) + 0x1F) & ~0x1F);
    FGM_IndexLargestSSMSize((lbaudio_GetLargestSSMSizeInGroup(1) + 0x1F) & ~0x1F);
    FGM_IndexLargestSSMSize((lbaudio_GetLargestSSMSizeInGroup(2) + 0x1F) & ~0x1F);
    FGM_IndexLargestSSMSize((lbaudio_GetLargestSSMSizeInGroup(3) + 0x1F) & ~0x1F);
    FGM_IndexLargestSSMSize((lbaudio_GetLargestSSMSizeInGroup(4) + 0x1F) & ~0x1F);
    FGM_IndexLargestSSMSize((lbaudio_GetLargestSSMSizeInGroup(5) + 0x1F) & ~0x1F);
    FGM_IndexLargestSSMSize((lbaudio_GetLargestSSMSizeInGroup(6) + 0x1F) & ~0x1F);
    FGM_IndexLargestSSMSize((lbaudio_GetLargestSSMSizeInGroup(7) + 0x1F) & ~0x1F);
    FGM_IndexLargestSSMSize((lbaudio_GetLargestSSMSizeInGroup(8) + 0x1F) & ~0x1F);
    lbaudio_InitAuxEffects();
}

void lbaudio_InitFGM(void)
{
    lbaudio_SetStreamVolume(0xFF);
    lbaudio_AdjustFGMVolume(0xFF);
    lbaudio_AdjustBGMVolume(0xFF);
    lbaudio_SetSpatialVolume(0xFF);
    lbaudio_SetFGMOn(1);
    lbaudio_SetBGMOn(1);
    if (lbAudioGlobal.lang == 0) {
        lbaudio_StopAllFGM();
        lbaudio_FreeBankForFile(0, 0x11);
        lbaudio_LoadFileSlotSync(0x11, 0, 1);
        lbaudio_FreeBankForFile(1, 6);
        lbaudio_LoadFileSlotSync(6, 1, 1);
    }
    lbaudio_ChangeLanguage(1);
    axdriver_SetTrackVoiceLimit(0xA, 999);
    axdriver_SetTrackVoiceLimit(0xC, 2);
    axdriver_SetTrackVoiceLimit(0xD, 2);
    axdriver_SetTrackVoiceLimit(0xE, 2);
    axdriver_SetTrackVoiceLimit(0xF, 2);
    axdriver_SetTrackVoiceLimit(0x10, 2);
    axdriver_SetTrackVoiceLimit(0x11, 2);
    axdriver_SetTrackVoiceLimit(0x12, 2);
    axdriver_SetTrackVoiceLimit(0x13, 2);
    axdriver_SetTrackVoiceLimit(0x14, 2);
    axdriver_SetTrackVoiceLimit(0x15, 2);
    axdriver_SetTrackVoiceLimit(0x16, 2);
    axdriver_SetTrackVoiceLimit(0x17, 2);
    axdriver_SetTrackVoiceLimit(0x18, 2);
    axdriver_SetTrackVoiceLimit(0x19, 2);
    axdriver_SetTrackVoiceLimit(0x1A, 2);
    axdriver_SetTrackVoiceLimit(0x1B, 2);
    axdriver_SetTrackVoiceLimit(0x1C, 2);
    axdriver_SetTrackVoiceLimit(0x1D, 2);
    axdriver_SetTrackVoiceLimit(0x1E, 2);
    axdriver_SetTrackVoiceLimit(0x1F, 2);
    axdriver_SetTrackVoiceLimit(0x20, 2);
    axdriver_SetTrackVoiceLimit(0x21, 2);
}

void lbaudio_InitAuxEffects(void)
{
    struct AXFX_DELAY b; /* the aux 1 effect (type 4: AXDriverSetupAux copies it into axd_delay) */
    struct AXFX_REVERBSTD a;
    s32 size;

    axdriver_SetChannelMixOverrideEnable(0, 0);
    HSD_AudioSFXGetDefaultAuxParam(2, &a);
    size = HSD_AudioGetAuxHeapSize(2, &a);
    size = (size & 0xFF) ? (size / 256 + 1) * 256 : size;
    HSD_AudioSFXSetupAux(0, 2, &a, OSAllocFromHeap(lbaudio_heap, size), size);
    axdriver_SetChannelMixOverrideEnable(1, 1);
    HSD_AudioSFXGetDefaultAuxParam(4, &b);
    b.delay[0] = 270;
    b.delay[1] = 300;
    b.delay[2] = 10;
    b.feedback[0] = 33;
    b.feedback[1] = 33;
    b.feedback[2] = 0;
    b.output[0] = 29;
    b.output[1] = 29;
    b.output[2] = 0;
    size = HSD_AudioGetAuxHeapSize(4, &b);
    size = (size & 0xFF) ? (size / 256 + 1) * 256 : size;
    HSD_AudioSFXSetupAux(1, 4, &b, OSAllocFromHeap(lbaudio_heap, size), size);
}

void lbaudio_LoadInGameSoundBanks(void) {
    lbaudio_FreeBankForFile(3, 0x12);
    lbaudio_RequestFileSlotAsync(0x12, 3);
    lbaudio_FreeBankForFile(4, 4);
    lbaudio_RequestFileSlotAsync(4, 4);
    lbaudio_FreeBankForFile(6, 5);
    lbaudio_RequestFileSlotAsync(5, 6);
    lbaudio_FreeBankForFile(7, 0x13);
    lbaudio_RequestFileSlotAsync(0x13, 7);
    lbaudio_FreeBankForFile(8, 0x14);
    lbaudio_RequestFileSlotAsync(0x14, 8);
}

void lbaudio_LoadTopRideSoundBanks(void) {
    lbaudio_FreeBankForFile(2, 1);
    lbaudio_RequestFileSlotAsync(1, 2);
    lbaudio_FreeBankForFile(4, 0);
    lbaudio_RequestFileSlotAsync(0, 4);
    lbaudio_FreeBankForFile(5, 2);
    lbaudio_RequestFileSlotAsync(2, 5);
}

void lbaudio_Load2dMainFGM(void) {
    lbaudio_FreeBankForFile(2, 1);
    lbaudio_RequestFileSlotAsync(1, 2);
}

void lbaudio_LoadStageFGM(s32 ground_id) {
    s32 r = -1;
    s32 id = lbaudio_GetLanguage();
    s32 i;
    LbAudioStageFGM* e = lbAudioStageFGMs;

    for (i = 0; i < 21; e++, i++) {
        if (ground_id == e->key) {
            r = e->file;
            if (id == e->lang) {
                break;
            }
        }
    }
    if (r != -1) {
        lbaudio_FreeBankForFile(5, r);
        lbaudio_RequestFileSlotAsync(r, 5);
    }
}

void lbaudio_LoadMapCity1FGMSync(void) {
    s32 id = lbaudio_GetLanguage();
    lbaudio_FreeBankForFile(5, 8);
    lbaudio_LoadFileSlotSync(8, 5, id);
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
}

void lbaudio_Load2dMainFGMSync(void) {
    s32 id = lbaudio_GetLanguage();
    lbaudio_FreeBankForFile(2, 1);
    lbaudio_LoadFileSlotSync(1, 2, id);
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
}

void lbaudio_LoadStageFGMSync(s32 ground_id) {
    s32 r = -1;
    s32 id = lbaudio_GetLanguage();
    s32 i;
    LbAudioStageFGM* e = lbAudioStageFGMs;

    for (i = 0; i < 21; e++, i++) {
        if (ground_id == e->key) {
            r = e->file;
            if (id == e->lang) {
                break;
            }
        }
    }
    if (r != -1) {
        lbaudio_FreeBankForFile(5, r);
        lbaudio_LoadFileSlotSync(r, 5, id);
    }
}

static inline void resetAudio(void) {
    int i;

    for (i = 0; i < 5; i++) {
        lbAudioGlobal.play_stats[i] = 0;
    }
    for (i = 0; i < 350; i++) {
        lbAudioGlobal.track_status[i] = LbAudioTrack_Free;
        lbAudioGlobal.track_owner[i] = LbAudioTrackOwner_None;
        lbAudioGlobal.track_release_tick[i] = 0;
    }
    for (i = 0; i < 59; i++) {
        lbAudioGlobal.sg_status[i] = 0;
    }
    for (i = 0; i < 512; i++) {
        LbAudioGroup* e = &lbAudioGlobal.groups[i];
        e->kind = LbAudioGroupKind_None;
        e->dist_kind = LbAudioDistKind_None;
        e->ig = -1;
        e->sg = -1;
        e->muted = 0;
        e->init = 1;
        e->req = 0;
    }
    lbAudioGlobal.var_startpos_audio_handle = -1;
    lbAudioGlobal.tick_num = 0;
}

void lbaudio_ResetTracksAndGroups(void) {
    resetAudio();
}

void lbaudio_ResetForEnding(void) {
    resetAudio();
}

/* the 3D-audio listeners (one per camera / rider) */
typedef struct Listener {
    s32 active;     /* lbaudio_UpdateListeners: 1 when camera j exists and gave all its vectors */
    s32 player;     /* camGetFollowedPlayer(j); a player-owned group (kind 2) is heard by the listeners of its instance */
    s32 side;       /* 1 / 2 / 4: the camera's viewport is on the left / right / centre of the screen (4 = mono) */
    Vec3 pos;       /* camGetPosition(j) */
    Vec3 prevPos;   /* camGetPrevPosition(j); lbaudio_UpdateSingleListener: the previous frame's position */
    Vec3 dir;       /* camGetDirection(j); lbaudio_UpdateSingleListener: the normalized direction to the target */
    Vec3 up;        /* camGetUp(j): the axis lbaudio_UpdateSpatialTrack projects onto to get the pan angle */
} Listener;

typedef struct ListenerSet {
    Listener l[0x20];
    f32 volume;     /* by the number of active cameras (1 for one, less for 2..4) */
    f32 player_volume; /* the extra scale of player-owned groups (kind 2, debug page owner "pl"); always 1.0f */
} ListenerSet;

void lbaudio_UpdateListeners(ListenerSet* set);

/* the race / city files (lbaudio_LoadFilesAndCreateManager); loadAll is lbaudio_LoadTopRideFiles's set */
static inline void loadManagerFiles(void) {
    s32 id = lbaudio_GetLanguage();

    lbaudio_FreeBankForFile(3, 0x12);
    lbaudio_LoadFileSlotSync(0x12, 3, id);
    lbaudio_FreeBankForFile(4, 4);
    lbaudio_LoadFileSlotSync(4, 4, id);
    lbaudio_FreeBankForFile(6, 5);
    lbaudio_LoadFileSlotSync(5, 6, id);
    lbaudio_FreeBankForFile(7, 0x13);
    lbaudio_LoadFileSlotSync(0x13, 7, id);
    lbaudio_FreeBankForFile(8, 0x14);
    lbaudio_LoadFileSlotSync(0x14, 8, id);
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
}

static inline void loadAll(void) {
    s32 id = lbaudio_GetLanguage();

    lbaudio_FreeBankForFile(2, 1);
    lbaudio_LoadFileSlotSync(1, 2, id);
    lbaudio_FreeBankForFile(4, 0);
    lbaudio_LoadFileSlotSync(0, 4, id);
    lbaudio_FreeBankForFile(5, 2);
    lbaudio_LoadFileSlotSync(2, 5, id);
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
}
char lbAudioGlobal_hps_basename_table[68][0x20];
LbAudioGlobal lbAudioGlobal;
ListenerSet lbAudioListeners;
u8 var_lbAudioTrackFullCount;

void lbaudio_LoadFilesAndCreateManager(void) {
    HSD_GObj* gobj;

    loadManagerFiles();
    resetAudio();
    lbaudio_UpdateListeners(&lbAudioListeners);
    gobj = (void*)GObj_Create(0x1F, 0x16, 0);
    if (gobj == NULL) {
        __assert("lbaudio.c", 0x3D4, "gobj");
    }
    HSD_GObj_SetupProc(gobj, lbaudio_Proc, 0x11);
}

void lbaudio_LoadTopRideFiles(void) {
    loadAll();
    resetAudio();
    lbAudioGlobal.var_listener_reset = 1;
}

void fn_lbaudio_DeprecatedStub(void) {
    OSReport("This function is due to be deleted.\n");
}

s32 FGM_IndexLargestSSMSize(s32 size) {
    s32 i = HSD_SynthSFXAllocateBank(size);
    LbAudioGlobal* b = &lbAudioGlobal;
    b->largest_ssm_sizes[i] = size;
    return i;
}

void lbaudio_SetLanguage(s32 lang) {
    lbAudioGlobal.lang = lang;
}

s32 lbaudio_GetLanguage(void) {
    return lbAudioGlobal.lang;
}

s32 lbaudio_ChangeLanguage(s32 lang) {
    if (lbAudioGlobal.lang != lang) {
        LbAudioGlobal* b;
        lbaudio_StopAllFGM();
        b = &lbAudioGlobal;
        b->lang = lang;
        lbaudio_FreePlaylist(b->playlist);
        b->playlist = lbaudio_LoadPlaylist("jp/airride.sem");
        if (b->playlist == NULL) {
            __assert("lbaudio.c", 0x46B, "lbAudioGlobal.playlist");
        }
        return 1;
    }
    return 0;
}

void lbaudio_SetSoundMode(s32 mode) {
    if (mode != 1 && mode != 0 && mode != 2 && mode != 3 && mode != 4) {
        return;
    }
    HSD_SynthSetSoundMode(mode);
}

s32 lbaudio_GetSoundMode(void) {
    return HSD_SynthGetSoundMode();
}

void lbaudio_FreeBankForFile(s32 bank, s32 file) {
    s32 i;
    if (lbaudio_IsFileLoading(file) == 0 && lbaudio_IsFileInSlot(file) == 0) {
        HSD_SynthSFXUnloadBank(bank);
        for (i = 0; i < 16; i++) {
            if (lbAudioGlobal.slots[i].bank == bank) {
                lbAudioGlobal.slots[i].file = -1;
                lbAudioGlobal.slots[i].state = 0;
            }
        }
    }
}

void lbaudio_UnloadBank(s32 bank) {
    s32 i;
    HSD_SynthSFXUnloadBank(bank);
    for (i = 0; i < 16; i++) {
        if (lbAudioGlobal.slots[i].bank == bank) {
            lbAudioGlobal.slots[i].file = -1;
            lbAudioGlobal.slots[i].state = 0;
        }
    }
}

s32 lbaudio_IsFileLoading(s32 file) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if (lbAudioGlobal.slots[i].file == file && lbAudioGlobal.slots[i].state == 1) {
            return 1;
        }
    }
    return 0;
}

s32 lbaudio_IsFileInSlot(s32 file) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if (lbAudioGlobal.slots[i].file == file) {
            return 1;
        }
    }
    return 0;
}

void lbaudio_OnFileLoaded(s32 handle) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if (lbAudioGlobal.slots[i].handle == handle) {
            lbAudioGlobal.slots[i].state = 2;
            return;
        }
    }
}

s32 lbaudio_RequestFileSlotAsync(s32 file, s32 bank) {
    char path[64];
    s32 lang = lbAudioGlobal.lang;
    s32 i;
    char* filename;
    s32 intr;
    s32 h;

    if (lbaudio_IsFileLoading(file)) {
        return 1;
    }
    if (lbaudio_IsFileInSlot(file)) {
        return 1;
    }
    for (i = 0; i < 16; i++) {
        if (lbAudioGlobal.slots[i].file == -1) {
            break;
        }
    }
    if (i >= LbAudio_File_Max) {
        __assert("lbaudio.c", 0x505, "i<LbAudio_File_Max");
    }
    filename = lbaudio_GetSSMFileName(file, lang);
    if (filename == NULL) {
        __assert("lbaudio.c", 0x509, "filename");
    }
    strcpy(path, "audio/");
    strcat(path, filename);
    intr = OSDisableInterrupts();
    h = HSD_SynthSFXLoad(path, bank, lbaudio_OnFileLoaded, 0);
    if (h == -1) {
        __assert("lbaudio.c", 0x519, "0");
    }
    lbAudioGlobal.slots[i].bank = bank;
    lbAudioGlobal.slots[i].file = file;
    lbAudioGlobal.slots[i].handle = h;
    lbAudioGlobal.slots[i].state = 1;
    OSRestoreInterrupts(intr);
    return 1;
}

s32 lbaudio_LoadFileSlotSync(s32 file, s32 bank, s32 lang) {
    char path[64];
    s32 i;
    char* filename;
    s32 h;

    if (lbaudio_IsFileInSlot(file)) {
        return 1;
    }
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
    for (i = 0; i < 16; i++) {
        if (lbAudioGlobal.slots[i].file == -1) {
            break;
        }
    }
    if (i >= LbAudio_File_Max) {
        __assert("lbaudio.c", 0x53C, "i<LbAudio_File_Max");
    }
    filename = lbaudio_GetSSMFileName(file, lang);
    if (filename == NULL) {
        __assert("lbaudio.c", 0x540, "filename");
    }
    strcpy(path, "audio/");
    strcat(path, filename);
    h = HSD_SynthSFXLoad(path, bank, NULL, 0);
    if (h == -1) {
        __assert("lbaudio.c", 0x54D, "0");
    }
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
    lbAudioGlobal.slots[i].bank = bank;
    lbAudioGlobal.slots[i].file = file;
    lbAudioGlobal.slots[i].handle = h;
    lbAudioGlobal.slots[i].state = 2;
    return 1;
}

void* lbaudio_LoadPlaylist(const char* name) {
    DVDFileInfo fi;
    char path[64];
    u32 size;
    void* buf;
    u32 len;

    strcpy(path, "audio/");
    strcat(path, name);
    if (DVDOpen(path, &fi) == 0) {
        OSReport("Cannot open file.(%s)\n", name);
        return NULL;
    }
    len = fi.length;
    size = (len + 0x1F) & ~0x1F;
    buf = HSD_AudioMalloc(size);
    if (buf != NULL) {
        if ((u32)DVDReadPrio(&fi, buf, size, 0, 2) < len) {
            OSReport("Error occured when reading file (data body).");
        } else {
            while (axdriver_GetSoftwareVoiceCount() != 0) {
                HSD_AudioSFXKeyOffAll();
            }
            axdriver_SetPlaylistData(buf);
            return buf;
        }
    }
    DVDClose(&fi);
    if (buf == NULL) {
        HSD_AudioFree(buf);
    }
    return NULL;
}

void lbaudio_FreePlaylist(void* playlist) {
    if (playlist != NULL) {
        while (axdriver_GetSoftwareVoiceCount() != 0) {
            HSD_AudioSFXKeyOffAll();
        }
        HSD_AudioFree(playlist);
    }
}

static inline s32 collect(s32 idx, s32* buf) {
    s32 n;
    s32 intr;
    HSD_SM* v;
    n = 0;
    intr = (s32)OSDisableInterrupts();
    if (axdriver_CountPlayingGroupVoices(idx) != 0) {
        s32* p;
        v = axdriver_GetActiveVoices();
        p = buf;
        while (v != NULL) {
            if ((v->flags & 0xC0000000) && v->track == idx) {
                n++;
                *p++ = v->sound_id;
                if (n == 4) {
                    break;
                }
            }
            v = v->next;
        }
    }
    (s32)OSRestoreInterrupts(intr);
    return n;
}

#define DUMP(max, idx) \
    if (max != 0) { \
        s32* bp; \
        s32 n = collect(idx, buf); \
        for (bp = buf; j < n; bp++) { \
            OSReport("%d:%d ", *bp >> 16, *bp & 0xFFFF); \
        } \
    } \
    OSReport("\n");

s32 lbaudio_AllocTrack(void) {
    s32 buf[4];
    s32 i;
    s32 j;
    s32 cnt0, cnt1, cnt2, cnt3, cnt4, cnt5, cnt6;
    u32 sum0, sum1, sum2, sum3, sum4, sum5, sum6;
    u32 max0, max1, max2, max3, max4, max5, max6;
    s32 idx0, idx1, idx2, idx3, idx4, idx5, idx6;

    for (i = 0; i < 350; i++) {
        if (lbAudioGlobal.track_status[i] == LbAudioTrack_Free) {
            break;
        }
        if (lbAudioGlobal.track_status[i] == LbAudioTrack_Released && axdriver_CountPlayingGroupVoices(i + 0x22) == 0) {
            break;
        }
    }
    if (i >= 350) {
    if (var_lbAudioTrackFullCount == 0) {
        u32 now;
        max6 = 0;
        max5 = 0;
        max4 = 0;
        max3 = 0;
        max2 = 0;
        max1 = 0;
        max0 = 0;
        sum6 = 0;
        sum5 = 0;
        sum4 = 0;
        sum3 = 0;
        sum2 = 0;
        sum1 = 0;
        sum0 = 0;
        cnt6 = 0;
        cnt5 = 0;
        cnt4 = 0;
        cnt3 = 0;
        cnt2 = 0;
        cnt1 = 0;
        cnt0 = 0;
        now = lbAudioGlobal.tick_num;
        for (j = 0; j < 350; j++) {
            BOOL active = (lbAudioGlobal.track_status[j] == LbAudioTrack_Released) ? TRUE : FALSE;
            u32 age = active ? now - lbAudioGlobal.track_release_tick[j] : 0;
            switch (lbAudioGlobal.track_owner[j]) {
            case LbAudioTrackOwner_None:
                sum0 += active;
                cnt0++;
                if (max0 < age) {
                    max0 = age;
                    idx0 = j;
                }
                break;
            case LbAudioTrackOwner_Rider:
                sum1 += active;
                cnt1++;
                if (max1 < age) {
                    max1 = age;
                    idx1 = j;
                }
                break;
            case LbAudioTrackOwner_Vehicle:
                sum2 += active;
                cnt2++;
                if (max2 < age) {
                    max2 = age;
                    idx2 = j;
                }
                break;
            case LbAudioTrackOwner_Weapon:
                sum3 += active;
                cnt3++;
                if (max3 < age) {
                    max3 = age;
                    idx3 = j;
                }
                break;
            case LbAudioTrackOwner_Enemy:
                sum4 += active;
                cnt4++;
                if (max4 < age) {
                    max4 = age;
                    idx4 = j;
                }
                break;
            case LbAudioTrackOwner_Item:
                sum5 += active;
                cnt5++;
                if (max5 < age) {
                    max5 = age;
                    idx5 = j;
                }
                break;
            case LbAudioTrackOwner_Map:
                sum6 += active;
                cnt6++;
                if (max6 < age) {
                    max6 = age;
                    idx6 = j;
                }
                break;
            }
        }
        OSReport("---- track used list ----\n");
        OSReport("         used release frame fid...\n");
        OSReport("none   :  %3d     %3d %7d ", cnt0, sum0, max0);
        DUMP(max0, idx0)
        OSReport("rider  :  %3d     %3d %7d ", cnt1, sum1, max1);
        DUMP(max1, idx1)
        OSReport("vehicle:  %3d     %3d %7d ", cnt2, sum2, max2);
        DUMP(max2, idx2)
        OSReport("weapon :  %3d     %3d %7d ", cnt3, sum3, max3);
        DUMP(max3, idx3)
        OSReport("enemy  :  %3d     %3d %7d ", cnt4, sum4, max4);
        DUMP(max4, idx4)
        OSReport("item   :  %3d     %3d %7d ", cnt5, sum5, max5);
        DUMP(max5, idx5)
        OSReport("map    :  %3d     %3d %7d ", cnt6, sum6, max6);
        DUMP(max6, idx6)
        OSReport("-------------------------\n");
        OSReport("Warning: audio track is full!!(max=%d)\n", 350);
    }
    var_lbAudioTrackFullCount++;
    i = -1;
    __assert("lbaudio.c", 0x65B, "0");
    }
    return i;
}

void lbaudio_GetTrackStates(s32* arg0, s32* arg1, s32* arg2, s32* arg3, s32* arg4) {
    s32 i;
    s32 n0;
    s32 n3;
    s32 n2;
    s32 nd;
    s32 n1;

    n2 = 0;
    nd = 0;
    n3 = 0;
    n1 = 0;
    n0 = 0;

    for (i = 0; i < 350; i++) {
        switch (lbAudioGlobal.track_status[i]) {
        case LbAudioTrack_Free:
            n0++;
            break;
        case LbAudioTrack_Single:
            n2++;
            break;
        case LbAudioTrack_Multi:
            n3++;
            break;
        case LbAudioTrack_Released:
            n1++;
            break;
        default:
            nd++;
            break;
        }
    }
    *arg0 = n0;
    *arg1 = n3;
    *arg2 = n2;
    *arg3 = nd;
    *arg4 = n1;
}

static void lbaudio_GetGroupKindCounts(s32* arg0, s32* arg1, s32* arg2, s32* arg3, s32* arg4, s32* arg5, s32* arg6) {
    s32 i;
    s32 c0;
    s32 c1;
    s32 c2;
    s32 c3;
    s32 c4;
    s32 c6;
    s32 c57;

    c57 = 0;
    c6 = 0;
    c4 = 0;
    c3 = 0;
    c2 = 0;
    c1 = 0;
    c0 = 0;

    for (i = 0; i < 0x200; i++) {
        switch ((u32)lbAudioGlobal.groups[i].kind) {
        case LbAudioGroupKind_None:
            c0++;
            break;
        case LbAudioGroupKind_Default:
            c1++;
            break;
        case LbAudioGroupKind_Player:
            c2++;
            break;
        case LbAudioGroupKind_Weapon:
            c3++;
            break;
        case LbAudioGroupKind_Enemy:
            c4++;
            break;
        case LbAudioGroupKind_Map:
            c6++;
            break;
        case LbAudioGroupKind_Item:
        case LbAudioGroupKind_Other:
            c57++;
            break;
        }
    }
    *arg0 = c0;
    *arg1 = c1;
    *arg2 = c2;
    *arg3 = c3;
    *arg4 = c4;
    *arg5 = c6;
    *arg6 = c57;
}

s32 lbaudio_AllocRiderSingleTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Single;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_Rider;
        if (axdriver_SetTrackVoiceLimit(id, 1) == 0) {
            __assert("lbaudio.c", 0x6AA, "0");
        }
    }
    return id;
}

s32 lbaudio_AllocMachineSingleTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Single;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_Vehicle;
        if (axdriver_SetTrackVoiceLimit(id, 1) == 0) {
            __assert("lbaudio.c", 0x6AA, "0");
        }
    }
    return id;
}

s32 lbaudio_AllocEnemySingleTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Single;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_Enemy;
        if (axdriver_SetTrackVoiceLimit(id, 1) == 0) {
            __assert("lbaudio.c", 0x6AA, "0");
        }
    }
    return id;
}

s32 lbaudio_AllocItemSingleTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Single;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_Item;
        if (axdriver_SetTrackVoiceLimit(id, 1) == 0) {
            __assert("lbaudio.c", 0x6AA, "0");
        }
    }
    return id;
}

s32 lbaudio_AllocMapSingleTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Single;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_Map;
        if (axdriver_SetTrackVoiceLimit(id, 1) == 0) {
            __assert("lbaudio.c", 0x6AA, "0");
        }
    }
    return id;
}

s32 lbaudio_AllocMultiTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Multi;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_None;
        if (axdriver_SetTrackVoiceLimit(id, 0x3E7) == 0) {
            __assert("lbaudio.c", 0x709, "0");
        }
    }
    return id;
}

s32 lbaudio_AllocRiderMultiTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Multi;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_Rider;
        if (axdriver_SetTrackVoiceLimit(id, 0x3E7) == 0) {
            __assert("lbaudio.c", 0x709, "0");
        }
    }
    return id;
}

s32 lbaudio_AllocMachineMultiTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Multi;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_Vehicle;
        if (axdriver_SetTrackVoiceLimit(id, 0x3E7) == 0) {
            __assert("lbaudio.c", 0x709, "0");
        }
    }
    return id;
}

s32 lbaudio_AllocWeaponMultiTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Multi;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_Weapon;
        if (axdriver_SetTrackVoiceLimit(id, 0x3E7) == 0) {
            __assert("lbaudio.c", 0x709, "0");
        }
    }
    return id;
}

s32 lbaudio_AllocMapMultiTrack(void) {
    s32 idx;
    s32 id;

    idx = lbaudio_AllocTrack();
    if (idx == -1) {
        id = 0;
    } else {
        id = idx + 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Multi;
        lbAudioGlobal.track_owner[idx] = LbAudioTrackOwner_Map;
        if (axdriver_SetTrackVoiceLimit(id, 0x3E7) == 0) {
            __assert("lbaudio.c", 0x709, "0");
        }
    }
    return id;
}

void lbaudio_ReleaseTrack(s32 track) {
    s32 ok;
    s32 idx;

    if (track != 0) {
        ok = 0;
        if (track >= LbAudio_Track_Auto_Start && track <= LbAudio_Track_Auto_End) {
            ok = 1;
        }
        if (ok == 0) {
            __assert("lbaudio.c", 0x762, "track >= LbAudio_Track_Auto_Start && track <= LbAudio_Track_Auto_End");
        }
        idx = track - 0x22;
        lbAudioGlobal.track_status[idx] = LbAudioTrack_Released;
        lbAudioGlobal.track_release_tick[idx] = lbAudioGlobal.tick_num;
    }
}

static inline void setChannelVolume(s32 channel, u8 volume) {
    HSD_SynthSFXUpdateAllVolume(volume, 1, channel, 0);
}

s32 lbaudio_AcquireSoundGenerator(LbAudioGroup* snd, s32 alt) {
    s32 r;
    s32 i;
    LbAudioGroup* v;

    r = -1;
    if (alt != 0) {
        if (snd->ig != -1) {
            return snd->ig;
        }
    } else {
        if (snd->sg != -1) {
            return snd->sg;
        }
    }
    for (i = 0; i < 0x3B; i++) {
        if (lbAudioGlobal.sg_status[i] == 0) {
            r = i + 4;
            lbAudioGlobal.sg_status[i] = 1;
            break;
        }
    }
    if (r == -1) {
        v = lbAudioGlobal.groups;
        for (i = 0; i < 0x200; i++, v++) {
            if (v->req) {
                if (v->sg != -1 && axdriver_CountPlayingOwnerVoices(v->sg) == 0) {
                    r = v->sg;
                    v->sg = -1;
                    break;
                } else if (v->ig != -1 && axdriver_CountPlayingOwnerVoices(v->ig) == 0) {
                    r = v->ig;
                    v->ig = -1;
                    break;
                } else if (v->sg == -1 && v->ig == -1) {
                    v->req = 0;
                }
            }
        }
    }
    if (r != -1) {
        if (alt != 0) {
            snd->ig = r;
        } else {
            snd->sg = r;
        }
        setChannelVolume(r, snd->volume);
    }
    return r;
}

static inline s32 findVoice(void) {
    LbAudioGroup* w;
    s32 i;
    s32 j;
    LbAudioGroup* v;
    s32 ok;

    w = lbAudioGlobal.groups;
    v = w;
    for (i = 0; i < 0x200; i++, v++) {
        if (v->dist_kind == LbAudioDistKind_Release) {
            ok = 1;
            if (v->ig != -1) {
                if (axdriver_CountPlayingOwnerVoices(v->ig) == 0) {
                    lbAudioGlobal.sg_status[v->ig - 4] = 0;
                    v->ig = -1;
                } else {
                    ok = 0;
                }
            }
            if (v->sg != -1) {
                if (axdriver_CountPlayingOwnerVoices(v->sg) == 0) {
                    lbAudioGlobal.sg_status[v->sg - 4] = 0;
                    v->sg = -1;
                } else {
                    ok = 0;
                }
            }
            if (ok != 0) {
                return i;
            }
        }
    }
    for (j = 0; j < 0x200; j++, w++) {
        if (w->kind == LbAudioGroupKind_None) {
            return j;
        }
    }
    OSReport("Warning: audio virtual group is full!!(max=%d)\n", 0x200);
    return -1;
}

s32 lbaudio_AllocVirtualGroup(LbAudioGroupKind kind, s32 instance) {
    s32 i;
    LbAudioGroup* v;

    i = findVoice();
    if (i != -1) {
        v = &lbAudioGlobal.groups[i];
        v->kind = kind;
        v->instance = instance;
        v->dist_kind = LbAudioDistKind_None;
        v->ig = -1;
        v->sg = -1;
        v->volume = 0xFF;
        v->pitch = 0;
        v->pan = 0x7F;
        v->spa = 0;
        v->var_spatial_scale = 0xFF;
        v->doppler_add = 0;
        v->mix = 0;
        v->pri = 0;
        v->muted = 0;
        v->init = 1;
        v->req = 0;
        v->mix_on = 0;
        v->queued_num = 0;
        v->var_dist_from_center = 0;
        v->pitch_on = 1;
        v->pan_on = 1;
        v->spa_on = 1;
        v->vol_on = 1;
        v->pri_on = 1;
        v->slots[0].sfx_id = -1;
        v->slots[1].sfx_id = -1;
        v->slots[2].sfx_id = -1;
        v->slots[3].sfx_id = -1;
    }
    return i;
}

void lbaudio_SetEmitterNoPosition(s32 id) {
    LbAudioGroup* v;
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->dist_kind = LbAudioDistKind_NoPosition;
    }
}

void lbaudio_SetEmitterPosition(s32 id, Vec3* pos, f32 range) {
    LbAudioGroup* v;
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->dist_kind = LbAudioDistKind_Position;
        v->pos = *pos;
        v->range = range;
        v->var_dist_from_center = 1;
    }
}

void lbaudio_SetEmitterSpline(s32 id, struct HSD_Spline* spline, f32 range) {
    LbAudioGroup* v;
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->dist_kind = LbAudioDistKind_Spline;
        v->spline = spline;
        v->range = range;
    }
}

s32 lbaudio_AllocDefaultEmitter(void) {
    s32 id;
    LbAudioGroup* v;
    id = lbaudio_AllocVirtualGroup(LbAudioGroupKind_Default, 0);
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->vol_on = 1;
        v->pitch_on = 1;
        v->pan_on = 1;
        v->spa_on = 1;
        v->mix_on = 0;
        v->pri_on = 1;
    }
    return id;
}

s32 lbaudio_AllocPlayerEmitter(s32 a) {
    s32 id;
    LbAudioGroup* v;
    id = lbaudio_AllocVirtualGroup(LbAudioGroupKind_Player, a);
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->vol_on = 1;
        v->pitch_on = 1;
        v->pan_on = 1;
        v->spa_on = 1;
        v->mix_on = 1;
        v->pri_on = 1;
    }
    return id;
}

void lbaudio_SetPlayerEmitterInstance(s32 id, s32 instance) {
    LbAudioGroup* v;
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        if (v->kind == LbAudioGroupKind_Player) {
            v->instance = instance;
        }
    }
}

s32 lbaudio_AllocWeaponEmitter(s32 a) {
    s32 id;
    LbAudioGroup* v;
    id = lbaudio_AllocVirtualGroup(LbAudioGroupKind_Weapon, a);
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->vol_on = 1;
        v->pitch_on = 1;
        v->pan_on = 1;
        v->spa_on = 1;
        v->mix_on = 1;
        v->pri_on = 1;
    }
    return id;
}

s32 lbaudio_AllocEnemyEmitter(s32 a) {
    s32 id;
    LbAudioGroup* v;
    id = lbaudio_AllocVirtualGroup(LbAudioGroupKind_Enemy, a);
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->vol_on = 1;
        v->pitch_on = 1;
        v->pan_on = 1;
        v->spa_on = 1;
        v->mix_on = 0;
        v->pri_on = 1;
    }
    return id;
}

s32 lbaudio_AllocItemEmitter(s32 a) {
    s32 id;
    LbAudioGroup* v;
    id = lbaudio_AllocVirtualGroup(LbAudioGroupKind_Item, a);
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->vol_on = 1;
        v->pitch_on = 1;
        v->pan_on = 1;
        v->spa_on = 1;
        v->mix_on = 0;
        v->pri_on = 1;
    }
    return id;
}

s32 lbaudio_AllocMapEmitter(s32 a) {
    s32 id;
    LbAudioGroup* v;
    id = lbaudio_AllocVirtualGroup(LbAudioGroupKind_Map, a);
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->vol_on = 1;
        v->pitch_on = 1;
        v->pan_on = 1;
        v->spa_on = 1;
        v->mix_on = 0;
        v->pri_on = 1;
    }
    return id;
}

s32 lbaudio_AllocDefaultPanOnlyEmitter(void) {
    s32 id;
    LbAudioGroup* v;
    id = lbaudio_AllocVirtualGroup(LbAudioGroupKind_Default, 0);
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->vol_on = 0;
        v->pitch_on = 0;
        v->pan_on = 1;
        v->spa_on = 1;
        v->mix_on = 0;
        v->pri_on = 0;
    }
    return id;
}

s32 lbaudio_AllocWeaponPanOnlyEmitter(s32 a) {
    s32 id;
    LbAudioGroup* v;
    id = lbaudio_AllocVirtualGroup(LbAudioGroupKind_Weapon, a);
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        v->vol_on = 0;
        v->pitch_on = 0;
        v->pan_on = 1;
        v->spa_on = 1;
        v->mix_on = 0;
        v->pri_on = 0;
    }
    return id;
}

void lbaudio_ReleaseEmitter(s32 id) {
    LbAudioGroup* v;
    if (id != -1) {
        v = &lbAudioGlobal.groups[id];
        if (v->ig != -1 || v->sg != -1) {
            v->dist_kind = LbAudioDistKind_Release;
            return;
        }
        v->dist_kind = LbAudioDistKind_None;
        v->kind = LbAudioGroupKind_None;
    }
}

void lbaudio_DecodeGroupHandle(u32 h, s32* voice, s32* slot) {
    *voice = (h >> 4) & 0x07FFFFFF;
    *slot = h & 0xF;
}

s32 lbaudio_IsGroupHandle(s32 h) {
    if (h == -1) {
        return 0;
    }
    if (h & 0x80000000) {
        return 1;
    }
    return 0;
}

s32 lbaudio_IsTrackHandlePlaying(s32 h) {
    LbAudioGroup* v;
    if (lbaudio_IsGroupHandle(h) == 0) {
        return HSD_AudioSFXCheck(h);
    }
    v = &lbAudioGlobal.groups[((u32)h >> 4) & 0x07FFFFFF];
    return v->slots[h & 0xF].sfx_id != 0;
}

s32 lbaudio_IsPrimaryBGMPlaying(void) {
    return axdriver_IsSlotPlaying(1);
}

static inline char* findLangPath(s32 id, s32 lang) {
    s32 i;
    char* path = NULL;
    for (i = 0; i < 0x45; i++) {
        if (id == lbAudioStreamFiles[i].id && lang == lbAudioStreamFiles[i].lang) {
            path = lbAudioStreamFiles[i].path;
            break;
        }
    }
    return path;
}

static inline char* findPath(s32 id, s32 lang) {
    char* path = findLangPath(id, lang);
    if (path == NULL) {
        path = findLangPath(id, 1);
    }
    return path;
}

s32 lbaudio_PlayPrimaryBGM(s32 id) {
    char buf[0x40];
    char* path;
    s32 ret;
    s32 vol;

    if (!lbAudioGlobal.bgm_on) {
        return 0;
    }
    if (id <= 0 || id >= 0x44) {
        return 0;
    }
    if (lbAudioGlobal.bgm1_id == id) {
        return 1;
    }
    path = findPath(id, lbAudioGlobal.lang);
    if (path == NULL) {
        ret = 0;
    } else {
        lbAudioGlobal.bgm1_id = id;
        strcpy(buf, "audio/");
        strcat(buf, path);
        if (!lbAudioGlobal.bgm1_paused) {
            vol = lbAudioGlobal.bgm1_volume;
            if (vol > 0xFF) {
                vol = 0xFF;
            } else if (vol < 0) {
                vol = 0;
            }
            ret = axdriver_PlayFileInSlotDefault(buf, vol, 0x3F, 1) == 1;
        } else {
            ret = axdriver_PlayFileInSlotDefault(buf, 0, 0x3F, 1) == 1;
            if (ret) {
                lbaudio_PausePrimaryBGM();
                lbaudio_FadePrimaryBGMVolume(lbAudioGlobal.bgm1_volume, 1);
            }
        }
    }
    return ret;
}

s32 lbaudio_RestartPrimaryBGM(s32 id) {
    char buf[0x40];
    char* path;
    s32 ret;
    s32 vol;

    if (!lbAudioGlobal.bgm_on) {
        return 0;
    }
    if (id <= 0 || id >= 0x44) {
        return 0;
    }
    path = findPath(id, lbAudioGlobal.lang);
    if (path == NULL) {
        ret = 0;
    } else {
        lbAudioGlobal.bgm1_id = id;
        strcpy(buf, "audio/");
        strcat(buf, path);
        if (!lbAudioGlobal.bgm1_paused) {
            vol = lbAudioGlobal.bgm1_volume;
            if (vol > 0xFF) {
                vol = 0xFF;
            } else if (vol < 0) {
                vol = 0;
            }
            ret = axdriver_PlayFileInSlotDefault(buf, vol, 0x3F, 1) == 1;
        } else {
            ret = axdriver_PlayFileInSlotDefault(buf, 0, 0x3F, 1) == 1;
            if (ret) {
                lbaudio_PausePrimaryBGM();
                lbaudio_FadePrimaryBGMVolume(lbAudioGlobal.bgm1_volume, 1);
            }
        }
    }
    return ret;
}

s32 lbaudio_StopPrimaryBGM(void) {
    lbAudioGlobal.bgm1_volume = 0xFF;
    lbAudioGlobal.bgm1_paused = 0;
    lbAudioGlobal.bgm1_id = 0;
    lbAudioGlobal.legendary_bgm = 0;
    axdriver_StopSlot(1);
    return 1;
}

s32 lbaudio_StopBGM(void) {
    lbAudioGlobal.bgm1_volume = 0xFF;
    lbAudioGlobal.bgm1_paused = 0;
    lbAudioGlobal.bgm1_id = 0;
    lbAudioGlobal.legendary_bgm = 0;
    axdriver_StopSlot(1);
    lbAudioGlobal.bgm2_volume = 0xFF;
    lbAudioGlobal.bgm2_id = 0;
    axdriver_StopSlot(2);
    return 1;
}

void lbaudio_PausePrimaryBGM(void) {
    lbAudioGlobal.bgm1_paused = 1;
    axdriver_PauseSlot(1);
}

void lbaudio_ResumePrimaryBGM(void) {
    lbAudioGlobal.bgm1_paused = 0;
    axdriver_ResumeSlot(1);
}

s32 lbaudio_PauseBGM(void) {
    LbAudioGlobal* st = &lbAudioGlobal;
    st->bgm1_paused = 1;
    axdriver_PauseSlot(1);
    st->bgm1_paused = 1;
    axdriver_PauseSlot(2);
    return 1;
}

s32 lbaudio_ResumeBGM(void) {
    LbAudioGlobal* st = &lbAudioGlobal;
    st->bgm1_paused = 0;
    axdriver_ResumeSlot(1);
    st->bgm1_paused = 0;
    axdriver_ResumeSlot(2);
    return 1;
}

void lbaudio_StopAllFGM(void) {
    s32 i;

    axdriver_StopVoicesByOwner(-1);
    axdriver_StopVoicesByOwner(2);
    for (i = 4; i <= 0x3E; i++) {
        axdriver_StopVoicesByOwner(i);
    }
    axdriver_ResumeAllVoices();
}

/* stops a handle and every handle chained after it: the recursion inlines 3 levels deep, the 4th calls */
s32 lbaudio_StopTrackHandleChain(s32 h) {
    s32 v;
    s32 s;
    LbAudioGroup* vp;

    if (lbaudio_IsGroupHandle(h) == 0) {
        return HSD_AudioSFXKeyOff(h);
    }
    lbaudio_DecodeGroupHandle(h, &v, &s);
    vp = &lbAudioGlobal.groups[v];
    vp->slots[s].sfx_id = -1;
    h = vp->slots[s].fgm_instance;
    if (vp->slots[s].fgm_instance != -1) {
        return lbaudio_StopTrackHandleChain(h);
    }
    return 1;
}

s32 lbaudio_StopTrack(s32 track, s32 owner) {
    s32 i;
    s32 j;
    LbAudioGroup* v;

    if (track != -1 && track >= 0x22) {
        s32 idx = track - 0x22;
        if (lbAudioGlobal.track_owner[idx] != owner) {
            OSReport("warning: stop track owner differ. %d -> %d\n", lbAudioGlobal.track_owner[idx], owner);
            OSReport("       : addr %08x %08x %08x %08x\n", HSD_GetStackFrameReturnAddress(1), HSD_GetStackFrameReturnAddress(2), HSD_GetStackFrameReturnAddress(3), HSD_GetStackFrameReturnAddress(4));
            return 0;
        }
    }
    v = lbAudioGlobal.groups;
    for (i = 0; i < 0x200; i++, v++) {
        if (v->req) {
            for (j = 0; j < 4; j++) {
                if (v->slots[j].audio_track == track) {
                    v->slots[j].sfx_id = -1;
                }
            }
        }
    }
    return HSD_AudioSFXKeyOffTrack(track);
}

s32 lbaudio_StopTrackAnyOwner(s32 track) {
    return lbaudio_StopTrack(track, -1);
}

/* whether sfx may start on track: 0x22..0x17F must be a loaded bank (track_status 2 or 3); the FGM tracks 3..8 and 9
 * are stopped first */
static inline s32 checkTrack(SfxId sfx, s32 track) {
    if (track >= 0x22 && track <= 0x17F) {
        s32 t = lbAudioGlobal.track_status[track - 0x22];
        if (t == 3) {
            return 1;
        } else if (t == 2) {
            return 1;
        } else if (t == 0 || t == 1) {
            OSReport("This track is already removed. (fid=%d track=%d)\n", sfx, track);
            __assert("lbaudio.c", 0xB52, "0");
            return 0;
        } else {
            OSReport("unknown track status. %d (fid=%d track=%d)\n", t, sfx, track);
            __assert("lbaudio.c", 0xB57, "0");
        }
    } else if ((u32)(track - 3) <= 5 || track == 9) {
        s32 i;
        s32 j;
        LbAudioGroup* v;

        if (track != -1 && track >= 0x22 && lbAudioGlobal.track_owner[(s32)(track - 0x22)] != -1) {
            OSReport("warning: stop track owner differ. %d -> %d\n", lbAudioGlobal.track_owner[track - 0x22], -1);
            OSReport("       : addr %08x %08x %08x %08x\n", HSD_GetStackFrameReturnAddress(1), HSD_GetStackFrameReturnAddress(2),
                     HSD_GetStackFrameReturnAddress(3), HSD_GetStackFrameReturnAddress(4));
        } else {
            v = lbAudioGlobal.groups;
            for (i = 0; i < 0x200; i++, v++) {
                if (v->req) {
                    for (j = 0; j < 4; j++) {
                        if (v->slots[j].audio_track == track) {
                            v->slots[j].sfx_id = -1;
                        }
                    }
                }
            }
            HSD_AudioSFXKeyOffTrack(track);
        }
        return 1;
    } else {
        return 1;
    }
    __assert("lbaudio.c", 0xB6F, "0");
    return 1;
}

s32 lbaudio_StartTrack(SfxId sfx, s32 track, s32 kind) {
    LbAudioGroup* gp;
    s32 alt;
    s32 r;
    s32 t;
    s32 h;
    s32 bk;
    s32 vol;
    s32 pitch;
    s32 mix;
    s32 vol0;
    s32 pan;

    vol0 = lbaudio_GetPan(kind);
    pan = lbaudio_GetSurroundPan(kind);
    pitch = lbaudio_GetPitch(kind);
    mix = lbaudio_GetPriority(kind);
    vol = vol0;
    bk = track;

    if (sfx == -1) {
        r = -1;
    } else {
        t = lbaudio_GetForcedTrack(sfx);
        if (t != 0) {
            bk = t;
        } else if (!checkTrack(sfx, bk)) {
            r = -1;
            goto end;
        }
        if (kind == -1) {
            r = -1;
        } else {
            alt = lbaudio_IsMainBankSFX(sfx);
            if (alt != 0) {
                vol = 0x7F;
            }
            gp = &lbAudioGlobal.groups[kind];
            h = lbaudio_AcquireSoundGenerator(gp, alt);
            if (h == -1) {
                r = -1;
            } else {
                r = HSD_AudioSFXStart(sfx, 0xFF, vol, bk, h);
                if (r != -1) {
                    gp->req = 1;
                    if (alt == 0) {
                        axdriver_SetVoiceSurroundPan(r, pan);
                        if (pitch != 0) {
                            axdriver_SetVoicePitchOffset(r, pitch);
                        }
                        if (gp->pri_on) {
                            axdriver_SetVoicePriorityOffset(r, mix, 1);
                        }
                        if (gp->mix_on) {
                            HSD_AudioSFXSetMix(r, 1, gp->mix);
                        }
                    }
                    lbAudioGlobal.play_stats[0]++;
                }
            }
        }
    }
end:
    return r;
}

static inline LbAudioGroup* getGroup(s32 kind) { return &lbAudioGlobal.groups[kind]; }

s32 lbaudio_StartTrackWithVolume(SfxId sfx, s32 track, s32 kind, s32 level) {
    s32 lv;
    s32 h;
    s32 alt;
    s32 bk;
    s32 r;
    s32 vol;
    s32 pitch;
    s32 mix;
    s32 vol0;
    LbAudioGroup* gp;
    s32 pan;

    lv = level;
    if (level > 0xFF) {
        lv = 0xFF;
    } else if (level < 0) {
        lv = 0;
    }
    vol0 = lbaudio_GetPan(kind);
    pan = lbaudio_GetSurroundPan(kind);
    pitch = lbaudio_GetPitch(kind);
    mix = lbaudio_GetPriority(kind);
    vol = vol0;
    bk = track;

    if (sfx == -1) {
        r = -1;
    } else {
        r = lbaudio_GetForcedTrack(sfx);
        if (r != 0) {
            bk = r;
        } else if (!checkTrack(sfx, bk)) {
            r = -1;
            goto end;
        }
        if (kind == -1) {
            r = -1;
        } else {
            alt = lbaudio_IsMainBankSFX(sfx);
            if (alt != 0) {
                vol = 0x7F;
            }
            gp = getGroup(kind);
            h = lbaudio_AcquireSoundGenerator(gp, alt);
            if (h == -1) {
                r = -1;
            } else {
                r = HSD_AudioSFXStart(sfx, lv, vol, bk, h);
                if (r != -1) {
                    gp->req = 1;
                    if (alt == 0) {
                        axdriver_SetVoiceSurroundPan(r, pan);
                        if (pitch != 0) {
                            axdriver_SetVoicePitchOffset(r, pitch);
                        }
                        if (gp->pri_on) {
                            axdriver_SetVoicePriorityOffset(r, mix, 1);
                        }
                        if (gp->mix_on) {
                            HSD_AudioSFXSetMix(r, 1, gp->mix);
                        }
                    }
                    lbAudioGlobal.play_stats[0]++;
                }
            }
        }
    }
end:
    return r;
}

s32 lbaudio_QueueSFX(SfxId sfx, s32 track, s32 kind) {
    s32 i;
    LbAudioGroup* v;

    if (kind == -1) {
        return -1;
    }
    v = &lbAudioGlobal.groups[kind];
    for (i = 0; i < 4; i++) {
        if (v->slots[i].sfx_id == sfx) {
            return -1;
        }
    }
    for (i = 0; i < 4; i++) {
        if (v->slots[i].sfx_id == -1) {
            v->req = 1;
            v->slots[i].sfx_id = sfx;
            v->slots[i].audio_track = track;
            v->slots[i].fgm_instance = -1;
            v->slots[i].is_queued = 1;
            return (kind << 4) | 0x80000000 | i;
        }
    }
    if (i >= LbAudio_Suspend_Max) {
        __assert("lbaudio.c", 0xC0A, "i<LbAudio_Suspend_Max");
    }
    __assert("lbaudio.c", 0xC0B, "0");
    return -1;
}

s32 lbaudio_CheckVolumeAndPlay(SfxId sfx, s32 track, s32 kind) {
    LbAudioGroup* v;
    if (kind == -1) {
        return -1;
    }
    v = &lbAudioGlobal.groups[kind];
    if (v->volume > 0xA) {
        return lbaudio_StartTrack(sfx, track, kind);
    }
    return -1;
}

s32 fn_8005F57C(s32 sfx, s32 track, s32 kind) {
    return lbaudio_StartTrack(sfx, track, kind);
}

s32 fn_8005F59C(s32 sfx, s32 track, s32 kind) {
    return lbaudio_StartTrack(sfx, track, kind);
}

s32 lbaudio_SetVoiceVolume(s32 ch, s32 vol) {
    if (vol > 0xFF) {
        vol = 0xFF;
    } else if (vol < 0) {
        vol = 0;
    }
    return axdriver_SetVoiceVolumeRamp(ch, vol, 1);
}

void lbaudio_FadeVoiceVolume(s32 ch, s32 vol, s32 frames) {
    s32 v;
    if (vol > 0xff) {
        vol = 0xff;
    } else if (vol < 0) {
        vol = 0;
    }
    v = (s32)(200.0f *
              ((f32)frames / 60.0f));
    if (v < 1) {
        v = 1;
    }
    axdriver_SetVoiceVolumeRamp(ch, (u8)vol, (u16)v);
}

/* the voice's pan angle (a2d_game_audio.cpp passes it, the definer forwards r4 untouched) */
void lbaudio_SetVoiceAnglePan(s32 ch, s32 angle) {
    axdriver_SetVoiceAnglePan(ch, angle);
}

s32 lbaudio_SetVoicePitch(s32 ch, s32 pitch) {
    if (pitch > 0x960) {
        pitch = 0x960;
    } else if (pitch < -0x2A30) {
        pitch = -0x2A30;
    }
    return axdriver_SetVoicePitchBend(ch, pitch);
}

void lbaudio_BuildHpsBasenameTable(char** out) {
    char* src;
    s32 lang;
    char* dst;
    char c;
    char* p;
    s32 i;
    s32 id;
    char* name;

    for (id = 0; id < 0x44; id++) {
        for (lang = 0; lang < 3; lang++) {
            name = findLangPath(id, lang);
            if (name != NULL) {
                p = strchr(name, '/');
                if (p != NULL) {
                    name = p + 1;
                }
                break;
            }
        }
        if (name == NULL) {
            __assert("lbaudio.c", 0xCF1, "name");
        }
        dst = lbAudioGlobal_hps_basename_table[id];
        src = name;
        i = 0;
        while (i < 0x1F && (c = *src) != 0 && c != '.') {
            *dst = c;
            dst++;
            i++;
            src++;
        }
        lbAudioGlobal_hps_basename_table[id][i] = 0;
        out[id] = lbAudioGlobal_hps_basename_table[id];
    }
}

char* lbaudio_GetSSMFileName(s32 file, s32 lang) {
    s32 i;
    char* r = 0;
    for (i = 0; i < 0x16; i++) {
        if (file == lbAudioSsmFiles[i].file && lang == lbAudioSsmFiles[i].lang) {
            r = lbAudioSsmFiles[i].name;
            break;
        }
    }
    return r;
}

static inline u32 maxSize(s32 id) {
    s32 j;
    u32 m = 0;
    for (j = 0; j < 0x16; j++) {
        if (id == lbAudioSsmFiles[j].file) {
            if (m < lbAudioSsmFiles[j].size) {
                m = lbAudioSsmFiles[j].size;
            }
        }
    }
    return m;
}

s32 lbaudio_GetLargestSSMSizeInGroup(s32 key) {
    u32 i;
    s32 best;
    s32 m;

    best = 0;
    for (i = 0; i < 0x14; i++) {
        if (key == var_lbAudioSsmGroups[i].key) {
            m = maxSize(var_lbAudioSsmGroups[i].ssm);
            if (best < m) {
                best = m;
            }
        }
    }
    return best;
}

s32 lbaudio_GetLargestSSMIndex(void) {
    s32 i;
    s32 idx;
    u32 max;

    max = 0;
    for (i = 0; i < 9; i++) {
        if (lbAudioGlobal.largest_ssm_sizes[i] > max) {
            idx = i;
            max = lbAudioGlobal.largest_ssm_sizes[i];
        }
    }
    if ((s32)max == 0) {
        __assert("lbaudio.c", 0xD49, "size");
    }
    return idx;
}

void lbaudio_SetStreamVolume(s32 vol) {
    f32 f;
    if (vol > 0xff) {
        vol = 0xff;
    } else if (vol < 0) {
        vol = 0;
    }
    if (lbAudioGlobal.stream_volume != vol) {
        lbAudioGlobal.stream_volume = vol;
        f = (f32)vol / 255.0f;
        if (f > 1.0f) {
            f = 1.0f;
        } else if (f < 0.0f) {
            f = 0.0f;
        }
        HSD_SynthStreamSetVolume(f);
    }
}

void lbaudio_AdjustFGMVolume(s32 vol) {
    if (vol > 0xFF) {
        vol = 0xFF;
    } else if (vol < 0) {
        vol = 0;
    }
    lbAudioGlobal.fgm_volume = vol;
    if (!lbAudioGlobal.fgm_on) {
        vol = 0;
    }
    if (lbAudioGlobal.fgm_master != vol) {
        lbAudioGlobal.fgm_master = vol;
        HSD_SynthSFXSetMasterVolume((u8)vol, 1, 0);
    }
}

void lbaudio_AdjustBGMVolume(s32 vol) {
    if (vol > 0xFF) {
        vol = 0xFF;
    } else if (vol < 0) {
        vol = 0;
    }
    lbAudioGlobal.bgm_volume = vol;
    if (!lbAudioGlobal.bgm_on) {
        vol = 0;
    }
    if (lbAudioGlobal.bgm_master != vol) {
        lbAudioGlobal.bgm_master = vol;
        fn_axdriver_SetStreamMasterVolume(vol, 1);
    }
}

void lbaudio_SetSpatialVolume(s32 vol) {
    if (vol > 0xFF) {
        vol = 0xFF;
    } else if (vol < 0) {
        vol = 0;
    }
    lbAudioGlobal.spatial_volume = vol;
}

void lbaudio_FadePrimaryBGMVolume(s32 vol, s32 frames) {
    s32 n;
    if (vol > 0xff) {
        vol = 0xff;
    } else if (vol < 0) {
        vol = 0;
    }
    lbAudioGlobal.bgm1_volume = vol;
    n = (s32) (200.0f * ((f32) frames / 60.0f));
    if (n < 1) {
        n = 1;
    }
    axdriver_SetSlotVolumeRamp(vol & 0xff, n & 0xffff, 1);
}

void fn_lbaudio_DuckBGMVolume(s32 vol, s32 frames) {
    s32 x;
    if (vol > 0xff) {
        vol = 0xff;
    } else if (vol < 0) {
        vol = 0;
    }
    lbAudioGlobal.bgm1_volume = vol;
    x = (s32) (200.0f * ((f32) frames / 60.0f));
    if (x < 1) {
        x = 1;
    }
    axdriver_SetSlotVolumeRamp((u8) vol, (u16) x, 1);
}

void lbaudio_SetFGMOn(s32 on) {
    s32 v;
    lbAudioGlobal.fgm_on = on;
    v = lbAudioGlobal.fgm_master;
    if (!lbAudioGlobal.fgm_on) {
        v = 0;
    }
    if (lbAudioGlobal.fgm_master != v) {
        lbAudioGlobal.fgm_master = v;
        HSD_SynthSFXSetMasterVolume((u8)v, 1, 0);
    }
}

static inline void applyBgmMaster(void) {
    s32 v = lbAudioGlobal.bgm_master;
    if (!lbAudioGlobal.bgm_on) {
        v = 0;
    }
    if (lbAudioGlobal.bgm_master != v) {
        lbAudioGlobal.bgm_master = v;
        fn_axdriver_SetStreamMasterVolume((u8)v, 1);
    }
}

void lbaudio_SetBGMOn(s32 on) {
    lbAudioGlobal.bgm_on = on;
    lbaudio_StopBGM();
    applyBgmMaster();
}

static void lbaudio_CalcSurroundPan(f32 angle, f32 dist, s32* out_l, s32* out_r) {
    s32 deg;
    s32 l;
    s32 r;
    f32 t;

    if (dist < 2.0f) {
        *out_l = 0x7F;
        *out_r = 0x7F;
        return;
    }
    deg = 57.29578f * angle;
    if (deg < 0) {
        deg += 360;
    }
    if (deg < 90) {
        t = (f32)deg / 90.0f;
        l = 40.0f * t + 127.0f;
        r = 127.0f * t;
    } else if (deg < 91) {
        l = 0xA7;
        r = 128.0f * ((f32)deg - 90.0f) + 127.0f;
    } else if (deg < 269) {
        r = 0xFF;
        l = -80.0f * (((f32)deg - 91.0f) / 178.0f) + 167.0f;
    } else if (deg < 270) {
        l = 0x57;
        r = -128.0f * ((f32)deg - 269.0f) + 255.0f;
    } else {
        t = ((f32)deg - 270.0f) / 90.0f;
        l = 40.0f * t + 87.0f;
        r = -127.0f * t + 127.0f;
    }
    if (dist < 20.0f) {
        t = (dist - 2.0f) / 18.0f;
        l = (f32)(l - 0x7F) * t + 127.0f;
        r = (f32)(r - 0x7F) * t + 127.0f;
    }
    l = (l < 0) ? 0 : ((l > 0xFE) ? 0xFE : l);
    r = (r < 0) ? 0 : ((r > 0xFE) ? 0xFE : r);
    *out_l = l;
    *out_r = r;
}

void lbaudio_SetVoiceParams(s32 idx, s32 vol, s32 pitch, s32 pan, s32 spa, s32 pri, s32 mix) {
    s32 volChg;
    s32 pitchChg;
    s32 panChg;
    s32 spaChg;
    s32 priChg;
    s32 mixChg;
    s32 on;
    s32 off;
    LbAudioGroup* v;
    LbAudioGroupSlot* s;
    s32 i;
    LbAudioGroupSlot* s2;
    s32 d;

    volChg = 0;
    v = &lbAudioGlobal.groups[idx];
    pitchChg = 0;
    panChg = 0;
    spaChg = 0;
    priChg = 0;
    mixChg = 0;
    on = 0;
    off = 0;

    if (v->init) {
        v->init = 0;
        volChg = 1;
        pitchChg = 1;
        panChg = 1;
        spaChg = 1;
        priChg = 1;
        mixChg = 1;
        v->volume = vol;
        v->pitch = pitch;
        v->pan = pan;
        v->spa = spa;
        v->pri = pri;
        v->mix = mix;
    } else {
        if (v->volume != vol) {
            if (vol > 10) {
                if (v->volume <= 10) {
                    on = 1;
                }
            } else if (v->volume > 10) {
                off = 1;
            }
            v->volume = vol;
            volChg = 1;
        }
        if (v->pitch != pitch) {
            d = pitch - v->pitch;
            if (d > 20) {
                v->pitch = v->pitch + 20;
            } else if (d < -20) {
                v->pitch = v->pitch - 20;
            } else {
                v->pitch = pitch;
            }
            pitchChg = 1;
        }
        if (v->pan != pan) {
            d = pan - v->pan;
            if (d > 10) {
                v->pan = v->pan + 10;
            } else if (d < -10) {
                v->pan = v->pan - 10;
            } else {
                v->pan = pan;
            }
            panChg = 1;
        }
        if (v->spa != spa) {
            d = spa - v->spa;
            if (d > 10) {
                v->spa = v->spa + 10;
            } else if (d < -10) {
                v->spa = v->spa - 10;
            } else {
                v->spa = spa;
            }
            spaChg = 1;
        }
        if (v->pri != pri) {
            v->pri = pri;
            priChg = 1;
        }
        if (v->mix != mix) {
            v->mix = mix;
            mixChg = 1;
        }
    }
    if (v->ig != -1 && volChg) {
        setChannelVolume(v->ig, v->volume);
    }
    if (v->sg != -1) {
        if (volChg) {
            setChannelVolume(v->sg, v->volume);
        }
        if (v->req) {
            if (pitchChg) {
                axdriver_SetChannelPitchOffset(v->sg, v->pitch);
            }
            if (panChg) {
                axdriver_SetChannelPan(v->sg, v->pan);
            }
            if (spaChg) {
                axdriver_SetChannelSurroundPan(v->sg, v->spa);
            }
            if (priChg) {
                axdriver_SetChannelPriorityOffset(v->sg, v->pri, 1);
            }
            if (mixChg) {
                HSD_AudioSFXSetMixGroup(v->sg, 1, v->mix);
            }
        }
    }
    if (off) {
        s2 = v->slots;
        for (i = 0; i < 4; i++, s2++) {
            if (s2->sfx_id != -1 && s2->fgm_instance != -1) {
                lbaudio_StopTrackHandleChain(s2->fgm_instance);
                s2->fgm_instance = -1;
            }
        }
    } else if (on) {
        s = v->slots;
        for (i = 0; i < 4; i++, s++) {
            if (s->sfx_id != -1 && s->fgm_instance == -1) {
                s->fgm_instance = lbaudio_StartTrack(s->sfx_id, s->audio_track, idx);
                s->is_queued = 0;
            }
        }
    } else if (vol > 10) {
        s = v->slots;
        for (i = 0; i < 4; i++, s++) {
            if (s->is_queued && s->sfx_id != -1 && s->fgm_instance == -1) {
                s->fgm_instance = lbaudio_StartTrack(s->sfx_id, s->audio_track, idx);
                s->is_queued = 0;
            }
        }
    }
}

static inline s32 groupUpdatePos(LbAudioGroup* v) {
    Vec3* src;

    switch (v->dist_kind) {
    case LbAudioDistKind_None:
        return 0;
    case LbAudioDistKind_Release:
        return 0;
    case LbAudioDistKind_NoPosition:
        return 0;
    case LbAudioDistKind_Position:
        src = &v->pos;
        break;
    case LbAudioDistKind_Spline:
        return 1;
    default:
        OSReport("owner=%d dist_kind=%d\n", v->kind, v->dist_kind);
        __assert("lbaudio.c", 0xE0B, "0");
        break;
    }
    if (v->init) {
        v->cur_pos = *src;
        v->prev_pos = v->cur_pos;
    } else {
        v->prev_pos = v->cur_pos;
        v->cur_pos = *src;
    }
    return 1;
}

static inline void vecReject(Vec3* out, Vec3* in, Vec3* n) {
    f32 t = in->x * n->x + in->y * n->y + in->z * n->z;
    t = -t;
    out->x = n->x * t + in->x;
    out->y = n->y * t + in->y;
    out->z = n->z * t + in->z;
}

static inline f32 vecSignedAngle(Vec3* a, Vec3* b, Vec3* n) {
    f32 ang = lbvector_AngleBetween(a, b);
    Vec3 c = vecCross(a, b);
    if (vlInner(n, &c) > 0.0f) {
        return 6.283185307179586 - ang;
    }
    return ang;
}

static void lbaudio_UpdateSpatialTrack(ListenerSet* set, s32 i) {
    s32 bestIdx;
    s32 k;
    s32 vol;
    s32 pitch;
    s32 lp;
    s32 fx;
    s32 mask;
    LbAudioGroup* v;
    s32 j;
    s32 id;
    s32 found;
    s32 active[0x20];
    Vec3 bestD;
    Vec3 d;
    Vec3 b;
    Vec3 a;
    f32 best;
    f32 ref;
    f32 scale;
    s32 tv;
    s32 pan;
    s32 surr;
    f32 dist;
    f32 att;
    f32 g;
    f32 volf;
    f32 w;
    f32 dd;
    f32 pf;

    v = &lbAudioGlobal.groups[i];
    if (groupUpdatePos(v)) {
        if (v->kind == LbAudioGroupKind_Player) {
            id = v->instance;
            scale = set->player_volume;
        } else {
            id = 5;
            scale = 1.0f;
        }
        found = 0;
        mask = 0;
        if (id != 5) {
            for (j = 0; j < 0x20; j++) {
                if (set->l[j].active != 0 && id == set->l[j].player) {
                    found = 1;
                    active[j] = 1;
                    mask |= set->l[j].side;
                } else {
                    active[j] = 0;
                }
            }
        }
        if (!found) {
            for (j = 0; j < 0x20; j++) {
                if (set->l[j].active != 0) {
                    active[j] = 1;
                } else {
                    active[j] = 0;
                }
            }
        } else if (mask == 3) {
            mask = 4;
        } else {
            mask = 0;
        }
        pan = 0x7F;
        best = 3.40282347e+38f;
        surr = 0;
        vol = 0;
        pitch = 0;
        lp = 0;
        fx = 0;
        bestIdx = -1;
        for (k = 0; k < 0x20; k++) {
            if (active[k]) {
                if (v->dist_kind == LbAudioDistKind_Spline) {
                    splArcLengthNearestPoint(v->spline, (struct Vec3*)&set->l[k].pos, (struct Vec3*)&v->cur_pos, 0);
                    v->prev_pos = v->cur_pos;
                }
                d.x = v->cur_pos.x - set->l[k].pos.x;
                d.y = v->cur_pos.y - set->l[k].pos.y;
                d.z = v->cur_pos.z - set->l[k].pos.z;
                dist = PSVECMag(&d);
                if (!(best < dist)) {
                    best = dist;
                    bestIdx = k;
                    bestD = d;
                }
            }
        }
        if (best < 3.40282347e+38f) {
            vecReject(&b, &bestD, &set->l[bestIdx].up);
            vecReject(&a, &set->l[bestIdx].dir, &set->l[bestIdx].up);
            if (PSVECMag(&a) < 9.99999975e-06f) {
                a.x = 0.0f;
                a.y = 0.0f;
                a.z = -1.0f;
            } else {
                lbvector_NormalizeWithAxisFallback(&a, &a);
            }
            if (PSVECMag(&b) < 9.99999975e-06f) {
                b = a;
            } else {
                lbvector_NormalizeWithAxisFallback(&b, &b);
            }
            att = best - v->range;
            if (att < 0.0f) {
                att = 0.0f;
            }
            v->distance = att;
            if (v->vol_on) {
                f32 dp;
                f32 m;
                if (att < 0.0f) {
                    g = 255.0f;
                } else if (att > 181.999985f * ((f32)(hsd_SynthDBxMin >> 16) / (-60.0f))) {
                    g = 0.0f;
                } else {
                    g = (s32)(255.0f *
                              HSD_SynthDBxToVol((s32)(-60.0f * att / 181.999985f) << 16));
                }
                dp = a.x * b.x + a.y * b.y + a.z * b.z;
                if (dp > 0.0f) {
                    m = 1.0f;
                } else {
                    m = -0.5f * -dp + 1.0f;
                }
                g *= m;
                g = g / 255.0f * v->var_spatial_scale;
                volf = g / 255.0f * lbAudioGlobal.spatial_volume;
                volf *= set->volume;
                volf *= scale;
            } else {
                volf = 255.0f;
            }
            tv = volf;
            if (tv > 0xFF) {
                tv = 0xFF;
            } else if (tv < 0) {
                tv = 0;
            }
            vol = tv;
            if (v->pri_on) {
                f32 f;
                f32 t = best - v->range;
                if (t < 0.0f) {
                    f = 0.0f;
                } else {
                    f = -t / 190.749985f;
                    if (f < (-8.0f)) {
                        f = -8.0f;
                    }
                }
                lp = f;
            }
            if (tv > 0) {
                if (v->var_dist_from_center) {
                    ref = best;
                } else {
                    ref = best - v->range;
                }
                if (v->pitch_on) {
                    f32 q = (ref - 17.5f) / 17.5f;
                    f32 r;
                    w = (q < 0.0f) ? 0.0f : ((q > 1.0f) ? 1.0f : q);
                    r = PSVECDistance(&set->l[bestIdx].prevPos, &v->prev_pos);
                    if (v->var_dist_from_center) {
                        dd = best - r;
                    } else {
                        f32 r2 = r - v->range;
                        f32 b2;
                        if (r2 < 0.0f) {
                            r2 = 0.0f;
                        }
                        b2 = best - v->range;
                        if (b2 < 0.0f) {
                            b2 = 0.0f;
                        }
                        dd = b2 - r2;
                    }
                    if (dd < 0.0f) {
                        if (dd < (-7.29166651f)) {
                            pf = 95.0f * w;
                        } else {
                            pf = 95.0f * w * (dd / (-7.29166651f));
                        }
                    } else if (dd > 0.0f) {
                        if (dd > 7.29166651f) {
                            pf = -95.0f * w;
                        } else {
                            pf = -95.0f * w * (dd / 7.29166651f);
                        }
                    } else {
                        pf = 0.0f;
                    }
                    pf += v->doppler_add;
                } else {
                    pf = 0.0f;
                }
                pitch = pf;
                if (v->pan_on || v->spa_on) {
                    lbaudio_CalcSurroundPan(vecSignedAngle(&a, &b, &set->l[bestIdx].up), ref, &pan, &surr);
                    if (!v->pan_on) {
                        pan = 0x7F;
                    }
                    if (!v->spa_on) {
                        surr = 0;
                    }
                } else {
                    pan = 0x7F;
                    surr = 0;
                }
                if (set->l[bestIdx].side == 1) {
                    pan = 0x57;
                } else if (set->l[bestIdx].side == 2) {
                    pan = 0xA7;
                } else if (mask & 4) {
                    pan = 0x7F;
                }
                if (mask & 8) {
                    surr = 0x7F;
                }
                if (v->mix_on && grIsInMixArea(&v->cur_pos)) {
                    fx = 0x2D;
                }
            }
        }
        if (v->muted) {
            vol = 0;
        }
        lbaudio_SetVoiceParams(i, vol, pitch, pan, surr, lp, fx);
    }
}

#pragma auto_inline off

void lbaudio_StartQueuedSFX(void* unused, s32 i) {
    LbAudioGroup* gp = &lbAudioGlobal.groups[i];
    s32 j;

    if (gp->queued_num) {
        if (!gp->req) {
            __assert("lbaudio.c", 0x105B, "gp->req");
        }
        if (gp->volume > 10) {
            for (j = 0; j < gp->queued_num; j++) {
                lbaudio_StartTrack(gp->queued[j].sfx, gp->queued[j].track, i);
            }
        }
        gp->queued_num = 0;
    }
}

void lbaudio_UpdateListeners(ListenerSet* set) {
    Vec3 v;
    s32 n = 0;
    s32 i;
    s32 j;
    Listener* l;
    HSD_CObj* cam; /* camGetCObj: the camera's CObj */
    s32 w;
    f32 sum;

    for (i = 0; i < 0x20; i++) {
        if (camIsActive(i)) {
            n++;
        }
    }
    if (n == 1) {
        set->volume = 1.0f;
    } else if (n == 2) {
        set->volume = 0.88f;
    } else if (n == 3) {
        set->volume = 0.77f;
    } else {
        set->volume = 0.67f;
    }
    set->player_volume = 1.0f;
    l = set->l;
    for (j = 0; j < 0x20; j++, l++) {
        if (camIsActive(j) && camGetPosition(j, &l->pos) && camGetPrevPosition(j, &l->prevPos) &&
            camGetDirection(j, &l->dir) && camGetUp(j, &v)) {
            l->player = camGetFollowedPlayer(j);
            l->up = v;
            cam = camGetCObj(j);
            if (cam != NULL) {
                w = (cam->viewport.xmin + cam->viewport.xmax) / 2.0f;
                if (w < 0x100) {
                    l->side = 1;
                } else if (w > 0x180) {
                    l->side = 2;
                } else {
                    l->side = 4;
                }
                l->active = 1;
            } else {
                l->active = 0;
            }
        } else {
            l->active = 0;
        }
    }
}

void lbaudio_UpdateEmitter(s32 i) {
    lbaudio_UpdateSpatialTrack(&lbAudioListeners, i);
    lbaudio_StartQueuedSFX(&lbAudioListeners, i);
}

static void lbaudio_UpdateAllEmitters(void) {
    s32 i;
    ListenerSet* p = &lbAudioListeners;

    lbaudio_UpdateListeners(p);
    for (i = 0; i < 0x200; i++) {
        lbaudio_UpdateSpatialTrack(p, i);
    }
    for (i = 0; i < 0x200; i++) {
        lbaudio_StartQueuedSFX(p, i);
    }
}

static inline void updateStats(void) {
    s32 v;

    v = lbAudioGlobal.play_stats[0];
    lbAudioGlobal.play_stats[1] = v;
    if (lbAudioGlobal.play_stats[2] < v || lbAudioGlobal.play_stats[3]++ > 300) {
        lbAudioGlobal.play_stats[2] = v;
        lbAudioGlobal.play_stats[3] = 0;
    }
    if (lbAudioGlobal.play_stats[4] < v) {
        lbAudioGlobal.play_stats[4] = v;
    }
    lbAudioGlobal.play_stats[0] = 0;
}

void lbaudio_UpdateSingleListener(Vec3* pos, Vec3* target, Vec3* up) {
    Vec3 diff;
    ListenerSet set;
    s32 i;
    u32 j;

    updateStats();
    set.volume = 1.0f;
    set.player_volume = 1.0f;
    if (lbAudioGlobal.var_listener_reset) {
        lbAudioGlobal.var_listener_reset = 0;
        lbAudioGlobal.prev_listener_pos = *pos;
    }
    set.l[0].prevPos = lbAudioGlobal.prev_listener_pos;
    set.l[0].pos = *pos;
    lbAudioGlobal.prev_listener_pos = set.l[0].pos;
    set.l[0].player = 5;
    diff.x = target->x - pos->x;
    diff.y = target->y - pos->y;
    diff.z = target->z - pos->z;
    if (!(PSVECMag(&diff) < 0.0001f)) {
        lbvector_NormalizeWithAxisFallback(&diff, &set.l[0].dir);
        set.l[0].up = *up;
        set.l[0].side = 4;
        set.l[0].active = 1;
        for (j = 1; (s32)j < 0x20; j++) {
            set.l[j].active = 0;
        }
        for (i = 0; i < 0x200; i++) {
            lbaudio_UpdateSpatialTrack(&set, i);
        }
        for (i = 0; i < 0x200; i++) {
            lbaudio_StartQueuedSFX(&set, i);
        }
    }
}

void lbaudio_Proc(HSD_GObj* gobj) {
    lbAudioGlobal.tick_num++;
    lbaudio_UpdateAllEmitters();
    updateStats();
}

s32 lbaudio_GetPan(s32 i) {
    if (i == -1) {
        return 0x7F;
    }
    return lbAudioGlobal.groups[i].pan;
}

s32 lbaudio_GetSurroundPan(s32 i) {
    if (i == -1) {
        return 0x7F;
    }
    return lbAudioGlobal.groups[i].spa;
}

s32 lbaudio_GetPitch(s32 i) {
    if (i == -1) {
        return 0;
    }
    return lbAudioGlobal.groups[i].pitch;
}

s32 lbaudio_GetPriority(s32 i) {
    if (i == -1) {
        return 0;
    }
    return lbAudioGlobal.groups[i].pri;
}

void lbaudio_PlayMenuSFX(SfxId id) {
    HSD_AudioSFXStart(id, 0xFF, 0x7F, 0, 1);
}

void lbaudio_PlayCursorSFX(void) {
    HSD_AudioSFXStart(SFX_cs_mv, 0xFF, 0x7F, 4, 1);
}

void lbaudio_PlayKetteiSFX(void) {
    HSD_AudioSFXStart(SFX_cs_kettei, 0xFF, 0x7F, 6, 1);
}

void lbaudio_PlayKetteiPreSFX(void) {
    HSD_AudioSFXStart(SFX_cs_kettei_pre, 0xFF, 0x7F, 7, 1);
}

void lbaudio_PlayCancelSFX(void) {
    HSD_AudioSFXStart(SFX_cs_cancel, 0xFF, 0x7F, 5, 1);
}

void lbaudio_PlayCountSFX(void) {
    HSD_AudioSFXStart(SFX_cs_count, 0xFF, 0x7F, 9, 1);
}

void lbaudio_PlayBeepSFX(void) {
    HSD_AudioSFXStart(SFX_cs_beep1, 0xFF, 0x7F, 8, 1);
}

s32 lbaudio_PlaySFXFullVolume(SfxId id) {
    return HSD_AudioSFXStart(id, 0xFF, 0x7F, 0xA, 2);
}

void lbaudio_PlaySFXVolumePan(SfxId id, s32 vol, s32 pan) {
    HSD_AudioSFXStart(id, vol, pan, 0xA, 2);
}

s32 lbaudio_PlayFanfareSFX(s32 id) {
    return HSD_AudioSFXStart(id, 0xFF, 0x7F, 0xB, 2);
}

void lbaudio_PlayPauseSFX(void) {
    HSD_AudioSFXStart(SFX_pause, 0xFF, 0x7F, 3, 1);
}

s32 lbaudio_PlaySFXPanSurround(s32 id, s32 pan, s32 x) {
    s32 r = HSD_AudioSFXStart(id, 0xFF, pan, 0xA, 2);
    axdriver_SetVoiceSurroundPan(r, x);
    return r;
}

static inline s32 createVoice(s32 instance) {
    s32 t = lbaudio_AllocVirtualGroup(LbAudioGroupKind_Player, instance);
    LbAudioGroup* v;

    if (t != -1) {
        v = &lbAudioGlobal.groups[t];
        v->vol_on = 0;
        v->pitch_on = 1;
        v->pan_on = 0;
        v->spa_on = 1;
        v->mix_on = 0;
        v->pri_on = 0;
    }
    return t;
}

s32 lbaudio_PlaySFXAtStartpos(s32 sfx, s32 instance) {
    Vec3 pos;
    Vec3 dir;
    Vec3 up;
    s32 h;
    LbAudioGroup* v;

    h = lbAudioGlobal.var_startpos_audio_handle;
    if (h == -1) {
        if (grGetStartposNum() > 0) {
            f32 k = 350.0f;
            grGetStartpos(0, &pos, &dir, &up);
            pos.x = dir.x * k + pos.x;
            pos.y = dir.y * k + pos.y;
            pos.z = dir.z * k + pos.z;
            h = createVoice(instance);
            if (h != -1 && h != -1) {
                v = &lbAudioGlobal.groups[h];
                v->dist_kind = LbAudioDistKind_Position;
                v->pos = pos;
                v->range = 1750.0f;
                v->var_dist_from_center = 1;
            }
        }
        lbAudioGlobal.var_startpos_audio_handle = h;
    }
    if (h != -1 && h != -1) {
        v = &lbAudioGlobal.groups[h];
        if (v->kind == LbAudioGroupKind_Player) {
            v->instance = instance;
        }
    }
    return lbaudio_StartTrack(sfx, 0, h);
}

void lbaudio_PauseAllSFX(void) {
    s32 i;

    HSD_AudioPStreamPauseCh(2);
    for (i = 4; i <= 0x3E; i++) {
        HSD_AudioPStreamPauseCh(i);
    }
}

void lbaudio_ResumeAllSFX(void) {
    s32 i;

    HSD_AudioPStreamResumeCh(2);
    for (i = 4; i <= 0x3E; i++) {
        HSD_AudioPStreamResumeCh(i);
    }
}

void lbaudio_PauseGroupSFX(void) {
    s32 i;

    for (i = 4; i <= 0x3E; i++) {
        HSD_AudioPStreamPauseCh(i);
    }
}

void lbaudio_ResumeGroupSFX(void) {
    s32 i;

    for (i = 4; i <= 0x3E; i++) {
        HSD_AudioPStreamResumeCh(i);
    }
}

void lbaudio_LowerBGMVolume(void) {
    s32 v = 0x1E;

    if (!lbAudioGlobal.bgm_on) {
        v = 0;
    }
    if (lbAudioGlobal.bgm_master != v) {
        lbAudioGlobal.bgm_master = v;
        fn_axdriver_SetStreamMasterVolume(v, 1);
    }
}

void lbaudio_RaiseBGMVolume(void) {
    s32 v = lbAudioGlobal.bgm_volume;

    if (!lbAudioGlobal.bgm_on) {
        v = 0;
    }
    if (lbAudioGlobal.bgm_master != v) {
        lbAudioGlobal.bgm_master = v;
        fn_axdriver_SetStreamMasterVolume(v, 1);
    }
}

static inline char* gp(s32 id) {
    char* path = findLangPath(id, lbAudioGlobal.lang);
    if (path == NULL) path = findLangPath(id, 1);
    return path;
}

void lbaudio_PlayCityIsogiBGM(void) {
    char buf[0x40];
    char* path;
    s32 v;
    if (!lbAudioGlobal.legendary_bgm && lbAudioGlobal.bgm_on) {
        if (lbAudioGlobal.bgm1_id != 0x27) {
            path = gp(0x27);
            if (path != NULL) {
                lbAudioGlobal.bgm1_id = 0x27;
                strcpy(buf, "audio/");
                strcat(buf, path);
                if (!lbAudioGlobal.bgm1_paused) {
                    v = lbAudioGlobal.bgm1_volume;
                    if (v > 0xFF) {
                        v = 0xFF;
                    } else if (v < 0) {
                        v = 0;
                    }
                    axdriver_PlayFileInSlotDefault(buf, v, 0x3F, 1);
                } else if (v = (axdriver_PlayFileInSlotDefault(buf, 0, 0x3F, 1) == 1), v) {
                    lbAudioGlobal.bgm1_paused = 1;
                    axdriver_PauseSlot(1);
                    v = lbAudioGlobal.bgm1_volume;
                    if (v > 0xFF) {
                        v = 0xFF;
                    } else if (v < 0) {
                        v = 0;
                    }
                    lbAudioGlobal.bgm1_volume = v;
                    axdriver_SetSlotVolumeRamp(v, 3, 1);
                }
            }
        }
    }
}

void lbaudio_FadeOutMusic(s32 t) {
    if (!lbAudioGlobal.legendary_bgm) {
        s32 v;
        lbAudioGlobal.bgm1_volume = 0;
        v = (s32) (200.0f * ((f32) t / 60.0f));
        if (v < 1) {
            v = 1;
        }
        axdriver_SetSlotVolumeRamp(0, (u16) v, 1);
    }
}

void lbaudio_PlaySecondaryBGMFile(s32 id) {
    char buf[0x40];
    char* path;
    s32 v;
    if (!lbAudioGlobal.legendary_bgm) {
        if (lbAudioGlobal.bgm2_id != id && id > 0 && id < 0x44) {
            path = gp(id);
            if (path != NULL) {
                lbAudioGlobal.bgm2_id = id;
                strcpy(buf, "audio/");
                strcat(buf, path);
                v = lbAudioGlobal.bgm2_volume;
                if (v > 0xFF) {
                    v = 0xFF;
                } else if (v < 0) {
                    v = 0;
                }
                axdriver_PlayFileInSlotDefault(buf, v, 0x3F, 2);
            }
        }
        lbAudioGlobal.bgm1_paused = 1;
        axdriver_PauseSlot(1);
    }
}

void lbaudio_CrossfadeToPrimaryBGM(s32 t) {
    if (!lbAudioGlobal.legendary_bgm) {
        s32 n;
        lbAudioGlobal.bgm1_paused = 0;
        axdriver_ResumeSlot(1);
        lbAudioGlobal.bgm1_volume = 0xFF;
        n = (s32)(200.0f * ((f32)t / 60.0f));
        {
            s32 m = n;
            if (n < 1) {
                m = 1;
            }
            axdriver_SetSlotVolumeRamp(0xFF, (u16)m, 1);
        }
        lbAudioGlobal.bgm2_volume = 0;
        if (n < 1) {
            n = 1;
        }
        axdriver_SetSlotVolumeRamp(0, (u16)n, 2);
    }
}

void lbaudio_StopSecondaryBGM(void) {
    if (!lbAudioGlobal.legendary_bgm) {
        lbAudioGlobal.bgm2_volume = 0xFF;
        lbAudioGlobal.bgm2_id = 0;
        axdriver_StopSlot(2);
    }
}

void lbaudio_LowerSpatialVolume(void) {
    lbAudioGlobal.spatial_volume = 0xCC;
}

void lbaudio_RaiseSpatialVolume(void) {
    lbAudioGlobal.spatial_volume = 0xFF;
}

static inline void playBgm(s32 id) {
    char buf[0x40];
    char* path;
    s32 v;

    if (lbAudioGlobal.bgm_on && lbAudioGlobal.bgm1_id != id) {
        path = gp(id);
        if (path != NULL) {
            lbAudioGlobal.bgm1_id = id;
            strcpy(buf, "audio/");
            strcat(buf, path);
            if (!lbAudioGlobal.bgm1_paused) {
                v = lbAudioGlobal.bgm1_volume;
                if (v > 0xFF) {
                    v = 0xFF;
                } else if (v < 0) {
                    v = 0;
                }
                axdriver_PlayFileInSlotDefault(buf, v, 0x3F, 1);
            } else if ((axdriver_PlayFileInSlotDefault(buf, 0, 0x3F, 1) == 1 ? TRUE : FALSE)) {
                lbAudioGlobal.bgm1_paused = 1;
                axdriver_PauseSlot(1);
                v = lbAudioGlobal.bgm1_volume;
                if (v > 0xFF) {
                    v = 0xFF;
                } else if (v < 0) {
                    v = 0;
                }
                lbAudioGlobal.bgm1_volume = v;
                axdriver_SetSlotVolumeRamp(v, 3, 1);
            }
        }
    }
}

void lbaudio_PlayLegendaryMachineBGM(void) {
    lbAudioGlobal.bgm1_paused = 0;
    axdriver_ResumeSlot(1);
    lbAudioGlobal.bgm1_paused = 0;
    lbAudioGlobal.bgm1_volume = 0xFF;
    lbAudioGlobal.bgm1_id = 0;
    lbAudioGlobal.legendary_bgm = 0;
    axdriver_StopSlot(1);
    lbAudioGlobal.bgm2_volume = 0xFF;
    lbAudioGlobal.bgm2_id = 0;
    axdriver_StopSlot(2);
    playBgm(0x2A);
    lbAudioGlobal.bgm1_volume = 0xFF;
    axdriver_SetSlotVolumeRamp(0xFF, 3, 1);
    lbAudioGlobal.legendary_bgm = 1;
}

s32 lbaudio_CountGroupVoices(s32 i) {
    LbAudioGroup* v = &lbAudioGlobal.groups[i];
    s32 n = 0;

    if (v->ig != -1) {
        n = axdriver_CountPlayingOwnerVoices(v->ig);
    }
    if (v->sg != -1) {
        n += axdriver_CountPlayingOwnerVoices(v->sg);
    }
    return n;
}

s32 lbaudio_IsMainBankSFX(SfxId x) {
    return (x >> 16) == 0;
}

/* a sound effect that always plays on one track (lbaudio_GetForcedTrack) */
typedef struct LbForcedTrack {
    s32 sfx;
    s32 track;
} LbForcedTrack;

LbForcedTrack var_lbAudioForcedTracks[] = {
    { 0x20076, 12 },
    { 0x20077, 13 },
    { 0x20078, 14 },
    { 0x20079, 15 },
    { 0x2007B, 16 },
    { 0x2007C, 17 },
    { 0x2007D, 18 },
    { 0x2007E, 19 },
    { 0x2007F, 20 },
    { 0x20081, 21 },
    { 0x20082, 22 },
    { 0x20083, 23 },
    { 0x20084, 24 },
    { 0x20085, 25 },
    { 0x20088, 26 },
    { 0x2008A, 27 },
    { 0x2008B, 28 },
    { 0x2008C, 29 },
    { 0x2008D, 30 },
    { 0x20090, 31 },
    { 0x50009, 32 },
    { 0x50006, 33 },
    { 0x50007, 33 },
    { 0x50008, 33 },
};

s32 lbaudio_GetForcedTrack(SfxId key) {
    LbForcedTrack* e = var_lbAudioForcedTracks;
    s32 i;

    for (i = 0; i < 24; i++, e++) {
        if (e->sfx == key) {
            return e->track;
        }
    }
    return 0;
}
