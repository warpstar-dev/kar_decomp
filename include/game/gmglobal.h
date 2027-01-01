#ifndef GAME_GMGLOBAL_H
#define GAME_GMGLOBAL_H

/*
 * The gm global work area: gmGlobal (.bss 0x805359D8, 0x1518 bytes).
 * Owner: src/game/gmglobal.c. Accessors there:
 *   gmGetGlobalP()        -> &gmGlobal               (GmGlobal*) gmGetRaceInfo()           -> &gmGlobal.race_info
 *   gmGetClearcheckerP()  -> gmGlobal + 0xD68 (clearchecker block) Memcard_GetSaveFileSize()            -> 0x7B0 (a
 *   size constant, purpose unknown)
 *
 * GmGlobal below is the whole block. Every field type is
 * the one the matching code's loads and stores need (lbz vs lbz+extsb, lha vs
 * lhz, bitfield positions): do not change a type without rebuilding every
 * unit that includes this header and comparing objects.
 * Names are the reference decomp's (../refs/kar_wj GmMainData) where it has
 * one, names obvious from use (mode/scene state), else xNNN offset names.
 *
 * Units whose view disagrees with this layout in a way that changes codegen
 * (a different bitfield split, an s32 bitfield used as a byte, a nested
 * sub-block type) keep a local view.
 *
 * Known layout notes (offsets from gmGlobal). "guess" = inferred from usage only.
 *   0x10A, 0x197, 0x1D0  the Air Ride / Top Ride / City Trial selection blocks GmAirRideSel / GmTopRideSel /
 *                 GmCitySel
 *   0x354, 0x374  the Air Ride / Top Ride settings blocks GmSettings354/374 (gmInitSettings defaults the first)
 *   0x394  GmCitySettings city: City Trial settings (timer, stadium selection), defaulted by gmInitSettings
 *   0x7D4..0x7D8  mode / scene state machine, see game/gmscene.h
 *   0x830  GmRaceState race (ref decomp GmMainData_830): phase, play timer, per-player standings (0x264 bytes, to 0xA94)
 *   0x8CC  race.best_lap[5], lap_time[5][3], lap_num[5][3], lap_record[5][3]: per-player lap times and records
 *   0xA94  0x34-byte options block, reset by gmInitOptions; bitfields at 0xAA5..0xAA7
 *   0xAC8  GmGlobalEntryAC8[5]: 0x30-byte config entries, reset by PlayerDesc_Init(idx)
 *   0xBB8  GmGlobalEntryBB8[4]: 3-byte entries {s8 ply, flag, view_index} (hoshi ply_view_desc), reset by PlyViewDesc_Init(idx)
 *   0xBC4  GmRaceResult race_result: the last race's standings (Game_MinorExit copies them from race; cleared by gmClearRaceResult)
 *   0xCC8  the Top Ride RaceInfo (gmGetRaceInfo)
 *   0xD20  race_info.players, one getter/setter per byte
 *   0xD50  GmUnlockBits unlock: ClearChecker unlock bits (Checklist_BuildUnlockBitfields) + two per-port bit words
 *   0xD68  clearchecker block (gmGetClearcheckerP)
 */

#include "types.h"
#include "dolphin/os.h"
#include "game/plstats.h"
#include "game/a2d_raceinfo.h"

struct HSD_GObj;

/* The race-state block at gm+0x830 (ref decomp GmMainData_830), 0x264 bytes (gmCreateManagerGObj memsets 0x264 and then
 * clears dist_to_leader / dist_to_human per player and clearchecker_index / legendary_assembly_gobj / hitstop_gobj: the
 * block runs up to the options at 0xA94): the race state machine, the play timer and the per-player standings, all
 * indexed by player slot (5).  Names from use: Game_Think (race manager: phase machine, tickClock `frame++; if (frame
 * >= 60) { seconds++; frame -= 60; }`, time[i] = frame + seconds * 60 at the goal, calcRanksByDist / calcRanksByScore
 * write rank[]), the hud distance readouts (dist[i] / 0.3048) and the score readout (score[i]). gmGetIntroState returns
 * phase. */
typedef struct GmRaceState {
    /* 0x000 */ u8 pause_port;  /* the port whose Start paused (gmPauseThink stores it, reads its pad, unpauses on its
                                 * Start; ifCreatePauseAll(pause_port)) */
    /* 0x001 */ s8 pause_cursor; /* (hoshi GameData 0x831 pause_cursor, 0 resume / 1 start over / 2 exit) -1 at start
                                 * (gmCreateManagerGObj shares the -1 with replay_exit_timer / title_exit_timer); the
                                 * pause menu cursor 0..2 (gmPauseThink; 0 on pause, -1 on unpause), gmGetPauseCursor */
    /* 0x002 */ s8 phase;       /* race state machine (gmGetIntroState) */
    /* 0x003 */ u8 frame;       /* play timer: frame within the second (0..59) */
    /* 0x004 */ u32 seconds;    /* play timer: seconds */
    /* 0x008 */ s32 pause_wait; /* 60 at the start (gmCreateManagerGObj), 0x10 on pause / unpause; counted down by
                                 * gmPauseThink, which ignores input meanwhile */
    /* 0x00C */ s32 replay_exit_timer; /* the replay's exit countdown (gmReplayExitThink, run by gmPauseThink while gmIsReplay): 0x1E with a fade to white once the input samples run out (cpIsInputSampleBufferFinished), the play time passes 0x4632 or a human presses Start; gmExitMinor at 0; -1 = not leaving (gmCreateManagerGObj) */
    /* 0x010 */ s32 title_exit_timer; /* the title demo's exit countdown (gmPauseThink's updateQuit while gmIsTitleMode): 0x1E with a fade to black after 0x3C0 frames or on A / Start (direction 0x200 / 0x100); gmExitMinor at 0; -1 = not leaving */
    /* 0x014 */ f32 course_len;   /* the course length: Game_Think sets it from the course spline (grGetCourseLength), gmRaceUpdateLaps makes dist = (lap + course_rate) * course_len */
    /* 0x018 */ s8 rank[5];
    /* 0x01D */ s8 lap_section[5]; /* which third of the lap course_rate is in (0..2, gmRaceUpdateLaps / gmRaceUpdateLapSection): a lap counts only after passing all three */
    /* 0x022 */ s8 goal[5];
    /* 0x027 */ s8 retired[5]; /* out of the race: Respawner_Update sets it at the respawn (perma-death, or the rider is
                                * on foot outside rule 14) instead of respawning; checkGoal then finishes the player
                                * behind the finished ones */
    /* 0x02C */ s8 start_pos[5];      /* gmCreateManagerGObj: i, Game_MinorLoad: 0 in Time Attack and Free Run; the
                                       * spawn point gmCreateRacePlayer / gmCreateRaceCameras pass to grGetStartpos (Air
                                       * Ride) */
    /* 0x031 */ s8 city_start_pos[5]; /* gmCreateManagerGObj: -1; the spawn point in City Trial / a stadium (Game_MinorLoad picks
                                       * a random free one, gmCreateRacePlayer / gmCreateRaceCameras use it instead of start_pos) */
    u8 pad36[0x38 - 0x36];
    /* 0x038 */ s32 lap[5];     /* gm+0x868: the lap count (gmGetRaceLap; karchipelago docs) */
    /* 0x04C */ s32 laps_done[5]; /* laps counted so far (gmRaceCompleteLap counts one when lap[] passes it; never goes down) */
    /* 0x060 */ f32 course_rate[5]; /* progress within the lap (plGetCoursePos's CoursePos.rate, 0..1) */
    /* 0x074 */ f32 speed[5];
    /* 0x088 */ s32 time[5];    /* goal time in frames */
    /* 0x09C */ s32 best_lap[5];  /* the lap record in frames (gmRaceCompleteLap keeps the minimum of lap_time; the hud's laprec element shows it) */
    /* 0x0B0 */ s32 lap_time[5][3]; /* the last three lap times in frames (gmRaceCompleteLap shifts them; gmGetRaceLapMinSecMs reads them) */
    /* 0x0EC */ s32 lap_num[5][3]; /* the laps_done value of each lap_time entry */
    /* 0x128 */ s8 lap_record[5][3]; /* 1 when that lap set a new best_lap (gmRaceCompleteLap) */
    u8 pad137[0x138 - 0x137];
    /* 0x138 */ OSCalendarTime cal[5]; /* wall-clock time of each goal, of the time-up for the riders without one (checkTimeUp) (OSTicksToCalendarTime(OSGetTime())) */
    /* 0x200 */ s8 finished[5];
    u8 pad205[0x208 - 0x205];
    /* 0x208 */ s32 score[5];
    /* 0x21C */ f32 dist[5];
    /* 0x230 */ f32 dist_to_leader[5]; /* the leader's dist minus this player's (gmUpdateRaceDistGaps; 0 for the
                                        * leader); gmUpdateBoostLevels maps it through the rule's level thresholds to
                                        * the catch-up level */
    /* 0x244 */ f32 dist_to_human[5];  /* the best-ranked human's dist minus this player's, set only for CPUs ranked
                                        * behind that human (gmUpdateRaceDistGaps), else 0; gmUpdateBoostLevels
                                        * adds it to the CPU's level */
    /* 0x258 */ s32 clearchecker_index; /* ref decomp GmMainData (gm+0xA88) */
    /* 0x25C */ struct HSD_GObj* legendary_assembly_gobj; /* karchipelago docs Gm_SetLegendaryAssemblyGObj / Gm_IsLegendaryAssembling; gm+0xA8C: set by gmSetLegendaryAssemblyGObj (LegendaryMachine_CreateAssembly hands it a GObj), tested by gmIsLegendaryAssembling */
    /* 0x260 */ struct HSD_GObj* hitstop_gobj; /* karchipelago docs: the legendary-piece hitstop (LegendaryPiece_CreateHitstop creates, LegendaryPiece_DestroyHitstop destroys); gm+0xA90: set by gmSetLegendaryHitstopGObj (a GObj or NULL), read by gmGetLegendaryHitstopGObj (callers use its user_data) */
} GmRaceState; /* size 0x264 */

/* The 0x18-byte block at gm+0xD50 (gmClearUnlockBits clears its first 0x17 bytes): Checklist_BuildUnlockBitfields fills cat0 with
 * ClearChecker_CheckUnlocked(0, i) for i < 0x2E and cat2 with ClearChecker_CheckUnlocked(2, i) for i < 0x2C, one bit
 * per item (word i / 32, bit i % 32; gmIsAirRideRewardUnlocked / gmIsCityRewardUnlocked test them), then copies gm+0x1510 into stadium_open.
 * gmMergeLinkUnlockBits ORs all six words over every slot's copy (lbNetGetUnlockBits(i)). */
typedef struct GmUnlockBits {
    /* 0x00 */ u32 cat0[2];
    /* 0x08 */ u32 cat2[2];
    /* 0x10 */ u32 stadium_open; /* bit = stadium kind (0..23), the session-wide copy of GmGlobal.stadium_open (gmSetStadiumOpen / gmIsStadiumOpen use it while lbnet's session check is set) */
    /* 0x14 */ u32 stadium_new; /* bit = stadium kind, the session-wide copy of GmGlobal.stadium_new (gmSetStadiumNew / gmIsStadiumNew) */
} GmUnlockBits; /* size 0x18 */

/* The three mode bytes at gm+0x7D4: gmGetSceneData returns their address, gmClearSceneData and gmMainLoop clear
 * them with one memset(.., 3), AirRide_ / TopRide_ / CityTrial_MajorExit test mode_exit through
 * the getter. Named after its getter gmGetSceneData (hoshi Gm_GetSceneData) and the member; hoshi game.h
 * spells the three bytes major_cur / major_pending / request_major_exit. */
typedef struct GmSceneData {
    /* 0x0 */ s8 mode_cur; /* current mode (gmModeTable id), see game/gmscene.h */
    /* 0x1 */ s8 mode_next; /* next mode (gmSetNextMajor) */
    /* 0x2 */ s8 mode_exit; /* leave-current-mode flag (gmExitMajor / gmClearModeExit) */
} GmSceneData; /* size 3 */

/* One 0x30-byte entry of the table at gm+0xAC8 (5 entries; gmGetHumanPlayerNum walks all 5).
 * Byte types are the ones the getters/users load with (CSS_airRide_StorePlayers writes the widest view). */
typedef struct GmGlobalEntryAC8 {
    /* 0x00 */ s8 p_kind; /* hoshi PlayerDesc.p_kind: 0 = human (gmGetHumanPlayerNum counts them), 1 = CPU, 4 = no player (gmInitViews skips it) */
    /* 0x01 */ s8 rider_kind;   /* hoshi PlayerDesc.rider_kind: gmCreateRacePlayer -> plSetRiderKind (PlayerData.rider_kind) */
    /* 0x02 */ s8 is_bike;      /* hoshi PlayerDesc.is_bike: gmCreateRacePlayer -> plSetIsBike (PlayerData.is_bike) */
    /* 0x03 */ s8 machine_kind; /* hoshi PlayerDesc.machine_kind: gmCreateRacePlayer -> plSetMachineKind (PlayerData.machine_kind) */
    /* 0x04 */ s8 color; /* gmGetPlyColor */
    /* 0x05 */ s8 rumble;       /* hoshi PlayerDesc.rumble: gmCreateRacePlayer -> plSetRumble (PlayerData.rumble) */
    /* 0x06 */ s8 ply;          /* hoshi PlayerDesc.ply: gmCreateRacePlayer -> plSetControllerIndex (PlayerData.controller_index); the player's camera port (gmCreateRaceCameras) */
    /* 0x07 */ s8 x7; /* s8 (PlayerDesc_Init stores li -1) */
    /* 0x08 */ u8 handicap; /* the CSS row's hmn_handicap (human) or cpu_handicap (CitySelect_StorePlayers); 8 by default */
    /* 0x09 */ s8 cpu_level; /* the CSS row's cpu_level, -1 for a human (CitySelect_StorePlayers) */
    u8 padA[0xC - 0xA];
    /* 0x0C */ PlBlk24 stats; /* zeroed one by one by PlayerDesc_Init (gmglobal.c); gmCreateRacePlayer copies GmCitySettings.stats[i] here and passes it to plStoreStats (PlBlk24*) */
} GmGlobalEntryAC8; /* size 0x30 */

/* One 3-byte entry of the table at gm+0xBB8 (4 entries, getters plIsViewOn..gmGetPlyViewIndex): hoshi game.h
 * ply_view_desc[4] { s8 ply; s8 flag (PlayerCamFlag); s8 x2 }: `ply` is returned by gmGetViewPly when `flag == 1`
 * (plIsViewOn) and searched by gmGetPlyViewIndex; plGetCameraFlag returns `flag`. */
typedef struct GmGlobalEntryBB8 {
    /* 0x0 */ s8 ply;  /* the player shown in this view, -1 = none */
    /* 0x1 */ s8 flag; /* hoshi PlayerCamFlag: 1 = view on (plIsViewOn) */
    /* 0x2 */ s8 view_index; /* plGetViewIndex (which returns it as u8); -1 = no view (gmInitViews) */
} GmGlobalEntryBB8;

/* One 3-byte record of the character table Character_DescTable (0x80495814, 0x3C bytes = 20 records), returned by
 * Character_GetDesc(kind) (Character_GetDesc); the auto-demo pickers TitleScreen_SelectRandomMachine / TitleScreen_SetupDemoMachines read it */
typedef struct CharacterDesc {
    s8 rider_kind;   /* copied into GmGlobalEntryAC8.rider_kind by both CSS-to-player-config copies (Air Ride, City Trial) */
    s8 is_bike;      /* TitleScreen_CheckMachineUnlocked's first argument (TitleScreen_SelectRandomMachine),
                      * TitleScreen_SetupDemoMachines's x; the CSS copies and the city demo slot filler store it as
                      * GmGlobalEntryAC8.is_bike / GmCitySettings.is_bike */
    s8 machine_kind; /* TitleScreen_CheckMachineUnlocked's second argument; stored as GmGlobalEntryAC8.machine_kind /
                      * GmCitySettings.machine_kind by the same writers */
} CharacterDesc;
CharacterDesc* Character_GetDesc(s8 kind);
s8 TitleScreen_CheckMachineUnlocked(s8 is_bike, s8 machine_kind);

/* The per-player selection blocks of the character/vehicle select screens (split by a census of every gmGlobal access in the DOL): Air Ride's at 0x10A (fn_CSS_airRide_*), Top Ride's at 0x197 (fn_CSS_topRide_*,
 * CSS_topRide_PushCursorOrder..CSS_topRide_MinorThink) and City Trial's at 0x1D0 (CitySelect_MinorLoad*, CitySelect_InputUpdate).
 * Air Ride and City Trial share the layout up to 0x7A; Air Ride has one more byte at 0x7B, so its four
 * per-port arrays and the closing flag sit one byte later (inits CSS_airRide_MinorLoad vs CitySelect_MinorLoad; the
 * flag setters CSS_airRide_SetLoadingLeave/CSS_airRide_ClearLoadingLeave store +0x8C where CitySelect_SetLoadingLeave/CitySelect_ClearLoadingLeave store +0x8B: loading_leave).
 * Most members are per-player arrays of 4 indexed by player; `mask` has bit i set for each player that has a pad
 * (`if (s->mask & (1 << i))` in every user).  Signs (every field flipped alone and every user prechecked): the rows the users test are s8; the u8 ones
 * left are stored only or read into u8 parameters (color is s8 like gmGetColorAnimFrame's s8 parameter).
 * Some units view 0x21..0x65 as s8 [17][4] rows. */
