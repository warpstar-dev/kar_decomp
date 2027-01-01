#ifndef GAME_GMSCENE_H
#define GAME_GMSCENE_H

/*
 * Game-mode / scene dispatch tables (src/game/gmscene.c).
 *
 * Two-level state machine driven from the gm global work area
 * (see include/game/gmglobal.h):
 *   - outer loop gmMainLoop walks gmModeTable: current mode at
 *     gm+0x7D4, next mode at gm+0x7D5, "leave mode" flag at gm+0x7D6.
 *   - inner loop gmRunScene walks gmSceneTable: current scene at
 *     gm+0x7D7, next scene at gm+0x7D8 (scene 0x26 = the memory card prompt, entered before any other scene while
 *     lbMemCardNeedsCheck()).
 * Lookups are linear searches on `id`; a miss prints "gmmode erorr." / "gmscene erorr." and returns NULL.
 *
 * Names follow the reference decomp (refs/kar_wj src/kar/gm/gmautodemo.c:
 * GmModeTransition / AutodemoSceneConfig). Field types are the ones the
 * matching code needs: do not change them (u8 vs s8 changes codegen).
 */

#include "types.h"

/* One entry of gmModeTable (.data 0x80495058, 0xFC bytes, 20 entries used). */
typedef struct GmModeEntry {
    /* 0x0 */ s8 id;          /* mode id compared against gm+0x7D4 */
    /* 0x1 */ u8 next;        /* default next mode (copied to gm+0x7D5) */
    /* 0x2 */ s8 arg;         /* passed to gmSetNextMinor on entry */
    /* 0x3 */ u8 pad3;
    /* 0x4 */ void (*enter)(void);  /* called when the mode starts (may be NULL) */
    /* 0x8 */ void (*leave)(void);  /* called when the mode ends (may be NULL) */
} GmModeEntry; /* size 0xC */

#define GM_MODE_TABLE_COUNT 0x14

/* The per-frame hooks of a scene (GmSceneEntry.procs).  gmInitMinorScene stores the running scene's at gm+0x814 and
 * gmUpdateFrames calls them each frame in this order, skipping NULL ones. */
typedef struct GmSceneProcs {
    /* 0x00 */ void (*update)(void);      /* before HSD_GObj_RunProcs, only while the game is not frozen */
    /* 0x04 */ void (*update_late)(void); /* after HSD_GObj_RunProcs, only while the game is not frozen */
    /* 0x08 */ void (*frame)(void);       /* after HSD_GObj_RunProcs, every frame */
    /* 0x0C */ void (*draw_pre)(void);    /* before HSD_StartRender */
    /* 0x10 */ void (*draw_post)(void);   /* after the frame is rendered */
} GmSceneProcs; /* size 0x14 */

/* One entry of gmSceneTable (.data 0x80495154, 0x5EC bytes, 41 entries used). */
typedef struct GmSceneEntry {
    /* 0x00 */ s8 id;            /* scene id compared against gm+0x7D7 */
    /* 0x01 */ u8 next;          /* default next scene (copied to gm+0x7D8) */
    /* 0x02 */ s8 pixel_format;  /* passed to HSD_SetPixelFormat on entry */
    /* 0x03 */ u8 pad3;
    /* 0x04 */ void (*enter)(void);  /* called after gmInitMinorScene (may be NULL) */
    /* 0x08 */ void (*leave)(void);  /* called when the scene ends (may be NULL) */
    /* 0x0C */ GmSceneProcs procs;   /* handed to gmInitMinorScene */
    /* 0x20 */ s32 kdcoll_mode;      /* gmInitHeaps: passed to lbDvd_SetPersistentHeaps */
} GmSceneEntry; /* size 0x24 */

#define GM_SCENE_TABLE_COUNT 0x29

extern GmModeEntry gmModeTable[];
extern GmSceneEntry gmSceneTable[];

