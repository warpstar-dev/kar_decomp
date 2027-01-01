#ifndef _GAME_A2D_COURSEPERFORM_H_
#define _GAME_A2D_COURSEPERFORM_H_

/*
 * CoursePerform: the course-wide tuning block courseDesc (0x748), returned by
 * CoursePerform_GetDesc. Its dumper CoursePerform_Print prints it as a C initializer ("/// コース性能",
 * "static CoursePerform   courseDesc = {"), one Japanese label per member, and the twelve ground kinds as
 * "/// 地面性能" rows; the member names translate those labels (originals in the comments).
 */

#include "types.h"

/* One ground kind ("/// 地面性能" row): a display name and the material pattern it matches ("GROUND_GRASS*"). */
typedef struct GroundPerform {
    char name[0x40];            /* 0x00 地面名 */
    char material[0x40];        /* 0x40 マテリアル名 */
    f32 friction[2];            /* 0x80 摩擦係数 */
    f32 bumpPeriod[2];          /* 0x88 バンプ周期[m] */
    f32 bumpHeight[2];          /* 0x90 バンプ高さ[m] */
} GroundPerform;                /* 0x98 */

typedef struct CoursePerform {
    f32 randomSeed[7];          /* 0x00 乱数種 (one per course slot; CourseFactory::CourseFactory seeds the course with it) */
    f32 gravity;                /* 0x1C 重力加速度[m/s/s] */
    f32 wallBounce;             /* 0x20 壁弾性係数 */
    f32 wallFriction;           /* 0x24 壁摩擦係数 */
    GroundPerform ground[12];   /* 0x28 地面性能 */
} CoursePerform;                /* 0x748 */

/*
 * CourseFactoryInfo: the per-course camera block, a2d_coursefactory.cpp's `static CourseFactoryInfo infoDesc[7]` (0x804E02D0; the
 * CourseFactory picks the course's row).  Its dumper CourseFactory_DumpInfo prints "/// コースファクトリ情報", "static CourseFactoryInfo infoDesc[] = {" and each
 * row as "{ {6 f32}, f32, f32 }" without member labels; the names come from the menu rows that edit them.
 */
typedef struct CourseFactoryInfo {
    f32 fixedCameraPos[6];      /* 0x00 固定カメラ座標1[m] xyz, 固定カメラ座標2[m] xyz (GameMenu::Camera; dumped as one row) */
    f32 humanExtraDist;         /* 0x18 人間プレイヤ余分に写す距離[m] (GameMenu::Camera) */
    f32 claccoZLimit;           /* 0x1C Ｚ位置リミット (WidgetAllItemFolder::Clacco; Kracko's minimum z) */
} CourseFactoryInfo;            /* 0x20 */

/* One row of the course background table at CourseBgDescTable (CourseFactory::CourseFactory defines the data; 8 rows,
 * the last one zeros; CourseBgDesc_GetNum returns 7): the course name, its a2dBG / EfBg archive names, then six words
 * the accessors CourseBgDesc_GetBgFile .. CourseBgDesc_GetLapNum return. */
typedef struct CourseBgDesc {
    /* 0x00 */ char* name;    /* "The ... (000F)" */
    /* 0x04 */ char* bg_file; /* "A2a2dBG_000F.dat" */
    /* 0x08 */ char* ef_file; /* "A2EfBg00.dat" */
    /* 0x0C */ s32 groundSpray;  /* EffectRun.kind, the spray effect, on ground kind 11 (EffectRun_UpdateKind / EffectOptionRun_UpdateKind) */
    /* 0x10 */ s32 bgm;          /* the course music: SoundPlayer_PlayBgm (stop the primary BGM, lbaudio_PlayPrimaryBGM)
                                  * at the GameModeCameraMove ctor / GameModeCountDown (a2d_gamemodenormal.cpp) while RaceInfo.altBgm
                                  * == 0 */
    /* 0x14 */ s32 bgmAlt;       /* the same while RaceInfo.altBgm != 0 */
    /* 0x18 */ s32 ambientSound; /* the course's ambient loop, SFX_a2d_map_amb_<kusa / desert / sky / kazan / water /
                                  * light / iron> (sfxid.h): the same two play it on
                                  * GameModeOperate_Component::ambientSound unless -1 */
    /* 0x1C */ s32 groundSound;  /* EffectRun.soundId, the run sound, on ground kind 11 (EffectRun_UpdateSound) */
    /* 0x20 */ s32 lapNum;       /* the course's standard lap count (7, 7, 6, 6, 6, 5, 5): GameSession_Kirby_Update
                                  * grants box ByteArray_1[course].id + 4 for a time under lim4 only when
                                  * GameSession.lapNum equals it */
} CourseBgDesc; /* size 0x24 */

#ifdef __cplusplus
extern "C" {
#endif
CoursePerform* CoursePerform_GetDesc(void);    /* &courseDesc */
void CoursePerform_Print(CoursePerform* p);            /* the dumper */
CourseFactoryInfo* CourseFactory_GetCurrentInfo(void);          /* the current course's row */
CourseFactoryInfo* CourseFactory_GetInfo(s32 i);
void CourseFactory_DumpInfo(void);                        /* the dumper (all 7 rows) */
char* CourseBgDesc_GetBgFile(s32 i);   /* the row's bg_file */
char* CourseBgDesc_GetEfFile(s32 i);   /* the row's ef_file */
char* CourseBgDesc_GetEffectFile(s32 i);
s32 CourseBgDesc_GetLapNum(s32 i);
s32 CourseBgDesc_GetNum(void);
char* CourseBgDesc_GetName(s32 i); /* the course row's name (the SelectMode course spin box items) */
/* a2d_coursefactory.cpp: words of the current course's row, p the CourseFactory (its Memento's RaceInfo course) */
s32 CourseFactory_GetBgm(struct CourseFactory* p);                      /* bgm */
s32 CourseFactory_GetBgmAlt(struct CourseFactory* p);                      /* bgmAlt */
s32 CourseFactory_GetAmbientSound(struct CourseFactory* p);                      /* ambientSound */
s32 CourseFactory_GetLapNum(struct CourseFactory* p);                 /* lapNum */
s32 CourseFactory_GetGroundSpray(struct CourseFactory* p);                 /* groundSpray */
s32 CourseFactory_GetGroundSound(struct CourseFactory* p);                 /* groundSound */

#ifdef __cplusplus
}
#endif

#endif