typedef struct GmAirRideSel {
    /* 0x00 */ s8 var_solo_port;               /* the port that entered the free run / time attack select (CSS_airRide_FreeTimeUpdate's argument); only its pad gives buttons */
    /* 0x01 */ s8 screen; /* which setup built the screen (as GmCitySel.screen / GmTopRideSel.screen): 0 CSS_airRide_RaceUpdate, 2 CSS_airRide_FreeTimeUpdate, -1 CSS_airRide_InitSelectData; a change resets the panels */
    /* 0x02 */ u8 started;              /* the race was started from this screen (set with the BGM stop); cleared by the setups */
    /* 0x03 */ s8 resume; /* 1 = the screen was left with Z for the rules menu (CSS_airRide_inputGrabber / CitySelect_Think set it on the 0x10 exit, the major then runs AirRideSettings / CitySettings); the next setup (CSS_airRide_RaceUpdate, CitySelect_LoadCityTrial; CSS_airRide_FreeTimeUpdate resets them anyway) then keeps the cursors and selections instead of resetting them, and clears it */
    /* 0x04 */ u8 mask; /* bit i = player i has a pad: pad i answers, in link play a sub-pad of its port (canSelect) */
    /* 0x05 */ s8 all_ready; /* set once no cursor is still picking and enough players are ready; Start is only taken
                              * while it is 1 (fn_CSS_airRide_inputGrabber; hoshi is_all_ready) */
    /* 0x06 */ u8 selecting_mask; /* bit per slot while a cursor picks for it (an icon, a handicap / cpu bar)
                                * (hoshi city_select_ply.ply_is_selecting_bitfield, GmCitySel's copy) */
    /* 0x07 */ u8 var_acted_mask;       /* as GmCitySel.var_acted_mask */
    /* 0x08 */ u8 cpu_edited; /* set by the input handlers whenever a cursor edits a CPU slot (adds one, X / Y colour, opens / cancels it); while 0, a join that makes >= 2 human slots turns every CPU slot back to none (CitySelect_TrialJoinInput / CitySelect_StadiumJoinInput, CSS_airRide_JoinInput); cleared by the screen setups */
    /* 0x09 */ s8 ready[4]; /* 1 = the player is done selecting, 2 = a CPU slot (hoshi is_ready) */
    /* 0x0D */ s8 hold_b_timer[0x14]; /* per pad (20), frames B is held; > 30 quits the CSS
                                       * (fn_CSS_airRide_inputGrabber; hoshi hold_b_timer) */
    /* 0x21 */ s8 cursor_state[4]; /* per port; 0 = A-button prompt, 2 = the bar row (CitySelect_LoadCityTrial); hoshi player_state 0 inactive, 1 icon, 2 handicap / cpu bar, 3 element */
    /* 0x25 */ s8 cursor[4]; /* the player each port's cursor is on (CSS_airRide_CpuSettingInput: cursor[i] == p) */
    /* 0x29 */ s8 bar[4]; /* the bar the cursor is on in cursor_state 2 */
    /* 0x2D */ s8 icon[4]; /* the selected icon (index into icon_ckind) */
    /* 0x31 */ s8 icon_saved[4]; /* icon kept for the port when its player leaves
                                  * (fn_CSS_airRide_chooseVehicleInputGrabber; hoshi icon_saved) */
    /* 0x35 */ s8 cursor_order[4]; /* per port: its place among the cursors on the same player
                                         * (CSS_airRide_PushCursorOrder appends a cursor that arrives,
                                         * order[cursor_order[i]] = i; CSS_airRide_RestoreCursorOrder draws them in
                                         * that order) (as GmTopRideSel.cursor_order) */
    /* 0x39 */ s8 state_order[4]; /* per port: its place among the cursors in the same cursor_state
                                         * (CSS_airRide_PushStateOrder closes the gaps and appends,
                                         * CSS_airRide_InitStateOrder numbers them at a fresh setup) */
    /* 0x3D */ s8 icon_order[4]; /* per port: its place among the cursors on the same icon in cursor_state 1 (CSS_airRide_PushIconOrder appends, order[icon_order[i]] = i; the SelplyCursor5 GX links follow it: CSS_airRide_GXLinkSelplyCursor5After), as cursor_order / state_order */
    /* 0x41 */ s8 icon_row_slot[4]; /* per port: its slot in the row of cursor marks over the same icon (CSS_airRide_AddIconRowSlot / CSS_airRide_RemoveIconRowSlot place it; fn_CSS_airRide_ShiftSelplyCursor1(port, cursor, count, slot) -> mnShiftSelplyCursor1 shifts the SelplyCursor1 mark by var_mnSelplyCursorIconOffsets[count][slot]) */
    /* 0x45 */ s8 slot_kind[4]; /* 0 human, 2 CPU, 3 none (CitySelect_LoadCityTrial maps them to pkind 0 / 2 / 4); hoshi x215 */
    /* 0x49 */ u8 prev_slot_kind[4]; /* slot_kind before the port joined (CitySelect_TrialJoinInput) */
    /* 0x4D */ s8 pkind[4]; /* player kind: 0 human (hmn_handicap), 1 / 2 CPU (cpu_handicap, cpu_level), 3..5 none (CSS_airRide_CpuSettingInput) */
    /* 0x51 */ s8 color[4];
    /* 0x55 */ s8 hmn_handicap[4];
    /* 0x59 */ s8 cpu_handicap[4];
    /* 0x5D */ s8 cpu_level[4]; /* 0..8 (CitySelect_HandicapInput); karchipelago docs ply_cpu_level */
    /* 0x61 */ s8 ply_icon_ckind[4]; /* = icon_ckind[icon[i]] (karchipelago docs name) */
    /* 0x65 */ s8 icon_num; /* the icon count (icon = HSD_Randi(icon_num); karchipelago docs) */
    /* 0x66 */ s8 icon_ckind[0x14]; /* one CharacterKind per icon (karchipelago docs) */
    /* 0x7A */ s8 two_rows; /* 1 = the icons sit in two rows of 10 (Icon_GetCKind(row, col); 10 or more icons available,
                            * or the debug unlock), 0 = one row (AirRide_PopulateSelectIcons); CSS_airRide_SetSelplyMode
                            * hands it to the panel / board / cpos modes (mode 1 places the board rows at 13.9 / -10.4)
                            * */
    /* 0x7B */ s8 all_unlocked; /* the debug unlock, as GmCitySel.all_unlocked: CSS_airRide_RaceUpdate / FreeTimeUpdate set it when DbLevel >= 3 and pad 0 holds 0x28 (only on a fresh setup, resume == 0); then every colour (CSS_airRide_ChangeColor) and icon (AirRide_PopulateSelectIcons) is selectable */
    /* 0x7C */ u8 sub_pad_taken[4]; /* per controller port, bit i = sub-pad i taken (GmCitySel.sub_pad_taken; a leaving
                                     * player clears its sub_pad's bit) */
    /* 0x80 */ s8 port_index[4]; /* the player's index among those sharing its port (CSS_airRide_MinorLoad: 0..3 with
                                  * one port, 0 / 1 with two); a sub-pad is only taken when port_index + 1 of the port's
                                  * sub-pads answer */
    /* 0x84 */ s8 port[4]; /* controller port (GmCitySel.port; HSD_PadCopyStatusRows[port + 1]) */
    /* 0x88 */ s8 sub_pad[4]; /* sub-pad index, -1 = none (GmCitySel.sub_pad) */
    /* 0x8C */ s8 loading_leave; /* 1 = the screen was entered through the MnLoading screen: its setup plays MnLoading_CreateLeaveAnim and the think waits 0x1E frames first (CSS_airRide_SetLoadingLeave / ClearLoadingLeave) */
} GmAirRideSel; /* size 0x8D */

/* Top Ride's selection block at gm+0x197 (0x39 bytes, zeroed by CSS_topRide_InitSelectData with memset(p, 0, 0x39)). */
typedef struct GmTopRideSel {
    /* 0x00 */ s8 port; /* CSS_topRide_SoloInit stores its port here (s8: the users index with it) */
    /* 0x01 */ s8 screen; /* which lobby set it up (as GmCitySel.screen): 0 CSS_topRide_Init (race), 2
                         * CSS_topRide_SoloInit (solo), -1 CSS_topRide_InitSelectData; CSS_topRide_MinorThink runs
                         * CSS_topRide_Think for 0, else CSS_topRide_SoloThink */
    /* 0x02 */ s8 started;              /* the race was started from this screen (set with the BGM stop); cleared by the setups */
    /* 0x03 */ s8 resume; /* as GmAirRideSel.resume: 1 = the lobby was left with Z for the rules menu (CSS_topRide_Think's 0x10 exit); the next race setup CSS_topRide_Init keeps the cursors and the debug all_colors instead of resetting them, and clears it (CSS_topRide_SoloInit tests it too) */
    /* 0x04 */ u8 mask; /* bit i = pad i answers (as GmAirRideSel.mask) */
    /* 0x05 */ s8 all_ready; /* as GmAirRideSel.all_ready: set once no panel bit is left in selecting_mask and, in the
                            * race lobby, a human and a second player take part (CSS_topRide_Think /
                            * CSS_topRide_SoloThink show the ready banner, CSS_topRide_CreateSelplyPstartm2d); Start is
                            * only taken while it is set (karchipelago docs is_all_ready) */
    /* 0x06 */ u8 selecting_mask; /* as GmAirRideSel.selecting_mask */
    /* 0x07 */ s8 hold_b_timer[4]; /* per port, frames B is held; > 30 quits the lobby (as GmAirRideSel.hold_b_timer; > 45 quits (CitySelect_Think)) */
    /* 0x0B */ s8 cursor_state[4]; /* per port: 0 no cursor (CSS_topRide_JoinThink waits for the join press), 1
                                         * free cursor over the panels (CSS_topRide_CursorThink; Start is only taken
                                         * from it), 2 editing the panel it is on (CSS_topRide_PanelThink)
                                         * (CSS_topRide_Think's switch; as GmCitySel.cursor_state) */
    /* 0x0F */ s8 cursor[4]; /* per port: the panel (player slot) its cursor is on;
                                         * CSS_topRide_CursorThink moves it over the panels not in selecting_mask,
                                         * the editor works on panel cursor[port] (as GmCitySel.cursor) */
    /* 0x13 */ s8 cursor_order[4]; /* per port: its place among the cursors on the same panel
                                         * (CSS_topRide_PushCursorOrder appends a cursor that arrives,
                                         * order[cursor_order[i]] = i; CSS_topRide_RestoreCursorOrder draws them in
                                         * that order) */
    /* 0x17 */ s8 panel_row[4]; /* per port: the editor row (CSS_topRide_PanelThink: 0 pkind, 1 machine, 2
                                         * handicap / cpu_level; CSS_topRide_UpdateSelplyCursor1m2d shows its arrows)
                                         * */
    /* 0x1B */ s8 pkind[4]; /* karchipelago docs panel_pkind (gate-colors.md); 0 (human) / 1 (CPU) pick the handicap /
                             * cpu_level row (CSS_topRide_Init), 2 = none (every slot set to 2 when no slot is 0) */
    /* 0x1F */ s8 slot_kind[4]; /* per panel: 0 human (its port joined, CSS_topRide_JoinThink), 1 CPU, 2
                                         * open, 3 closed (the solo screen, CSS_topRide_SoloInit);
                                         * CSS_topRide_SetSelplyBoardm2dKind draws it; set to pkind when the editor
                                         * closes (CSS_topRide_PanelThink) or its port leaves (CSS_topRide_Think);
                                         * another port cannot take a human panel (CSS_topRide_CursorThink) (as
                                         * GmCitySel.slot_kind) */
    /* color / machine are the karchipelago docs' names (css-system.md: color, panel_machine, the Control Type row: 0
     * Free Star, 1 Steer Star); color is what CSS_topRide_ChangeColor cycles and gmGetColorAnimFrame maps. The docs'
     * panel_cpu_level / panel_handicap were swapped: 0x27 is edited on a human panel and 0x2B on a CPU panel
     * (CSS_topRide_PanelThink, CSS_topRide_UpdateSelplyCursor1m2d), and CSS_topRide_Think stores them as
     * RacePlayerInfo +2 (ハンデ) / +3 (ＣＰＵ). */
    /* 0x23 */ s8 color[4];
    /* 0x27 */ s8 handicap[4]; /* 0..4 (CSS_topRide_UpdateSelplyCursor1m2d), a human panel's row; 0 by default (CSS_topRide_InitSelectData); shown as 4 - handicap pips (CSS_topRide_PanelThink) */
    /* 0x2B */ s8 cpu_level[4]; /* 0..4 (CSS_topRide_UpdateSelplyCursor1m2d), a CPU panel's row; defaults to 2 (CSS_topRide_InitSelectData) */
    /* 0x2F */ s8 machine[4]; /* 0 / 1 (CSS_topRide_UpdateSelplyCursor1m2d, CSS_topRide_SoloPanelThink) */
    /* 0x33 */ s8 var_special[4];       /* mnSetSelplySpecialm2dFrame */
    /* 0x37 */ s8 all_colors; /* == 1: every colour selectable (CSS_topRide_ChangeColor) and the three reward items on (gmSetTopRideUnlockedItems) */
    /* 0x38 */ s8 loading_leave; /* as GmAirRideSel.loading_leave: CSS_topRide_SetLoadingLeave / ClearLoadingLeave (the Top Ride
                          * major\'s step machine); CSS_topRide_MinorLoad plays MnLoading_CreateLeaveAnim(4) and
                          * CSS_topRide_MinorThink waits 0x1E frames */
} GmTopRideSel; /* size 0x39 */

/* City Trial's selection block at gm+0x1D0 (layout of GmAirRideSel without its byte at 0x7B). */
typedef struct GmCitySel {
    /* 0x00 */ s8 screen; /* which selection screen set it up: 0 CitySelect_LoadCityTrial, 1 CitySelect_LoadStadium, 2
                           * CitySelect_LoadFree (each stores it; with 2 an empty slot of a port without a pad takes
                           * indicator colour 5) */
    /* 0x01 */ s8 var_stadium_group;        /* the stadium screen: the menu group of gmGetCurrentStadiumKind() (6 = the destruction derbies: two players needed), -1 at init */
    /* 0x02 */ u8 started;              /* the trial was started from this screen (CitySelect_Think sets it with the BGM stop); cleared by the setups (as GmAirRideSel.started) */
    /* 0x03 */ s8 resume; /* 1 = the screen was left with Z for the rules menu (CSS_airRide_inputGrabber / CitySelect_Think set it on the 0x10 exit, the major then runs AirRideSettings / CitySettings); the next setup (CSS_airRide_RaceUpdate, CitySelect_LoadCityTrial; CSS_airRide_FreeTimeUpdate resets them anyway) then keeps the cursors and selections instead of resetting them, and clears it */
    /* 0x04 */ u8 mask; /* bit i = player i has a pad: pad i answers, in link play a sub-pad of its port (canSelect) */
    /* 0x05 */ s8 all_ready; /* as GmAirRideSel.all_ready */
    /* 0x06 */ u8 selecting_mask; /* hoshi city_select_ply.ply_is_selecting_bitfield (GameData 0x1D6) */
    /* 0x07 */ u8 var_acted_mask;       /* bit per player, set the first time one of its input handlers reports an action (CitySelect_Think); cleared by the screen setups, no other reader */
    /* 0x08 */ u8 cpu_edited; /* set by the input handlers whenever a cursor edits a CPU slot (adds one, X / Y colour, opens / cancels it); while 0, a join that makes >= 2 human slots turns every CPU slot back to none (CitySelect_TrialJoinInput / CitySelect_StadiumJoinInput, CSS_airRide_JoinInput); cleared by the screen setups */
    /* 0x09 */ s8 ready[4]; /* 1 = the player is done selecting, 2 = a CPU slot (hoshi is_ready) */
    /* 0x0D */ s8 hold_b_timer[0x14]; /* as GmAirRideSel.hold_b_timer; > 45 quits (CitySelect_Think) */
    /* 0x21 */ s8 cursor_state[4]; /* per port; 0 = A-button prompt, 2 = the bar row (CitySelect_LoadCityTrial); hoshi player_state 0 inactive, 1 icon, 2 handicap / cpu bar, 3 element */
    /* 0x25 */ s8 cursor[4]; /* the player each port's cursor is on (CSS_airRide_CpuSettingInput: cursor[i] == p) */
    /* 0x29 */ s8 bar[4]; /* the bar the cursor is on in cursor_state 2 */
    /* 0x2D */ s8 icon[4]; /* the selected icon (index into icon_ckind) */
    /* 0x31 */ s8 icon_saved[4]; /* as GmAirRideSel.icon_saved (CitySelect_LoadStadium: = icon for a human slot) */
    /* 0x35 */ s8 cursor_order[4]; /* per port: its place among the cursors on the same player (CitySelect_PushCursorOrder; as GmAirRideSel.cursor_order) */
    /* 0x39 */ s8 state_order[4]; /* per port: its place among the cursors in the same cursor_state (CitySelect_PushStateOrder = CSS_airRide_PushStateOrder, CitySelect_InitStateOrder) */
    /* 0x3D */ s8 icon_order[4]; /* as GmAirRideSel.icon_order (CitySelect_PushIconOrder appends; CitySelect_GXLinkSelplyCursor5CtAfter) */
    /* 0x41 */ s8 icon_row_slot[4]; /* as GmAirRideSel.icon_row_slot (CitySelect_AddIconRowSlot / CitySelect_RemoveIconRowSlot / CitySelect_InitIconRowSlots; fn_CitySelect_ShiftSelplyCursor1Ct(port, cursor, count, slot)) */
    /* 0x45 */ s8 slot_kind[4]; /* 0 human, 2 CPU, 3 none (CitySelect_LoadCityTrial maps them to pkind 0 / 2 / 4); hoshi x215 */
    /* 0x49 */ u8 prev_slot_kind[4]; /* slot_kind before the port joined (CitySelect_TrialJoinInput) */
    /* 0x4D */ s8 pkind[4]; /* player kind: 0 human (hmn_handicap), 1 / 2 CPU (cpu_handicap, cpu_level), 3..5 none (CSS_airRide_CpuSettingInput) */
    /* 0x51 */ s8 color[4];
    /* 0x55 */ s8 hmn_handicap[4];
    /* 0x59 */ s8 cpu_handicap[4];
    /* 0x5D */ s8 cpu_level[4]; /* 0..8 (CitySelect_HandicapInput); karchipelago docs ply_cpu_level */
    /* 0x61 */ s8 ply_icon_ckind[4]; /* = icon_ckind[icon[i]] (karchipelago docs name) */
    /* 0x65 */ s8 icon_num; /* the icon count (icon = HSD_Randi(icon_num); karchipelago docs) */
    /* 0x66 */ s8 icon_ckind[0x14]; /* one CharacterKind per icon (karchipelago docs) */
    /* 0x7A */ s8 all_unlocked; /* the debug unlock: set by the stadium / free-run loaders when DbLevel >= 3 and
                                         * pad 0 holds 0x28; then every colour is selectable (CitySelect_ChangeColor)
                                         * and all 20 machines (CitySelect_CreateMachineIcons) (as
                                         * GmTopRideSel.all_colors) */
    /* 0x7B */ u8 sub_pad_taken[4]; /* per controller port: bit i = sub-pad i taken */
    /* 0x7F */ s8 port_index[4]; /* as GmAirRideSel.port_index */
    /* 0x83 */ s8 port[4]; /* controller port */
    /* 0x87 */ s8 sub_pad[4]; /* sub-pad index, -1 = none */
    /* 0x8B */ u8 loading_leave; /* 1 = the screen was entered through the MnLoading screen: its setup plays MnLoading_CreateLeaveAnim and the think waits 0x1E frames first (CitySelect_SetLoadingLeave / ClearLoadingLeave; 5 frames otherwise) */
} GmCitySel; /* size 0x8C */

/* gm+0x25C: the per-player results shown by Air Ride's result boards (0x5C bytes; gm+0x2D8 holds a similar block).
 * AirRideResult_MinorLoad fills it from the player getters (p_kind..finished per port), AirRideResult_InitResult /
 * AirRideResult_InitResult2 / AirRideResult_InitResult4 draw it (gmairrideresult.c) and AirRideResult_Think /
 * AirRideResult_SortPorts step through it. Types from the DOL census and the users' loads. */
typedef struct GmAirRideResult {
    /* 0x00 */ s8 rule;    /* the Air Ride rule (its only writer copies gmGetAirRideRule); 0: show times, else distances */
    /* 0x01 */ u8 mask;    /* bit i: port i's player is human (AirRideResult_MinorLoad) */
    /* 0x02 */ u8 ready_mask; /* bit i: port i pressed Start (AirRideResult_Think joins it); as GmGlobalBlock2D8.ready_mask */
    /* 0x03 */ s8 delay;   /* frames left before the screen exits: 0x14 once mask == ready_mask (AirRideResult_Think) */
    /* 0x04 */ s8 state[4]; /* per port: 1 after leaving, 2 after joining (AirRideResult_Think), as GmGlobalBlock2D8.state */
    /* 0x08 */ s16 timer[4]; /* per port, counted down by AirRideResult_Think (0x7D at first), as GmGlobalBlock2D8.timer */
    /* 0x10 */ s8 row[4];  /* board row of port i */
    /* 0x14 */ s8 p_kind[4]; /* GmGlobal.ply_desc[i].p_kind (4: skipped) */
    /* 0x18 */ s8 placement[4]; /* plGetStadiumRacePlacement (AirRideResult_MinorLoad tests it with extsb.) */
    /* 0x1C */ s8 order[4]; /* port per rank, -1 = none */
    /* 0x20 */ s32 time[4]; /* plGetStadiumRaceTime (frames) */
    /* 0x30 */ s32 lap[4]; /* GmRaceResult.lap[i] (its only writer copies gmGetRaceResultLap(i)) */
    /* 0x40 */ f32 distance[4]; /* plGetStadiumDistance */
    /* 0x50 */ s8 finished[4];  /* gmGetRaceResultFinished(i) = race_result.finished[i] */
    /* 0x54 */ s8 show[4];              /* per port: mnSetResult4BoardTime / Dist's show (0: the board prints dashes); 1 from AirRideResult_MinorLoad */
    /* 0x58 */ s8 board;   /* which board draws it: 1 AirRideResult_InitResult, 2 AirRideResult_InitResult2, 4 AirRideResult_InitResult4 (AirRideResult_MinorExit picks the exit by it) */
    /* 0x59 */ s8 fade_from_white;      /* 1: the result screen comes in from white (lbfade_FadeInFromWhite, AirRideResult_MinorLoad) and takes input 0x19 frames later */
    u8 pad5A[0x5C - 0x5A];
} GmAirRideResult; /* size 0x5C */

/* gm+0x484: the Stadium select list (gmstadiumselect.c; StadiumSelect_InitSelectData clears its 0x128 bytes).
 * StadiumSelect_BuildList lists the unlocked stadium kinds (0..0x17; gmIsStadiumOpen, or unlocked now through
 * ClearChecker category 2), StadiumSelect_Think moves sel / scroll over them and stores the chosen entry's kind as
 * stadium.kind (StadiumSelect_GetStadiumKind).  gmGetStadiumSel returns it. */
typedef struct GmStadiumSelEntry {
    /* 0x0 */ s8 kind;  /* the stadium as its index in var_StadiumSelect_KindTable, -1 = none */
    u8 pad1[3];
    /* 0x4 */ s32 var_listed;               /* 1 for every listed kind (StadiumSelect_BuildList) */
    /* 0x8 */ s32 is_new; /* 1: gmIsStadiumNew's new-unlock flag is set (or the kind was unlocked just now, gmSetStadiumNew(kind, 1)); drawn highlighted (StadiumSelect_SetSelstadiumRows's mask) */
} GmStadiumSelEntry;