/* the callbacks of the two tables, in table order */
void TitleScreen_MajorEnter(void);
void TitleScreen_MajorExit(void);
void MainMenu_MajorEnter(void);
void MainMenu_MajorExit(void);
void AirRide_MajorEnter(void);
void AirRide_MajorExit(void);
void TopRide_MajorEnter(void);
void TopRide_MajorExit(void);
void CityTrial_MajorEnter(void);
void CityTrial_MajorExit(void);
void Race3D_MajorExit(void);
void SpecialMovie_MajorEnter(void);
void CardPrompt_MajorEnter(void);
void CardPrompt_MajorExit(void);
void LAN_MajorEnter(void);
void LAN_MajorExit(void);
void TitleScreen_MinorLoad(void);
void TitleScreen_MinorExit(void);
void TitleScreen_MinorThink(void);
void OpeningMovie_MinorLoad(void);
void OpeningMovie_MinorExit(void);
void OpeningMovie_MinorThink(void);
void MainMenu_MinorLoad(void);
void MainMenu_MinorExit(void);
void MainMenu_MinorThink(void);
void AirRideSettings_MinorLoad(void);
void AirRideSettings_MinorExit(void);
void AirRideSettings_MinorThink(void);
void TopRideSettings_MinorLoad(void);
void TopRideSettings_MinorExit(void);
void TopRideSettings_MinorThink(void);
void CitySettings_MinorLoad(void);
void CitySettings_MinorExit(void);
void CitySettings_MinorThink(void);
void AirRideSelect_Init(void);
void AirRideSelect_MinorExit(void);
void AirRideSelect_MinorThink(void);
void TopRideSelect_MinorLoad(void);
void TopRideSelect_MinorExit(void);
void TopRideSelect_MinorThink(void);
void CSS_airRide_MinorLoad(void);
void CSS_airRide_MinorExit(void);
void CSS_airRide_MinorThink(void);
void CSS_topRide_MinorLoad(void);
void CSS_topRide_MinorExit(void);
void CSS_topRide_MinorThink(void);
void CitySelect_MinorLoad(void);
void CitySelect_MinorExit(void);
void CitySelect_MinorThink(void);
void AirRideResult_MinorLoad(void);
void AirRideResult_MinorExit(void);
void AirRideResult_MinorThink(void);
void TopRideResult_MinorLoad(void);
void TopRideResult_MinorExit(void);
void TopRideResult_MinorThink(void);
void ResultScreen_MinorLoad(void);
void ResultScreen_MinorExit(void);
void ResultScreen_MinorThink(void);
void fn_800425B0(void);
void fn_800425D0(void);
void fn_80042570(void);
void fn_80042590(void);
void MnRadar_Init(void);
void MnRadar_MinorExit(void);
void MnRadar_MinorThink(void);
void LoadingStadium_MinorLoad(void);
void LoadingStadium_MinorExit(void);
void LoadingStadium_MinorThink(void);
void Game_MinorLoad(void);
void Game_MinorExit(void);
void Game_MinorThink(void);
void Game_MinorFrame(void);
void Race2D_MinorLoad(void);
void Race2D_MinorExit(void);
void Race2D_Update(void);
void Race2D_MinorThink(void);
void Race2D_DrawPre(void);
void Race2D_DrawPost(void);
void Race2DDebug_MinorLoad(void);
void StadiumSelect_MinorLoad(void);
void StadiumSelect_MinorExit(void);
void StadiumSelect_MinorThink(void);
void HowToPlay_MinorLoad(void);
void SpecialMovie_MinorExit(void);
void SpecialMovie_MinorThink(void);
void HowToAirRide_MinorLoad(void);
void HowToTopRide_MinorLoad(void);
void HowToCityTrial_MinorLoad(void);
void SpecNormal_MinorLoad(void);
void SpecHidden_MinorLoad(void);
void Ending3D_MinorLoad(void);
void Ending3D_MinorExit(void);
void Ending3D_MinorThink(void);
void Ending2D_MinorLoad(void);
void Ending2D_MinorExit(void);
void Ending2D_MinorThink(void);
void EndingCity_MinorLoad(void);
void EndingCity_MinorExit(void);
void EndingCity_MinorThink(void);
void EndingCity_DrawPre(void);
void Progressive_MinorLoad(void);
void Progressive_MinorExit(void);
void Progressive_MinorThink(void);
void Checklist_MinorLoad(void);
void Checklist_MinorExit(void);
void Checklist_MinorThink(void);
void SboardAirRide_MinorLoad(void);
void Sboard_MinorExit(void);
void Sboard_MinorThink(void);
void SboardTopRide_MinorLoad(void);
void SboardStadium_MinorLoad(void);
void DebugMenu_MinorLoad(void);
void DebugMenu_MinorExit(void);
void CardPrompt_MinorLoad(void);
void CardPrompt_MinorExit(void);
void CardPrompt_MinorThink(void);
void LAN_MinorLoad(void);
void LAN_MinorExit(void);
void LAN_MinorThink(void);

#endif
