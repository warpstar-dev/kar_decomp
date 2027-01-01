#ifndef _GAME_GREVENTGENERATOR_H_
#define _GAME_GREVENTGENERATOR_H_

/*
 * City Trial event generator (greventgenerator, 0x800EDCF8-0x800EEFB0; ref names fn_greventgenerator_*): one proc GObj
 * (stc_eventCheck_gobj) whose user_data is the EvState. CityTrial_GetEventParam returns the stage's EvDesc: the
 * timing root (min / max wait, the chances, the frame counts, the weights) and the per-event entries. field names from
 * CityEvent_Init's copy, the rest keep their offsets.
 * member names from greventgenerator.c's asserts (gep, gep->data->param, reserve_kind_num, prev_kind_num).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

#define Gm_StadiumGroup_Max 8
enum { Gr_EventGene_PrevKind_Num = 10, Gr_EventGene_Reserve_Num = 16 };
typedef struct EvInfo {
    s32 kind;
    s32 key_frame;   /* the event's key frame (CityEvent_GetCurrentKeyFrame) */
    u8 once;    /* != 0: at most once per match (CityEvent_Decide zeroes the kind's weight once use_count is set; karchipelago once_only) */
    u8 siren;   /* != 0: announce it with the siren (sfx 0x130002 as the music fade-out starts, lbaudio_FadeOutMusic /
                   lbaudio_PlaySecondaryBGMFile / lbaudio_StopSecondaryBGM / lbaudio_CrossfadeToPrimaryBGM; hoshi
                   event.h is_siren) */
    u8 padA[2];
} EvInfo;
typedef struct EvWeights {
    s32 w[16];
} EvWeights;
typedef struct EvRoot { /* gep->data->param */
    /* 0x00 */ s32 minTime;
    /* 0x04 */ s32 maxTime;
    /* 0x08 */ s32 chanceA;
    /* 0x0C */ s32 chanceB;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ u32 startTime;
    /* 0x18 */ s32 prev_kind_num; /* <= Gr_EventGene_PrevKind_Num */
    /* 0x1C */ s32 music_fadeout;  /* the length in frames of the music fade-out that starts with the siren (lbaudio_FadeOutMusic; hoshi event.h) */
    /* 0x20 */ u32 delay;
    /* 0x24 */ u32 duration;
    /* 0x28 */ s32 text_time;           /* frames the event message stays: ifEventCtThink counts it down in the event element, then ifDestroyEventText */
    /* 0x2C */ EvWeights* weights;   /* per stadium group */
    /* 0x30 */ EvInfo* infos;
} EvRoot;
typedef struct EvEntry {
    s32 bgm;    /* the event music CityEvent_StateStarting streams for a siren kind (lbaudio_PlaySecondaryBGMFile) */
    s32 fog_entry; /* the fog entry the siren start fades to (grStartFogFade -> grfog_StartFade) */
    s32 eventpos_start; /* the kind's first eventpos (CityEvent_GetCurrentEventposStart) */
    s32 eventpos_num;   /* its eventpos count (CityEvent_GetCurrentEventposCount) */
    void* param; /* the kind's event param (GrEvent*Param; CityEvent_GetCurrentParam) */
} EvEntry;
typedef struct EvDesc { /* gep->data */
    EvRoot* param;
    EvEntry* entries;
} EvDesc;
typedef struct EvState { /* gep */
    /* 0x00 */ EvDesc* data;
    /* 0x04 */ s32 state;
    /* 0x08 */ s32 idx;
    /* 0x0C */ s32 var_frames;          /* counted up every think */
    /* 0x10 */ u32 timer;
    /* 0x14 */ u32 next;
    /* 0x18 */ s32 hist[Gr_EventGene_PrevKind_Num]; /* the last kinds, newest first */
    /* 0x40 */ s32 histCount;
    /* 0x44 */ s32 use_count[16];  /* per kind: times started (CityEvent_GetKindUseCount) */
    /* 0x84 */ s32 reserve_kind[Gr_EventGene_Reserve_Num]; /* kinds whose check failed, retried first */
    /* 0xC4 */ s32 reserve_kind_num;
} EvState;

/* One kind's row of CityEvent_FuncTable (16 kinds; hoshi event.h EventFunction): the
 * state callbacks, and check (NULL = always), which CityEvent_ForceStart asks before starting the kind. */
typedef struct EvFuncs {
    void (*start)(EvState*);
    void (*active)(EvState*);
    void (*update)(EvState*);
    void (*end)(EvState*);
    s32 (*check)(EvState*);
} EvFuncs;

/* the per-kind event params (EvEntry.param), one view per event; the kinds are the
 * CityEvent_FuncTable slots (meteor 2, restorationAreas 5, stationFire 6, secretChamber 9,
 * formation 11, UFO 12, rubberyItems 13).  The rock (pillar, kind 3) and lighthouse (kind 8) params are in
 * greventrock.h / greventlighthouse.h.  Fields keep their offsets. */