typedef struct GmStadiumSel {
    /* 0x0 */ s8 wrap_timer; /* frames into the wrap-around */
    /* 0x1 */ s8 loading_leave; /* 1 = the screen was entered through the MnLoading screen: its setup plays MnLoading_CreateLeaveAnim and the think waits 0x1E frames first (StadiumSelect_SetLoadingLeave / ClearLoadingLeave; 10 frames otherwise) */
    /* 0x2 */ s8 wrap;   /* up at the first entry: 1, down at the last: 2; after 8 frames sel jumps to the last / first entry */
    /* 0x3 */ s8 scroll; /* the selected entry's row on screen (0..7) */
    /* 0x4 */ s8 sel;    /* the selected entry */
    /* 0x5 */ s8 count;  /* listed entries */
    /* 0x6 */ s8 cur;    /* the selected entry's kind */
    u8 pad7;
    /* 0x8 */ GmStadiumSelEntry entries[24];
} GmStadiumSel; /* size 0x128 */

/* gm+0x5AC: the Stadium state, 0x218 bytes.  round counts the rounds played (gmAdvanceStadiumRound bumps it, rules 9 /
 * 11 end after 2; gmInitStadiumState clears it and the scores).  Per port the results of the last two rounds:
 * Game_Think shifts [0] into [1] and stores the new one from race (score / dist / cal); Game_MinorExit sums the scores
 * (rule 9) or keeps the better distance and its time (rule 11); ifCreateTargetFlightPointsTotalElement / ifCreateLapPt
 * draw them. */
typedef struct GmStadiumState {
    u8 pad0;
    /* 0x01 */ s8 kind;  /* gmGetCurrentStadiumKind (ref decomp GmMainData._5AD) */
    u8 pad2;
    /* 0x03 */ s8 round; /* gmGetStadiumRound */
    /* 0x04 */ s8 var_stat_ofs;    /* gmInitStadiumState: -2 unless gmGetCurrentCityMode(); gmInitDededeStats subtracts it from every stat */
    u8 pad5[0x8 - 0x5];
    /* 0x08 */ s32 score[5][2];
    /* 0x30 */ f32 dist[5][2];
    /* 0x58 */ f32 dedede_hp_start; /* vs-Dedede: King Dedede's (port 4) machine HP at the start (MachineGObj_GetHp at the vs-Dedede setup); the vs-Dedede CPU boost divides his HP by it */
    /* 0x5C */ f32 player_hp_start; /* ... the other players' machine HP summed at the start; the players' HP is divided by it */
    /* 0x60 */ f32 hp_ratio_gap; /* ... Dedede's HP ratio minus the players' (the vs-Dedede CPU boost; 0 at the start); read by the CPU through its getter */
    /* 0x64 */ PlBlk24 stats; /* port 4's stats (plGetAllStats, gmInitDededeStats); gmUpdateDededeCheat hands a copy to plSetStatBonus */
    /* 0x88 */ OSCalendarTime cal[5][2];
} GmStadiumState; /* size 0x218 */

/* gm+0xBC4: the standings of the last race, 0x100 bytes: storeRaceResults in Game_MinorExit copies them from
 * GmRaceState (four ports); the plGetStadium* getters and the result boards read them. */
typedef struct GmRaceResult {
    /* 0x00 */ s32 play_time; /* gmGetPlayTime() at storeRaceResults (Game_MinorExit), frames */
    /* 0x04 */ s8 rank[4]; /* plGetStadiumRacePlacement */
    /* 0x08 */ s8 goal[4];
    /* 0x0C */ s32 time[4]; /* plGetStadiumRaceTime */
    /* 0x1C */ s32 best_lap[4]; /* race.best_lap (Game_MinorExit) */
    /* 0x2C */ s32 lap[4]; /* race.lap (Game_MinorExit); gmGetRaceResultLap */
    /* 0x3C */ s8 finished[4]; /* gmGetRaceResultFinished */
    /* 0x40 */ s32 score[4]; /* plGetStadiumPoints */
    /* 0x50 */ f32 dist[4]; /* plGetStadiumDistance */
    /* 0x60 */ OSCalendarTime cal[4];
} GmRaceResult; /* size 0x100 */

/* gm+0x2B8: a 0x20-byte per-port block shaped like the head of GmAirRideResult: TopRideResult_MinorLoad sets it up
 * (timer 0x5F, kind / p_kind / rank per port), TopRideResult_Think steps it (ports in active join / quit: joined bit i,
 * state[i], timer[i]). */
typedef struct GmGlobalBlock2B8 {
    /* 0x00 */ u8 active; /* bit i: port i's player is human (TopRideResult_MinorLoad) */
    /* 0x01 */ u8 joined; /* bit i: port i joined (TopRideResult_Think) */
    /* 0x02 */ s8 delay;
    /* 0x03 */ s8 state[4];
    u8 pad7;
    /* 0x08 */ s16 timer[4];
    /* 0x10 */ s8 kind[4]; /* 0 / 1 / 2 (TopRideResult_MinorLoad) */
    /* 0x14 */ s8 placement[4]; /* the Top Ride finishing place (gmGetTopRideResultRank): 0 counts
                                         * a win (win_count), rank counts the ports placed ahead (as
                                         * GmAirRideResult.placement) */
    /* 0x18 */ s8 rank[4];
    /* 0x1C */ s8 fade_from_white;      /* as GmAirRideResult.fade_from_white (TopRideResult_MinorLoad / _Think) */
    u8 pad1D[0x20 - 0x1D];
} GmGlobalBlock2B8; /* size 0x20 */

/* gm+0x2D8: the 0x5C-byte block of the result screen (ResultScreen_MinorLoad fills it, ResultScreen_Think / gmresultscreen.c
 * draw it).  Same layout as GmAirRideResult except that 0x30 is the f32 distance and 0x40 the s32 points here. */
typedef struct GmGlobalBlock2D8 {
    /* 0x00 */ u8 human_mask; /* bit i = port i's player is human (ResultScreen_MinorLoad: ply_desc[i].p_kind == 0) */
    /* 0x01 */ u8 ready_mask; /* the humans who pressed Start (B takes it back); == human_mask starts exit_timer
                               * (ResultScreen_Think) */
    /* 0x02 */ s8 exit_timer; /* 20 once everyone is ready; the screen exits when it counts down to 0 (ResultScreen_Think) */
    /* 0x03 */ s8 state[4]; /* per port, as GmGlobalBlock2B8.state: 0 at first, 2 after Start, 1 after B took it back (ResultScreen_Think) */
    u8 pad7;
    /* 0x08 */ s16 timer[4]; /* per port, as GmGlobalBlock2B8.timer: ResultScreen_Think counts it down (0xE1 or 0x87 at first, 10 after Start, 0x82 after B) */
    /* 0x10 */ s8 row[4]; /* the board row port i's results take (ResultScreen_InitResultBoardCt /
                           * ResultScreen_InitResultBoard2Ct / ResultScreen_InitResultBoard4Ct), the index
                           * ResultScreen_Think hands the menu helpers */
    /* 0x14 */ s8 p_kind[4]; /* ply_desc[i].p_kind (ResultScreen_MinorLoad); as GmAirRideResult.p_kind */
    /* 0x18 */ s8 placement[4]; /* plGetStadiumRacePlacement (ResultScreen_MinorLoad) */
    /* 0x1C */ s8 order[4]; /* port per finishing place, -1 = none (ResultScreen_SortPorts), as GmAirRideResult.order */
    /* 0x20 */ s32 time[4]; /* plGetStadiumRaceTime (frames; ResultScreen_MinorLoad) */
    /* 0x30 */ f32 distance[4]; /* plGetStadiumDistance, clamped to >= 0 (ResultScreen_MinorLoad) */
    /* 0x40 */ s32 points[4]; /* plGetStadiumPoints (ResultScreen_MinorLoad) */
    /* 0x50 */ s8 finished[4]; /* gmGetRaceResultFinished(i) = race_result.finished[i] (ResultScreen_MinorLoad) */
    /* 0x54 */ s8 win_count[4]; /* per port: the win count the result board shows (gmresultscreen.c: city.win_count
                                         * or stadium_win_count after this round, 0 with one player;
                                         * ResultScreen_SetResultBoardCtWinCount) */
    /* 0x58 */ s8 board; /* the board layout drawn, 1 / 2 / 4 (ResultScreen_InitResultBoardCt /
                          * ResultScreen_InitResultBoard2Ct / ResultScreen_InitResultBoard4Ct, picked by the human
                          * count; as GmAirRideResult.board) */
    /* 0x59 */ s8 fade_from_white;      /* as GmAirRideResult.fade_from_white (ResultScreen_MinorLoad / _Think) */
    u8 pad5A[0x5C - 0x5A];
} GmGlobalBlock2D8; /* size 0x5C */

/* The head of one clear checker type's block (gmGetClearcheckerTypeP(type): gm+0xD68 / 0xE80 / 0xFA8), 0xF4 bytes:
 * order[] / flags[] per box (0x78 boxes; gmclearchecker.c, the clear checker menu in mnclearchecker.c). */
typedef struct GmClearcheckerType {
    /* 0x00 */ u8 complete; /* all 0x78 boxes are cleared: set by mnclearchecker_RevealNextEligibleTileAndRefreshGrid (n >= 0x78, then the clearchecker.complete scene) and the debug unlock gmSetAllClearcheckerFlags; the grid shows the gold model while set */
    /* 0x01 */ u8 ending_unlocked : 4;  /* set with the 100th box: the mode's ending scene is due */
    /* 0x01 */ u8 ending_shown : 4;     /* the ending scene has been started for it */
    /* 0x02 */ u8 cursor_num;       /* the menu cursor stays below it */
    /* 0x03 */ u8 mark_num; /* purple marks shown (at most 5); the first cursor_num are usable */
    /* 0x04 */ u8 order[0x78];
    /* 0x7C */ u8 flags[0x78]; /* bit 0: met, not revealed yet (ClearChecker_SetNewUnlock), 1: cleared with a purple mark, 2: cleared, 3: unlocked (ClearChecker_CheckUnlocked), 4: beside a cleared box (markNeighbors) */
} GmClearcheckerType; /* size 0xF4 */

/* GMGLOBAL-STRUCT begin */
/* gm+0x354: the Air Ride settings, a 0x20-byte block (mode = gmGetAirRideMode) zeroed and defaulted by gmInitSettings
 * (time_limit = 120, mode = loser_port = -1, bits 1/0/1/1); getters gmGetAirRideRule (rule),
 * gmSetAirRideUraBGMPads/gmGetAirRideUraBGMPads (ura_bgm_pads), gmAddAirRideWin/gmGetAirRideWinCount (win_count[],
 * counted to
 * 99). */
typedef struct GmSettings354 {
    /* 0x00 */ s8 rule; /* AirRide_CopySettingsToGame copies it into GmGlobal.options.rule; the Air Ride settings menu offers 0 / 1 (s8, AirRideSettings_LoadValues lbz+extsb) */
    u8 pad1;
    /* 0x02 */ s16 laps; /* the lap count for rule 0 (0..99 in the settings menu): AirRide_CopySettingsToGame copies it
                          * into GmGlobal.options.laps, which Game_MinorLoad divides by 3 for rule 0 as it divides the time
                          * limit for rule 1 (s16, lha) */
    /* 0x04 */ s16 time_limit; /* seconds (120 by default): AirRide_CopySettingsToGame copies it into GmGlobal.options.time_limit; the settings menu edits it in minutes */
    /* 0x06 */ u8 boost : 2; /* -> GmGlobal.options.boost (AirRide_CopySettingsToGame); the settings menu's boost row 0 / 1 / 2 = SisSelrule.dat 15 / 16 / 17 "Your machine's speed is not affected by place!" / "... grows as you fall behind!" / "... grows greatly as you fall behind!" */
    /* 0x06 */ u8 hitpoint : 1; /* -> GmGlobal.options.hitpoint; menu row 0 / 1 = SisSelrule 13 "If you take damage, your speed will drop slightly." / 14 "Damage drops your HP. Lose it all and retire!" */
    /* 0x06 */ u8 enemy_req : 1; /* -> GmGlobal.options.enemy_req; 1 = SisSelrule 19 "Enemy characters appear! ...", 0 = 20 "Enjoy the race without any enemies!" */
    /* 0x06 */ u8 game_tempo : 2; /* 1 normal, 2 slow (as GmCitySettings.game_tempo); AirRide_CopySettingsToGame copies it to GmGlobal.options.game_tempo, AirRideSettings_StoreValues stores the menu choice (1 -> 2) */
    /* 0x06 */ u8 x6_03 : 2;
    /* 0x07 */ u8 x7;
    /* 0x08 */ s8 from_debug_menu; /* 1 only from the debug-menu starts (dbRaceNormalMenuCallback / dbRaceNormalStart):
                                  * AirRide_CopySettingsToGame then keeps their rule / laps / time; initRumble then
                                  * leaves the menu rumble settings alone */
    /* 0x09 */ s8 mode;      /* Air Ride mode (gmGetAirRideMode; gmSetAirRideMode sets it, keeping the old one in prev_mode) */
    /* 0x0A */ s8 prev_mode;
    /* 0x0B */ s8 menu_port; /* the port that chose the Air Ride mode in the main menu (gmSetAirRideMenuPort: MainMenu,
                         * gmlanmenu); the course select (AirRideSelect_Init) gives that pad control (ctrl_port = it +
                         * 1) outside mode 0, the CSS passes it on */
    /* 0x0C */ s8 step; /* the Air Ride major's minor-scene step (s8, lbz + extsb): AirRide_MajorExit (hoshi
                      * MinorExit_AirRideMachineSelect) switches on it and sets the next (as GmCitySettings.step) */
    /* 0x0D */ s8 prev_step; /* the step AirRide_MajorExit last ran (-1 from AirRide_MajorEnter) */
    /* 0x0E */ s8 course_select; /* the settings menu's option-kind-6 row (gmSet / gmGetAirRideCourseSelect): 0 / 1 / 2 =
                            * SisSelrule 23 "Anyone can select the first course!" / 24 "The course for each race is
                            * decided randomly!" / 25 "The loser of the previous race selects the course!";
                            * gmIsAirRideCourseSelectOn / AirRide_MajorExit test 1 (s8, cmpwi) */
    /* 0x0F */ s8 loser_port; /* course_select 2: the last-placed human of the previous race (gmSetAirRideLoserPort), who gets the course select; -1 otherwise */
    /* 0x10 */ s8 var_selected_stage;   /* the course select's stage_kind, -1 = none chosen */
    /* 0x11 */ s8 var_new_record;           /* the race stored a course record: gmUpdateAirRideRecords's result (it sets GmTimeRecord14.new_record), then forced to 1; AirRide_MajorExit then clears it and goes to minor 0x23 */
    /* 0x12 */ s8 win_count[6]; /* per player: Air Ride races a human won (AirRideResult_MinorLoad: placement 0
                                         * -> gmAddAirRideWin, counted to 99); gmGetAirRideWinCount returns it
                                         * (gmairrideresult.c) (as GmSettings374.win_count) */
    /* 0x18 */ s32 ura_bgm_pads; /* the pads holding X / Y (button 0xC00, 20 pads) when the course was chosen
                            * (gmSetAirRideUraBGMPads); CSS_airRide_UpdateUraBGM sets gmSetAlwaysUraBGM(1) when every
                            * human entry is among them */
    /* 0x1C */ s8 var_exit_after_unlocks;   /* new unlocks were found (ClearChecker_CheckForNewUnlocks): the mode is left for the menu once their screen ends */
    u8 pad1D[0x20 - 0x1D];
} GmSettings354; /* size 0x20 */

/* gm+0x374: the Top Ride settings, a 0x20-byte block (between the Air Ride (0x354) and City Trial (0x394) blocks; the
 * Top Ride settings menu (top_ride_menu, gmtopridesettings.c) loads and stores it; gmEraseTopRideChecklist resets item_kind /
 * yakumono / camera_angle after ClearChecker_ShuffleRewardSlots(1 = GMMODE_TOPRIDE)); bytes 0x0..0xC have one
 * getter/setter pair each (gmGetTopRideCourse.. gmSetTopRideUnlockedItems), win_count[] counts to 99
 * (gmAddTopRideWin). */
typedef struct GmSettings374 {
    /* 0x00 */ s8 course; /* the Top Ride course: the course select / TopRide_RandomStageSelect /
                                         * TopRideSelect_PickRandomCourse store it (gmSetTopRideCourse),
                                         * gmInitTopRideRaceInfo copies it into the race (top_course) and its default
                                         * lap count, the lobbies pass it to MnLoading_CreateLeaveAnim (karchipelago
                                         * docs topride_selected_course, GameData 0x374) */
    /* 0x01 */ s8 laps; /* 0 = the course\'s default: gmInitTopRideRaceInfo copies it into the race (top_lap_num;
                         * CourseBgDesc_GetLapNum when <= 0), the lobby (CSS_topRide_Init) shows
                         * gmGetTopRideCourseLaps\'s default for 0; the settings menu (top_ride_menu) edits it */
    /* 0x02 */ s8 item_amount; /* RaceInfo.itemAmount (gmInitTopRideRaceInfo -> top_item_amount): 3 none, 2 few, 0
                                * normal, 1 many; TopRideSettings_LoadValues shows them as menu entries 0..3 in that
                                * order */
    /* 0x03 */ s8 item_kind; /* RaceInfo.itemKind (gmInitTopRideRaceInfo -> top_item_kind; 0 outside mode 0): the debug
                              * rule menu's アイテム種別 0 通常 / 1 隠し / 2 攻撃; TopRideSettings_LoadValues / _StoreValues
                              * (top_ride_menu.item_kind) */
    /* 0x04 */ s8 yakumono; /* RaceInfo.yakumono (-> top_yakumono; 1 outside mode 0): やくもの 0 なし / 1 通常 / 2 激しい; the
                             * settings menu's top_ride_menu.yakumono */
    /* 0x05 */ s8 boost_mode; /* RaceInfo.boostMode (gmInitTopRideRaceInfo -> top_boost_mode): 1 normal, 2 strong catch-up boost, else none */
    /* 0x06 */ s8 camera_kind; /* RaceInfo.cameraKind (-> top_camera_kind; 0 outside mode 0): カメラ種別 0 通常 / 1 固定; the
                                * settings menu's on / off row top_ride_menu.camera_kind, the lobby shows it
                                * (CSS_topRide_Init) */
    /* 0x07 */ s8 camera_angle; /* RaceInfo.cameraAngle (-> top_camera_angle; 0 outside mode 0): カメラ角度 0 通常 / 1 斜め / 2
                                 * 横; the settings menu's top_ride_menu.camera_angle */
    /* 0x08 */ s8 game_tempo; /* 1 normal, 2 slow (as GmSettings354.game_tempo; TopRideSettings_StoreValues stores 1 /
                               * 2): gmInitTopRideRaceInfo -> RaceInfo.gameTempo, which Race2D_MinorLoad turns into the
                               * pad-alarm period (x1.5 for 2) */
    /* 0x09 */ s8 ura_bgm; /* the course\'s ura BGM (gmSetAlwaysUraBGM, stGetCurrentUraBgmId): the Top Ride lobby
                            * (CSS_topRide_Think) sets it when the course's reward is unlocked and every human holds X /
                            * Y (or 1 in 6 at random); gmInitTopRideRaceInfo -> top_ura_bgm (RaceInfo.altBgm:
                            * CourseFactory_GetBgmAlt) */
    /* 0x0A..0x0C: RaceInfo.piyorinOn / dareyanenOn / lanternOn (gmInitTopRideRaceInfo, every mode): the item kinds 20 /
     * 18 / 15 the ItemMgr ctor leaves out of the default set while 0; the Top Ride lobby sets them from the Top Ride
     * checklist rewards 8 / 9 / 10 (ClearChecker_CheckUnlocked(1, ..)), or all 1 while all_colors
     * (gmSetTopRideUnlockedItems) */
    /* 0x0A */ u8 piyorin_on;
    /* 0x0B */ u8 dareyanen_on;
    /* 0x0C */ u8 lantern_on;
    /* 0x0D */ s8 mode;      /* Top Ride mode (gmGetTopRideMode returns it, gmSetTopRideMode sets it keeping the old one
                            * in prev_mode; as GmSettings354.mode / GmCitySettings.mode; karchipelago docs
                            * TopRide_GetMode = GameData 0x381) */
    /* 0x0E */ s8 prev_mode;
    /* 0x0F */ s8 menu_port; /* as GmSettings354.menu_port (gmSetTopRideMenuPort; TopRideSelect_MinorLoad, CSS_topRide_MinorLoad) */
    /* 0x10 */ s8 step; /* the Top Ride major's minor-scene step: TopRide_MajorExit switches on it and sets the next */
    /* 0x11 */ s8 prev_step; /* the step TopRide_MajorExit last ran (-1 from TopRide_MajorEnter) */
    /* 0x12 */ s8 course_select; /* as GmSettings354.course_select (gmSet / gmGetTopRideCourseSelect; SisSelrule 40 / 41 / 42) */
    /* 0x13 */ s8 loser_port; /* as GmSettings354.loser_port (gmSet / gmGetTopRideLoserPort) */
    /* 0x14 */ s8 course_laps; /* the chosen course\'s own lap count (TopRideSelect_Think: course_laps[cursor], -1 for
                           * random); the lobby (CSS_topRide_Init) shows it while laps is 0 (gmGetTopRideCourseLaps)
                           * */
    /* 0x15 */ s8 var_new_record;           /* as GmSettings354.var_new_record: gmUpdateTopRideRecords's result, then 1 */
    /* 0x16 */ s8 win_count[4]; /* per player: Top Ride races a human won (TopRideResult_MinorLoad: rank 0 ->
                                         * gmAddTopRideWin, counted to 99; gmGetTopRideWinCount returns it for the
                                         * result panel) */
    /* 0x1A */ u16 ura_bgm_pads; /* as GmSettings354.ura_bgm_pads (TopRideSelect_Think); the lobby (CSS_topRide_Think) sets
                            * ura_bgm when every human pad is among them */
    /* 0x1C */ s8 var_exit_after_unlocks;   /* as GmSettings354.var_exit_after_unlocks */
    u8 pad1D[0x20 - 0x1D];
} GmSettings374; /* size 0x20 */

/* gm+0x394: the City Trial settings, 0xF0 bytes zeroed and defaulted by gmInitSettings (timer 300, bits 1/1,
 * mode = recent_stadiums[] = -1, win_count[] / stadium_win_count[] = 0). */
typedef struct GmCitySettings {
    /* 0x00 */ s16 timer;           /* gmGetCityTimer; 300 by default */
    /* 0x02 */ s8 menu_stadium_sel; /* gmGetMenuStadiumSelection: the chosen stadium group + 1 (0: none) */
    /* 0x03 */ u8 game_tempo : 2; /* hoshi GameData 0x397 game_tempo, 1 normal / 2 slow (gmInitSettings defaults it to 1); gmInitCityOptions copies it to GmGlobal.options.game_tempo */
    /* 0x03 */ u8 events_enable : 1; /* hoshi GameData 0x397 events_enable: the City Trial settings menu's events row
                                      * (CitySettings_StoreValues / _LoadValues, city_menu.events_off == 0 = on); 1 by
                                      * default; gmInitCityOptions copies it to GmGlobal.options.is_enable_events for City
                                      * Trial */
    /* 0x03 */ u8 x3_1F : 5;
    /* 0x04 */ s8 from_debug_menu; /* 1 only from the debug-menu starts (dbRaceCitytrialMenuCallback /
                                  * dbRaceStadiumMenuCallback / dbRaceCitytrialStart / dbRaceStadiumStart): the city
                                  * load keeps their picks, CityTrial_MajorEnter / gmInitCityOptions / initRumble
                                  * skip the defaults */
    /* 0x05 */ s8 mode;      /* City Trial mode (CityTrial_GetCityMode, gmGetCityMode; gmSetCityMode keeps the old one in prev_mode) */
    /* 0x06 */ s8 prev_mode;
    /* 0x07 */ s8 step; /* the City Trial major's minor-scene step: CityTrial_MajorEnter / CityTrial_SelectFirstMinor pick the
                       * first one, CityTrial_MajorExit switches on it and sets the next with gmSetNextMinor */
    /* 0x08 */ s8 prev_step; /* the step CityTrial_MajorExit last ran (-1 from CityTrial_MajorEnter) */
    u8 pad9[0xC - 0x9];
    /* 0x0C */ PlBlk24 stats[5]; /* per player: plGetAllStats fills them (CityTrial_MajorExit), the ACT setting load
                                  * presets them by mode (CityTrial_Init); gmCreateRacePlayer copies stats[player] (0..4) */
    /* 0xC0 */ s8 is_bike[5];      /* per port (+ one): the census indexes both arrays by port and gmInitDededePlayer stores [4];
                                   * the GmGlobalEntryAC8.is_bike / machine_kind pair (gmInitDededePlayer copies them, gmCreateRacePlayer passes
                                   * them to plSetIsBike / plSetMachineKind) */
    /* 0xC5 */ s8 machine_kind[5];
    /* 0xCA */ s8 recent_stadiums[4]; /* the last four stadiums the random pick chose, newest first (gmSelectRandomStadium
                                * skips them and shifts its pick in; -1 = none, gmInitSettings) */
    /* 0xCE */ s8 var_new_record;           /* as GmSettings354.var_new_record (GmStadiumRecord) */
    /* 0xCF */ u8 win_count[4]; /* per player: City Trial stadiums a human won (gmresultscreen.c: placement 0 ->
                                         * gmAddCityWin, counted to 99; gmGetCityWinCount returns it for
                                         * GmGlobalBlock2D8.win_count) */
    /* 0xD3 */ u8 stadium_win_count[4]; /* per player: the same in the Stadium-only mode (city mode 1: gmAddStadiumWin / gmGetStadiumWinCount) */
    u8 padD7;
    /* 0xD8 */ f32 cpu_stat_pool[5];          /* per player (CityTrial_GrowCpuStats: drained by a random share of a config rate) */
    /* 0xEC */ s8 var_exit_after_unlocks;   /* as GmSettings354.var_exit_after_unlocks */
    u8 padED[0xF0 - 0xED];
} GmCitySettings; /* size 0xF0 */

/* gm+0x5C: the Air Ride settings menu, 0x12 bytes (AirRideSettings_InitSelectData clears it with memset(.., 0x12);
 * AirRideSettings_LoadValues loads it from GmSettings354, AirRideSettings_StoreValues stores it back: rule -> rule,
 * laps -> laps, time_limit_minutes * 60 -> time_limit, the option bits -> the bits at 0x6). */
typedef struct GmGlobalBlock5C {
    /* 0x00 */ s8 row;          /* cursor row */
    /* 0x01 */ s8 column[2];       /* cursor column per row (column[row]) */
    u8 pad3;
    /* 0x04 */ s16 wait;       /* frames the menu still ignores input (set to 5 on a row change) */
    /* 0x06 */ s8 rule;        /* GmSettings354.rule: 0 edits laps (0..99), 1 edits time_limit_minutes (1..99) */
    u8 pad7;
    /* 0x08 */ s16 laps;       /* GmSettings354.laps */
    /* 0x0A */ s16 time_limit_minutes; /* GmSettings354.time_limit / 60 */
    /* 0x0C */ u8 boost : 2; /* GmSettings354.boost (SisSelrule 15 / 16 / 17) */
    /* 0x0C */ u8 hitpoint : 1; /* GmSettings354.hitpoint (SisSelrule 13 / 14) */
    /* 0x0C */ u8 enemy_off : 1; /* the menu choice: 0 = SisSelrule 19 "Enemy characters appear!", 1 = 20 "... without any enemies!" (GmSettings354.enemy_req = !it) */
    /* 0x0C */ u8 game_tempo : 2; /* the menu choice, 0 normal / 1 slow (AirRideSettings_LoadValues / StoreValues map it to GmSettings354.game_tempo 1 / 2) */
    /* 0x0C */ u8 course_select : 2; /* GmSettings354.course_select (SisSelrule 23 / 24 / 25; choice 2 is hidden while linked) */
    /* 0x0D */ s8 delay;       /* frames (8) before a wrapped-around value of laps / time_limit_minutes is applied (as GmGlobalBlockBC.delay) */
    /* 0x0E */ s16 pending;    /* that value, -1 = none */
    /* 0x10 */ s8 linked;               /* lbNetIsLinked() at the load (AirRideSettings_MinorLoad): the course row's last option is left out */
    /* 0x11 */ s8 loading_leave;        /* as GmStadiumSel.loading_leave: 1 = the think waits 30 frames first (gmIsBeforeMinorFrame), else 5; the mode's step machine clears it before each entry like the other screens' ClearLoadingLeave, nothing sets it */
} GmGlobalBlock5C; /* size 0x12 */

/* gm+0x6E: the Top Ride settings menu, a 0x4E-byte block (it edits the gm+0x374 Top Ride settings and gates rows with
 * ClearChecker_CheckUnlocked(1 = GMMODE_TOPRIDE, ..); it sits between the Air Ride (0x5C) and City Trial (0xBC) menu
 * blocks, as minor 4 sits between hoshi's MNRKIND_AIRRIDESETINGS and MNRKIND_CITYSETTINGS): a page index, a cursor per
 * page, per-page [2][5] option kinds and counts and a [2][5][4] option table; then a word and eight 2-bit settings. */
typedef struct GmGlobalBlock6E {
    /* 0x00 */ s8 page;          /* current page (indexes the [2] arrays) */
    /* 0x01 */ s8 cursor[2];       /* cursor per page */
    /* 0x03 */ s8 choice;        /* the highlighted choice of the current row (index into choices, < choice_num) */
    /* 0x04 */ s16 wait;          /* frames the menu still ignores input (set to 5 on a page change) */
    /* 0x06 */ s8 option_num[2];       /* option count per page */
    /* 0x08 */ s8 option_kind[2][5];    /* option kind per page and row */
    /* 0x12 */ s8 choice_num[2][5];  /* entries in choices per page and row (TopRideSettings_InitOptions) */
    /* 0x1C */ s8 choices[2][5][4]; /* per page and row: the choice table entries (TopRideSettings_ChoiceTable indices) */
    /* 0x44 */ s16 laps;          /* gmGetTopRideLaps / gmSetTopRideLaps (0 = the description for no lap limit) */
    /* 0x46 */ u8 item_amount : 2; /* the menu choice for gmGetTopRideItemAmount 0/1/2/3 -> 2/3/1/0 */
    /* 0x46 */ u8 boost_mode : 2;  /* gmGetTopRideBoostMode */
    /* 0x46 */ u8 camera_kind : 2; /* GmSettings374.camera_kind: SisSelrule 35 "The camera zooms in based on your movements." / 36 "The camera is fixed and doesn't zoom." */
    /* 0x46 */ u8 game_tempo : 2;  /* 1 when gmGetTopRideGameTempo is 2 (as GmGlobalBlockBC.game_tempo) */
    /* 0x47 */ u8 course_select : 2; /* GmSettings374.course_select (option kind 6; SisSelrule 40 / 41 / 42) */
    /* 0x47 */ u8 camera_angle : 2; /* GmSettings374.camera_angle: SisSelrule 43 "A top-down camera angle." / 44 "A diagonal ..." / 45 "A side-view ..." */
    /* 0x47 */ u8 yakumono : 2; /* GmSettings374.yakumono: SisSelrule 46 "Turn features off ..." / 47 "A few features ..." / 48 "A lot of features ..." */
    /* 0x47 */ u8 item_kind : 2; /* the menu choice for GmSettings374.item_kind 0 / 2 / 1: SisSelrule 49 "All items will appear." / 50 "Items that help you attack rivals will appear." / 51 "Items appear as question marks! ..." */
    /* 0x48 */ s8 delay;         /* frames (8) before a wrapped-around value of laps is applied (as GmGlobalBlockBC.delay) */
    u8 pad49;
    /* 0x4A */ s16 pending;       /* that value, -1 = none */
    /* 0x4C */ s8 loading_leave;        /* as GmGlobalBlock5C.loading_leave */
    u8 pad4D;
} GmGlobalBlock6E; /* size 0x4E */

/* gm+0xBC: the City Trial setup menu block, 0x18 bytes (CitySettings_InitSelectData clears it with memset(.., 0x18)).
 * */
typedef struct GmGlobalBlockBC {
    /* 0x00 */ s8 cursor;                /* CitySettings_Think: the item, < CitySettings_ItemNum[page] */
    /* 0x01 */ s8 page; /* the item page: indexes CitySettings_ItemNum / ItemKind / OptionNum with cursor (one page; CitySettings_InitSelectData sets 0) */
    /* 0x02 */ s16 wait;                 /* frames the settings menu still ignores input */
    /* 0x04 */ s16 timer_minutes;         /* CitySettings_LoadValues: the City Trial timer in minutes (city.timer / 60) */
    /* 0x06 */ s8 stadium_index; /* the chosen entry of stadium_groups (CitySettings_LoadValues starts on
                                         * city.menu_stadium_sel's; CitySettings_MinorExit stores
                                         * stadium_groups[stadium_index] back into it) */
    /* 0x07 */ u8 game_tempo : 2; /* the menu choice, 0 normal / 1 slow (CitySettings_LoadValues / MinorExit map it to GmCitySettings.game_tempo 1 / 2) */
    /* 0x07 */ u8 events_off : 1; /* the menu choice: 0 = SisSelrule 57 "Crazy events will occur in the city!", 1 = 58 "No events will occur, ..." (GmCitySettings.events_enable = !it) */
    /* 0x07 */ u8 x7_1F : 5;
    /* 0x08 */ s8 stadium_groups[9]; /* the stadium choices: [0] = 0 (random), then every stadium group + 1 with an
                                         * unlocked stadium (CitySettings_LoadValues; -1 past stadium_num) */
    /* 0x11 */ s8 stadium_num;           /* CitySettings_LoadValues: the entries filled in stadium_groups */
    /* 0x12 */ s8 delay;                 /* frames (8) before a wrapped-around choice is applied */
    u8 pad13;
    /* 0x14 */ s16 pending;              /* that choice, -1 = none */
    /* 0x16 */ s8 loading_leave;        /* as GmGlobalBlock5C.loading_leave */
    u8 pad17;
} GmGlobalBlockBC; /* size 0x18 */

/* gm+0xD4: the Air Ride course select state, 0x22 bytes (AirRideSelect_InitSelectData clears it with memset(.., 0x22);
 * AirRideSelect_Init / AirRideSelect_Think (gmairrideselect.c) run it). */
typedef struct GmGlobalBlockD4 {
    /* 0x00 */ s8 ctrl_port;          /* the controlling pad + 1 (0: every pad) */
    /* 0x01 */ s8 mode;        /* gmGetAirRideMode() at init; 1 / 2: AirRideSelect_Think shows the entry's air_ride_records[0] / [1] time record */
    /* 0x02 */ s8 cursor;      /* the cursor: the entry (0..9, two rows of 5) */
    /* 0x03 */ s8 rule;                 /* gmGetAirRideRule() (AirRideSelect_Init) */
    /* 0x04 */ s16 var_rule_value;          /* the laps under rule 0 (0 = the stage's own), else the time limit in minutes */
    /* 0x06 */ s8 hitpoint;             /* gmGetAirRideHitpoint() */
    u8 pad7;
    /* 0x08 */ u16 random_mask; /* AirRideSelect_Think: bit n = entry n already picked by the random choice (HSD_Randi(9)); cleared when every selectable one is set and by a direct choice (as GmGlobalBlockF6.random_mask) */
    /* 0x0A */ u16 selectable_mask; /* bit j = entry j can be chosen (AirRideSelect_Init; AirRideSelect_Think plays the error noise for the others) */
    /* 0x0C */ s8 course[10];  /* per entry: the course (AirRideSelect_CourseTable[j]; 9 = random, 10 when AirRideSelect_CourseTable[j] == 8 is still locked) */
    /* 0x16 */ s8 stage_kind[10]; /* per entry: stGetLapNum of the course's stage (-1 for 9 / 10) */
    /* 0x20 */ s8 loading_leave; /* 1 = the screen was entered through the MnLoading screen: its setup plays MnLoading_CreateLeaveAnim and the think waits 0x1E frames first (AirRideSelect_SetLoadingLeave / ClearLoadingLeave; 0xC frames otherwise) */
    u8 pad21;
} GmGlobalBlockD4; /* size 0x22 */

/* gm+0xF6: the Top Ride course select state, 0x14 bytes (TopRideSelect_InitSelectData clears it with memset(.., 0x14);
 * TopRideSelect_MinorLoad / TopRideSelect_Think (gmtoprideselect.c) run it). */
typedef struct GmGlobalBlockF6 {
    /* 0x00 */ s8 ctrl_port;          /* the controlling pad + 1 (0: every pad) */
    /* 0x01 */ s8 mode;       /* gmGetTopRideMode() at init (as GmGlobalBlockD4.mode); 0 = race: B leaves, the lap count is shown */
    /* 0x02 */ s8 cursor;          /* the cursor; TopRideSelect_PickRandomCourse sets 7 (random) */
    u8 pad3;
    /* 0x04 */ s16 laps; /* gmGetTopRideLaps at init: shown instead of course_laps[cursor] when nonzero */
    /* 0x06 */ s8 camera_kind;          /* gmGetTopRideCameraKind() (TopRideSelect_MinorLoad), shown by the rule text */
    u8 pad7;
    /* 0x08 */ u16 random_mask; /* TopRideSelect_PickRandomCourse: bit r = course r already picked by the random choice (HSD_Randi(7)); cleared when all 7 are set and by a direct choice (TopRideSelect_Think) */
    /* 0x0A */ s8 loading_leave; /* TopRideSelect_SetLoadingLeave sets 1, TopRideSelect_ClearLoadingLeave clears; 1 = TopRideSelect_MinorLoad plays
                                * MnLoading_CreateLeaveAnim(2) and TopRideSelect_Think waits 0x1E frames instead of 0xC (as GmGlobalBlockD4.loading_leave) */
    /* 0x0B */ s8 course_laps[9]; /* per cursor slot: CourseBgDesc_GetLapNum of its course, -1 for random (id 8) */
} GmGlobalBlockF6; /* size 0x14 */

/* The record date of GmTimeRecord14 / GmTimeRecord10 / GmStadiumRecord: the race's OSCalendarTime sec..year with mon + 1
 * (gmUpdateAirRideRecords / gmUpdateTopRideRecords / gmUpdateStadiumRecord fill it).  SboardAirRide_UpdateRecords / SboardTopRide_UpdateRecords / SboardStadium_UpdateRecords copy it whole to
 * mnBestrapNumSetDate (which shows mon, mday, year, hour, min; year 0 = no record). */
typedef struct GmRecordDate {
    /* 0x00 */ s8 sec;
    /* 0x01 */ s8 min;
    /* 0x02 */ s8 hour;
    /* 0x03 */ s8 mday;
    /* 0x04 */ s8 mon;   /* OSCalendarTime.mon + 1 */
    u8 pad5;
    /* 0x06 */ s16 year;
} GmRecordDate;

/* gm+0x10BC (gmGetAirRideRecords returns it): the Air Ride time records, [2][9] x 0x14 (gmairrideselect.c reads valid / time;
 * gmClearAirRideRecords inits, gmUpdateAirRideRecords / gmGetAirRideRecord / SboardAirRide_UpdateRecords compare and
 * store).  the record body from gmUpdateAirRideRecords, which fills one from the player's GmGlobalEntryAC8 (rider_kind,
 * is_bike, machine_kind, color -> valid, is_bike, machine_kind, color), GmRaceResult.time and the race's OSCalendarTime
 * (mon + 1); gmClearAirRideRecords inits valid / is_bike / color = -1, machine_kind = 0x13.
 * SboardAirRide_UpdateRecords copies the date (GmRecordDate) whole. */
typedef struct GmTimeRecord14 {
    /* 0x00 */ s8 valid; /* -1 = empty; else, as GmStadiumRecord, the record holder's GmGlobalEntryAC8 rider_kind /
                          * is_bike / machine_kind / color (gmUpdateAirRideRecords copies the four bytes;
                          * gmClearAirRideRecords inits -1, -1, 0x13, -1; SboardAirRide_UpdateRecords shows the machine
                          * icon from is_bike / machine_kind and the colour digit) */
    /* 0x01 */ s8 is_bike;
    /* 0x02 */ s8 machine_kind;
    /* 0x03 */ s8 color;
    /* 0x04 */ s8 new_record;    /* set 1 by gmUpdateAirRideRecords when it stores the record (SboardAirRide_UpdateRecords then shows the extra mark; signed load) */
    u8 pad5[0x8 - 0x5];
    /* 0x08 */ s32 time;
    /* 0x0C */ GmRecordDate date;
} GmTimeRecord14;