typedef struct GrEventMeteorLoc {
    s16 loc;     /* eventpos offset of the spawn line (two eventpos) */
    s16 pad;
    f32 scale;
} GrEventMeteorLoc;
typedef struct GrEventMeteorWave {
    s16 a;       /* -> GrEventMeteorWork.a8 (GrEventMeteorParam.locs index) */
    s16 b;       /* -> a38 (GrEventMeteorParam.vecs index) */
    s16 c;       /* -> a68 */
    s16 d;       /* -> a98 (the delay before the next spawn) */
    s32 e;       /* -> aF8 */
} GrEventMeteorWave;
typedef struct GrEventMeteorWeight {
    s16 id;      /* the GrEventMeteorParam.tbl pattern */
    s16 weight;
} GrEventMeteorWeight;
typedef struct GrEventMeteorParam {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ GrEventMeteorLoc* locs;
    /* 0x08 */ u8 pad8[4];
    /* 0x0C */ Vec3* vecs;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ GrEventMeteorWave** tbl; /* per pattern, ended by a == b == -1 */
    /* 0x18 */ s32 count;
    /* 0x1C */ GrEventMeteorWeight* weights;
} GrEventMeteorParam;
enum { GrEventMeteor_WaveMax = 48 };
typedef struct GrEventMeteorWork { /* 0x218: grEventMeteorWork, from grEventMeteorWork_alloc_data */
    /* 0x000 */ s16 x0;
    /* 0x002 */ s16 spawn_timer;   /* frames to the next spawn (-1: wait for the field to clear) */
    /* 0x004 */ s8 pattern;   /* the chosen pattern (GrEventMeteorWeight.id: a GrEventMeteorParam.tbl index) */
    /* 0x005 */ s8 wave_num;  /* the pattern's wave count (the rows before the a == b == -1 end) */
    /* 0x006 */ s8 wave;      /* the next wave to spawn (grEventMeteor_Active) */
    /* 0x007 */ s8 done;      /* every wave spawned and none alive: grEventMeteor_Active enters the finish state */
    /* 0x008 */ s8 a8[GrEventMeteor_WaveMax];
    /* 0x038 */ s8 a38[GrEventMeteor_WaveMax];
    /* 0x068 */ s8 a68[GrEventMeteor_WaveMax];
    /* 0x098 */ s16 a98[GrEventMeteor_WaveMax];
    /* 0x0F8 */ u16 aF8[GrEventMeteor_WaveMax];
    /* 0x158 */ struct HSD_GObj* a158[GrEventMeteor_WaveMax]; /* the spawned enemies */
} GrEventMeteorWork;
typedef struct GrEventRestorationAreasParam {
    s32 data_kind;                      /* 0x00: the yaku's data_kind (the index of its data entry; HAL's name) */
    s32 pick_num;      /* how many of the eventpos get one (gryakulib_RandomChooseKOfNMask) */
    f32* scales;                        /* 0x08: per eventpos: the zone's scale */
} GrEventRestorationAreasParam;
typedef struct GrEventStationFireParam {
    s32 data_kind;                      /* 0x00: the yaku's data_kind (the index of its data entry; HAL's name) */
} GrEventStationFireParam;
typedef struct GrEventSecretChamberParam {
    s32 data_kind;                      /* 0x00: as GrEventStationFireParam.data_kind */
} GrEventSecretChamberParam;
typedef struct GrEventFormationData {
    Vec3 pos;
    s32 weight[10]; /* per eventpos pair (grEventFormation_Check) */
} GrEventFormationData;
typedef struct GrEventFormationParam {
    GrEventFormationData* data;
} GrEventFormationParam;
typedef struct GrEventUFOParam {
    s32 data_kind;                      /* 0x00: as GrEventStationFireParam.data_kind (grYakuUFO_Create) */
} GrEventUFOParam;
typedef struct GrEventRubberyItemsData {
    /* itBeginRubberyItemsEvent's arguments -> ItDataManager (the items' overrides while the event runs) */
    f32 gravity;
    f32 max_fall_speed;
    f32 bounce_normal_scale;
    f32 bounce_min_speed;
    f32 bounce_dir_share;
} GrEventRubberyItemsData;
typedef struct GrEventRubberyItemsParam {
    GrEventRubberyItemsData* data;
} GrEventRubberyItemsParam;

/* the param getters (the callers' Src* local prototypes dropped). */
void* CityEvent_GetCurrentParam(EvState* p);
void* CityEvent_GetParamForKind(EvDesc** p, s32 i);

void CityEvent_AddThinkProc(void);
s32 CityEvent_GetActiveKind(void);

struct GrGlobal;
void CityEvent_ForceStart(s32 ev);
s32 grglobaldead_GetConfiguredCount(struct GrGlobal* g);