/* gm+0x1224 (gmGetTopRideRecords returns it): the Top Ride time records, [2][8] x 0x10 (gmtoprideselect.c reads valid /
 * time).  the body from gmUpdateTopRideRecords (valid = gmGetTopRideMachine(i), color = gmGetTopRideColor(i), the date
 * as in GmTimeRecord14); gmClearTopRideRecords inits. */
typedef struct GmTimeRecord10 {
    /* 0x00 */ s8 valid; /* -1 = empty; else the holder's Top Ride machine (gmUpdateTopRideRecords: gmGetTopRideMachine) */
    /* 0x01 */ s8 color;    /* the holder's colour (gmUpdateTopRideRecords: gmGetTopRideColor; SboardTopRide_UpdateRecords shows it) */
    /* 0x02 */ s8 new_record;    /* set 1 when the record is stored (gmUpdateTopRideRecords; SboardTopRide_UpdateRecords loads it signed) */
    u8 pad3;
    /* 0x04 */ s32 time;
    /* 0x08 */ GmRecordDate date;
} GmTimeRecord10;

/* gm+0x1324: the City Trial stadium records, one 0x14-byte record per stadium kind (24; gmClearStadiumRecords inits
 * them with memset(.., 0x1E0)).  gmUpdateStadiumRecord stores the race's record at gmGetCurrentStadiumKind() * 0x14
 * when it beats or equals the old one: by a smaller s32 (rules 7 / 15 / 18), a larger s32 (9 / 13 / 14) or a larger f32
 * (8 / 11) value; SboardStadium_UpdateRecords reads them. */
typedef struct GmStadiumRecord {
    /* 0x00 */ s8 valid; /* -1 = empty; valid / is_bike / machine_kind / color = the player's GmGlobalEntryAC8 rider_kind, is_bike, machine_kind, color (init -1, -1, 0x13, -1) */
    /* 0x01 */ s8 is_bike;
    /* 0x02 */ s8 machine_kind;
    /* 0x03 */ s8 color;
    /* 0x04 */ s8 kind;  /* how value compares: 0 = time (s32, smaller wins), 1 = score (s32, larger), 2 = distance (f32, larger) */
    /* 0x05 */ s8 new_record;    /* set 1 when the record is stored (signed load in SboardStadium_UpdateRecords) */
    u8 pad6[0x8 - 0x6];
    /* 0x08 */ union {
        s32 i;
        f32 f;
    } value;
    /* 0x0C */ GmRecordDate date;
} GmStadiumRecord;

/* gm+0x1504 (0x80536EDC): a 0x14-byte block (gmGetSavedOptions returns it, gmInitSaveData clears it with one memset(..,
 * 0x14); gmGetRumble(i) reads rumble[i], i = player 0..3);
 * AirRide_CheckToPlayTutorialMovie..CityTrial_SetTutorialMovieShown read/write the tutorial counts. */
typedef struct GmGlobalBlock1504 {
    /* 0x0 */ s8 rumble[4];  /* saved rumble on/off per port (MainMenu_LoadSavedOptions loads GmMainMenu.rumble from it, MainMenu_OprumThink
                            * stores it back before the memory card save) */
    /* 0x4 */ f32 bgm_balance; /* saved GmMainMenu.bgm_balance (MainMenu_LoadSavedOptions / MainMenu_SoundTestThink) */
    /* 0x8 */ s8 tutorial_air;  /* times the mode's tutorial movie was played, counted up to 5 (AirRide_SetTutorialMovieShown / TopRide_SetTutorialMovieShown / */
    /* 0x9 */ s8 tutorial_top;  /* CityTrial_SetTutorialMovieShown); while < 5, AirRide_CheckToPlayTutorialMovie / TopRide_CheckToPlayTutorialMovie / CityTrial_CheckToPlayTutorialMovie (hoshi */
    /* 0xA */ s8 tutorial_city; /* map name) let MainMenu_OptionsThink leave without the loading screen */
    u8 padB;
    /* 0xC */ u32 stadium_open; /* bit = stadium kind (0..23) unlocked: gmIsStadiumOpen / gmSetStadiumOpen (unlock.stadium_open in a session); 0x221 by default (kinds 0, 5, 9) */
    /* 0x10 */ u32 stadium_new; /* bit = stadium kind unlocked but not yet played: gmIsStadiumNew / gmSetStadiumNew; StadiumSelect_BuildList highlights them */
} GmGlobalBlock1504; /* size 0x14 */

/* gm+0x30: the main menu state, 0x2C bytes (MainMenu_InitSelectData clears it with memset(.., 0x2C);
 * MainMenu_InitCursor resets the cursor; MainMenu_Think dispatches on page to the page procs MainMenu_SelectModeThink /
 * MainMenu_OptionsThink / MainMenu_OprumThink / MainMenu_SoundTestThink / MainMenu_OpmovThink / MainMenu_OpdelThink).
 * signs from the DOL census (extsb at every s8). */
typedef struct GmMainMenu {
    /* 0x00 */ s8 input_wait;          /* input delay frames (MainMenu_Think counts it down) */
    /* 0x01 */ s8 option_name; /* the chosen option's name texture: MainMenu_MenuOptionDesc[submenu][sel].option_name_tex_idx (0 at the main page) */
    /* 0x02 */ s8 menu_name;    /* the open submenu's name texture: MainMenu_MenuDesc[submenu].menu_name_tex_idx, passed to MainMenu_LeaveOprum (hoshi
                                 * menu.h MainMenuData 0x32 menu_name_tex_idx, MainMenu_AnimateOptions(depth, menu_name_tex_idx)) */
    /* 0x03 */ s8 page;          /* page (MainMenu_Think's switch) */
    /* 0x04 */ s8 main_cursor;   /* the main page's item (0..4; MainMenu_SelectModeThink moves it, MainMenu_InitCursor
                                 * clears it, MainMenu_SetCursorToLan sets 4); MainMenu_ModeButtonDesc /
                                 * MainMenu_MajorKindTable are indexed by it */
    /* 0x05 */ s8 cursor[2];       /* cursor per menu depth */
    /* 0x07 */ s8 depth;          /* menu depth */
    /* 0x08 */ s8 submenu;     /* the open submenu, row of MainMenu_MenuDesc / MainMenu_MenuOptionDesc /
                                 * var_mainMenuSubmenuChoices (MainMenu_ModeButtonDesc[main_cursor].submenu when a main
                                 * item opens; MainMenu_MenuOptionDesc[submenu][cursor].next on going one level
                                 * deeper) */
    /* 0x09 */ s8 major_kind;   /* the major to enter on leaving the menu: MainMenu_MajorKindTable[main_cursor] = 4 / 5 / 6 (Air Ride /
                                 * Top Ride / City Trial, set beside gmSetAirRideMode / gmSetTopRideMode / gmSetCityMode) or 3 for an
                                 * option scene; MainMenu_GetMajorKind returns it to gmSetNextMajor (hoshi MainMenuData 0x39 major_kind) */
    /* 0x0A */ s8 option_scene; /* the option scene entered when major_kind is 3:
                                 * var_mainMenuSubmenuChoices[submenu][sel][1] / MainMenu_OpmovSceneTable[sub_cursor]
                                 * (0xF..0x11 stop the song); MainMenu_MajorExit copies it (MainMenu_GetOptionScene) to
                                 * clearchecker_flag, the index of MainMenu_OptionSceneMinorTable's next minor */
    /* 0x0B */ s8 sub_cursor;  /* the cursor of the option pages (MainMenu_OpmovThink, MainMenu_OpdelThink,
                                 * MainMenu_SoundTestThink); MainMenu_OptionsThink sets 0 when it opens one */
    /* 0x0C */ s8 choice;       /* MainMenu_OpdelThink's yes / no dialog: the highlighted answer (0 runs the item; left / right) */
    /* 0x0D */ s8 confirm;      /* MainMenu_OpdelThink: the dialog step (0 = item list, 1 = asked, 2 = asked again for item 6) */
    /* 0x0E */ s8 unlocked;     /* ClearChecker_CheckUnlocked(0, 0x23): MainMenu_OpmovThink's list has 7 entries instead of 6 */
    /* 0x0F */ u8 pad_mask;          /* connected pads mask */
    /* 0x10 */ s8 rumble[4];      /* rumble on/off per port (MainMenu_LoadSavedOptions copies GmGlobalBlock1504.rumble) */
    /* 0x14 */ s8 sound_mode;  /* the sound test's mode row: 1 when HSD_SynthGetSoundMode() is 0 (MainMenu_InitSelectData / MainMenu_MinorLoad);
                                * toggling it calls lbaudio_SetSoundMode(!sound_mode); text 0x25 + sound_mode */
    u8 pad15[0x18 - 0x15];
    /* 0x18 */ f32 bgm_balance;        /* BGM volume balance (MainMenu_LoadSavedOptions) */
    /* 0x1C */ s16 sound_test_cursor;        /* sound test cursor */
    /* 0x1E */ s16 song;       /* sound test song (MainMenu_GetSoundTestSong); -1 = none */
    /* 0x20 */ s8 broadband;    /* fn_lbNetHasAdapter(): the LAN item (main_cursor 4) can only be chosen when set */
    /* 0x21 */ s8 delay;        /* frames (8) before a wrapped-around sound test pick is applied (as GmGlobalBlock6E.delay) */
    /* 0x22 */ s16 pending;     /* that pick, -1 = none */
    /* 0x24 */ s16 stop_wait;    /* frames (0x78) left while a playing sound test song fades out; at 0 song = -1 and the menu
                                * music (0x3C) starts again */
    /* 0x26 */ s8 playing;        /* MainMenu_SoundTestThink started a new song (pressing A again fades it out) */
    u8 pad27;
    /* 0x28 */ s32 idle_frames;        /* idle frames (MainMenu_Think: >= 0x1C20 leaves the menu) */
} GmMainMenu; /* size 0x2C */

/* gm+0x14: a 0x17-byte block of the attract-mode (auto demo) state: gmInitP14 (gmglobal.c, from gmInitData)
 * clears it with memset(.., 0x17), sets the four histories to -1 and kind to 0 or 2 at random.  Its users are gmautodemo
 * functions (refs/kar_wj symbol file names).  air_course_history / air_machine_history / top_course_history / city_machine_history are the last four picks of the demo's random pickers
 * AirRide_RandomStageSelect / TitleScreen_SelectRandomMachine / TopRide_RandomStageSelect / TitleScreen_SelectRandomCityMachine (each skips the ids in its history, then shifts the new pick in at
 * [0]; AirRide_RandomStageSelect's pick is the map: it also stores it in GmGlobal.options.map). */
typedef struct GmGlobalBlock14 {
    /* 0x00 */ s8 skip_op_movie; /* TitleScreen_Set/CheckSkipOpMovieFlag */
    /* 0x01 */ s8 step;   /* TitleScreen_MajorExit's step: 0 at the title, 1 / 2 / 3 after minor 0x12-0x13 / 0x16-0x19 / 0x1A-0x1B */
    /* 0x02 */ s8 prev_step;   /* TitleScreen_MajorExit: the step it last ran */
    /* 0x03 */ s8 kind;   /* the demo kind 0..3 (gmGetAutoDemoKind returns it; out of range: OSReport String__autodemo_kind_none) */
    /* 0x04 */ u8 x4;
    /* 0x05 */ s8 air_course_history[4];  /* AirRide_RandomStageSelect's Air Ride course picks (demo kinds 0 / 2, 9 courses) */
    /* 0x09 */ s8 air_machine_history[4]; /* TitleScreen_SelectRandomMachine's CharacterKind picks for the Air Ride demo
                                         * racers (TitleScreen_SetupDemoMachines; karchipelago docs: the 4 most recent
                                         * CKinds, gd[0x1D..0x20]) */
    /* 0x0D */ s8 top_course_history[4];  /* TopRide_RandomStageSelect's Top Ride course picks (demo kind 3, 7 courses) */
    /* 0x11 */ u8 x11;
    /* 0x12 */ s8 city_machine_history[4]; /* TitleScreen_SelectRandomCityMachine's CharacterKind picks for the City Trial demo (TitleScreen_SetupCityDemoMachines, kind 1) */
    /* 0x16 */ s8 tutorial_air_shown : 1;  /* hoshi GameData is_showed_tutorial_airride (0x2A bit 0x80):
                                          * AirRide_SetTutorialMovieShown sets it with tutorial_air++,
                                          * AirRide_CheckToPlayTutorialMovie then plays no tutorial movie */
    /* 0x16 */ s8 tutorial_top_shown : 1;  /* hoshi is_showed_tutorial_topride: TopRide_SetTutorialMovieShown / TopRide_CheckToPlayTutorialMovie */
    /* 0x16 */ s8 tutorial_city_shown : 1; /* hoshi is_showed_tutorial_city: CityTrial_SetTutorialMovieShown / CityTrial_CheckToPlayTutorialMovie */
    /* 0x16 */ s8 x16_1F : 5;
} GmGlobalBlock14; /* size 0x17 */

struct MenuItem; /* game/dbmenu.h */

/* gm+0x7F4: the debug freeze checks Debug_GlobalPadHotkeyCheck polls each frame (set by gmInitMinorScene / gmSetGameFreezeCallbacks). */
typedef struct GmFreezeCallbacks {
    /* 0x0 */ s32 (*toggle)(void); /* nonzero: toggle freeze_flags bit 0 */
    /* 0x4 */ s32 (*step)(void);   /* while frozen, nonzero: set hsd_update.step_flags bit 0 (advance one frame) */
} GmFreezeCallbacks;

/* gm+0xD68: the ClearChecker type-0 block, 0x118 bytes (gmGetClearcheckerAirRideP; gmglobal.c clears it).  lap_total..ground_mask are
 * running totals: AirRide_CheckRaceFinishObjectives stores the results of AirRide_GetLapTotal, AirRide_GetAirborneTimeTotal, AirRide_GetEnemyDefeatTotal, AirRide_GetGoalTotal, AirRide_GetSwallowTotal,
 * AirRide_GetStarShotTotal, AirRide_GetSpinDefeatTotal, AirRide_GetSpinHitTotal and AirRide_GetGroundMask into them, and those counters add the stored total to the live counts. */
typedef struct GmClearChecker0 {
    /* 0x00 */ GmClearcheckerType head;
    /* 0xF4 */ s32 lap_total; /* laps of all races: AirRide_GetLapTotal adds the players' lap[] (gm+0x868, gmGetRaceLap) */
    /* 0xF8 */ s32 airborne_time_total; /* frames airborne: AirRide_GetAirborneTimeTotal adds plGetTotalTimeSpentAirborne */
    /* 0xFC */ s32 enemy_defeat_total; /* enemies defeated: AirRide_GetEnemyDefeatTotal adds plGetEnemyDefeatTotal + plGetSwallowNum */
    /* 0x100 */ s32 goal_total; /* goals reached: AirRide_GetGoalTotal adds one per human player with gmGetRaceGoal */
    /* 0x104 */ s32 swallow_total; /* enemies swallowed: AirRide_GetSwallowTotal adds plGetSwallowNum */
    /* 0x108 */ s32 star_shot_total; /* enemies defeated by star shots: AirRide_GetStarShotTotal adds
                                      * plGetEnemyDefeatNum(i, 0xF) + (i, 0x15); the db clear-checker page prints it in
                                      * the row "StarShot" (DbCommon.dat, dbIndexMenuPrintAirRideCounters) */
    /* 0x10C */ s32 spin_defeat_total; /* enemies defeated by the Quick Spin: AirRide_GetSpinDefeatTotal adds
                                         * plGetEnemyDefeatNum(i, 0x10) (attack kind 0x10 = the quick spin rows of
                                         * vcCommon_ActionTable with atk_id 0x110) */
    /* 0x110 */ s32 spin_hit_total; /* rivals hit by the Quick Spin: AirRide_GetSpinHitTotal adds plGetRivalHitNum(i, 0x10) */
    /* 0x114 */ s32 ground_mask; /* courses played: AirRide_GetGroundMask ORs 1 << stGetGroundId(the current stage) */
} GmClearChecker0; /* size 0x118 */

/* gm+0xE80+0xF4: the Top Ride counters (gmGetClearcheckerTopRideCounters; TopRide_GetCounters hands them to the GameSession
 * checks).  GameSession_Kirby_Update counts them per frame, GameSession_Update / TopRide_CheckSessionFinalizeObjectives test them against the kind-1 boxes; "course" is
 * the Top Ride course 0..6 (the ByteArray_1 row).  Masks hold one bit per course. */
typedef struct GmTopRideCounters {
    /* 0x00 */ u8 x0;
    /* 0x01 */ u8 race_total;       /* TopRide_CheckSessionFinalizeObjectives: races, box 0 at 20 */
    /* 0x02 */ u8 normal_race_total;    /* races of mode 0 (TopRide_CheckSessionFinalizeObjectives), capped at 0xFF; the play count window's first row */
    /* 0x03 */ u8 multi_race_total; /* TopRide_CheckSessionFinalizeObjectives: races with the multiplayer flag (self->multiPlayer), capped at 0xFF; boxes 2 / 3 at 10 / 50 (SisClrChk2D 6 / 7 "Top Ride: Compete in more than 10 / 50 multiplayer races!") */
    /* 0x04 */ u8 time_attack_goal_total; /* mode-1 (Time Attack) races someone finished, capped at 0xFF; box 5 at 30 (SisClrChk2D 9 "Time Attack: Cross the goal 30 or more times!") */
    /* 0x05 */ u8 pad5;
    /* 0x06 */ u16 lap_total;       /* laps run in mode 0 (race), capped at 0xFFFF: box 1 at 300 */
    /* 0x08 */ u8 free_lap_total;   /* laps run in mode 2 (free run): box 4 at 100 */
    /* 0x09 */ u8 wins[7];          /* per course: first place with >= 2 Kirbys, human control: box id + 3 at 10, box 6 once all 7 */
    /* 0x10 */ u8 laps[7];          /* per course: mode-0 laps: box id + 5 at 100 */
    /* 0x17 */ u8 items[22];        /* per item kind (Kirby::PopPickedItem): pickups; boxes 0x13 / 0x14 / 0x15 at 20 of kinds 4 / 6 / 16 */
    /* 0x2D */ u8 no_item_mask;     /* courses finished in mode 0 with no item picked (items on): box 9 at all 7 */
    /* 0x2E */ u8 no_push_mask;     /* courses finished in mode 0 without pushing: box 12 at all 7 */
    /* 0x2F */ u8 no_wall_lap_mask; /* courses with a lap run without a wall hit */
    /* 0x30 */ u8 doodlebug_total;  /* changes into KirbyDoodlebug in mode 0 */
    /* 0x31 */ u8 grind_total;      /* changes into KirbyGrind in mode 0 */
    /* 0x32 */ u8 x32[2];
} GmTopRideCounters; /* size 0x34 */

/* gm+0xE80: the ClearChecker type-1 (Top Ride) block, 0x128 bytes (gmGetClearcheckerTopRideP; gmInitSaveData clears
 * 0x128 bytes); gmGetClearcheckerTopRideCounters returns the counters. */
typedef struct GmClearChecker1 {
    /* 0x00 */ GmClearcheckerType head;
    /* 0xF4 */ GmTopRideCounters counters;
} GmClearChecker1; /* size 0x128 */

/* gm+0xFA8: the ClearChecker type-2 block, 0x114 bytes (gmGetClearcheckerCityP): the box head, then the running
 * counters the type-2 checks keep (layout from CityTrial_CheckForNewUnlocks, kar_wj gmclearchecker_8004db74.c).  target_flight_plays counts the
 * rule-9 plays (CityTrial_CheckStadiumObjectives: box 0x1D at 15); target_flight_score_total / derby_score_total / melee_score_total sum the players' rule-9 / rule-14 /
 * rule-13 scores, clamped to 0xFFFF (fn_CityTrial_CheckFlightObjectives: box 0x1E at 1500; boxes 0x29 / 0x2A at 50 / 150, 0x2D / 0x2E at
 * 500 / 1500); x110 adds up plGetTotalTimeSpentMoving over the human players (CityTrial_AddMoveTimeTotal; CityTrial_CheckFreeRunObjectives: boxes 9 / 10 / 11 at 36000 /
 * 108000 / 432000). */
typedef struct GmClearChecker2 {
    /* 0x000 */ GmClearcheckerType head;
    /* 0x0F4 */ u8 target_flight_plays; /* Target Flight games (rule 9) played, capped at 0xFF (CityTrial_CheckStadiumObjectives: box 0x1D at 15) */
    /* 0x0F5 */ u8 pillar_break_total; /* CityTrial_CheckForNewUnlocks adds plGetYakuBreakNumKind(i, 0x28), capped at 0xFF; box 0x32 at 5 (SisClrChkCT 54 "City Trial: Break 5 or more of the huge pillars that appear!") */
    /* 0x0F6 */ u8 meteor_total; /* CityTrial_CheckForNewUnlocks adds CityEvent_GetKindUseCount(2), capped at 0xFF; box 0x35 at 3 (SisClrChkCT 57 "City Trial: The meteor attacks the city 3 or more times!") */
    /* 0x0F7 */ u8 star_pole_break_total; /* CityTrial_CheckForNewUnlocks adds plGetYakuBreakNumKind(i, 0x1D), capped at 0xFF; box 0x3B at 10 (SisClrChkCT 63 "City Trial: Bust the Star Pole 10 times or more!") */
    /* 0x0F8 */ u8 sensor_bomb_ko_total; /* CityTrial_CheckForNewUnlocks adds plGetSensorBombKONum (capped at 0xFF) */
    /* 0x0F9 */ u8 gold_spike_ko_total; /* CityTrial_CheckForNewUnlocks adds plGetGoldSpikeKONum */
    /* 0x0FA */ u8 firework_ko_total; /* CityTrial_CheckForNewUnlocks adds plGetFireworkKONum */
    /* 0x0FB */ u8 glide_patch_total; /* CityTrial_CheckForNewUnlocks adds plGetItemCollectNum(i, 0xD), capped at 0xFF; box 0x5D at 30 (SisClrChkCT 97 "City Trial: Get 30 or more Glide Patches!") */
    /* 0x0FC */ u8 lift_total; /* CityTrial_CheckForNewUnlocks adds plGetLiftNum */
    /* 0x0FD */ u8 cpu_ko_total; /* CityTrial_CheckForNewUnlocks adds plGetCPUKONum */
    /* 0x0FE */ u8 waterwheel_total; /* CityTrial_CheckForNewUnlocks adds plGetWaterwheelNum */
    /* 0x0FF */ u8 padFF;
    /* 0x100 */ u16 target_flight_score_total; /* the Target Flight (rule 9) scores of the players who reached the goal, capped at 0xFFFF */
    /* 0x102 */ u16 derby_score_total; /* the Destruction Derby (rule 14, gmIsDestructionDerby) scores, capped at 0xFFFF */
    /* 0x104 */ u16 melee_score_total; /* the Kirby Melee (rule 13, gmIsKirbyMelee) scores, capped at 0xFFFF */
    /* 0x106 */ u16 item_total; /* CityTrial_CheckForNewUnlocks adds plGetItemCollectTotal (capped at 0xFFFF) */
    /* 0x108 */ u16 box_total; /* CityTrial_CheckForNewUnlocks adds plGetBoxCollectTotal */
    /* 0x10A */ u16 pad10A;
    /* 0x10C */ f32 distance_total; /* CityTrial_CheckForNewUnlocks adds plGetTotalDistance, capped at 87500000 (boxes 0 / 1 test it in miles) */
    /* 0x110 */ s32 move_time_total; /* frames moving: CityTrial_AddMoveTimeTotal adds plGetTotalTimeSpentMoving of the human players */
} GmClearChecker2; /* size 0x114 */

/* gm+0xD68..0x1518: the block gmGetClearcheckerP returns, 0x7B0 bytes: the three clear checker blocks, the time and stadium
 * records and the settings words after them.  lbMemCardInit hands it to the memory card layer with
 * Memcard_GetSaveFileSize() (0x7B0) bytes, and gmEraseAllData clears it piece by piece. */
typedef struct GmClearchecker {
    /* 0x000 */ GmClearChecker0 cc0; /* gmGetClearcheckerAirRideP */
    /* 0x118 */ GmClearChecker1 cc1; /* gmGetClearcheckerTopRideP */
    /* 0x240 */ GmClearChecker2 cc2; /* gmGetClearcheckerCityP */
    /* 0x354 */ GmTimeRecord14 air_ride_records[2][9]; /* gmGetAirRideRecords */
    /* 0x4BC */ GmTimeRecord10 top_ride_records[2][8]; /* gmGetTopRideRecords */
    /* 0x5BC */ GmStadiumRecord stadium_records[24]; /* gmGetStadiumRecords */
    /* 0x79C */ GmGlobalBlock1504 var_saved_options; /* gmGetSavedOptions / _Array */
} GmClearchecker; /* size 0x7B0 */

/* gm+0x0: the gmdialogue.c state, 0xC bytes: the memory card dialogue ("[GmDialogue]" OSReports in gmdialoguesub.c;
 * hoshi map CardPrompt_*).  CardPrompt_MinorLoad clears it (memset 0xC) and sets the defaults;
 * CardPrompt_MenuStateChange stores state and runs the state's setup (CardPrompt_MenuDataExistsEnter ..
 * fn_CardPrompt_MenuExitEnter: cursor, msg0, choice_kind), CardPrompt_MenuThink dispatches on state,
 * CardPrompt_InputThink moves cursor and sets answer, CardPrompt_MinorThink draws: the cursor slot anims and the three
 * text boxes. */
typedef struct GmDialogue {
    /* 0x0 */ s8 input_delay; /* the pads are ignored while the scene frame count is below it (gmIsBeforeMinorFrame(input_delay); 0x1E) */
    /* 0x1 */ s8 cursor;      /* the highlighted choice 0 / 1 (left / right toggle it; mnSelectDialogueCursor opens that cursor slot), 2 = no choice */
    /* 0x2 */ s8 msg0;        /* the message of text box 0 (mnSetDialogueText, kar_wj mndialoguebg set_sis_dialogue_box0_message_id): each
                               * state's setup sets it; with DbLevel >= 3 the X button steps it (0..0x20) */
    /* 0x3 */ s8 msg1;        /* text box 1 (mnSetDialogueFirstChoiceText): 7 / 3 / 2 by choice_kind */
    /* 0x4 */ s8 msg2;        /* text box 2 (mnSetDialogueSecondChoiceText): 7 / 4 / 5 by choice_kind */
    /* 0x5 */ s8 state;       /* CardPrompt_MenuStateChange's argument (10 becomes 16 while card_unusable is set) */
    /* 0x6 */ s8 choice_kind; /* 0: message only (cursor slots hidden, msg1 / msg2 = 7), 1: msg1 / msg2 = 3 / 4, 2: 2 / 5 */
    /* 0x7 */ s8 answer;      /* 2 while unanswered; A / Start stores the cursor (0 / 1); the state thinks (gmdialoguesub.c) wait for != 2 */
    /* 0x8 */ s8 x8;          /* CardPrompt_MinorLoad: 0x11 */
    /* 0x9 */ u8 x9;          /* CardPrompt_MinorLoad: 8 */
    /* 0xA */ u8 xA;          /* CardPrompt_MinorLoad: 0xA */
    /* 0xB */ s8 card_unusable; /* the card in Slot A cannot be used: set (CardPrompt_SetCardUnusable) by CardPrompt_MenuDamagedEnter (SisDialogue 25 "The Memory Card in Slot A is damaged and cannot be used.") and CardPrompt_MenuDeleteCorruptFailEnter (12 "... could not be created."), CardPrompt_MenuCreateSaveFailEnter and CardPrompt_MenuFormatFailEnter; while set the format request (state 10) becomes the Damaged state 16 and confirming choice 1 beeps into it (CardPrompt_InputThink); cleared by CardPrompt_MinorLoad / MinorThink */
} GmDialogue; /* size 0xC */

/* gm+0xA94 (GmGlobal.options): the 0x34-byte race options block. gmInitOptions (from gmInitData) resets it through a
 * pointer to its start (memset 0x34, then the defaults); gmCreateRacePlayer stores and gmApplyHandicapStats /
 * gmUpdateBoostLevels read handicap_rate / level_thresholds from its base (addi 0xA94, then 0x14(rN)); the other
 * users go through GmGlobal. the type keeps gmInitOptions's name. Field names x<NNN> are their GmGlobal offsets. */
typedef struct ThingA94 {
    /* 0x00 */ s8 rule; /* game rule number (gmGetRule) */
    /* 0x01 */ s8 player_num; /* the players in the match: dbRaceStorePlayers counts the GmGlobalEntryAC8 rows whose
                               * p_kind != 4 into it; gmracecommon ranks against it */
    /* 0x02 */ s8 view_num; /* the active view count (gmInitViews counts views[].flag; signed compare there) */
    /* 0x03 */ s8 map; /* gmSetMap; stGetUraBgmUnlock(map) */
    /* 0x04 */ s8 bgm_override; /* hoshi GameData.bgm_override: 1 = the stage's own BGM (gmStartRaceBgm), else the music id to play */
    /* 0x05 */ s8 is_always_ura_bgm; /* hoshi GameData.is_always_ura_bgm: gmStartRaceBgm plays the ura BGM without its chance roll (read signed) */
    /* 0x06 */ s8 laps; /* the race's lap count (AirRide_CopySettingsToGame copies GmSettings354.laps; gmCheckRaceGoal: goal once lap >= laps) */
    u8 pad7;
    /* 0x08 */ s16 time_limit; /* seconds: the race manager ends the race when race.seconds >= time_limit */
    u8 padA[0xC - 0xA];
    /* 0x0C */ s32 rand_seed; /* Game_MinorLoad: *HSD_RandSeedPtr is saved here, or restored from it when gmIsReplay(); gmInitOptions resets it */
    /* 0x10 */ u8 intro_fade;       /* gmSetIntroFade / gmClearIntroFade set it; Game_MinorLoad: 1 = play the intro fade (MnLoading_CreateLeaveAnim) */
    /* 0x11 */ u8 team_battle : 1; /* debug "< Race Normal Mode >" row "Team Battle  :" (dbRaceNormalStart stores dbMenuValues[9]); gmGetTeamBattle: the hit checks skip teammates */
    /* 0x11 */ u8 team_attack : 1; /* debug "< Race Normal Mode >" row "Team Attack  :" (dbRaceNormalStart stores dbMenuValues[10]); gmGetTeamAttack: teammates may hit each other */
    /* 0x11 */ u8 map_debug : 1; /* debug "< Race Normal Mode >" row "Map Debug    :" (dbRaceNormalStart stores dbMenuValues[19]); gmGetMapDebug reports "mapdebug error." while it is set */
    /* 0x11 */ u8 hitpoint : 1; /* debug "< Race Normal Mode >" row "Hitpoint     :" (dbRaceNormalStart stores dbMenuValues[15]); gmIsDamageEnabled */
    /* 0x11 */ u8 perma_death : 1; /* hoshi Gm_IsPermaDeathEnabled (gmIsPermaDeathEnabled) returns it; Respawner_Update
                                    * tests it; AirRide_CopySettingsToGame copies air_ride.hitpoint in, a stadium its
                                    * GmStadiumDesc bit */
    /* 0x11 */ u8 boost : 2; /* debug "< Race Normal Mode >" row "Boost        :" (dbRaceNormalStart stores dbMenuValues[16]); gmGetBoost: Game_MinorLoad picks level_thresholds by it */
    /* 0x11 */ u8 body_attack : 1; /* debug "< Race Normal Mode >" row "Bodyattack   :" (dbRaceNormalStart stores dbMenuValues[17]); gmGetBodyattack */
    /* 0x12 */ u8 xAA6_80 : 1;
    /* 0x12 */ u8 enemy_req : 1; /* debug "< Race Normal Mode >" row "Enemy Req    :" (dbRaceNormalStart stores dbMenuValues[11]); gmGetEnemyReq */
    /* 0x12 */ u8 item_req : 1; /* debug "< Race Normal Mode >" row "Item Req     :" (dbRaceNormalStart stores dbMenuValues[12]); gmGetItemReq */
    /* 0x12 */ u8 vehicle_req : 1; /* debug "< Race Normal Mode >" row "Vehicle Req  :" (dbRaceNormalStart stores dbMenuValues[13]); gmGetVehicleReq */
    /* 0x12 */ u8 trial_flag : 1; /* debug "< Race Normal Mode >" row "Trial Flag   :" (dbRaceNormalStart stores dbMenuValues[14]); gmIsInCity */
    /* 0x12 */ u8 game_tempo : 2; /* the race's tempo, 0 fast / 1 normal / 2 slow (gmApplyGameTempo sets the pad alarm period to 0.5 / 1 / 1.5 frames) (AirRide_CopySettingsToGame / gmInitCityOptions copy GmSettings354 / GmCitySettings.game_tempo; gmGetGameTempo returns it, and the stadium / time records are only stored while it is 1) */
    /* 0x12 */ u8 xAA6_01 : 1;
    /* 0x13 */ u8 xAA7_C0 : 2; /* gmInitOptions clears both bits with one store; no other reader or writer */
    /* 0x13 */ u8 is_play_music : 1; /* hoshi GameData.is_play_music: gmStartRaceBgm loads no BGM without it */
    /* 0x13 */ u8 is_enable_events : 1; /* hoshi GameData.is_enable_events: gmCheckEventsEnabled; while 0
                                          * CityTrial_GetEventParam gives no event table and the event enemies
                                          * 0x4C..0x4E are not loaded (Enemy_CheckAndLoad) */
    /* 0x13 */ u8 is_replay : 1; /* gmIsReplay / gmSetReplay; dbCameraReplaySpec sets it, Game_MinorLoad then restores rand_seed */
    /* 0x13 */ u8 xAA7_04 : 1;
    /* 0x13 */ u8 xAA7_02 : 1;
    /* 0x13 */ u8 xAA7_01 : 1;
    /* 0x14 */ f32 handicap_rate[5]; /* per player: gmCreateRacePlayer stores GmGameParams.handicap_rate[ply_desc[i].handicap] (or [8] when the
                                       * mode has no handicaps); gmApplyHandicapStats passes it as stats a[1] / a[2] to plSetStatBonus */
    /* 0x28 */ f32* level_thresholds; /* Game_MinorLoad: GmGameParams.level_thresholds when boost == 1, else level_thresholds_alt; gmUpdateBoostLevels reads the 4 f32 */
    /* 0x2C */ s32 rank_window_start; /* the first lap done (rule 0: laps / 3 - 1) or play-time frame (rule 1: time limit * 60 / 3) of the window in which a CPU gets game_params rank_window_bonus[cpu level] (gmUpdateBoostLevels's bonus130); -1 for the other rules (Game_MinorLoad) */
    /* 0x30 */ s32 rank_window_end; /* the window's end, exclusive (laps * 2 / 3 - 1 / two thirds of the time limit); -1 for the other rules */
} ThingA94; /* size 0x34 */

/* gm+0x7E0: the per-scene update block (gmGetHSDUpdate returns its address; gmInitMinorScene clears its 0x50 bytes); fields as the
 * accessors at 0x8000A444..0x8000A5C4 and the frame loop use them. */
typedef struct GmHSDUpdate {
    /* 0x00 */ s8 exit_minor; /* the minor scene's exit request: gmExitMinor (hoshi Scene_ExitMinor) sets it, the minor
                               * scene's frame loop (hoshi "loop") runs until it is set; gmInitMinorScene clears it */
    u8 pad1[0x4 - 0x1];
    /* 0x04 */ u32 game_frame; /* frames the game advanced (not frozen), saturating at -2; gmGetGameFrame returns it */
    /* 0x08 */ u32 draw_frame; /* frames rendered, saturating at -2 (gmUpdateFrames) */
    u8 padC[0x10 - 0xC];
    /* 0x10 */ u8 freeze_flags; /* freeze-game bits: gmSetFreezeGameFlag(n) / gmUnsetFreezeGameFlag(n) set / clear bit n, gmGetFreezeGameFlag returns them all */
    /* 0x11 */ u8 prev_freeze_flags; /* freeze_flags as of the last change (gmUpdateFrames recomputes plink_blacklist when they differ) */
    /* 0x12 */ u8 step_flags; /* frame-step requests: Debug_GlobalPadHotkeyCheck sets bit 0 while frozen when
                             * freeze_cb.step() fires; gmUpdateFrames advances one frame for it, then clears it */
    /* 0x13 */ u8 prev_step_flags; /* step_flags as of the last change */
    /* 0x14 */ GmFreezeCallbacks freeze_cb; /* debug freeze / frame-step input checks, polled by Debug_GlobalPadHotkeyCheck */
    u8 pad1C[0x20 - 0x1C];
    /* 0x20 */ u64 plink_blacklist; /* (hoshi HSD_Update.plink_blacklist) the p_link bits whose procs the freeze state
                                     * stops: rebuilt from freeze_flags through the per-bit p_link masks when
                                     * freeze_flags / step_flags change (every bit while advance is clear) */
    /* 0x28 */ u64 plink_skip_mask;       /* gmInitMinorScene hands its address to HSD_GObjInit (HSD_GObjLibInitDataType.plink_skip_mask): the mask
                               * HSD_GObj_RunProcs skips by (a proc does not run while its GObj's p_link bit is set); each frame
                               * plink_blacklist, or every bit when the frame-timing check before HSD_GObj_RunProcs returns 0 */
    /* 0x30 */ u8 advance : 1; /* gmUpdateFrames: the game is not frozen (or is stepping) this frame */
    /* 0x30 */ u8 x30_7F : 7;
    u8 pad31[0x34 - 0x31];
    /* 0x34 */ struct GmSceneProcs* procs; /* the running scene's per-frame hooks: gmInitMinorScene stores its argument here */
    /* 0x38 */ s32 direction_port; /* the pad port of the press that ends the minor scene (gmStoreDirectionPort, stored
                                    * with gmStoreDirection's button); no reader found */
    /* 0x3C */ s32 direction; /* gmGetDirection / gmStoreDirection */
    /* 0x40 */ s32 minor_frame; /* the minor scene's frame count: gmGetMinorFrame / gmIsBeforeMinorFrame, gmCountMinorFrame steps it; 0 at gmInitMinorScene */
    /* 0x44 */ s32 minor_exit_timer; /* gmGetMinorExitTimer / gmSetMinorExitTimer; gmTickMinorExitTimer counts it down; -1 at gmInitMinorScene */
    /* 0x48 */ s8 disk_error; /* the drive reported an error, cleared at the end of gmUpdateFrames:
                             * lbDvdHandleDiskError sets it (gmSetDiskError(1)) before the disk-error message and clears
                             * it (0) when a check finds none; cleared at init; read by gmGetDiskError */
    /* 0x49 */ u8 var_single_frame;
    u8 pad4A[0x50 - 0x4A];
} GmHSDUpdate; /* size 0x50 (gmInitMinorScene memsets it) */