struct HSD_GObj;
s32 CityTrial_GetCurrentStadiumsGroup(void);
void CityEvent_ModifyItemFallDesc(s32 kind);
void CityEvent_ResetItemFallDesc(s32 kind);
void CityItemSpawn_InitPoolsA(s32 col);
void CityItemSpawn_InitPoolsB(s32 col);
void CityEvent_FreeUserData(void* p);
void CityEvent_Think(struct HSD_GObj* gobj);
struct HSD_GObj* CityEvent_GetGObj(void);
s32 CityEvent_GetCurrentKind(void);

void CityEvent_Decide(EvState* p);

void CityItemSpawn_SetLegendaryPieceBox(struct HSD_GObj* gobj, s32 area, s32 spot);
void CityEvent_EnterFinishState(EvState* p);
s32 CityEvent_GetStateElapsedFrames(EvState* p);
s32 CityEvent_GetCurrentKeyFrame(EvState* p);
s32 CityEvent_GetCurrentEventposStart(EvState* p);
s32 CityEvent_GetCurrentEventposCount(EvState* p);
s32 CityEvent_GetEventposStartForKind(EvDesc** p, s32 i);
void grEventMeteor_InitWork(struct EvState* gep);
void grEventRock_EnterFinishState(struct EvState* gep);
void grEventUFO_EnterFinishState(void);
struct HSD_GObj* grEventUFO_GetGObj(void);

/* the event callbacks of CityEvent_FuncTable. */
void grEventUFO_Active(void);
void grEventUFO_Start(struct EvState* gep);
void grEventDenseFog_Active(struct EvState* gep);
void grEventDenseFog_Update(void);
void grEventDenseFog_End(void);
void grEventDenseFog_Start(void);
void grEventDynaBlade_Active(struct EvState* gep);
void grEventDynaBlade_Update(void);
void grEventDynaBlade_End(struct EvState* gep);
void grEventDynaBlade_Start(struct EvState* gep);
void grEventFakeItems_Active(struct EvState* gep);
void grEventFakeItems_Start(struct EvState* gep);
void grEventFormation_Active(struct EvState* gep);
void grEventFormation_Update(void);
void grEventFormation_End(void);
void grEventFormation_Check(void* gep);
void grEventFormation_Start(struct EvState* gep);
void grEventLighthouse_Active(struct EvState* gep);
void grEventLighthouse_Start(struct EvState* gep);
void grEventMeteor_Active(struct EvState* gep);
void grEventMeteor_Update(void);
void grEventMeteor_End(void);
void grEventMeteor_Start(struct EvState* gep);
void grEventRock_Active(struct EvState* gep);
void grEventRock_End(struct EvState* gep);
void grEventRock_Start(struct EvState* gep);
void grEventRestorationArea_Start(struct EvState* gep);
void grEventRubberyItems_Active(struct EvState* gep);
void grEventRubberyItems_Start(struct EvState* gep);
void grEventRunAmok_Active(struct EvState* gep);
void grEventRunAmok_Update(void);
void grEventRunAmok_End(void);
void grEventRunAmok_Start(struct EvState* gep);
void grEventSameItems_Active(struct EvState* gep);
void grEventSameItems_Start(void);
void grEventSecretChamber_Active(struct EvState* gep);
void grEventSecretChamber_Start(struct EvState* gep);
void grEventStationFire_Active(struct EvState* gep);
void grEventStationFire_Start(struct EvState* gep);
void grEventTac_Active(struct EvState* gep);
void grEventTac_Update(void);
void grEventTac_End(void);
void grEventTac_Start(void);

void fn_grEventRock_NotifyBroken(struct EvState* gep);
void grSimple2_CreateAirflow(struct HSD_GObj* gobj);

s32 CityItemSpawn_CheckToSpawnLegendaryPiece(f32 t);
void CityItemSpawn_ResetSpecialFall(void);
void grEventMeteor_GetAngle(s32 i, f32* out);
void grEventMeteor_GetFallParam(s32 i, f32* x, f32* y, f32* z);

s32 CityEvent_GetActiveElapsedFrames(void);
s32 CityEvent_GetKindUseCount(s32 i);

struct GrGlobal;
void CityEvent_Init(struct GrGlobal* gp);

#ifdef __cplusplus
extern "C" {
#endif
/* one row of the fake-item hit table; members named from their sole reader, which copies each into the HitInit member
 * of the same name */
typedef struct GrEventFakeItemsHit {
    s32 attack_kind;
    s32 damage;
    f32 scale;
    f32 amount;
    u8 b : 3;
    u8 sfx : 4;
    u8 d : 1;
    u8 pad11[3];
} GrEventFakeItemsHit;

typedef struct GrEventFakeItemsParam {
    GrEventFakeItemsHit* recs;
    s32 count;
} GrEventFakeItemsParam;
struct HitInit;
void grEventFakeItems_FillHitInit(GrEventFakeItemsParam* tbl, struct HitInit* out);
#ifdef __cplusplus
}
#endif

#endif