typedef struct GmGlobal {
    /* 0x000 */ GmDialogue dialogue; /* gmdialogue.c's state */
    /* 0x00C */ u8 title_state; /* hoshi TitleScreenData.state (GameData 0xC): TitleScreen_Think's title screen state
                                * machine (0..4; 5 when the debug skip leaves it); TitleScreen_MinorLoad /
                                * gmGetTitleState take its address */
    /* 0x00D */ u8 var_title_player_created;      /* the title screen's rider was created (plCreateTitlePlayer: the opening movie is over or skipped); TitleScreen_MinorExit then frees the stage objects */
    /* 0x00E */ s16 title_timer; /* hoshi TitleScreenData.timer: frames in title_state, reset on each state change */
    /* 0x010 */ u8 x10;
    /* 0x011 */ u8 x11;
    u8 pad12[0x14 - 0x12];
    /* 0x014 */ GmGlobalBlock14 auto_demo;
    /* 0x02B */ s8 clearchecker_flag; /* ref decomp GmMainData */
    u8 pad2C[0x30 - 0x2C];
    /* 0x030 */ GmMainMenu main_menu;
    /* 0x05C */ GmGlobalBlock5C air_ride_menu;
    /* 0x06E */ GmGlobalBlock6E top_ride_menu;
    /* 0x0BC */ GmGlobalBlockBC city_menu;
    /* 0x0D4 */ GmGlobalBlockD4 air_ride_course_sel;
    /* 0x0F6 */ GmGlobalBlockF6 top_ride_course_sel;
    /* 0x10A */ GmAirRideSel air_ride_sel;
    /* 0x197 */ GmTopRideSel top_ride_sel;
    /* 0x1D0 */ GmCitySel city_sel;
    /* 0x25C */ GmAirRideResult air_ride_result;
    /* 0x2B8 */ GmGlobalBlock2B8 top_ride_result; /* TopRideResult_MinorLoad sets it up, TopRideResult_Think steps it */
    /* 0x2D8 */ GmGlobalBlock2D8 result_screen;
    u8 pad334[0x33C - 0x334];
    /* 0x33C */ s32 var_radar_load_done; /* MnRadar_Init clears it, MnRadar_InputThink sets it once the stadium's preload is done (or at once from the debug menu) and the screen starts to leave */
    /* 0x340 */ s32 stadium_desc_timer; /* frames left before the stadium loading screen shows its description (LoadingStadium_MinorLoad starts it at 30; LoadingStadium_MinorThink counts it down and calls mnSetLoadingStadiumDescription at 0, or at once on a press) */
    /* 0x344 */ struct MenuItem* debug_menu; /* root debug-menu items (DebugMenu_MinorLoad opens it) */
    /* 0x348 */ s32 (*debug_menu_cb)(s32);  /* its event callback (debug_quit) */
    u8 pad34C[0x354 - 0x34C];
    /* 0x354 */ GmSettings354 air_ride;
    /* 0x374 */ GmSettings374 top_ride;
    /* 0x394 */ GmCitySettings city;
    /* 0x484 */ GmStadiumSel stadium_sel;
    /* 0x5AC */ GmStadiumState stadium;
    /* 0x7C4 */ u8 special_movie; /* the gmspecialmovie row to play: gmSetSpecialMovie (the main-menu movie items pass
                               * 0..5), SpecialMovie_MajorEnter maps 0..5 to scenes 0x16..0x1B (HowToPlay .. SpecHidden)
                               * */
    u8 pad7C5[0x7C8 - 0x7C5];
    /* 0x7C8 */ s8 sboard_kind; /* the records (sboard) board shown: 0 / 1 / 2 (SboardAirRide_MinorLoad /
                                * SboardTopRide_MinorLoad set it, then mnBestrapBgSetKind(sboard_kind);
                                * mnBestrapSnameDisp takes it) */
    /* 0x7C9 */ s8 sboard_scroll; /* s8 (SboardStadium_UpdateRecords loads it signed as its line skip count); the board's
                                  * first shown line: Sboard_InputThink steps it on up / down while sboard_more_up /
                                  * _down, SboardStadium_InitScroll centres the current stadium */
    u8 pad7CA[0x7CC - 0x7CA];
    /* 0x7CC */ s32 sboard_more_up;   /* lines above the shown ones (SboardStadium_UpdateRecords sets it while skipping);
                                      * with sboard_more_down the two arrows (Sboard_UpdateScrollArrows:
                                      * mnbestrapbg_SetSboardBgArrowsVisible) */
    /* 0x7D0 */ s32 sboard_more_down; /* lines below the nine shown (SboardStadium_UpdateRecords) */
    /* 0x7D4 */ GmSceneData scene_data; /* gmGetSceneData returns its address */
    /* 0x7D7 */ s8 scene_cur; /* current scene (gmSceneTable id) */
    /* 0x7D8 */ s8 scene_next; /* next scene (gmSetNextMinor) */
    u8 pad7D9[0x7E0 - 0x7D9];
    /* 0x7E0 */ GmHSDUpdate hsd_update; /* gmGetHSDUpdate: game_frame at 0x7E4, freeze_flags 0x7F0, freeze_cb 0x7F4, procs 0x814,
                                          * minor_frame 0x820, disk_error 0x828 */
    /* 0x830 */ GmRaceState race;
    /* 0xA94 */ ThingA94 options; /* the race options block: dbRaceNormalStart stores the debug "< Race Normal Mode >"
                                  * rows (Player Num, Stage Sel, BGM, Rule Sel, Lap Num, Time Num and the flags) here,
                                  * the mode loaders copy their menu settings in (AirRide_CopySettingsToGame,
                                  * gmInitCityOptions), gmInitOptions resets it */
    /* 0xAC8 */ GmGlobalEntryAC8 ply_desc[5]; /* hoshi GameData.ply_desc; 5 x 0x30-byte entries, reset by PlayerDesc_Init(idx) */
    /* 0xBB8 */ GmGlobalEntryBB8 views[4]; /* 4 x 3-byte entries, reset by PlyViewDesc_Init(idx) */
    /* 0xBC4 */ GmRaceResult race_result;
    u8 padCC4[0xCC8 - 0xCC4];
    /* 0xCC8 */ RaceInfo race_info; /* the Top Ride race's settings and results: gmGetRaceInfo returns it, RaceInfo_Get
                                     * and the a2d game read it, gmInitTopRideRaceInfo fills it from top_ride; the
                                     * players have one getter / setter per byte (gmGetTopRidePlayerKind ..
                                     * gmSetTopRideRumble) */
    /* 0xD48 */ u8 dist; /* gmGetDist / gmSetDist: 1 = /dist_us.ini found, 0 = /dist_jp.ini (gmInitData) */
    /* 0xD49 */ u8 language; /* gmGetLanguage / gmSetLanguage (set with dist) */
    /* 0xD4A..0xD4E: the progressive-scan prompt (Progressive_MinorLoad inits it and calls
     * fn_mnclearchecker_CreateProgressiveTextWindows; Progressive_MinorThink runs it; s8, Progressive_MinorThink loads
     * them signed) */
    /* 0xD4A */ s8 progressive_input_delay;/* the pads are ignored while the scene frame count is below it (gmIsBeforeMinorFrame; 0x1E), as GmDialogue.input_delay */
    /* 0xD4B */ s8 progressive_choice;  /* 2 none yet; 0 / 1 = the cursor when A was pressed or the timer ran out */
    /* 0xD4C */ s8 progressive_cursor;  /* 0 / 1, toggled by left / right (2 locks it); choice 0 sets
                                         * OSSetProgressiveMode(1) and VI configuration 2, choice 1 OSSetProgressiveMode(0) */
    /* 0xD4D */ s8 progressive_state;   /* 0 asking (gmIsProgressiveAsking tests it), 1 switch, 2 wait, 3 / 4 the "on" / "off" message */
    /* 0xD4E */ u16 progressive_timer;  /* frames: the choice is made at 600 (state 0), state 2 ends at 150 */
    /* 0xD50 */ GmUnlockBits unlock;
    /* 0xD68 */ GmClearchecker clearchecker; /* gmGetClearcheckerP: cc0 at 0xD68, cc1 0xE80, cc2 0xFA8, air_ride_records
                                              * 0x10BC, top_ride_records 0x1224, stadium_records 0x1324,
                                              * var_saved_options 0x1504, stadium_open 0x1510, stadium_new 0x1514 */
} GmGlobal; /* size 0x1518 */
/* GMGLOBAL-STRUCT end */

#ifdef __cplusplus
extern "C" {
#endif

GmGlobal* gmGetGlobalP(void);
/* the mode blocks (inlined in the callers; gmGetStadiumSel is the one of the family with its own address) */
static inline GmMainMenu* gmGetMainMenu(void) { return &gmGetGlobalP()->main_menu; }
static inline GmGlobalBlock6E* gmGetTopRideMenu(void) { return &gmGetGlobalP()->top_ride_menu; }
static inline GmAirRideSel* gmGetAirRideSel(void) { return &gmGetGlobalP()->air_ride_sel; }
static inline GmTopRideSel* gmGetTopRideSel(void) { return &gmGetGlobalP()->top_ride_sel; }
static inline GmCitySel* gmGetCitySel(void) { return &gmGetGlobalP()->city_sel; }
static inline GmAirRideResult* gmGetAirRideResult(void) { return &gmGetGlobalP()->air_ride_result; }
static inline GmGlobalBlock2B8* gmGetTopRideResult(void) { return &gmGetGlobalP()->top_ride_result; }
static inline GmGlobalBlock2D8* gmGetResultScreen(void) { return &gmGetGlobalP()->result_screen; }
GmCitySettings* gmGetCityData(void);
/* scene/mode control (gmglobal.c, gmscene.c, gmlib.c), as the callers declare them. */
void gmExitMinor(void);
void gmExitMajor(void);
void gmStoreDirection(s32 dir);
s8 gmGetAirRideMode(void);
#ifndef GM_OWN_STADIUM_GROUP_PROTO /* the event generator calls it with the event desc, which the definition does not take */
s8 gmGetCurrentStadiumGroup(void);
#endif
GmSceneData* gmGetSceneData(void);
/* 0x80537000 (0x400 bytes): the pad repeat state, one 0x30-byte entry per pad slot (21); Pad_Update fills them every
 * frame and calls `func` (Pad_UpdateRapid: key repeat, `delay0` frames, then rate0/1/2 as `count` passes
 * count1/count2); the getters Pad_GetHeld / Pad_GetDown / Pad_GetRepeat / Pad_GetRapidHeld return held / trigger /
 * pad_repeat / repeat; Pad_Init copies the defaults from var_padRepeatStateInit. */
typedef struct RepeatEntry {
    /* 0x00 */ u64 held;
    /* 0x08 */ u64 trigger;
    /* 0x10 */ u64 pad_repeat; /* HSD_PadCopyStatus[i].repeat, the library's own key repeat (Pad_Update; Pad_UpdateButtonGroups adds the group bits, Pad_GetRepeat returns it); `repeat` below is the game's (func) */
    /* 0x18 */ u64 release;
    /* 0x20 */ u64 repeat;
    /* 0x28 */ s32 timer;
    /* 0x2C */ s32 count;
} RepeatEntry; /* size 0x30 */

typedef struct RepeatState {
    /* 0x000 */ RepeatEntry e[21];
    /* 0x3F0 */ void (*func)(s32 i);
    /* 0x3F4 */ u16 delay0;
    /* 0x3F6 */ u8 rate0;
    u8 pad3F7;
    /* 0x3F8 */ u16 count1;
    /* 0x3FA */ u8 rate1;
    u8 pad3FB;
    /* 0x3FC */ u16 count2;
    /* 0x3FE */ u8 rate2;
    u8 pad3FF;
} RepeatState; /* size 0x400 */

extern RepeatState var_padRepeatStateInit;

/* gm data archive load (0x8000FC70) and the per-port pad words (0x8000ECD0..0x8000ED30). */
void gmLoadData(void);
/* u8 port is the definitions' form (they read padRepeatState.e[port]); every caller compiles the same */
u64 Pad_GetHeld(u8 port);
u64 Pad_GetDown(u8 port);
u64 Pad_GetRepeat(u8 port);
u64 Pad_GetRapidHeld(u8 port);
/* gmlib.c getters / setters (callers' form; gmIsInCity's callers extsb an s8). */
s32 gmIsBeforeMinorFrame(s32 frame);
s32 gmTickMinorExitTimer(void);
s8 gmIsInCity(void);
s8 gmIsTitleMode(void);

/* shared prototypes, spelled as the callers compile them. */
s8 gmGetRule(void);
s8 gmGetCurrentStageKind(void);
s8 gmGetMap(void); /* map; in Air Ride modes 1 / 2 less 0x22 / 0x2B */
s8 gmGetStadiumRound(void);
s8 gmGetRaceRank(s32 i);
s8 gmGetRaceGoal(s32 i);
GmGlobal* CardPrompt_GetGlobal(void);

/* helpers of gmglobal.c and gmlib.c. */
void PlyViewDesc_Init(s8 idx);
u8 gmGetDist(void);
struct GmClearcheckerType* gmGetClearcheckerTypeP(u8 type);
struct GmClearChecker1* gmGetClearcheckerTopRideP(void);

s32 gmGetRaceTimeLeft(void);
s32 gmGetRaceTime(s32 i);
s32 gmGetRaceBestLap(s32 a);
s8 gmIsReplay(void);
void MainMenu_PlayBGM(void);
s32 gmGetTeamBattle(void);
s32 gmGetTeamAttack(void);
s8 gmGetPlayerNum(void);
u8 gmGetPlyHandicap(int i);
void gmSetPlayerNum(s8 player_num);
s8 gmIsTimeAttackEnded(void);
s32 gmGetMapDebug(void);
s32 gmIsDamageEnabled(void);
s32 gmCheckFreezeGameFlag(s32 kind);
void gmInitOptions(void);
s32 gmGetBodyattack(void);
s32 gmGetDirection(void);
s8 gmGetPauseCursor(void); /* race.pause_cursor is s8 (-1 at start); ifPauseGaugeCtThink / ifPausePmCtThink sign-extend */
void gmStepFreezeAndHideUi(s32 arg0);
s8 gmIsAirRideCourseUnlocked(s8 course);
s32 HitColl_CheckIfSamePlayer(struct HSD_GObj* gobj, struct HSD_GObj* other);
s32 HitColl_CheckIfSameTeam(struct HSD_GObj* gobj, struct HSD_GObj* other);
s32 gmGetRaceLap(s32 player);
void gmSetFreezeGameFlag(s32 kind);
s8 plGetCameraFlag(s32 i);
s8 gmGetPatchMax(void);
void MainMenu_InitAllVariables(void);
s8 CityTrial_CheckLegendaryMachineUnlocked(s32 machine_kind);
s32 gmGetBoost(void);
void gmClearRaceResult(void);
s32 gmGetRaceLapsDone(s32 i);
unsigned char gmGetLanguage(void);
void City_GetMinSecMs(s32* out_minutes, s32* out_seconds, s32* out_centiseconds);
f32 gmGetRaceCourseRate(s32 i);
s32 gmGetVehicleReq(void);
s32 gmGetPlayerAtRank(s32 rank);

s8 gmGetTopRideCourseSelect(void);
void gmSetCityMode(s8 mode);

s32 gmIsEndingPending(u8 type);
s8 gmGetLaps(void);
u8 gmGetGameTempo(void);
u32 gmGetMinorExitTimer(void);
void gmSetEndingShown(u8 type);
s8 gmGetCurrentStadiumKind(void);
s8 gmGetIntroState(void);
s8 gmIsInStadium(void);
s8 gmIsStadiumDefaultUnlocked(s8 kind);
void TitleScreen_SetSkipOpMovieFlag(s8 skip_op_movie);
void gmSetStadiumOpen(s8 kind, s8 on);
void gmSetStadiumNew(s8 kind, s8 on);
u32 gmGetPlayTime(void);

s8 gmGetPlyRiderKind(s32 i);
s8 gmGetPlyPKind(s32 i);
s8 gmGetAutoDemoKind(void);
s8 gmGetCityMode(void);

GmClearchecker* gmGetClearcheckerP(void);
GmTimeRecord14* gmGetAirRideRecords(void);
GmTimeRecord10* gmGetTopRideRecords(void);
GmStadiumRecord* gmGetStadiumRecords(void);
GmSettings354* gmGetAirRideData(void);
s8 gmGetCurrentCityMode(void);
s8 CityTrial_GetCityMode(void);

s8 gmGetTopRideColor(s8 player);
s32 gmGetGameFrame(void);

/* the gm main / global functions (0x80005800..0x8000C9F4). */
void gmInitPad(void);
void fn_gmVIPostRetraceCallback(void);
GmHSDUpdate* gmGetHSDUpdate(void);
void gmUnsetFreezeGameFlag(s32 kind);
s32 gmCheckFreezeToggle(void);
s32 gmCheckGameFreezeToggle(void);
s32 gmCheckFreezeStep(void);
void gmSetGameFreezeCallbacks(void);
void gmSetDiskError(s8 disk_error);
u8 gmGetDiskError(void); /* fn_lbDvd_HasDiskError tests the result as an unsigned byte */
void gmResetGame(void);
void gmRequestSingleFrame(void);
s32 gmUpdateFrames(s32 count);
void gmRunMinorLoop(void);
int Memcard_GetSaveFileSize(void);
RaceInfo* gmGetRaceInfo(void);
void PlayerDesc_Init(s8 idx);
void gmInitData(void);
void gmLoadSavedOptions(void);
void gmSetDist(unsigned char value);
void gmSetLanguage(unsigned char value);
struct GmClearChecker0* gmGetClearcheckerAirRideP(void);
struct GmTopRideCounters* gmGetClearcheckerTopRideCounters(void);
signed char gmIsClearcheckerComplete(unsigned char type);
void* gmGetSavedOptions(void);
void gmEraseAirRideChecklist(void);
void gmEraseTopRideChecklist(void);
void gmEraseCityChecklist(void);
void gmEraseAirRideRecords(void);
void gmEraseStadiumRecords(void);
void gmEraseAllData(void);
GmUnlockBits* gmGetUnlockBits(void);
void gmClearUnlockBits(void);
void Checklist_BuildUnlockBitfields(void);
void gmMergeLinkUnlockBits(void);
void gmInitSettings(void);
BOOL fn_gmIsDebugMode(void);
void gmClearModeExit(void);
void gmClearSceneData(void);
void gmMainLoop(void);
s8* gmGetMinorData(void);
s32 gmGetAirRideHitpoint(void);
void gmSetNextMinor(s8 minor);
s8 gmGetNextMinor(void);
s8 gmGetCurrentMinor(void);
void gmInitMinorData(void);
void gmInitHeaps(void);
void gmRunScene(void);
struct DispItem;
struct DispItem* gmGetFrameCountText(void);
s16 gmGetTimeLimit(void);
s8 gmGetHumanPlayerNum(void);
void gmSetBgmOverride(s8 bgm_override);
void gmSetAlwaysUraBGM(s8 is_always_ura_bgm);
f32 gmGetRaceDist(s32 i);
struct GXColor;
void Machine_GetArrowColor(s32 idx, struct GXColor* out);
s8 AirRideSelect_GetCourseKind(s8 idx);
/* the colour of player i (GmGlobalEntryAC8.color) */
s8 gmGetPlyColor(s32 i);
f32 gmGetWarpstarIconHeight(s32 kind, s32 i);
f32 gmGetRaceSpeed(s32 i);
s32 gmGetViewPly(s32 i);
s32 gmGetPlyViewIndex(s32 x);
void gmGetPlayTimeMinSecMs(s32* out_minutes, s32* out_seconds, s32* out_centiseconds);
void gmClearPlayTime(void);
void gmGetRaceLapMinSecMs(s32 player, s32 lap, s32* out_value, s32* out_minutes, s32* out_seconds, s32* out_centiseconds, s32* out_flag);
void gmSetRaceLapRecord(s32 a, s32 b, s32 w);
void gmGetRaceBestLapMinSecMs(s32 player, s32* out_minutes, s32* out_seconds, s32* out_centiseconds);
s32 gmGetRaceLapTime(s32 a, s32 b);
s32 gmGetRaceLastLapTime(s32 a);
s32 gmIsPermaDeathEnabled(void);
s32 gmGetEnemyReq(void);
s32 gmGetItemReq(void);
void fn_gmRestoreGameTempo(void);
s32 gmCheckEventsEnabled(void);
void gmStoreDirectionPort(s32 direction_port);
s32 gmGetMinorFrame(void);
void gmCountMinorFrame(void);
void gmSetMinorExitTimer(s32 timer);
s32 gmGetMiniMapDotPly(s32 slot);
void gmSetReplay(s32 is_replay);
s8 gmGetPatchMin(void);
f32 plGetCityStatNum(s32 idx, s32 stat, s32 flag);
s32 gmGetPlyNumRange(void);
s32 gmGetPliconRange(void);
s8 gmIsAirRideCourse(void);
s32 fn_gmIsRace3DAutoDemo(void);
s16 gmGetAirRideLaps(void);
s16 gmGetAirRideTimeLimit(void);
void gmSetTopRideUraBGM(s8 ura_bgm);
void gmSetTopRideUnlockedItems(s8 piyorin_on, s8 dareyanen_on, s8 lantern_on);
s16 gmGetCityTimer(void);
s8 plGetStadiumRacePlacement(s8 player);
s32 plGetStadiumRaceTime(s8 player);
s32 gmGetRaceResultLap(s8 player);
s8 gmGetRaceResultFinished(s8 player);
s32 plGetStadiumPoints(s8 player);
f32 plGetStadiumDistance(s8 player);
void gmInitMenuObjects(void);
void fn_gmInitTitleObjects(void);
void gmFreeShadowsAndStage(void);
s8 AirRideSelect_GetCourseIndex(s8 kind);
extern s8 AirRideSelect_CourseTable[10]; /* the course of each entry of the Air Ride map select (9 = random) */
s8 Icon_GetCKindLinear(s8 idx);
s8 Icon_GetCKind(s8 row, s8 col);
s8 gmGetMenuStadiumGroup(s8 idx);
s8 StadiumSelect_GetStadiumKind(s8 idx);
GmStadiumSel* gmGetStadiumSel(void);
s8 StadiumSelect_GetStadiumIndex(s8 kind);
s8 Menu_StadiumGroupToResultKind(s8 group);
void gmClearSoundTestSong(void);
void gmInitTopRideRaceInfo(s8 mode);
void gmSetTopRidePlayerKind(s8 player, s8 kind);
s8 gmGetTopRidePlayerKind(s8 player);
void gmSetTopRideColor(s8 player, s8 color);
void gmSetTopRideHandicap(s8 player, s8 handicap);
void gmSetTopRidePort(s8 player, s8 port);
void gmSetTopRideCpuLevel(s8 player, s8 cpu_level);
s8 gmGetTopRideMachine(s8 player);
void gmSetTopRideMachine(s8 player, s8 machine);
void gmSetTopRideRumble(s8 player, s8 rumble);
u8 gmGetTopRideResultRank(s8 player);
s32 gmGetTopRideRaceFrames(s8 player);
s32 gmGetTopRideCourseRecord(void);
s64 gmGetTopRideRecordDate(void);
s8 gmIsStadiumUnlocked(s8 kind);
s8 gmGetStadiumResultKind(s8 idx);
s8 gmIsAirRideRewardUnlocked(s8 id);
s8 gmIsCityRewardUnlocked(s8 id);
s8 gmIsRiderUnlocked(s8 kind);
s8 fn_gmIsAirRideMovieUnlocked(s8 movie); /* 1: the special machine intros (Air Ride reward 0x23), 2: the ending (0x24); else 0 */
void gmSetAllClearcheckerFlags(void);
s8 Pause_CheckStatsUnlocked(void);
BOOL gmIsLegendaryAssembling(void);
BOOL gmIsLegendaryHitstopActive(void);

/* the race / autodemo / player-select functions (0x8000C9F4..0x800460BC). */
f32 gmGetStadiumHpRatioGap(void);
BOOL AirRide_CheckToPlayTutorialMovie(void);
void AirRide_SetTutorialMovieShown(void);
BOOL TopRide_CheckToPlayTutorialMovie(void);
void TopRide_SetTutorialMovieShown(void);
BOOL CityTrial_CheckToPlayTutorialMovie(void);
void CityTrial_SetTutorialMovieShown(void);
s32 TitleScreen_CheckToSkipOpMovie(void);
void gmInitResetState(void);
/* the boot / reset state (.sbss 0x805DD540, 0x8). gmInitResetState sets it up: reset_kind = 1 after a hot reset
 * (OSGetResetCode() == 0x80000000), else 0; reset_request = 0. gmResetGame sets reset_kind to 1 / 2 / 3; the boot menu
 * (CardPrompt_MajorEnter, CardPrompt_MajorExit) switches on reset_kind. reset_request is set to 1 on a reset-switch
 * press with the disk in (gmUpdateFrames, lbneterror.c) and to 2 by lbneterror.c / gmlanmenu; the scene loop
 * (gmRunScene, gmMainLoop) checks it. */
typedef struct ResetState {
    s32 reset_kind; /* how the game came to boot (gmResetGame / gmInitResetState): 0 power-on, 1 restart (OSGetResetCode() == 0x80000000; gmResetGame's default), 2 network on or in-game reset (reset_request 2), 3 from major 0xD (progressive prompt); CardPrompt_MajorEnter / MajorExit pick the next major from it (0 / 1 title with / without the opening movie, 2 main menu) */
    s32 reset_request;                  /* 0 none, 1 reset switch, 2 in-game reset (see above); cleared by gmInitResetState */
} ResetState;
extern ResetState gmResetState;
u8* gmGetTitleState(void); /* &title_state, the title state machine's state (mnCreateTitle / mnTitleThink: >= 3) */
void TitleScreen_MovieGX(struct HSD_GObj* gobj, u32 pass); /* render callback (GObj_RenderFunc) */
void TitleScreen_Think(void);
void OpeningMovie_GX(struct HSD_GObj* gobj, u32 pass); /* render callback (GObj_RenderFunc) */
s8 TitleScreen_SelectRandomMachine(void);
void TitleScreen_SetupDemoMachines(void);
void AirRide_RandomStageSelect(void);
void TopRide_RandomStageSelect(void);
s8 TitleScreen_SelectRandomCityMachine(void);
void TitleScreen_SetupCityDemoMachines(void);
void Pad_UpdateButtonGroups(s32 i);
void Pad_UpdateRapid(s32 i);
void Pad_Update(void);
void Pad_Init(void);
s32 debug_quit(s32 ev);
void gmStartRaceBgm(void);
void Respawner_Update(void);
void gmRaceUpdateLaps(void);
s32 gmRaceUpdateLapSection(s32 i);
void gmRaceUpdateRankByTime(void);
void gmRaceUpdateRankByScore(void);
void gmRaceUpdateRankByDistance(void);
s32 gmCheckRaceGoal(s32 player);
s32 gmUpdateAirGlider(s32 idx);
struct HitObject;
void fn_80010FA8(struct HitObject* victim, struct HitObject* attacker);
void Game_CreateHitRiderIcon(s32 a, s32 b, s32 c);
void fn_Game_AddHitIcon(s32 idx, s32 b);
void Game_Think(struct HSD_GObj* gobj);
void Game_UpdatePause(void);
void gmFreeRaceUserData(void* gp);
void gmInitViews(void);
void gmCreateManagerGObj(void);
s32 gmGetRaceTimer(void);
void gmSetIntroFade(void);
void gmClearIntroFade(void);
void AirRide_CopySettingsToGame(void);
void gmApplyGameTempo(void);
void gmCreateRacePlayer(s8 player);
void gmCreateRaceCameras(void);
void Game_MinorLoad(void);
void Game_MinorExit(void);
void gmApplyHandicapStats(void);
void gmSetTimeAttackAccelBonus(s32 a);
void fn_gmGetDefaultDamageScales(f32* a, f32* b);
void gmUpdateRaceDistGaps(void);
void gmUpdateBoostLevels(void);
void gmTickBoostLevels(void);
void CityTrial_GrowCpuStats(void);
s8 MainMenu_GetSoundTestSong(void);
void MainMenu_SetSoundTestSong(s8 song);
void MainMenu_ClearSoundTestSong(void);
u8 MainMenu_GetOptionScene(void);
void MainMenu_Think(void);
void MainMenu_InitSelectData(void);
void MainMenu_LoadSavedOptions(void);
void MainMenu_InitCursor(void);
void MainMenu_SetCursorToLan(void);
void AirRideSettings_UpdateCursor(s8 a, s8 b);
void AirRideSettings_SelectItem(s8 a, s8 b);
void AirRideSettings_DeselectItem(s8 a, s8 b);
void AirRideSettings_Think(void);
void AirRideSettings_LoadValues(void);
void AirRideSettings_InitSelectData(void);
void AirRideSettings_ClearLoadingLeave(void);
void AirRideSettings_CreateItemContents(s8 i, s8 j);
void AirRideSettings_StoreValues(void);
void TopRideSettings_SelectItem(s8 a, s8 b);
void TopRideSettings_DeselectItem(s8 p, s8 q);
void TopRideSettings_Think(void);
void TopRideSettings_LoadValues(void);
void TopRideSettings_StoreValues(void);
void TopRideSettings_InitSelectData(void);
void TopRideSettings_ClearLoadingLeave(void);
void TopRideSettings_InitOptions(void);
void TopRideSettings_CreateItemContents(s8 i, s8 j);
void CitySettings_UpdateCursor(s8 a, s8 b);
void CitySettings_Think(void);
void CitySettings_LoadValues(void);
void CitySettings_InitSelectData(void);
void CitySettings_ClearLoadingLeave(void);
void gmAssignLinkViews(void);
void CSS_airRide_UpdateUraBGM(void);
void CSS_airRide_StorePlayers(void);
void CSS_airRide_UpdateSelplyCursor3(s8 player, s8 bar);
s8 gmIsAirRideCKindUnlocked(s8 a);
void AirRide_PopulateSelectIcons(void);
void CSS_airRide_PushCursorOrder(s8 port);
void CSS_airRide_RestoreCursorOrder(void);
void CSS_airRide_PushStateOrder(s8 player, s8 team);
void CSS_airRide_RestoreStateOrder(s8 state);
void CSS_airRide_InitStateOrder(s8 state);
void CSS_airRide_PushIconOrder(s8 port, s8 icon);
void CSS_airRide_RestoreIconOrder(void);
void CSS_airRide_InitIconOrder(void);
void CSS_airRide_RemoveCpuPlayers(s8 port); /* the input grabbers pass the port; the body does not read it */
void CSS_airRide_RemoveIconRowSlot(s8 port, s8 icon);
void CSS_airRide_RestoreIconRowSlots(void);
void CSS_airRide_InitIconRowSlots(void);
void CSS_airRide_FillCpuPlayers(s8 port);
s8 fn_CSS_airRide_chooseVehicleInputGrabber(s8 p);
void fn_CSS_airRide_inputGrabber(void);
void CSS_airRide_FreeTimeInputGrabber(void);
void CSS_airRide_Main(void);
void CSS_airRide_InitSelectData(void);
void CSS_airRide_SetLoadingLeave(void);
void CSS_airRide_ClearLoadingLeave(void);
void CSS_airRide_RaceUpdate(void);
void CSS_airRide_FreeTimeUpdate(s8 player);
void CSS_topRide_PushCursorOrder(s8 player);
void CSS_topRide_RestoreCursorOrder(void);
void CSS_topRide_UpdateSelplyCursor1m2d(s8 player);
void CSS_topRide_JoinThink(s8 p);
void CSS_topRide_CursorThink(s8 port);
void CSS_topRide_Think(void);
void CSS_topRide_SoloPanelThink(s8 port);
void CSS_topRide_InitSelectData(void);
void CSS_topRide_SetLoadingLeave(void);
void CSS_topRide_ClearLoadingLeave(void);
void CSS_topRide_Init(void);
void CSS_topRide_SoloInit(s8 port);
void gmPreloadTopRideCourse(void);
void CitySelect_StorePlayers(void);
void CitySelect_UpdateSelplyHandiCtLevel(s8 port, s32 a, s32 b);
void CitySelect_CreateMachineIcons(void);
void CitySelect_RestoreCursorOrder(void);
void CitySelect_RestoreStateOrder(s8 state);
void CitySelect_InitStateOrder(s8 state);
void CitySelect_InitIconOrder(void);
void CitySelect_InitIconRowSlots(void);
void CitySelect_AddCpuPlayers(s8 port);
void CitySelect_RemoveCpuPlayers(s8 port); /* the input grabbers pass the port; the body does not read it */
s8 CitySelect_TrialJoinInput(s8 port);
void CSS_airRide_AddIconRowSlot(s8 port, s8 icon, s8 mode);
s8 CSS_airRide_ChangeColor(s8 player, s8 dir);
s8 CSS_topRide_ChangeColor(s8 port, s8 dir);
void CitySelect_UpdateSelplyCursor3Ct(s8 idx, s8 bar);
s8 CitySelect_ChangeColor(s8 player, s8 dir);
void CitySelect_PushStateOrder(s8 player, s8 team);
void CitySelect_PushIconOrder(s8 port, s8 icon);
void CitySelect_AddIconRowSlot(s8 port, s8 icon, s8 mode);
s8 CitySelect_HandicapInput(s8 player);
s8 CitySelect_PanelCursorInput(s8 player);
s8 CitySelect_TrialSettingInput(s8 port);
s8 CitySelect_InputUpdate(s8 port);
s8 CitySelect_StadiumMachineInput(s8 port);
s8 CitySelect_StadiumSettingInput(s8 port);
s8 CitySelect_StadiumReadyInput(s8 port);
s8 CitySelect_FreeMachineInput(s8 port);
s8 CitySelect_MoveMachineCursor(s8 player);
s8 CitySelect_FreeReadyInput(s8 port);
s8 CitySelect_IsReadyToStart(void);
void CitySelect_Think(void);
void CitySelect_InitSelectData(void);
void CitySelect_SetLoadingLeave(void);
void CitySelect_ClearLoadingLeave(void);
void CitySelect_LoadCityTrial(void);
void CitySelect_LoadStadium(void);
void CitySelect_LoadFree(void);
void AirRideSelect_PickRandomCourse(void);
void AirRideSelect_Think(void);
void AirRideSelect_InitSelectData(void);
void AirRideSelect_SetLoadingLeave(void);
void AirRideSelect_ClearLoadingLeave(void);
void TopRideSelect_PickRandomCourse(void);
void TopRideSelect_Think(void);
void TopRideSelect_InitSelectData(void);
void TopRideSelect_SetLoadingLeave(void);
void TopRideSelect_ClearLoadingLeave(void);
void gmSetAirRideMenuPort(s8 port);
s8 gmGetAirRideMenuPort(void);
void gmSetAirRideCourseSelect(s8 course_select);
s8 gmGetAirRideCourseSelect(void);
void gmSetAirRideLoserPort(s8 port);
s8 gmGetAirRideLoserPort(void);
void gmSetSelectedStage(s8 stage_kind);
s8 gmGetSelectedStage(void);
void gmSetAirRideUraBGMPads(s32 pads);
s32 gmGetAirRideUraBGMPads(void);
void gmAddAirRideWin(s8 player);
s8 gmGetAirRideWinCount(s8 player);
void AirRide_InitDemoOptions(void);
void AirRide_SelectFirstMinor(s32 arg0);
GmSettings374* gmGetTopRideData(void);
s8 gmGetTopRideMode(void);
void gmSetTopRideMenuPort(s8 port);
s8 gmGetTopRideMenuPort(void);
void gmSetTopRideCourseSelect(s8 course_select);
/* the gm+0x374 Top Ride settings setters (gmtopridesettings.c's TopRideSettings_StoreValues stores the menu's choices through
 * them); gmSetTopRideLaps stays local there: its caller passes an s16 as s8 (extsb), the definition takes u8. */
void gmSetTopRideItemAmount(s8 item_amount);
void gmSetTopRideItemKind(s8 item_kind);
void gmSetTopRideYakumono(s8 yakumono);
void gmSetTopRideBoostMode(s8 boost_mode);
void gmSetTopRideCameraKind(s8 camera_kind);
void gmSetTopRideCameraAngle(s8 camera_angle);
void gmSetTopRideGameTempo(s8 game_tempo);
void gmSetTopRideLoserPort(s8 port);
s8 gmGetTopRideLoserPort(void);
void gmSetTopRideCourseLaps(s8 course_laps);
s8 gmGetTopRideCourseLaps(void);
void gmSetTopRideUraBGMPads(u8 pads);
u8 gmGetTopRideUraBGMPads(void);
void gmAddTopRideWin(s8 player);
void gmInitTopRideDemoRaceInfo(void);
void TopRide_SelectFirstMinor(s32 arg0);
void gmAddCityWin(s8 player);
u8 gmGetCityWinCount(s8 player);
void gmAddStadiumWin(s8 player);
u8 gmGetStadiumWinCount(s8 player);
void gmSelectRandomStadium(void);
void CityTrial_Init(void);
void CityTrial_SelectFirstMinor(s32 arg0);
void CityTrial_ApplyStadiumDesc(void);
void gmInitStadiumState(void);
s8 gmAdvanceStadiumRound(void);
void gmInitDededeStats(void);
f32 gmGetDededeHp(void);
f32 gmGetPlayersHpTotal(void);
void gmUpdateDededeCheat(void);
void gmReplayExitThink(void);
void gmPauseThink(void);
void gmClearAirRideRecords(void);
void gmClearTopRideRecords(void);
void gmClearStadiumRecords(void);
void gmClearAirRideNewRecord(s32 kind, s32 idx);
s32 gmUpdateAirRideRecords(void);
s32 gmGetTopRideRecord(s32 kind, s32 i, GmTimeRecord10* out);
void gmClearTopRideNewRecord(s32 kind, s32 i);
s32 gmUpdateTopRideRecords(void);
void gmClearStadiumNewRecord(s32 i);
s32 gmUpdateStadiumRecord(void);
void AirRideResult_Think(void);
void AirRideResult_SetFadeFromWhite(void);
void AirRideResult_SortPorts(void);
void AirRideResult_InitResult(s8 players, s8 course);
void AirRideResult_InitResult2(s8 players, s8 course);
void AirRideResult_InitResult4(s8 players, s8 course);
void TopRideResult_Think(void);
void TopRideResult_SetFadeFromWhite(void);
void ResultScreen_Think(void);
void ResultScreen_SetFadeFromWhite(void);
void ResultScreen_SortPorts(void);
void ResultScreen_SetResultAllrankCt(s8 total, s8 mode);
void gmInitCityOptions(void);
void gmInitDededePlayer(void);
void MnRadar_InputThink(void);
void MnRadar_InitPlayers(void);

s8 gmGetAirRideRule(void);
s8 gmGetResultBoardCtKind(s8 rule);
struct HSD_GObj* gmCreateFrameCountText(u16 class_id, u8 p_link, u8 obj_kind, u8 render_prio);
void gmInitSaveData(void);

/* signed getters: every caller tests the result as s8 */
s8 gmGetRumble(s8 port);
s8 gmGetStadiumGroup(s8 kind);
s8 gmGetTopRideItemAmount(void);
s8 gmGetTopRideItemKind(void);
s8 gmGetTopRideYakumono(void);
s8 gmGetTopRideBoostMode(void);
s8 gmGetTopRideCameraKind(void);
s8 gmGetTopRideCameraAngle(void);
s8 gmGetTopRideGameTempo(void);
s8 gmIsStadiumOpen(s8 kind);
s8 gmIsStadiumAvailable(s8 kind);
s8 plGetViewIndex(s32 i);
s8 gmGetTopRideCourse(void);
s8 gmGetTopRideLaps(void);
void gmSetTopRideLaps(s8 laps);
#ifdef __cplusplus
}
#endif

/* the gmdialogue-range functions (0x800460BC..0x8004788C). */
void StadiumSelect_InitSelectData(void);
void StadiumSelect_SetLoadingLeave(void);
void StadiumSelect_ClearLoadingLeave(void);

void StadiumSelect_Think(void);

struct GmClearChecker2* gmGetClearcheckerCityP(void);
f32 gmGetStartAnimFrame(s32 player);

/* forwarders whose only caller kept a copy (between gmglobal's own functions) */
void fn_gmRaceGetDefaultDamageScales(f32* a, f32* b); /* 0x800095A0 */
void fn_gmGetLapTimeMinSecMs(s32* out_minutes, s32* out_seconds, s32* out_centiseconds); /* 0x80009B9C */
void gmSetSoundTestSong(s8 v); /* 0x8000BBF0 */

struct HSD_GObj;
void gmSetLegendaryAssemblyGObj(struct HSD_GObj* gobj);
void gmSetLegendaryHitstopGObj(struct HSD_GObj* gobj);
struct HSD_GObj* gmGetLegendaryHitstopGObj(void);
void CardPrompt_SetCardUnusable(void);

s32 gmGetFreezeGameFlag(void);
s8 gmIsStadiumNew(s8 kind);
s8 gmGetRaceRetired(s32 i);
s8 MainMenu_GetMajorKind(void);
s8 gmIsAirRideCourseSelectOn(void);
s8 gmIsTopRideCourseSelectOn(void);

struct HSD_GObj;
void fn_gmDestroyFrameCountText(struct HSD_GObj* gobj);

s32 fn_gmIsLegendaryAssemblyFreeze(void);
struct GmSceneProcs;
void Debug_GlobalPadHotkeyCheck(GmFreezeCallbacks* cb);
void gmInitMinorScene(struct GmSceneProcs* procs);
BOOL fn_gmShouldResetGameCache(void);
s32 gmGetPlyHudView(s32 i);
void gmSetLaps(s8 laps);
s8 CSS_airRide_JoinInput(s8 p);
s8 CSS_airRide_CpuSettingInput(s8 p);
void CSS_topRide_PanelThink(s8 port);
void CSS_topRide_SoloThink(s8 port);
s8 CitySelect_StadiumJoinInput(s8 p);
s8 CitySelect_FreeJoinInput(s8 port);
s32 gmIsProgressiveAsking(void);
s8 fn_CSS_airRide_inputGrabberReadyScreen(s8 p);

s32 gmGetAirRideRecord(s32 kind, s32 idx, GmTimeRecord14* out);

#ifdef __cplusplus
extern "C" {
#endif
s8 CSS_airRide_MoveMachineCursor(s8 player);
s8 gmGetTopRideWinCount(s8 player);
s8 gmGetMenuStadiumSelection(void);
void gmSetTopRideCourse(s8 course);
void gmSetMap(s8 map);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
void gmSetAirRideMode(s8 mode);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
void gmSetTopRideMode(s8 mode);

s32 gmIsDestructionDerby(void);
s32 gmIsKirbyMelee(void);

s8 gmGetCurrentMajor(void);
void gmSetNextMajor(s8 id);
#ifdef __cplusplus
}
#endif

#endif
