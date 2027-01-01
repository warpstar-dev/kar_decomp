#ifndef GAME_MNPANEL_H
#define GAME_MNPANEL_H

/*
 * The menu GObj user data (0x1F0 bytes from mnAddElementData, mnlib.h MnObjHead first) per scene set: each menu builds one GObj
 * per MnGlobal scene set (mnglobal.h) and keeps that set's state from 0xC on. One struct per set,
 * Mn<Menu><Set>Panel (the refs/kar_wj spelling of MnSelruleNumPanel / -StadiumPanel / -CursorPanel); the set is
 * the one whose GObj the users read: d-><menu>.<set>.gobj[..]->user_data, mnAddElementData on a GObj built from
 * <set>.scene_models, or a proc registered on that GObj with HSD_GObj_SetupProc.
 * Members: xNNN = offset; names from refs/kar_wj (selrule).
 * Sets with the same layout keep separate structs: nothing shows they are one kind.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnlib.h"

/* The options menu's (0x8014BA28-0x8014DE38, mnCreateSoundCursor ..) generic view, also used by later menus
 * that only touch the four state bytes or the three part joints: the head spelled out + var_port..xF + jobj[3]. */
typedef struct MnObj {
    /* 0x00 */ u8 x0[4];
    /* 0x04 */ s32 kind;        /* MnObjHead.kind: mnAddElementData's second argument */
    /* 0x08 */ u8 visible : 1;  /* MnObjHead.visible */
    /* 0x08 */ u8 x8_b : 7;
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ s8 var_port;   /* mnCreateSelplyWin / ..Ct: the player whose cursor picked, beside the window's slot; no reader */
    /* 0x0D */ s8 var_slot;
    /* 0x0E */ s8 xE;
    /* 0x0F */ s8 xF;
    /* 0x10 */ HSD_JObj* jobj[3];
    /* 0x1C */ u8 pad1C[0x1F0 - 0x1C];
} MnObj; /* size 0x1F0 */

/* mainmenu.bg */
typedef struct MnMainMenuBgPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 idx;
    u8 padD[0x10 - 0xD];
    /* 0x10 */ s32 timer;
    /* 0x14 */ GXColor col;
    /* 0x18 */ HSD_JObj* color_jobj; /* joint 1: its material's diffuse colour is col */
} MnMainMenuBgPanel;

/* mainmenu.cursor */
typedef struct MnMainMenuCursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 broadband;        /* GmMainMenu.broadband (MainMenu_UpdateModeMenu's last argument); mnSelectCursor's second argument: while 0, jobj[4] uses frames 2/3 instead of 0/1 */
    /* 0x0D */ s8 animating; /* 1 while the proc mnCursorThink shows the joints one by one */
    /* 0x0E */ s8 timer;     /* frames since the start; jobj[shown] appears when it reaches var_mnCursorShowTimes[shown] */
    /* 0x0F */ s8 selected;  /* the highlighted joint (frame 1, or 3 for jobj[4]; mnSelectCursor / mnDeselectCursor) */
    /* 0x10 */ s8 shown;     /* joints shown so far (5: done) */
    u8 pad11[0x14 - 0x11];
    /* 0x14 */ HSD_JObj* jobj[5]; /* joints 1, 5, 2, 4, 3 (mnCreateCursor) */
} MnMainMenuCursorPanel;

/* mainmenu.dvd (built by mnCreateDvd, proc mnDvdThink) */
typedef struct MnMainMenuDvdPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 state;     /* 0 idle; 1 (mnStartDvdIntro / mnSetDvdActive) runs var_state_jobj for 9 frames, then 4: it stopped, var_loop_jobj
                                running; from 4, mnSetDvdActive starts 2 (var_state_jobj at frame 10, back to 1 at timer 19) or 3 (stops it at
                                timer 19, then 0) */
    /* 0x0D */ s8 timer;     /* frames in the current state (var_state_jobj's start frame when a state begins) */
    /* 0x0E */ s8 padE;
    /* 0x0F */ s8 padF;
    /* 0x10 */ HSD_JObj* var_state_jobj; /* its anim plays in states 1..3, started at timer; joint 1 */
    /* 0x14 */ HSD_JObj* var_loop_jobj; /* joint 2: its animations loop (mnCreateDvd) */
    /* 0x18 */ HSD_JObj* x18;
    /* 0x1C */ HSD_JObj* x1C;
} MnMainMenuDvdPanel;

/* mainmenu.mark */
typedef struct MnMainMenuMarkPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 state;     /* 0 idle; 1 (mnOpenMark) shows the mark: change_jobj unhidden at timer 5, then mnMarkThink
                                calls the icon menu (10/20/30/other); 2 (mnCloseMark) hides it: change_jobj hidden at timer 5, then
                                mnHideElement */
    /* 0x0D */ s8 timer;     /* counts the state down from 9 */
    /* 0x0E */ s8 icon_timer; /* mnChangeMarkIcon sets 0x13 and restarts change_jobj's anim; mnMarkThink counts it down, at 10
                                * shows the new icon on icon_jobj, at 0 stops change_jobj's anim */
    /* 0x0F */ s8 icon; /* the mark's icon: icon_jobj's frame (mnOpenMark / mnSetMarkIcon) and the menu
                                * mnMarkThink opens once the mark is in (10 / 20 / 30 / other) */
    /* 0x10 */ s8 fade_color;          /* colour index into the two fade tables (mnMarkThink) */
    /* 0x11 */ s8 x11;
    u8 pad12[0x14 - 0x12];
    /* 0x14 */ s32 fade_steps;         /* fade steps left */
    /* 0x18 */ f32 frame;    /* advanced by rate every frame; past 360 it restarts var_spin_jobj's animations (HSD_JObjReqAnimAll) */
    /* 0x1C */ f32 rate;     /* var_spin_jobj's animation rate (JObj_SetAllAOBJRateByFlags), eased down by 0.0125 */
    /* 0x20 */ GXColor var_spin_color;     /* var_spin_jobj's diffuse colour; faded towards var_mnMarkSpinColors[fade_color] */
    /* 0x24 */ GXColor var_mark_color;     /* faded towards var_mnMarkColors[fade_color] */
    /* 0x28 */ HSD_JObj* change_jobj; /* joint 3: its animation plays on mnOpenMark (from frame 10; shown at timer 5), mnCloseMark (from
                     * 0; hidden at timer 5) and mnChangeMarkIcon (from 0, covering the icon switch at icon_timer 10) */
    /* 0x2C */ HSD_JObj* icon_jobj; /* joint 10 (mnCreateMark), shown at frame icon */
    /* 0x30 */ HSD_JObj* open_jobj; /* joint 2: frame 0 on mnOpenMark, 10 on mnCloseMark; mnMarkThink stops it when the state ends */
    /* 0x34 */ HSD_JObj* var_spin_jobj; /* its animation runs at rate (frame) */
    /* 0x38 */ HSD_JObj* var_mark_jobj;
} MnMainMenuMarkPanel;

/* mainmenu.movie */
typedef struct MnMainMenuMoviePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 state;  /* mnOpenMoviePanel / mnCloseMoviePanel / mnReopenMoviePanel start 1 / 2 / 3 (the anim frame var_mnMoviePanelFrames[state]); 0 idle */
    /* 0x0D */ s8 timer;  /* frames left in state 1..3 (mnMovieThink counts it down, then stops the anims and clears state) */
    /* 0x0E */ s8 mode; /* mnSetMovieMode's argument (MainMenu_SetMovieMode: GmMainMenu.main_cursor); movie_jobj's frame */
    /* 0x0F */ s8 padF;
    /* 0x10 */ HSD_JObj* x10;
    /* 0x14 */ HSD_JObj* movie_jobj; /* joint 5: mnMovieThink puts the movie texture (MainMenu_OpenMovie) into its materials */
    /* 0x18 */ HSD_JObj* x18;
    /* 0x1C */ HSD_JObj* x1C;
} MnMainMenuMoviePanel;

/* mainmenu.opdelpanel */
typedef struct MnMainMenuOpdelPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 state; /* 0 idle; 1 (the creator: anim 0) / 2 (the closer: anim 1) until the anim ends, then the proc shows
                     * the page's cursors (1) or frees the panel (2) */
} MnMainMenuOpdelPanel;

/* mainmenu.opdelcursor (mnCreateOpdelcursor, element data 11) */
typedef struct MnMainMenuOpdelcursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 sub_cursor; /* the highlighted row: the anim frame (mnSetOpdelcursorSubCursor from MainMenu_UpdateOpdelCursor: GmMainMenu.sub_cursor) */
} MnMainMenuOpdelcursorPanel;

/* mainmenu.opdelwin */
typedef struct MnMainMenuOpdelwinPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 confirm; /* 0 / 1: the gm's first / second question (GmMainMenu.confirm 1 / 2); frame choice + confirm * 2 */
    /* 0x0D */ s8 choice; /* GmMainMenu.choice (mnSetOpdelwinChoice / mnCreateOpdelwin) */
} MnMainMenuOpdelwinPanel;

/* mainmenu.opmovcursor */
typedef struct MnMainMenuOpmovcursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* var_open_jobj; /* joint 1: its anim opens (from frame 0) and closes (from 5) the row cursor */
    /* 0x10 */ HSD_JObj* sub_cursor_jobj; /* its frame is sub_cursor */
    /* 0x14 */ s8 state;  /* 1 (mnCreateOpmovcursor: var_open_jobj's anim from frame 0) / 2 (mnCloseOpmovcursor: from frame 5; the proc mnOpmovcursorThink
                             frees the panel at the end); 0 idle */
    /* 0x15 */ s8 timer;  /* frames left in state 1 / 2 (4; mnOpmovcursorThink counts it down, then stops var_open_jobj's anim) */
    /* 0x16 */ s8 sub_cursor; /* the highlighted row: sub_cursor_jobj's frame (mnSetOpmovcursorSubCursor from MainMenu_UpdateOpmovCursor: GmMainMenu.sub_cursor) */
} MnMainMenuOpmovcursorPanel;

/* mainmenu.oprumcont */
typedef struct MnMainMenuOprumcontPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* rumble_jobj; /* joint 1: its anim plays when the port's controller rumbles (MainMenu_OprumThink) */
    /* 0x10 */ HSD_JObj* port_jobj; /* joint 2: its frame is port */
    /* 0x14 */ s8 port; /* the controller port (mnCreateOprumcont's i); placed at mnGetOprumpanelPos(port), port_jobj's frame */
} MnMainMenuOprumcontPanel;

/* mainmenu.oprumonoff */
typedef struct MnMainMenuOprumonoffPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* the controller port (mnCreateOprumonoff's i); placed at mnGetOprumpanelPos(port) */
    /* 0x0D */ s8 rumble; /* the frame: 1 on / 0 off (GmMainMenu.rumble[port]), 2 no pad (mnSetOprumonoff via MainMenu_SetOprumonoff) */
} MnMainMenuOprumonoffPanel;

/* mainmenu.oprumpanel */
typedef struct MnMainMenuOprumPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobjs[4]; /* GObj joints 3..6 */
    /* 0x1C */ Vec3 pos[4]; /* world positions of jobjs[] (mnGetOprumpanelPos returns one) */
    /* 0x4C */ s8 state; /* 0 idle; 1 (the creator: anim 0) / 2 (the closer: anim 1) until the anim ends, then the proc clears
                     * it (1) or destroys the panel with the oprumcont / oprumnocon / oprumonoff elements (2) */
} MnMainMenuOprumPanel;

/* mainmenu.opsndpanel */
typedef struct MnMainMenuOpsndPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 state; /* 0 idle; 1 (the creator: anim 0) / 2 (the closer: anim 1) until the anim ends, then the proc shows
                     * the page's cursors (1) or frees the panel (2) */
} MnMainMenuOpsndPanel;

/* mainmenu.opsndcursor0 (mnCreateSoundCursor, element data 0x12) */
typedef struct MnMainMenuOpsndcursor0Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 sub_cursor; /* the highlighted row: the anim index (mnSetOpsndcursor0SubCursor from MainMenu_UpdateOpsndCursor: GmMainMenu.sub_cursor) */
} MnMainMenuOpsndcursor0Panel;

/* mainmenu.opsndframe (mnCreateSoundOptionSelection, element data 0x13) */
typedef struct MnMainMenuOpsndframePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 state; /* 0 idle; 1 (the creator: anim 0) / 2 (mnCloseSoundOptionSelection: anim 1) until the anim ends */
} MnMainMenuOpsndframePanel;

/* mainmenu.opsndcursor1 (mnCreateOpsndcursor1, element data 0x14): the sound page's row 0, the sound mode */
typedef struct MnMainMenuOpsndcursor1Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 selected;   /* 1 / 0 from MainMenu_SelectOpsndRow / DeselectOpsndRow (mnSetOpsndcursor1Selected): jobj[sound_mode] at frame 1 / 2 */
    /* 0x0D */ s8 sound_mode; /* the chosen mode, 0..2 (mnSetOpsndcursor1SoundMode from MainMenu_SetOpsndValues / SetOpsndSoundMode) */
    u8 padE[0x10 - 0xE];
    /* 0x10 */ HSD_JObj* jobj[3]; /* joints 2, 1, 3: one per mode */
} MnMainMenuOpsndcursor1Panel;

/* mainmenu.opsndcursor2 (mnCreateOpsndcursor2, element data 0x15): the sound page's row 1, the BGM balance */
typedef struct MnMainMenuOpsndcursor2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 selected; /* 1 / 0 from MainMenu_SelectOpsndRow / DeselectOpsndRow (mnSetOpsndcursor2Selected): jobj[0]'s frame */
    /* 0x0D */ s8 balance;  /* the BGM balance (mnSetOpsndcursor2Balance from MainMenu_SetOpsndValues / MainMenu_SetOpsndcursor2Balance: GmMainMenu.bgm_balance): jobj[1]'s
                             * translate x */
    /* 0x0E */ s8 timer;    /* 2 when balance changes; mnOpsndcursor2Think stops jobj[1]'s anim when it runs out */
    u8 padF;
    /* 0x10 */ HSD_JObj* jobj[2]; /* joints 1 (the row) and 4 (the slider) */
} MnMainMenuOpsndcursor2Panel;

/* mainmenu.opsndcursor3 (built by mnCreateOpsndcursor3, proc mnOpsndcursor3Think): the sound options' third row
 * (MainMenu_SelectOpsndRow / MainMenu_DeselectOpsndRow pass 1 / 0 to mnSetOpsndcursor3Selected for row 2) */
typedef struct MnMainMenuOpsndcursor3Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 selected; /* 1 / 0 from MainMenu_SelectOpsndRow / DeselectOpsndRow for row 2 (mnSetOpsndcursor3Selected): the frame of all three joints */
    /* 0x0D */ s8 padD;
    /* 0x0E */ s16 value;    /* mnSetOpsndcursor3Value: shown as two digits, tens on jobj[1], ones on jobj[2] */
    /* 0x10 */ HSD_JObj* jobj[3]; /* joints 1, 3, 2 */
} MnMainMenuOpsndcursor3Panel;

/* mainmenu.panel */
typedef struct MnMainMenuPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 name;       /* the menu name shown (mnAnimateMenuNameInitial / Advance / Regress store it; name_jobj's frame) */
    /* 0x0D */ s8 animating;  /* 1 while the name animation runs (mnPanelThink clears it when timer runs out) */
    /* 0x0E */ s8 timer;      /* frames left of it (10; mnPanelThink shows the new name at 5) */
    /* 0x0F */ s8 var_description_timer;         /* frames left of var_description_jobj's animation (6 / 8; mnPanelThink resets it to frame 0 at 0) */
    /* 0x10 */ HSD_JObj* var_description_jobj; /* joint 3: its texture anim plays when the description text changes (after every mnSetDescription) */
    /* 0x14 */ HSD_JObj* var_change_jobj; /* joint 6; the animations start it at frame 20 / 0 / 10 (Initial / Advance / Regress) */
    /* 0x18 */ HSD_JObj* name_jobj;
    /* 0x1C */ HSD_JObj* var_hidden_on_change; /* hidden (0x10) while the name animates */
} MnMainMenuPanel;

/* selply.abtn */
typedef struct MnSelplyAbtnPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* the port (the selply.abtn.gobj slot); >= 2 picks anims 2 / 3 (selplyct.abtn twin) */
    /* 0x0D */ s8 pkind; /* the board's player kind (mnSetSelplyAbtnKind / mnCreateSelplyAbtn from the gm's pkind[p]); 4 picks anim 0 / 2, else 1 / 3 */
    /* 0x0E */ s8 padE;
    /* 0x0F */ s8 padF;
    /* 0x10 */ HSD_JObj* x10;
    /* 0x14 */ s8 x14;
    /* 0x15 */ s8 x15;
} MnSelplyAbtnPanel;

/* selply.board / selplyct.board: one 0x38-byte entry per player after the head (every user indexes e[i] at user_data +
 * 0xC + i * 0x38).  The creators (mnCreateSelplyBoard / mnCreateSelplyBoardCt) take the five joints of player i from
 * GObj joints 1/2/5/4/6 + i * 6 (selply) or + i * 7 (selplyct) and the per-frame procs keep pos[0] / pos[1] at the
 * world positions of jobj[3] / jobj[4].  cursors[cur] is the shown one of the cursors on the board; timer counts 0x2D
 * frames down (s8 loads, mnCycleSelplyBoardCursor / mnCycleSelplyBoardCtCursor).  pkind picks jobj[0]'s frame from
 * mnSelplyBoardFrameTable / mnSelplyBoardCtFrameTable (mnSetSelplyBoardKind / mnSetSelplyBoardCtKind), color is added
 * to it for the kinds 0..2. */
typedef struct MnSelplyBoardEntry {
    /* 0x00 */ s8 pkind; /* the board's player kind (GmAirRideSel.pkind: mnSetSelplyBoardKind / mnSetSelplyBoardCtKind
                     * through CSS_airRide_SetSelplyBoardKind from the input grabbers' setState); 3 -> 4 when
                     * var_pkind_timer runs out (mnSelplyBoardCtThink) */
    /* 0x01 */ s8 color; /* the board's colour (gmGetColorAnimFrame(GmAirRideSel.color)), added to jobj[0]'s frame for pkind 0..2 */
    /* 0x02 */ s8 var_pkind_timer;          /* frames left before kind 3 becomes 4 (mnSelplyBoardCtThink); every setter stores 0 */
    u8 pad3;
    /* 0x04 */ HSD_JObj* jobj[5];
    /* 0x18 */ Vec3 pos[2];
    /* 0x30 */ s8 cursors[4]; /* the ports whose selply.cursor0 sits on this board, in stack order (mnSetSelplyBoardCursors from
                     * CSS_airRide_RestoreCursorOrder / CSS_airRide_PushCursorOrder's sorted list), -1 unused;
                     * mnCycleSelplyBoardCursor shows cursors[cur] and cycles every 0x2D frames */
    /* 0x34 */ s8 cur;
    /* 0x35 */ s8 timer;
    u8 pad36[2];
} MnSelplyBoardEntry; /* size 0x38 */

/* selply.board (ScMenSelplyBoard) */
typedef struct MnSelplyBoardPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ MnSelplyBoardEntry e[4];
    /* 0xEC */ s8 mode; /* mnSetSelplyBoardMode: compared signed */
} MnSelplyBoardPanel;

/* selply.cpos (mnCreateSelplyCpos, element data 0x45; proc mnSelplyCposThink): the board cursor positions, as selplyct.cpos.
 * AirRideSelect_GetCursorPos(mode, idx) returns base + offset[idx]; modes 1 / 3 (the lower boards) move down by base.y - bottom.y,
 * modes 2 / 3 mirror offset x. */
typedef struct MnSelplyCposPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* base_jobj;   /* joint 1: its world position is base; mnSetSelplyCposMode puts it at y 13.9 (mode 1) / 13.1 */
    /* 0x10 */ HSD_JObj* bottom_jobj; /* joint 16: its world position is bottom; mnSetSelplyCposMode puts it at y -10.4 (mode 1) / -10.1 */
    /* 0x14 */ HSD_JObj* jobjs[14];   /* joints 2..15 */
    /* 0x4C */ Vec3 base;
    /* 0x58 */ Vec3 bottom;
    /* 0x64 */ Vec3 offset[14];       /* jobjs[i]'s translation */
    /* 0x10C */ s32 mode : 8;         /* mnSetSelplyCposMode's mode (the gm's GmAirRideSel.two_rows through CSS_airRide_SetSelplyMode, which also gives it to mnSetSelplyPanelMode / mnSetSelplyBoardMode) */
} MnSelplyCposPanel;

/* selply.cursor0 */
typedef struct MnSelplyCursor0Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* var_player_jobj; /* joint 2: shown on a board with a player (pkind < 4; mnSetSelplyCursor0Kind) */
    /* 0x10 */ HSD_JObj* var_empty_jobj; /* joint 1: shown instead of var_player_jobj on a board with no player (pkind >= 4) */
    /* 0x14 */ s8 port; /* the port (the selply.cursor0.gobj slot; mnCreateSelplyCursor0) */
    /* 0x15 */ s8 panel; /* the board the cursor is on (GmAirRideSel.cursor: mnSetSelplyCursor0Pos from the ready-screen
                     * grabber's pick); mnSelplyCursor0Think places the cursor at AirRideSelect_GetCursorPos(panel, 0),
                     * boards 2 / 3 turn it round */
    /* 0x16 */ s8 pkind; /* that board's player kind (mnSetSelplyCursor0Kind from setState / pick): >= 4 shows var_empty_jobj instead of var_player_jobj */
    /* 0x17 */ s8 color; /* the colour anim index (mnSetSelplyCursor0Color from the colour changer) */
    /* 0x18 */ s8 active; /* 1 from mnCreateSelplyCursor0 / mnActivateSelplyCursor0 (shown), 0 from mnDeactivateSelplyCursor0
                     * (hidden); mnGetSelplyCursor0Panel reports panel only while set */
} MnSelplyCursor0Panel;

/* selply.cursor1 */
typedef struct MnSelplyCursor1Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* player_icon; /* joint 4; its frame is the port (mnCreateSelplyCursor1; selplyct.cursor1 twin) */
    /* 0x10 */ HSD_JObj* background; /* joint 3; its frame is color */
    /* 0x14 */ HSD_JObj* arrow; /* joint 2; turned by arrow_rot (0 / -90 / 90 / 180 degrees) */
    /* 0x18 */ s8 port;          /* port (the selply.cursor1.gobj slot) */
    /* 0x19 */ s8 var_pos_idx;
    /* 0x1A */ s8 var_pos_kind;
    /* 0x1B */ s8 arrow_rot; /* 0 / 1 / 2 / 3: arrow's rotation (selplyct.cursor1 twin) */
    /* 0x1C */ s8 color; /* background's frame */
    /* 0x1D */ s8 var_front;
} MnSelplyCursor1Panel;

/* selply.cursor3 */
typedef struct MnSelplyCursor3Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* prev_jobj; /* joint 1: hidden while the bar's value is at its lowest (CSS_airRide_UpdateSelplyCursor3; selplym2d.cursor1's name) */
    /* 0x10 */ HSD_JObj* next_jobj; /* joint 2: hidden while the bar's value is at its highest */
    /* 0x14 */ s8 port; /* the port: its gobj slot (mnCreateSelplyCursor3) */
    /* 0x15 */ s8 bar; /* the gm's bar[port] (mnCreateSelplyCursor3 / mnSetSelplyCursor3Bar): 0 places it at cursor pos 0xA, 1 at 0xB */
    /* 0x16 */ s8 panel; /* the board the cursor is on (the gm's cursor[port]): AirRideSelect_GetCursorPos's first argument */
    /* 0x17 */ s8 x17;
    /* 0x18 */ s8 x18;
} MnSelplyCursor3Panel;

/* selply.cursor5 (mnCreateSelplyCursor5, element data 0x4B) */
typedef struct MnSelplyCursor5Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port;  /* the port (the selply.cursor5.gobj slot) */
    /* 0x0D */ s8 icon;  /* the icon it is on (mnSetSelplyCursor5Icon from the grabbers: GmAirRideSel.icon[o]); AirRideSelect_GetIconPos places it */
    /* 0x0E */ s8 color; /* the anim index (mnSetSelplyCursor5Color through CSS_airRide_SetSelplyCursor5Color: the colour frame, 8 for pkind 4) */
    /* 0x0F */ s8 shown; /* 1 from mnShowSelplyCursor5, 0 from mnHideSelplyCursor5 / the creator; mnGetSelplyCursor5Icon reports icon only while set */
} MnSelplyCursor5Panel;

/* selply.cursor6 */
typedef struct MnSelplyCursor6Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* var_loop_jobj;  /* mnSelplyCursor6Think replays its animation every 15 frames; joint 1: its anim restarts at frame 11 (the ctor mnCreateSelplyCursor6, mnSelplyCursor6Think) or 0 (mnStartSelplyCursor6) */
    /* 0x10 */ HSD_JObj* player_icon; /* joint 3; its frame is idx (selply.cursor1's name) */
    /* 0x14 */ HSD_JObj* color_bar; /* joint 2, at frame color (mnSetSelplyCursor6Color; selplyct.cursor6 twin: hoshi CSS_updatePlayerColorIndicatorBar) */
    /* 0x18 */ s8 idx;        /* the cursor's slot in selply.cursor6.gobj[] */
    /* 0x19 */ s8 panel; /* mnSetSelplyCursor6Pos: the board, AirRideSelect_GetCursorPos's first argument (< 2: element idx + 1, else 4 - idx) */
    /* 0x1A */ s8 shifted;        /* mnSetSelplyCursor6Pos: 1 shifts the cursor 8 units outward */
    /* 0x1B */ s8 color; /* color_bar's frame (mnSetSelplyCursor6Color) */
    /* 0x1C */ s8 var_anim_started;
    /* 0x1D */ s8 timer;      /* frames left (10 / 15); at 0 the proc mnSelplyCursor6Think restarts var_loop_jobj's anim and reloads 15 */
} MnSelplyCursor6Panel;

/* selply.ipos */
typedef struct MnSelplyIposPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* scale_jobj; /* joint 1: its scale is kept in scale */
    /* 0x10 */ HSD_JObj* jobjs[20];
    /* 0x60 */ Vec3 icon_pos[20]; /* jobjs[i]'s world position; AirRideSelect_GetIconPos returns one (as selplyct.ipos) */
    /* 0x150 */ Vec3 scale; /* scale_jobj's scale (HSD_JObjGetScale, with icon_pos) */
    /* 0x15C */ s8 anim_frame; /* the animation frame (mnSetSelplyIposIconNum; 0 at creation) */
} MnSelplyIposPanel;

/* selply.pstart (mnCreateSelplyPstart builds it, element data 0x4D; proc mnSelplyPstartThink) */
typedef struct MnSelplyPstartPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; mnSelplyPstartThink sets 1 when it ends and loops anim 1 */
} MnSelplyPstartPanel;

/* selply.sicon2 */
typedef struct MnSelplySicon2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* the port (the selply.sicon2.gobj slot); also its board: AirRideSelect_GetCursorPos(port, 0xD) places it */
    /* 0x0D */ s8 ckind; /* the character shown (GmAirRideSel.icon_ckind[icon], mnSetSelplySicon2Kind through
                     * CSS_airRide_SetSelplySicon2Kind): the anim index, 0x12 / 0x13 add color to 0x14 / 0x1E */
    /* 0x0E */ s8 color; /* the colour (gmGetColorAnimFrame(GmAirRideSel.color); mnSetSelplySicon2Color / mnSetSelplySicon2Kind) */
    /* 0x0F */ s8 win_closed; /* mnSetSelplySicon2WinClosed: 0 from mnOpenSelplyWin (icon dimmed, 1 unit out), 1 from
                     * mnCloseSelplyWin and at creation (3 units out and up 1, alpha_jobjs at alpha 0.47 / 0.99) */
    /* 0x10 */ HSD_JObj* alpha_jobjs[2]; /* joints 1 and 2: their material alpha follows win_closed (0.47 / 0.99 closed, 0 / 0.4 open) */
} MnSelplySicon2Panel;

/* selplym2d.abtn (mnCreateSelplyAbtnm2d, element data 0xC0) */
typedef struct MnSelplyM2dAbtnPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* the creator's i: its selplym2d.abtn.gobj slot, placed at mnGetSelplyPosm2dPos(port) */
} MnSelplyM2dAbtnPanel;

/* selplym2d.board */
typedef struct MnSelplyM2dBoardPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 pkind[4]; /* mnSetSelplyBoardm2dKind: the player kind; jobjs[i]'s frame is mnSelplyBoardm2dFrameTable[pkind] (+ color for kinds 0 / 1) */
    /* 0x10 */ s8 color[4]; /* the player's colour (gmGetColorAnimFrame(GmTopRideSel.color)) */
    /* 0x14 */ HSD_JObj* jobjs[4];
} MnSelplyM2dBoardPanel;

/* selplym2d.cplv */
typedef struct MnSelplyM2dCplvPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* mnCreateSelplyCplvm2d stores its idx (s8 store); mnSelplyCplvm2dThink positions the element by it */
    /* 0x0D */ s8 frame; /* the frame its setter gives the anim (JObj_AddAnimSetFrameAndRate); -1 keeps it hidden (the show checks it) */
} MnSelplyM2dCplvPanel;

/* selplym2d.cursor0 */
typedef struct MnSelplyM2dCursor0Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* the selplym2d.cursor0.gobj slot; var_mnSelplyTopRideCursorOffsets[port] shifts the cursor */
    /* 0x0D */ s8 panel; /* the board the cursor is on (GmTopRideSel.cursor[port]): mnGetSelplyPosm2dPos's index */
    /* 0x0E */ s8 color; /* color_jobj's frame (gmGetColorAnimFrame(GmTopRideSel.color), or 20) */
    u8 padF;
    /* 0x10 */ HSD_JObj* player_icon; /* joint 3 (mnCreateSelplyCursor0m2d sets its frame to the slot) */
    /* 0x14 */ HSD_JObj* color_jobj; /* joint 1: its frame is color */
    /* 0x18 */ HSD_JObj* prev_jobj; /* joint 2: its anim plays when the cursor moves to a lower board (mnMoveSelplyCursor0m2d's direction 0) */
    /* 0x1C */ HSD_JObj* next_jobj; /* joint 4: its anim plays when the cursor moves to a higher board (direction 1) */
} MnSelplyM2dCursor0Panel;

/* selplym2d.cursor1 */
typedef struct MnSelplyM2dCursor1Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* s8 (the creator's store of its s32 idx; u8 changes its epilogue); the proc places it at mnGetSelplyPosm2dPos(port) */
    /* 0x0D */ s8 panel_row; /* the anim (mnSetSelplyCursor1m2dPanelRow from CSS_topRide_SetSelplyCursor1m2dPanelRow: the gm's panel_row[port]) */
    u8 padE[0x10 - 0xE];
    /* 0x10 */ HSD_JObj* prev_jobj; /* joint 2: hidden at the first choice of the row the cursor is on (mnShowSelplyCursor1m2dPrev / mnHideSelplyCursor1m2dPrev from CSS_topRide_UpdateSelplyCursor1m2d) */
    /* 0x14 */ HSD_JObj* next_jobj; /* joint 5: hidden at the last choice of the row the cursor is on (mnShowSelplyCursor1m2dNext / mnHideSelplyCursor1m2dNext from CSS_topRide_UpdateSelplyCursor1m2d) */
} MnSelplyM2dCursor1Panel;

/* selplym2d.entry */
typedef struct MnSelplyM2dEntryPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the slot (mnCreateSelplyEntrym2d); mnSelplyEntrym2dThink places the element by it */
    /* 0x0D */ s8 visible; /* the wanted visibility: 1 for a human panel, 0 otherwise (mnSetSelplyEntrym2dVisible from
                           * the gm panel updates' slot_kind switch); mnShowSelplyEntrym2d shows the element only while
                           * it is 1, mnHideSelplyEntrym2d and the creator clear it (s8, compared signed with 1) */
    /* 0x0E */ s8 intro_playing; /* 1 while the intro animation (anim 0, mnStartSelplyEntrym2dIntro) plays; the proc clears it and loops anim 1; s8 (mnSelplyEntrym2dThink compares it signed with 1) */
} MnSelplyM2dEntryPanel;

/* selplym2d.handi */
typedef struct MnSelplyM2dHandiPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 idx;     /* the slot (mnCreateSelplyHandim2d's idx); mnSelplyHandim2dThink positions the element by it */
    /* 0x0D */ s8 level;   /* the highest lit pip of jobjs[] */
    /* 0x0E */ s8 mode;    /* what the pips show: 0 a human panel's handicap (as 4 - it), 1 a CPU panel's CPU level, -1
                            * hidden (CSS_topRide_PanelThink's calls; mnShowSelplyHandim2d hides the element); also
                            * the row of the 3-frame table mnSelplyHandim2dFrameTable */
    /* 0x0F */ s8 timer;   /* frames left of the pips' 3-frame animation (mnSelplyHandim2dThink counts it down) */
    /* 0x10 */ u16 mask;   /* the pips the animation sets (bit j = jobjs[j]) */
    u8 pad12[0x14 - 0x12];
    /* 0x14 */ HSD_JObj* jobjs[5];
} MnSelplyM2dHandiPanel;

/* selplym2d.panel */
typedef struct MnSelplyM2dPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation plays; the proc sets 1 when it ends (selply.pstart's name) */
    /* 0x0D */ s8 padD;
    /* 0x0E */ s8 padE;
    /* 0x0F */ s8 padF;
    /* 0x10 */ HSD_JObj* x10;
    /* 0x14 */ s8 x14;
    /* 0x15 */ s8 x15;
} MnSelplyM2dPanel;

/* selplym2d.pmark */
typedef struct MnSelplyM2dPmarkPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* its gobj slot; the proc places it at mnGetSelplyPosm2dPos(port) */
    /* 0x0D */ s8 pkind[4]; /* per port, the player kind (CSS_topRide_SetSelplyPmarkm2dKind / CSS_topRide_SetSelplyPmark2m2dKind: the gm's pkind[who]); picks the frame */
    /* 0x11 */ s8 color[4]; /* per port, the colour (gmGetColorAnimFrame(color[who])) */
} MnSelplyM2dPmarkPanel;

/* selplym2d.pmark2 */
typedef struct MnSelplyM2dPmark2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* its gobj slot; the proc places it at mnGetSelplyPosm2dPos(port) */
    /* 0x0D */ s8 pkind[4]; /* per port, the player kind (CSS_topRide_SetSelplyPmarkm2dKind / CSS_topRide_SetSelplyPmark2m2dKind: the gm's pkind[who]); picks the frame */
    /* 0x11 */ s8 color[4]; /* per port, the colour (gmGetColorAnimFrame(color[who])) */
} MnSelplyM2dPmark2Panel;

/* selplym2d.pos */
typedef struct MnSelplyM2dPosPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ Vec3 pos[4]; /* world positions of jobjs[] (mnSelplyPosm2dThink / mnCreateSelplyPosm2d; mnGetSelplyPosm2dPos returns one) */
    /* 0x3C */ HSD_JObj* jobjs[4];
} MnSelplyM2dPosPanel;

/* selplym2d.pstart */
typedef struct MnSelplyM2dPstartPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation plays; the proc sets 1 when it ends (selply.pstart's name) */
    /* 0x0D */ s8 padD;
    /* 0x0E */ s8 padE;
    /* 0x0F */ s8 padF;
    /* 0x10 */ HSD_JObj* x10;
    /* 0x14 */ s8 x14;
    /* 0x15 */ s8 x15;
} MnSelplyM2dPstartPanel;

/* selplym2d.score */
typedef struct MnSelplyM2dScorePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s32 visible; /* mnSetSelplyScorem2dVisible: 0 hides the element and its rule text, else shows them */
} MnSelplyM2dScorePanel;

/* selplym2d.special */
typedef struct MnSelplyM2dSpecialPanel {
    /* 0x00 */ MnObjHead head;
    u8 padC[0xD - 0xC];
    /* 0x0D */ s8 frame; /* the frame its setter gives the anim (JObj_AddAnimSetFrameAndRate); -1 keeps it hidden (the show checks it) */
} MnSelplyM2dSpecialPanel;

/* selplym2d.star */
typedef struct MnSelplyM2dStarPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* s8 (mnCreateSelplyStarm2d stores its s32 idx; u8 changes its epilogue) */
    /* 0x0D */ s8 frame; /* the frame its setter gives the anim (JObj_AddAnimSetFrameAndRate); -1 keeps it hidden (the show checks it) */
} MnSelplyM2dStarPanel;

/* selplym2d.startype */
typedef struct MnSelplyM2dStartypePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the slot (mnCreateSelplyStartypem2d stores it, mnSelplyStartypem2dThink places the GObj by it) */
    /* 0x0D */ s8 pkind;   /* the player kind (GmTopRideSel.pkind); s8: mnShowSelplyStartypem2d shows the GObj while it is <= 1 */
    /* 0x0E */ u8 machine; /* the machine (GmTopRideSel.machine), the anim; a negative one is stored but leaves the anim as it is */
} MnSelplyM2dStartypePanel;

/* selplym2d.weight */
typedef struct MnSelplyM2dWeightPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the weight slot (mnCreateSelplyWeightm2d stores it, mnSelplyWeightm2dThink places the GObj by it) */
    /* 0x0D */ s8 frame; /* the frame its setter gives the anim (JObj_AddAnimSetFrameAndRate); -1 keeps it hidden (the show checks it) */
} MnSelplyM2dWeightPanel;

/* selplym2d.win */
typedef struct MnSelplyM2dWinPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 frame; /* the open animation's frame: the proc counts it up while opening and down while closing; a reopen
                     * while closing or a close while opening restarts the anim from it (4 when closing from open, with the anim at 0) */
    /* 0x0D */ s8 slot; /* its selplym2d.win.gobj index (the creator's idx), mnGetSelplyPosm2dPos's position index */
    /* 0x0E */ s8 state; /* 0 hidden / 1 opening / 2 open / 3 closing (the proc: 1 -> 2 and 3 -> 0 when the anim ends) */
} MnSelplyM2dWinPanel;

/* selplym2d.win2 */
typedef struct MnSelplyM2dWin2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 frame; /* the open animation's frame: the proc counts it up while opening and down while closing; a reopen
                     * while closing or a close while opening restarts the anim from it (4 when closing from open, with the anim at 0) */
    /* 0x0D */ s8 slot; /* its selplym2d.win2.gobj index (the creator's idx), mnGetSelplyPosm2dPos's position index */
    /* 0x0E */ s8 state; /* 0 hidden / 1 opening / 2 open / 3 closing (the proc: 1 -> 2 and 3 -> 0 when the anim ends) */
} MnSelplyM2dWin2Panel;

/* selplyct.abtn (mnCreateSelplyAbtnCt, element data 0xB8) */
typedef struct MnSelplyCtAbtnPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port;  /* the port (the selplyct.abtn.gobj slot): CitySelect_GetCursorPos(port, 8) places it, >= 2 picks anims 2 / 3 */
    /* 0x0D */ s8 pkind; /* the board's player kind (mnSetSelplyAbtnCtKind from CitySelect_SetSelplyAbtnCtKind: the gm's pkind[cur]); 4 picks anim 0 / 2, else 1 / 3 */
} MnSelplyCtAbtnPanel;

/* selplyct.board (ScMenSelplyBoardCt): the selply.board entries */
typedef struct MnSelplyCtBoardPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ MnSelplyBoardEntry e[4];
} MnSelplyCtBoardPanel;

/* selplyct.cpos */
typedef struct MnSelplyCtCposPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* base_jobj; /* joint 1: its world position is base (mnselplycposct.c) */
    /* 0x10 */ HSD_JObj* bottom_jobj; /* joint 16: its world position is bottom (as selply.cpos, where
                                       * mnSetSelplyCposMode sets it at y -10.1 / -10.4 against base_jobj's 13.1 / 13.9)
                                       * */
    /* 0x14 */ HSD_JObj* jobjs[14];
    /* 0x4C */ Vec3 base;
    /* 0x58 */ Vec3 bottom; /* the lower boards' base: CitySelect_GetCursorPos moves modes 1 / 3 down by base.y - bottom.y */
    /* 0x64 */ Vec3 offset[14]; /* jobjs[i]'s translation; CitySelect_GetCursorPos returns base + offset[idx] (x mirrored for modes 2 / 3) */
} MnSelplyCtCposPanel;

/* selplyct.cursor0 */
typedef struct MnSelplyCtCursor0Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* var_player_jobj; /* joint 2: shown on a board with a player (pkind < 4; mnSetSelplyCursor0CtKind) */
    /* 0x10 */ HSD_JObj* var_empty_jobj; /* joint 1: shown instead of var_player_jobj on a board with no player (pkind >= 4) */
    /* 0x14 */ s8 port; /* the port (the selplyct.cursor0.gobj slot; the creator in mnselplycursor0ct.c, as selply.cursor0) */
    /* 0x15 */ s8 panel; /* the board the cursor is on (the creator starts it at the port, as selply.cursor0) */
    /* 0x16 */ s8 pkind; /* mnSetSelplyCursor0CtKind's mode: >= 4 shows var_empty_jobj instead of var_player_jobj (selply.cursor0 twin) */
    /* 0x17 */ s8 color; /* the colour anim index (mnSetSelplyCursor0CtColor; selply.cursor0 twin) */
    /* 0x18 */ s8 active; /* 1 from the creator (as selply.cursor0) */
} MnSelplyCtCursor0Panel;

/* selplyct.cursor1 */
typedef struct MnSelplyCtCursor1Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* player_icon; /* joint 4; its frame is the player index (mnCreateSelplyCursor1Ct) */
    /* 0x10 */ HSD_JObj* background;  /* joint 3; its frame is the colour index (mnSetSelplyCursor1CtColor) */
    /* 0x14 */ HSD_JObj* arrow;       /* joint 2; rotated by arrow_rot (mnSetSelplyCursor1CtPos) */
    /* 0x18 */ s8 player;             /* the cursor's player index (its slot in cursor1.gobj) */
    /* 0x19 */ s8 var_pos_idx;                /* mnSetSelplyCursor1CtPos's position index */
    /* 0x1A */ s8 var_pos_kind;                /* mnSetSelplyCursor1CtPos's position kind (>= 5: next to icon var_pos_kind - 5) */
    /* 0x1B */ s8 arrow_rot;          /* 0 / 1 / 2 / 3: the arrow at 0 / -90 / 90 / 180 degrees (mnSetSelplyCursor1CtPos) */
    /* 0x1C */ s8 color;              /* background's frame (mnSetSelplyCursor1CtColor) */
    /* 0x1D */ s8 var_front;                /* 1: GX link priority 100 (mnRaiseSelplyCursor1Ct), 0: 20 (mnLowerSelplyCursor1Ct); mnGXLinkSelplyCursor1CtBefore /
                                       * mnGXLinkSelplyCursor1CtAfter reorder two cursors only when it is equal */
} MnSelplyCtCursor1Panel;

/* selplyct.cursor3 */
typedef struct MnSelplyCtCursor3Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* prev_jobj; /* joint 1: hidden while the bar's value is at its lowest (selply.cursor3 twin) */
    /* 0x10 */ HSD_JObj* next_jobj; /* joint 2: hidden while the bar's value is at its highest */
    /* 0x14 */ s8 port; /* the port: its gobj slot (mnCreateSelplyCursor3Ct) */
    /* 0x15 */ s8 bar; /* the gm's bar[port] (mnCreateSelplyCursor3Ct / mnSetSelplyCursor3CtBar): 0 places it at cursor pos 0xA, 1 at 0xB */
    /* 0x16 */ s8 panel; /* the board the cursor is on (the gm's cursor[port]): CitySelect_GetCursorPos's first argument */
} MnSelplyCtCursor3Panel;

/* selplyct.cursor5 */
typedef struct MnSelplyCtCursor5Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port;  /* the port (the selplyct.cursor5.gobj slot; mnCreateSelplyCursor5Ct) */
    /* 0x0D */ s8 icon;  /* the icon it is on; CitySelect_GetIconPos places it (selply.cursor5 twin) */
    /* 0x0E */ s8 color; /* mnSetSelplyCursor5CtColor: the anim index it sets (selply.cursor5 twin) */
    /* 0x0F */ s8 shown; /* mnGetSelplyCursor5CtIcon reports icon only while set (selply.cursor5 twin; s8: its MnObj-view test) */
} MnSelplyCtCursor5Panel;

/* selplyct.cursor6 */
typedef struct MnSelplyCtCursor6Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* var_loop_jobj; /* mnSelplyCursor6CtThink replays its animation every 15 frames */
    /* 0x10 */ HSD_JObj* player_icon; /* joint 3; its frame is port (selply.cursor1's name) */
    /* 0x14 */ HSD_JObj* color_bar; /* the player colour indicator bar (hoshi map: mnSetSelplyCursor6CtColor's caller is
                                      * CSS_updatePlayerColorIndicatorBar, which only sets this frame) */
    /* 0x18 */ s8 port;          /* port (the selplyct.cursor6.gobj slot) */
    /* 0x19 */ s8 panel; /* the board, CitySelect_GetCursorPos's first argument (< 2: element port + 1, else 4 - port; selply.cursor6 twin) */
    /* 0x1A */ s8 shifted; /* 1 puts the cursor 8 units outward (the position setter; selply.cursor6 twin) */
    /* 0x1B */ s8 color;         /* color_bar's frame (mnSetSelplyCursor6CtColor) */
    /* 0x1C */ s8 var_anim_started;
    /* 0x1D */ s8 timer;         /* frames to the next var_loop_jobj anim restart (10/15; the proc mnSelplyCursor6CtThink counts it down) */
} MnSelplyCtCursor6Panel;

/* mainmenu.cursor1 (mnCreateCursor1; gobj[2][6]) */
typedef struct MnMainMenuCursor1Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 name; /* name_jobj's frame (mnSetOptionNameFrame's c; JObj_SetFrameAndRateMOBJ at creation) */
    /* 0x0D */ s8 kind; /* the option's MainMenu_MenuOptionDesc kind (mnSetOptionNameFrame's e); state_jobj's frame is state + kind * 3 */
    /* 0x0E */ s8 idx;   /* its mainmenu.cursor1.gobj[idx][slot] row = the mainmenu.cursorpos.gobj[] it follows */
    /* 0x0F */ s8 slot;  /* its column = the cursorpos panel's pos[] / scale[] entry (mnGetCursorposPos / mnGetCursorposScale) */
    /* 0x10 */ s8 state; /* 0 (mnDeselectCursor1) / 1 (mnSuspendCursor1Selection) / 2 (mnSelectCursor1, mnRestoreCursor1Selection); state_jobj's frame is state + kind * 3 */
    /* 0x11 */ s8 timer; /* frames to the next var_select_jobj anim restart (9; the proc mnCursor1Think counts it down while state != 0 and kind is 0) */
    u8 pad12[0x14 - 0x12];
    /* 0x14 */ HSD_JObj* state_jobj; /* joint 1: its frame is state + kind * 3 */
    /* 0x18 */ HSD_JObj* name_jobj; /* joint 7: the option name */
    /* 0x1C */ HSD_JObj* var_select_jobj; /* joint 6: its anim runs only while the option is selected */
} MnMainMenuCursor1Panel;

/* selplyct.hnum (mnCreateSelplyHnumCt, element data 0x64; proc mnSelplyHnumCtThink): the selply.hnum twin */
typedef struct MnSelplyCtHnumPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port;  /* the port; CitySelect_GetCursorPos(port, 8 / 12) places it */
    /* 0x0D */ s8 digit; /* which of the port's two numbers (0: position 8, 1: position 12); the hnum.gobj[port][digit] slot */
    /* 0x0E */ s8 value; /* the number shown, the anim */
    /* 0x0F */ s8 timer; /* 30 at creation; mnSelplyHnumCtThink frees the GObj when it runs out */
} MnSelplyCtHnumPanel;

/* selplyct.handi (mnCreateSelplyHandiCt, proc mnSelplyHandiCtThink) */
typedef struct MnSelplyCtHandiPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 idx; /* its board: the creator places it by mnGetSelplyBoardCtHandicapPos / fn_mnGetSelplyBoardCtCpuLevelPos(idx) (selply.handi twin) */
    /* 0x0D */ s8 mode; /* the creator's second argument (selply.handi twin) */
    /* 0x0E */ s8 level; /* the shown level 0..8 (mnSetSelplyHandiCtLevel / mnRaiseSelplyHandiCtLevel; selply.handi twin) */
    /* 0x0F */ s8 flip_timer;           /* frames left of the 3-frame digit flip */
    /* 0x10 */ u16 mask; /* bit i: jobjs[i] flips */
    u8 pad12[0x14 - 0x12];
    /* 0x14 */ HSD_JObj* jobjs[9]; /* GObj joints 1..9: the pips */
} MnSelplyCtHandiPanel;

/* selplyct.entry (mnCreateSelplyEntryCt, proc mnSelplyEntryCtThink) */
typedef struct MnSelplyCtEntryPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* xC;
    /* 0x10 */ HSD_JObj* player_icon; /* joint 2; its texture frame is port (selply.cursor1's name) */
    /* 0x14 */ s8 port;          /* port (the selplyct.entry.gobj slot) */
    /* 0x15 */ s8 intro_done; /* 0: the intro animation plays; mnSelplyEntryCtThink sets 1 when it ends (selply.entry twin) */
} MnSelplyCtEntryPanel;

/* selplyct.ipos */
typedef struct MnSelplyCtIposPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* scale_jobj; /* joint 1: its scale is kept in scale */
    /* 0x10 */ HSD_JObj* jobjs[20]; /* the icon joints (mnSelplyIposCtJointTable[i]), as selply.ipos */
    /* 0x60 */ Vec3 icon_pos[20]; /* jobjs[i]'s world position (mnCreateSelplyIposCt); CitySelect_GetIconPos returns one */
    /* 0x150 */ s8 anim_frame;        /* the animation frame (mnSetSelplyIposCtIconNum) */
    u8 pad151[0x154 - 0x151];
    /* 0x154 */ Vec3 scale; /* scale_jobj's scale (HSD_JObjGetScale, with icon_pos) */
} MnSelplyCtIposPanel;

/* selplyct.panel */
typedef struct MnSelplyCtPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; mnSelplyPanelCtThink sets 1 when it ends and loops anim 1 */
} MnSelplyCtPanel;

/* selplyct.pstart (mnCreateSelplyPstartCt, element data 0x61, proc mnSelplyPstartCtThink) */
typedef struct MnSelplyCtPstartPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; mnSelplyPstartCtThink sets 1 when it ends and loops anim 1 (selply.pstart twin) */
} MnSelplyCtPstartPanel;

/* selplyct.sicon */
typedef struct MnSelplyCtSiconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 ckind; /* the icon's machine kind (CitySelect_CreateSelplySiconCt from the city gm's icon_ckind[n]): the anim, as
                        * MnSelplySiconPanel.ckind (mnCreateSelplySiconCt is mnCreateSelplySicon's twin) */
    /* 0x0D */ s8 port;           /* port (the selplyct.sicon.gobj slot) */
    /* 0x0E */ s8 slots[4];     /* -1 at creation (mnCreateSelplySiconCt), set by mnSetSelplySiconCtSlots */
    /* 0x12 */ s8 cur;          /* mnCycleSelplySiconCtSlot cycles slots[cur] like selply.sicon's mnCycleSelplySiconSlot (s8 reads) */
    /* 0x13 */ s8 timer;        /* 0x2D frames per slot */
} MnSelplyCtSiconPanel;

/* selplyct.sicon2 */
typedef struct MnSelplyCtSicon2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port;          /* port (the selplyct.sicon2.gobj slot; mnCreateSelplySicon2Ct) */
    /* 0x0D */ s8 ckind; /* the character shown, the anim index (mnSetSelplySicon2CtKind); 0x12 / 0x13 add color to 0x14 / 0x1E (selply.sicon2 twin) */
    /* 0x0E */ s8 color; /* the colour (selply.sicon2 twin) */
    /* 0x0F */ s8 win_closed; /* 1 at creation; mnSetSelplySicon2CtWinClosed: 1 moves the icon further and raises joint 1/2's alpha (selply.sicon2 twin) */
    /* 0x10 */ HSD_JObj* alpha_jobjs[2]; /* joints 1 and 2, as MnSelplySicon2Panel.alpha_jobjs */
} MnSelplyCtSicon2Panel;

/* selmap.cursor (mnCreateSelmapCursor, gobj[10], element data 0x23) */
typedef struct MnSelmapCursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 course; /* the course shown: the texture frame (the selmap gm's course[slot], AirRideSelect_CreateSelmapCursor) */
    /* 0x0D */ s8 slot;   /* its selmap.cursor.gobj index; mnSelmapCursorThink places it at mnGetSelmapPosPos(slot) (selmap.pos) */
} MnSelmapCursorPanel;

/* selmap.selcursor (mnCreateSelmapSelcursor, element data 0x24) */
typedef struct MnSelmapSelcursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot;      /* the course slot it is on (mnMoveSelmapSelcursor from AirRideSelect_InitSelmapSelection / AirRideSelect_SelectSelmapCursor: the gm's cursor) */
    /* 0x0D */ s8 ctrl_port; /* the anim index (mnSetSelmapSelcursorPort from AirRideSelect_SetSelmapSelcursorPort: the gm's ctrl_port, the controlling port + 1 or 0) */
} MnSelmapSelcursorPanel;

/* selmap.panorama (mnCreateSelmapPanorama, element data 0x21) */
typedef struct MnSelmapPanoramaPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 course; /* the course shown: the anim (mnInitSelmapPanoramaCourse / mnSetSelmapPanoramaCourse: the gm's course[cursor]) */
} MnSelmapPanoramaPanel;

/* selmap.score (mnCreateSelmapScore, element data 0x25) */
typedef struct MnSelmapScorePanel {
    /* 0x00 */ MnObjHead head;
    u8 padC;
    /* 0x0D */ s8 mode; /* the gm's mode (mnSetSelmapScoreMode from AirRideSelect_InitSelmapSelection): anim 0 for 0, else 1 */
} MnSelmapScorePanel;

/* selmap.pos */
typedef struct MnSelmapPosPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 timer; /* 10 at creation; mnSelmapPosThink stops the anims when it runs out (selmapm2d.pos twin) */
    u8 padD[0x10 - 0xD];
    /* 0x10 */ Vec3 pos[10]; /* world positions of jobjs[] (refreshed every frame) */
    /* 0x88 */ HSD_JObj* jobjs[10]; /* GObj joints 1..10 */
} MnSelmapPosPanel;

/* selmapm2d.cursor (mnCreateSelmapCursorm2d, gobj[10], element data 0x2A; the selmap.cursor twin, its users load both bytes unsigned) */
typedef struct MnSelmapM2dCursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ u8 course; /* the texture frame (mnCreateSelmapCursorm2d's b; 7 creates none) */
    /* 0x0D */ s8 slot;   /* its selmapm2d.cursor.gobj index; mnSelmapCursorm2dThink places it at mnGetSelmapPosm2dPos(slot) */
} MnSelmapM2dCursorPanel;

/* selmapm2d.selcursor (mnCreateSelmapSelcursorm2d, element data 0x2B; the selmap.selcursor twin) */
typedef struct MnSelmapM2dSelcursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot;      /* the course slot it is on: mnSetSelmapSelcursorm2dSlot moves it to mnGetSelmapPosm2dPos(slot) */
    /* 0x0D */ u8 ctrl_port; /* the anim index (mnSetSelmapSelcursorm2dPort) */
} MnSelmapM2dSelcursorPanel;

/* selmapm2d.score (mnCreateSelmapScorem2d, element data 0x2C; the selmap.score twin) */
typedef struct MnSelmapM2dScorePanel {
    /* 0x00 */ MnObjHead head;
    u8 padC;
    /* 0x0D */ s8 mode; /* anim 0 for 0, else 1 (mnSetSelmapScorem2dMode) */
} MnSelmapM2dScorePanel;

/* selmapm2d.pos */
typedef struct MnSelmapM2dPosPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 timer;
    u8 padD[0x10 - 0xD];
    /* 0x10 */ Vec3 pos[10]; /* world positions of jobjs[] */
    /* 0x88 */ HSD_JObj* jobjs[10]; /* GObj joints 1..9; [9] is not set */
} MnSelmapM2dPosPanel;

/* selstadium.bg */
typedef struct MnSelstadiumBgPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 state;
} MnSelstadiumBgPanel;

/* selstadium.cursor */
typedef struct MnSelstadiumCursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 row; /* mnSetSelstadiumCursorRow's row (GmGlobal.stadium_sel.scroll), the anim's frame */
} MnSelstadiumCursorPanel;

/* selstadium.kicon */
typedef struct MnSelstadiumKiconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 kind; /* the record holder's kind (mnSetSelstadiumKiconKind from StadiumSelect_SetSelstadiumRecordIcons:
                       * GmStadiumRecord.valid); -1 hides it, else the anim is kind * 10 + color; mnShowSelstadiumKicon
                       * shows it only when not -1 */
    /* 0x0D */ s8 color; /* the record holder's colour (gmGetColorAnimFrame(GmStadiumRecord.color)) */
} MnSelstadiumKiconPanel;

/* selstadium.pos */
typedef struct MnSelstadiumPosPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobjs[8]; /* GObj joints 1..8 */
    /* 0x2C */ Vec3 pos[8]; /* world positions of jobjs[] */
} MnSelstadiumPosPanel;

/* selstadium.scroll */
typedef struct MnSelstadiumScrollPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* scroll_jobj; /* joint 1: mnSetSelstadiumScrollPos moves its y */
} MnSelstadiumScrollPanel;

/* selstadium.sicon */
typedef struct MnSelstadiumSiconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 icon; /* the record holder's icon, the anim (mnSetSelstadiumSiconIcon from StadiumSelect_SetSelstadiumRecordIcons: Machine_GetCKind(is_bike, machine_kind) for kind 0, else -1); -1 hides it */
} MnSelstadiumSiconPanel;

/* result.bg */
typedef struct MnResultBgPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; the proc sets 1 when it ends (or the skip function at
                     * once) and loops anim 1 of result.bg.scene_models (selply.pstart's name) */
} MnResultBgPanel;

/* result.bg2 */
typedef struct MnResultBg2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; the proc sets 1 when it ends (or the skip function at
                     * once) and loops anim 1 of result.bg2.scene_models (selply.pstart's name) */
} MnResultBg2Panel;

/* result.board: the record text as MnResultBoard4Entry's: a time (min / sec / csec, mnSetResultBoardTime; mnCreateResultBoardTimeText prints
 * min:sec:csec, clamped to 99:59:99) or a distance (dist, mnSetResultBoardDist; mnCreateResultBoardDistText prints it in feet), as kind says;
 * show 0 prints dashes; count is printed as "x n" (mnCreateResultBoardCountText, only when > 0). */
typedef struct MnResultBoardPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 color; /* the player's colour (mnSetResultBoardColor from AirRideResult_CreateResultPlayer: gmGetColorAnimFrame(ply_desc color)); color_jobj's material frame */
    u8 padD[0x10 - 0xD];
    /* 0x10 */ HSD_JObj* record_jobj; /* joint 1: the record text (mnCreateResultBoardTimeText / mnCreateResultBoardDistText /
                     * mnCreateResultBoardCountText) is drawn at its world position pos[0]; its anim plays through the
                     * board's sequences (fn_mnStartResultBoardIntro / fn_mnReopenResultBoard) and ends at
                     * mnSkipResultBoardIntro */
    /* 0x14 */ HSD_JObj* color_jobj; /* joint 3: its material anim frame is color (JObj_SetFrameAndRateMOBJ) */
    /* 0x18 */ HSD_JObj* count_jobj; /* joint 8: shown with the "x n" count text (mnSkipResultBoardIntro when count > 0), hidden while the board animates */
    /* 0x1C */ HSD_JObj* siconbig_jobj; /* joint 7: pos[1] (mnGetResultBoardSiconbigPos) is its world position */
    /* 0x20 */ HSD_JObj* kicon_jobj; /* joint 5: pos[2] (mnGetResultBoardKiconPos) */
    /* 0x24 */ HSD_JObj* plynum_jobj; /* joint 6: pos[3] (mnGetResultBoardPlynumPos) */
    /* 0x28 */ Vec3 pos[4]; /* world positions of record_jobj / siconbig_jobj / kicon_jobj / plynum_jobj (mnResultBoardThink refreshes them every frame) */
    /* 0x58 */ s8 state;    /* mnResultBoardThink: 0 idle; 1 (fn_mnStartResultBoardIntro) / 2 (fn_mnReopenResultBoard) / 3: timed sequences */
    /* 0x59 */ s8 timer;    /* frames left in state 1..3 (mnResultBoardThink counts it down and fires the steps at fixed values) */
    /* 0x5A */ s8 retired;  /* mnSetResultBoardRetired sets it: fn_mnStartResultBoardIntro then puts up the result.retire panel (mnCreateResultRetire) */
    /* 0x5B */ s8 show;
    /* 0x5C */ s8 min;
    /* 0x5D */ s8 sec;
    /* 0x5E */ s8 csec;
    u8 pad5F[0x62 - 0x5F];
    /* 0x62 */ s8 kind;     /* 0: time (mnSetResultBoardTime), 1: distance (mnSetResultBoardDist) */
    u8 pad63[0x64 - 0x63];
    /* 0x64 */ f32 dist;
    /* 0x68 */ s8 count;
} MnResultBoardPanel;

/* result.map */
typedef struct MnResultMapPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 course; /* the course index, course_jobj's frame (mnSetResultMapCourse; AirRideResult_InitResult's course: AirRideSelect_GetCourseIndex(stage kind)) */
    u8 padD[0x10 - 0xD];
    /* 0x10 */ HSD_JObj* course_jobj; /* joint 2 */
    /* 0x14 */ HSD_JObj* intro_jobj; /* joint 1: its anim is the intro mnSkipResultMapIntro ends at once */
    /* 0x18 */ void* x18;
    u8 pad1C[0x58 - 0x1C];
    /* 0x58 */ s8 x58;
    /* 0x59 */ s8 x59;
    /* 0x5A */ s8 x5A;
    /* 0x5B */ s8 x5B;
    /* 0x5C */ s8 x5C;
    /* 0x5D */ s8 x5D;
    /* 0x5E */ s8 x5E;
    u8 pad5F[0x62 - 0x5F];
    /* 0x62 */ s8 x62;
    u8 pad63[0x64 - 0x63];
    /* 0x64 */ f32 x64;
    /* 0x68 */ s8 x68;
} MnResultMapPanel;

/* result.map2 */
typedef struct MnResultMap2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 course; /* the course index, course_jobj's frame (mnSetResultMap2Course; AirRideResult_InitResult2's course: AirRideSelect_GetCourseIndex(stage kind)) */
    u8 padD[0x10 - 0xD];
    /* 0x10 */ HSD_JObj* course_jobj; /* joint 2 */
    /* 0x14 */ HSD_JObj* intro_jobj; /* joint 1: its anim is the intro (result.map twin) */
} MnResultMap2Panel;

/* result.board2 (fn_mnStartResultBoard2Intro .. mnDestroyResultBoard2): two 0x60-byte entries after the head, one per player, the result.board
 * layout (MnResultBoardPanel) repeated; field names are entry-relative like MnResultBoard4Entry.
 * pos[0..3] are the world positions of jobj[0] / jobj[2] / jobj[3] / jobj[5]. The record text is MnResultBoard4Entry's:
 * a time (min / sec / csec, mnSetResultBoard2Time; mnCreateResultBoard2TimeText prints min:sec:csec, clamped to 99:59:99) or a distance (dist,
 * mnSetResultBoard2Dist; mnCreateResultBoard2DistText prints it in feet), as the panel's kind says; show 0 prints dashes; count is printed as
 * "x n" (mnCreateResultBoard2CountText, only when > 0). state / timer are MnResultBoardPanel's state / timer per entry (the proc
 * mnResultBoard2Think counts timer down in states 1..3 and fires the steps at fixed values); retired is MnResultBoardPanel's. */
typedef struct MnResultBoard2Entry {
    /* 0x00 */ s8 var_color;
    u8 pad1[3];
    /* 0x04 */ HSD_JObj* jobj[6];
    /* 0x1C */ Vec3 pos[4];
    /* 0x4C */ s8 min;
    /* 0x4D */ s8 sec;
    /* 0x4E */ s8 csec;
    u8 pad4F[5];
    /* 0x54 */ f32 dist;
    /* 0x58 */ s8 show;
    /* 0x59 */ s8 state;  /* 0 idle; 1 (mnResultBoard2Think's start) / 2 (fn_mnReopenResultBoard2) / 3 (fn_mnCloseResultBoard2): timed sequences */
    /* 0x5A */ s8 timer;  /* frames left in state 1..3 */
    /* 0x5B */ s8 retired; /* mnSetResultBoard2Retired sets it: the procs then put up the result.retire2 panel (mnCreateResultRetire2) */
    /* 0x5C */ s8 count;
    u8 pad5D[3];
} MnResultBoard2Entry; /* size 0x60 */

typedef struct MnResultBoard2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ MnResultBoard2Entry e[2];
    /* 0xCC */ s8 kind;  /* 0: time (mnSetResultBoard2Time), 1: distance (mnSetResultBoard2Dist) */
    /* 0xCD */ s8 timer; /* counted down by the proc (mnResultBoard2Think: > 0 / <= 0 tests, signed) */
} MnResultBoard2Panel;

/* result.boardA4 / boardB4 (ScMenResultBoardA4 / B4_scene_models): two 0x50-byte entries after the head, one per
 * player of the board's pair (mnSetResult4BoardTime .. mnCreateResult4Board take a player 0..3: < 2 -> boardA4.e[i], else boardB4.e[i - 2]).
 * pos[0..2] are the world positions of jobj[0] / jobj[2] / jobj[3] (the per-frame proc, mnResultBoardB4Think).
 * The record text, as MnResultAllrank2Panel: a time (min / sec / csec, mnSetResult4BoardTime; AirRideResult_InitResult4 passes frames / 3600,
 * (frames / 60) % 60 and the hundredths, or 99:59:99; mnCreateResult4BoardTimeText prints min:sec:csec) or a distance (dist,
 * mnSetResult4BoardDist; mnCreateResult4BoardDistText prints it in feet), as the panel's kind says; show 0 prints dashes. count is printed as
 * "x n" (mnCreateResult4BoardCountText, only when > 0). state / timer are MnResultBoard2Entry's: the procs (mnResultBoardA4Think / mnResultBoardB4Think)
 * count timer down in states 1..3 and fire the steps at fixed values. */
typedef struct MnResultBoard4Entry {
    /* 0x00 */ s8 var_color;
    u8 pad1[3];
    /* 0x04 */ HSD_JObj* jobj[5];
    /* 0x18 */ Vec3 pos[3];
    /* 0x3C */ s8 min;
    /* 0x3D */ s8 sec;
    /* 0x3E */ s8 csec;
    u8 pad3F[5];
    /* 0x44 */ f32 dist;
    /* 0x48 */ s8 show;
    /* 0x49 */ s8 state; /* 0 idle; 1 (the proc's start: 0x46 frames, 0x16 when retired) / 2 (fn_mnReopenResult4Board) / 3
                          * (mnCloseResult4Board): timed sequences */
    /* 0x4A */ s8 timer; /* frames left in state 1..3 */
    /* 0x4B */ s8 status; /* 0: the record; 1 retired (mnSetResult4BoardRetired; the result.retire4 panel,
                           * mnCreateResultRetire4 / mnSkipResultRetire4Intro); 2 N/A (mnSetResult4BoardNa; the
                           * result.na4 panel, mnCreateResultNa4 / mnSkipResultNa4Intro) */
    /* 0x4C */ s8 count;
    u8 pad4D[3];
} MnResultBoard4Entry; /* size 0x50 */

typedef struct MnResultBoard4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ MnResultBoard4Entry e[2];
    /* 0xAC */ s8 kind;  /* 0: time (mnSetResult4BoardTime), 1: distance (mnSetResult4BoardDist) */
    /* 0xAD */ s8 timer; /* counted down by the procs (mnResultBoardA4Think: > 0 / <= 0 tests, signed) */
} MnResultBoard4Panel;

/* result.map4 */
typedef struct MnResultMap4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 course; /* the course index, course_jobj's frame (mnSetResultMap4Course; AirRideResult_InitResult4's course: AirRideSelect_GetCourseIndex(stage kind)) */
    u8 padD[0x10 - 0xD];
    /* 0x10 */ HSD_JObj* course_jobj; /* joint 2 */
    /* 0x14 */ HSD_JObj* intro_jobj; /* joint 1: its anim is the intro (result.map twin) */
} MnResultMap4Panel;

/* result.pos2 */
typedef struct MnResultPos2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobjs[2]; /* two marker joints (world_pos[] are their world positions) */
    /* 0x14 */ Vec3 world_pos[2]; /* world positions of jobjs[] (the proc, mnResultPos2Think) */
} MnResultPos2Panel;

/* result.pos4 */
typedef struct MnResultPos4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobjs[4]; /* GObj joints 1..4 */
    /* 0x1C */ Vec3 pos[4]; /* world positions of jobjs[] (the proc refreshes them; the getter returns one) */
} MnResultPos4Panel;

/* result.rank */
typedef struct MnResultRankPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 rank; /* the rank (mnSetResultRankRank from AirRideResult_CreateResultPlayer: GmAirRideResult.placement, as result.rank4); anims rank * 2 / rank * 2 + 1 */
} MnResultRankPanel;

/* result.rank4 */
typedef struct MnResultRank4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* its result.rank4.gobj index; mnResultRank4Think places it at mnGetResultPos4Pos(slot) */
    /* 0x0D */ s8 rank; /* the rank (mnSetResultRank4Rank from AirRideResult_CreateResult4Player: GmAirRideResult.placement); anims rank * 2 / rank * 2 + 1 (result.rank2's rank) */
} MnResultRank4Panel;

/* result.rpos */
typedef struct MnResultRposPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobjs[4]; /* GObj joints 1..4 */
    /* 0x1C */ Vec3 pos[4]; /* world positions of jobjs[] (the proc refreshes them; the getter returns one) */
} MnResultRposPanel;

/* result.rpos2 */
typedef struct MnResultRpos2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobjs[4]; /* GObj joints 1..4 */
    /* 0x1C */ Vec3 pos[4]; /* world positions of jobjs[] (the proc refreshes them; the getter returns one) */
} MnResultRpos2Panel;

/* resultm2d.bg */
typedef struct MnResultM2dBgPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; the proc sets 1 when it ends (or the skip function at
                     * once) and loops anim 1 of resultm2d.bg.scene_models (selply.pstart's name) */
} MnResultM2dBgPanel;

/* resultm2d.board (ScMenResultBoardm2d_scene_models; mnCreateResultBoardm2d, proc mnResultBoardm2dThink): one 0x20-byte entry per player
 * after the head.  jobj[] are GObj joints 1 / 2, 8 / 9, 0xF / 0x10, 0x16 / 0x17; pos is jobj[0]'s world position.
 * pkind / color / empty are mnSetResultBoardm2dKind's, time_* mnSetResultBoardm2dTime's (drawn by mnCreateResultBoardm2dTimeText), win_count mnSetResultBoardm2dWinCount's (all from
 * the Top Ride result gm TopRideResult_MinorLoad); state is 1..3 (started by the proc's countdown, fn_mnReopenResultBoardm2d / fn_mnCloseResultBoardm2d; 0 idle) and
 * timer its frames left. */
typedef struct MnResultM2dBoardEntry {
    /* 0x00 */ s8 x0;
    /* 0x01 */ s8 pkind; /* the player kind (0 human / 1 CPU / 2 none: the gm's ms->kind[i]); jobj[1]'s frame is color, color + 10 or 0x14 */
    /* 0x02 */ s8 color; /* the player's colour (gmGetColorAnimFrame(gmGetTopRideColor(i))) */
    u8 pad3;
    /* 0x04 */ HSD_JObj* jobj[2];
    /* 0x0C */ Vec3 pos;
    /* 0x18 */ s8 time_min; /* the player's time (mnSetResultBoardm2dTime from the gm: t / 3600, t / 60 % 60, hundredths;
                     * 99:59:99 at most), drawn by mnCreateResultBoardm2dTimeText */
    /* 0x19 */ s8 time_sec; /* see time_min */
    /* 0x1A */ s8 time_csec; /* see time_min */
    /* 0x1B */ s8 state;
    /* 0x1C */ s16 timer;
    /* 0x1E */ s8 empty; /* 1 for pkind 2 (no player): the entry's sequence then runs without the rank, star, time and win count */
    /* 0x1F */ s8 win_count; /* the player's win count (mnSetResultBoardm2dWinCount from the gm: gmGetTopRideWinCount for
                     * humans), drawn by mnCreateResultBoardm2dWinCountText when > 0 */
} MnResultM2dBoardEntry; /* size 0x20 */

typedef struct MnResultM2dBoardPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ MnResultM2dBoardEntry e[4];
    /* 0x8C */ s8 countdown;     /* frames; an entry starts when it reaches var_mnResultBoardStartTimes[i] (mnResultBoardm2dThink) */
} MnResultM2dBoardPanel;

/* resultm2d.map */
typedef struct MnResultM2dMapPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 course; /* the course index, course_jobj's frame (mnSetResultMapm2dCourse; TopRideResult_MinorLoad: gmGetTopRideCourse()) */
    u8 padD[0x10 - 0xD];
    /* 0x10 */ HSD_JObj* course_jobj; /* joint 2 */
    /* 0x14 */ HSD_JObj* intro_jobj; /* joint 1: its anim is the intro (result.map twin) */
} MnResultM2dMapPanel;

/* resultm2d.pos */
typedef struct MnResultM2dPosPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobjs[4]; /* GObj joints 1..4 */
    /* 0x1C */ Vec3 pos[4]; /* world positions of jobjs[] (the proc refreshes them; the getter returns one) */
} MnResultM2dPosPanel;

/* resultm2d.star (mnCreateResultStarm2d, element data 0xA1) */
typedef struct MnResultM2dStarPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* its resultm2d.star.gobj index (the top ride result gm's i, TopRideResult_CreateResultRankm2d); mnResultStarm2dThink places it at mnGetResultPosm2dPos(slot) */
} MnResultM2dStarPanel;

/* resultm2d.rankbase (mnCreateResultRankbasem2d, element data 0x9F) */
typedef struct MnResultM2dRankbasePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* its resultm2d.rankbase.gobj index (the top ride result gm's i, TopRideResult_CreateResultRankm2d); the proc places it at mnGetResultPosm2dPos(slot) */
} MnResultM2dRankbasePanel;

/* resultm2d.rank */
typedef struct MnResultM2dRankPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the element's slot: the creator's i; the proc places it at mnGetResultPosm2dPos(slot) */
    /* 0x0D */ s8 rank; /* the placement (mnCreateResultRankm2d from TopRideResult_CreateResultRankm2d: the top ride result gm's placement[i]): the anim */
} MnResultM2dRankPanel;

/* resultct.allrank */
typedef struct MnResultCtAllrankPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[6]; /* mnCreateResultAllrankCt: joints 4, 3, 2, 1, 6, 5 */
    u8 pad24[0x28 - 0x24];
    /* 0x28 */ Vec3 pos[2];   /* world positions of jobj[0] / jobj[1] (the proc, mnResultAllrankCtThink) */
    /* 0x40 */ Vec3 scale[2]; /* their scales */
    /* 0x58 */ s8 player; /* the player: mnCreateResultAllrankCtTimeText / mnCreateResultAllrankCtDistText take it as their s8 slot */
    /* 0x59 */ s8 var_player;
    /* 0x5A */ s8 color; /* the player's colour (gmGetColorAnimFrame(color), via ResultScreen_CreateResultAllrankCtRow); jobj[2]'s frame when var_player < 4 */
    /* 0x5B */ s8 placement; /* the player's placement (the gm's placement[idx], via ResultScreen_CreateResultAllrankCtRow) */
    /* 0x5C */ s8 time_min; /* time_* / ival / fval / kind: as in MnResultCtBoard4Entry, drawn by mnCreateResultAllrankCtText */
    /* 0x5D */ s8 time_sec;
    /* 0x5E */ s8 time_csec;
    u8 pad5F;
    /* 0x60 */ s32 ival;
    /* 0x64 */ f32 fval;
    /* 0x68 */ s8 kind;
    u8 pad69[0x6A - 0x69];
    /* 0x6A */ s16 timer; /* frames left: the proc (mnResultAllrankCtThink) counts it down from 0xAC and redraws the record at 0 */
    /* 0x6C */ s8 start_delay; /* frames before the row's animations (jobj[3] / jobj[5]) start: 7 per row + 1 */
    /* 0x6D */ s8 blank; /* mnCreateResultAllrankCtText passes it as the record printers' blank argument
                     * (mnCreateResultAllrankCtPointsText / mnCreateResultAllrankCtDistText /
                     * mnCreateResultAllrankCtEnemyCountText: 1 prints no digits); 0 at creation, 1 from
                     * mnSetResultAllrankCtBlank */
} MnResultCtAllrankPanel;


/* resultct.board2 / resultct.board4: one 0x78-byte record per player after the head (every user indexes the user
 * data by i * 0x78 from 0xC); mnResultBoard4CtThink's proc keeps pos[0..3] at the world positions of jobj[4] / jobj[2] /
 * jobj[3] / jobj[0] and scale at jobj[2]'s scale.  state / status are switched on signed (fn_mnCloseResultBoard4Ct, mnResultBoard4CtThink). */
typedef struct MnResultCtBoard4Entry {
    /* 0x00 */ u8 player; /* (mnSetResultBoard4CtPlayer; 4 = CPU, ResultScreen_SetResultBoard4CtCpu) jobj[6]'s texture frame */
    /* 0x01 */ u8 color; /* gmGetColorAnimFrame(the player's color), 10 = CPU (mnSetResultBoard4CtColor; jobj[1] / [5] / [6]) */
    u8 pad2[2];
    /* 0x04 */ HSD_JObj* jobj[9];
    /* 0x28 */ Vec3 pos[4];
    /* 0x58 */ s8 time_min; /* the time drawn for kind 0: gmresultscreen.c passes t / 3600, t / 60 % 60 and the hundredths */
    /* 0x59 */ s8 time_sec;
    /* 0x5A */ s8 time_csec;
    u8 pad5B;
    /* 0x5C */ s32 ival; /* the value drawn for kinds 4..8 (GmGlobalBlock2D8.points), fval for kinds 1..3 (distance) */
    /* 0x60 */ f32 fval;
    /* 0x64 */ s8 state; /* the procs (mnResultBoard4CtThink, mnResultBoard2CtThink) switch on it: 0 idle, the others count timer down and reset it to 0 */
    u8 pad65;
    /* 0x66 */ s16 timer; /* frames left in the state (set 0x80 / 0xA by the starters, e.g. fn_mnReopenResultBoard4Ct / fn_mnCloseResultBoard4Ct) */
    /* 0x68 */ s8 status; /* 0 ranked (the creators); 1 retired (mnSetResultBoard4CtRetired / mnSetResultBoard2CtRetired: the ResultCt gm's ResultScreen_SetResultBoard4CtRetired for a player
                     * with finished set, next to mnCreateResultRetireCt); 2 no player (mnSetResultBoard4CtNa: ResultScreen_SetResultBoard4CtNa for p_kind 4,
                     * next to mnCreateResultNaCt).  The procs run the state sequence only for 0 (1: the countdown only);
                     * MnResultBoard4Entry.status's name */
    /* 0x69 */ s8 win_count; /* the player's win count (mnSetResultBoard4CtWinCount from the ResultCt gm:
                     * result_screen.win_count[i] for humans), drawn as "x n" by mnCreateResultBoard2CtWinCountText /
                     * mnCreateResultBoard4CtWinCountText when > 0 */
    u8 pad6A[2];
    /* 0x6C */ Vec3 scale;
} MnResultCtBoard4Entry; /* size 0x78 */

/* the board2 record: the board4 one with the colour before the player */
typedef struct MnResultCtBoard2Entry {
    /* 0x00 */ u8 color; /* mnSetResultBoard2CtColor */
    /* 0x01 */ u8 player; /* mnSetResultBoard2CtPlayer */
    u8 pad2[2];
    /* 0x04 */ HSD_JObj* jobj[9];
    /* 0x28 */ Vec3 pos[4];
    /* 0x58 */ s8 time_min;
    /* 0x59 */ s8 time_sec;
    /* 0x5A */ s8 time_csec;
    u8 pad5B;
    /* 0x5C */ s32 ival;
    /* 0x60 */ f32 fval;
    /* 0x64 */ s8 state;
    u8 pad65;
    /* 0x66 */ s16 timer;
    /* 0x68 */ s8 status;
    /* 0x69 */ s8 win_count;
    u8 pad6A[2];
    /* 0x6C */ Vec3 scale;
} MnResultCtBoard2Entry; /* size 0x78 */

/* resultct.board: the single-player board.  Up to 0x74 it is the head plus a board2 / board4 entry's layout
 * (mnResultBoardCtThink's proc is the board4 proc for one entry), but the draw kind sits at 0x75 (board2/board4 keep it per
 * panel at 0xFC / 0x1EC) and win_count at 0x76; mnCreateResultBoardCt allocates 0x94. */
typedef struct MnResultCtBoardPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ u8 player; /* the player (mnSetResultBoardCtPlayer from the ResultCt gm's ResultScreen_SetResultBoardCtPlayerColor(i, ..)); jobj[6]'s frame */
    /* 0x0D */ u8 color; /* gmGetColorAnimFrame(the player's color) (mnSetResultBoardCtColor; jobj[1] / [5] / [6]) */
    u8 padE[2];
    /* 0x10 */ HSD_JObj* jobj[9];
    /* 0x34 */ Vec3 pos[4];
    /* 0x64 */ s8 time_min; /* time_* / ival / fval / kind: as in MnResultCtBoard4Entry */
    /* 0x65 */ s8 time_sec;
    /* 0x66 */ s8 time_csec;
    u8 pad67;
    /* 0x68 */ s32 ival;
    /* 0x6C */ f32 fval;
    /* 0x70 */ s8 state;  /* state / timer: as in MnResultCtBoard4Entry (mnResultBoardCtThink switches on state) */
    u8 pad71;
    /* 0x72 */ s16 timer;
    /* 0x74 */ s8 status; /* 0 ranked; 1 retired (mnSetResultBoardCtRetired, next to mnCreateResultRetireCt): the procs
                         * then run the countdown only; MnResultCtBoard4Entry.status */
    /* 0x75 */ s8 kind;
    /* 0x76 */ s8 win_count; /* result_screen.win_count[i] (mnSetResultBoardCtWinCount via ResultScreen_SetResultBoardCtWinCount), drawn by mnCreateResultBoardCtWinCountText when > 0 */
    u8 pad77;
    /* 0x78 */ Vec3 scale;
    u8 pad84[0x94 - 0x84];
} MnResultCtBoardPanel; /* size 0x94 */

/* resultct.board2 */
typedef struct MnResultCtBoard2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ MnResultCtBoard2Entry e[2];
    /* 0xFC */ s8 kind;
    /* 0xFD */ s8 timer; /* counted down by the proc, s8 loads (mnResultBoard2CtThink) */
} MnResultCtBoard2Panel;

/* resultct.board4 */
typedef struct MnResultCtBoard4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ MnResultCtBoard4Entry e[4];
    /* 0x1EC */ s8 kind;
    /* 0x1ED */ s8 timer; /* counted down by the proc, s8 loads (mnResultBoard4CtThink) */
} MnResultCtBoard4Panel;

/* resultct.frame */
typedef struct MnResultCtFramePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; mnResultFrameCtThink sets 1 when it ends and loops anim 1 (also the skip setter) */
} MnResultCtFramePanel;

/* resultct.frame2 */
typedef struct MnResultCtFrame2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; its proc sets 1 when it ends and loops anim 1 (also the skip setter) */
} MnResultCtFrame2Panel;

/* resultct.frame4 */
typedef struct MnResultCtFrame4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; its proc sets 1 when it ends and loops anim 1 (also the skip setter) */
} MnResultCtFrame4Panel;

/* resultct.pos */
typedef struct MnResultCtPosPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobjs[4]; /* four marker joints */
    /* 0x1C */ HSD_JObj* var_label_jobj[2];
    u8 pad24[0x2C - 0x24];
    /* 0x2C */ Vec3 pos[4]; /* world positions of jobjs[] (mnResultPosCtThink / mnCreateResultPosCt) */
    /* 0x5C */ Vec3 var_label_pos[2];
} MnResultCtPosPanel;

/* resultct.rpos */
typedef struct MnResultCtRposPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobjs[4]; /* GObj joints 1..4 */
    /* 0x1C */ Vec3 pos[4]; /* world positions of jobjs[] (the proc refreshes them; the getter returns one) */
} MnResultCtRposPanel;

/* resultct.title */
typedef struct MnResultCtTitlePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 stadium; /* the stadium group (mnSetResultTitleCtStadium from ResultScreen_SetResultTitleCtStadium: the stadium result gm's arg1); stadium_jobj's frame */
    u8 padD[0x10 - 0xD];
    /* 0x10 */ HSD_JObj* stadium_jobj; /* joint 2 */
    /* 0x14 */ HSD_JObj* intro_jobj; /* joint 1: its anim is the intro mnSkipResultTitleCtIntro ends at once */
} MnResultCtTitlePanel;

/* resultct.winner */
typedef struct MnResultCtWinnerPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 timer; /* 0x46 at creation, counts down in mnResultWinnerCtThink; mnSkipResultWinnerCtIntro skips it (0, the anim to frame 0x46) */
    /* 0x0D */ s8 player; /* the player (the creator's i, the gobj slot): mnGetResultPosCtPos(player) places it when mode > 1 */
    /* 0x0E */ s8 mode; /* the board layout (<= 1: mnGetResultPosCtLabelPos(0), one position; resultct.rank's mode) */
} MnResultCtWinnerPanel;

/* selrule.bg */
typedef struct MnSelruleBgPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; the proc sets 1 when
                     * it ends and loops anim 1 of selrule.bg.scene_models (selply.pstart's name) */
} MnSelruleBgPanel;

/* selrule.contents (gobj[2][5][5]; mnSelectSelruleContents / mnDeselectSelruleContents / mnSetSelruleContentsLabel set the frames of highlight_jobj / label_jobj from highlight / label) */
typedef struct MnSelruleContentsPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 row; /* the gobj[row][col][alt_position] slot (mnCreateSelruleContents builds it; alt_position == 0
                       * sets highlight). row / col / alt_position are mnSelruleGetCursorPos's (row, col, alt) arguments
                       * in mnSelruleContentsThink / mnCreateSelruleContents (mnmenu.h; refs/kar_wj mnselrule.c's names
                       * for those parameters) */
    /* 0x0D */ s8 col;
    /* 0x0E */ s8 alt_position;
    /* 0x0F */ s8 label; /* the alternative's text: label_jobj's frame (the gm's lbl_t18[row][col][k];
                       * mnSetSelruleContentsLabel rewrites alternative 0's to the chosen one when the list closes) */
    /* 0x10 */ s8 highlight; /* highlight_jobj's frame: 1 for the chosen alternative while the row's list is open
                       * (mnSelectSelruleContents), 0 when it closes (mnDeselectSelruleContents); alternative 0 starts
                       * at 1 */
    u8 pad11[3];
    /* 0x14 */ HSD_JObj* highlight_jobj; /* joint 1 */
    /* 0x18 */ HSD_JObj* label_jobj; /* joint 2 */
} MnSelruleContentsPanel;

/* selrule.cpos (gobj[2][5]; mnCreateSelruleCpos builds it at gobj[row][col] with anim frame anim_frame, proc
* mnSelruleCposThink): scale = scale_jobj's scale, pos[i] = jobjs[i]'s world position. */
typedef struct MnSelruleCposPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 row; /* its gobj[row][col] slot (mnCreateSelruleCpos's a / b) */
    /* 0x0D */ s8 col; /* see row */
    /* 0x0E */ s8 anim_frame; /* the anim frame it is built with (mnCreateSelruleCpos's c) */
    u8 padF;
    /* 0x10 */ HSD_JObj* scale_jobj; /* joint 2: its scale is kept in scale */
    /* 0x14 */ HSD_JObj* jobjs[5]; /* GObj joints 1, 3, 4, 5, 6 */
    /* 0x28 */ Vec3 scale; /* scale_jobj's scale (mnGetSelruleCposScale returns it) */
    /* 0x34 */ Vec3 pos[5]; /* world positions of jobjs[] (mnSelruleGetCursorPos returns one) */
} MnSelruleCposPanel;

/* selrule.cursor */
typedef struct MnSelruleCursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* primary_jobj;
    /* 0x10 */ HSD_JObj* secondary_jobj;
    /* 0x14 */ s8 row;
    /* 0x15 */ s8 col;
    /* 0x16 */ s8 cursor_kind;
    /* 0x17 */ s8 anim_frame; /* mnCreateSelruleCursor: the anim frame it starts the cursor joints at */
} MnSelruleCursorPanel;

/* selrule.frame (gobj[2][5]; mnCreateSelruleFrame builds it at gobj[row][col], proc mnSelruleFrameThink) */
typedef struct MnSelruleFramePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 row; /* its gobj[row][col] slot (mnCreateSelruleFrame); mnGetSelruleFposPos(row, col) places it (kar_wj mnselrule.c's names) */
    /* 0x0D */ s8 col; /* see row */
    /* 0x0E */ s8 label; /* label_jobj's frame (mnSetSelruleFrameLabel; the rule settings gm passes 1 / 11 when the race rule switches to laps / time limit) */
    /* 0x0F */ s8 highlight; /* highlight_jobj's frame: 1 while the row's list is open (mnSelectSelruleFrame), 0 when it closes (mnDeselectSelruleFrame) */
    /* 0x10 */ HSD_JObj* highlight_jobj; /* joint 1 */
    /* 0x14 */ HSD_JObj* label_jobj; /* joint 5 */
} MnSelruleFramePanel;

/* selrule.frame2 (mnCreateSelruleFrame2, gobj[2], element data 0xA6) */
typedef struct MnSelruleFrame2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 row; /* the creator's i / a: mnSelruleFrame2Think places it at mnGetSelruleFposPos(row, col), as selrule.frame */
    /* 0x0D */ s8 col;
    /* 0x0E */ s8 selected; /* 1 / 0 from mnSelectSelruleFrame2 / mnDeselectSelruleFrame2 (0 at mnCreateSelruleFrame2): the frame anim set (JObj_AddAnimSetFrameAndRate) */
} MnSelruleFrame2Panel;

/* selrule.fpos */
typedef struct MnSelruleFposPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[5];  /* GObj_GetJObjAtIndex(gobj, 1..5) (mnCreateSelruleFpos; it also stores index 6 one past the end,
                                    * where pos[0] overwrites it) */
    /* 0x20 */ Vec3 pos[5];         /* jobj[i]'s world position, each frame (mnSelruleFposThink) */
    /* 0x5C */ s8 row; /* its selrule.fpos.gobj slot (mnCreateSelruleFpos's a) */
    /* 0x5D */ s8 anim_frame; /* the anim frame it is built with (as selrule.cpos) */
    /* 0x5E */ s8 state;            /* mnSelruleFposThink: 0 idle; 1 / 4 slide right, 2 / 3 slide left (mnSlideSelruleFposInFromLeft .. mnSlideSelruleFposOutRight start
                                    * them from -60 / 0 / 60 / 0) */
    /* 0x5F */ s8 timer;            /* frames left of the slide (5; s8: mnSelruleFposThink's `--timer <= 0`) */
    /* 0x60 */ f32 translate_x;     /* the joint's translate.x (HSD_JObjSetTranslateX after each change) */
} MnSelruleFposPanel;

/* selrule.num */
typedef struct MnSelruleNumPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 row;
    /* 0x0D */ s8 col;
    /* 0x0E */ s8 padE;
    /* 0x0F */ s8 padF;
    /* 0x10 */ s32 value;
    /* 0x14 */ s8 digit;
    /* 0x15 */ s8 alt_position;
    u8 pad16[0x18 - 0x16];
    /* 0x18 */ HSD_JObj* tens_jobj;
    /* 0x1C */ HSD_JObj* ones_jobj;
    /* 0x20 */ HSD_JObj* digit_jobj;
    /* 0x24 */ HSD_JObj* empty_jobj;
} MnSelruleNumPanel;

/* selrule.panel (mnCreateSelrulePanel, proc mnSelrulePanelThink) */
typedef struct MnSelrulePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 timer; /* frames left: mnCreateSelrulePanel sets 5, the proc counts it down and calls mnShowSisFirstText at 0 */
} MnSelrulePanel;

/* selrule.stadium */
typedef struct MnSelruleStadiumPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 row;
    /* 0x0D */ s8 col;
    /* 0x0E */ u8 index; /* stadium index, mnCreateSelruleStadium's third argument */
    /* 0x0F */ s8 alt_position;
} MnSelruleStadiumPanel;

/* radarct.pos (mnCreateRadarctPos, proc mnRadarctPosThink) */
typedef struct MnRadarctPosPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s32 view_num; /* 2 or 4: the radar views for the human players (mnInitRadarctPosPlayers: gmGetPlyPKind 0 / 1 counted, 1 -> 2, 3 -> 4) */
    /* 0x10 */ s32 players[4]; /* per view, the player it shows or -1 (mnInitRadarctPosPlayers: packed in port order with 2
                     * views, by port with 4; mnGetRadarctPosPlayers returns it) */
    /* 0x20 */ f32 rate; /* animation rate (mnCreateRadarctPos sets 1.0, mnSkipRadarctPosIntro 50.0; mnGetRadarctPosPos returns it) */
    /* 0x24 */ Vec3 pos[4]; /* translations of jobjs[] (mnCreateRadarctPos; mnGetRadarctPosPos returns one) */
    /* 0x54 */ HSD_JObj* jobjs[4]; /* GObj joints 1..4 */
} MnRadarctPosPanel;

/* radarct.icon (mnCreateRadarctIcon, think MnRadar_Think): one player's radar chart, stored at radarct.icon.gobj[slot];
 * the think starts one radarct.gauge bar every 5 frames (MnRadar_CreateStat(player, slot, count / 5)) */
typedef struct MnRadarctIconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s32 player;     /* mnCreateRadarctIcon's player: the plGetCityStatNum stat source the gauges read */
    /* 0x10 */ s32 slot;       /* the radarct.icon.gobj[] index (the gauges' ply) */
    /* 0x14 */ s32 count;      /* frames shown; one gauge per 5 up to 45 (9 stats) */
    /* 0x18 */ f32 rate;       /* the animation rate (mnAddAnim's, then the JObj_SetAllAOBJRateByFlags one) */
    /* 0x1C */ Vec3 pos[9];    /* world positions of jobj[] (mnGetRadarctIconPos hands them to the gauges) */
    /* 0x88 */ HSD_JObj* jobj[9]; /* joints 10..18, one per stat (cf. IfWork.pausepmct's pos[9] / jobj[9]) */
} MnRadarctIconPanel;

/* radarct.gauge (MnRadar_CreateStat, think MnRadar_StatThink): one bar of the radar stat chart, stored at
 * radarct.gauge.gobj[ply][stat]; its digits work like IfWork.pausegaugect's (iflib.h) */
typedef struct MnRadarctGaugePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s32 count;       /* frames shown; the think counts it up to max */
    /* 0x10 */ s32 ply;         /* the radarct.icon.gobj[] slot (mnGetRadarctIconPos) */
    /* 0x14 */ s32 stat;        /* the plGetCityStatNum stat index (8: no +2) */
    /* 0x18 */ s32 max;
    /* 0x1C */ HSD_JObj* ones;  /* joint 4: the value's ones digit */
    /* 0x20 */ HSD_JObj* tens;  /* joint 5: the tens digit (frame 10: the minus of -9..-1) */
    /* 0x24 */ HSD_JObj* minus; /* joint 6: shown only for values <= -10 */
} MnRadarctGaugePanel;

/* the sets that had no panel (members from their users' views) */

/* dialogue.bg */
typedef struct MnDialogueBgPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[10];
} MnDialogueBgPanel;

/* lan.connect */
typedef struct MnLanConnectPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* indicators[4]; /* joints 1..4, shown per connected count (mnLanSetConnectIndicatorNum) */
    /* 0x1C */ s32 state;   /* the panel's animation index (mnLanConnectThink switches on it) */
    /* 0x20 */ s32 timer;   /* frames since the animation (re)started */
} MnLanConnectPanel;

/* lan.dialogue */
typedef struct MnLanDialoguePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[10];
} MnLanDialoguePanel;

/* lan.number (mnCreateLanNumber, element data 0xBA): four joints of the GObj */
typedef struct MnLanNumberPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* box_origin; /* joint 8: mnlannumber_ProjectBoxOriginToScreen projects its translation */
    /* 0x10 */ HSD_JObj* box_right;  /* joint 9: mnlannumber_ProjectBoxRightEdgeToScreen */
    /* 0x14 */ HSD_JObj* box_bottom; /* joint 10: mnlannumber_ProjectBoxBottomEdgeToScreen */
    /* 0x18 */ HSD_JObj* detail;     /* joint 4: mnlannumber_ShowDetailChildJobj / HideDetailChildJobj clear / set its flag 0x10 */
} MnLanNumberPanel;

/* lan.time */
typedef struct MnLanTimePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[10];
} MnLanTimePanel;

/* loading.course */
typedef struct MnLoadingCoursePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 state;
    /* 0x0D */ s8 timer;
} MnLoadingCoursePanel;

/* loading.title */
typedef struct MnLoadingTitlePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 state;
    /* 0x0D */ s8 timer;
} MnLoadingTitlePanel;

/* title.bg (mnCreateTitle, kind 0xAC); title.fg is built the same way and both GObjs run the proc mnTitleThink */
typedef struct MnTitleBgPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ DynamicModelDesc** scene_models; /* the set's scene_models (title.bg_scene_models / fg_scene_models) */
    /* 0x10 */ u16 anim;           /* the joint animation index: 0 (1 when skipping), the proc moves to 1 once 0 ends */
    /* 0x12 */ u16 x12;            /* 0 */
} MnTitleBgPanel;

/* mainmenu.cursorpos */
typedef struct MnMainMenuCursorposPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[6]; /* joints 1..6 (mnCreateCursorpos) */
    /* 0x24 */ Vec3 pos[6];   /* world positions of jobj[] (the proc, mnCursorposThink; mnGetCursorposPos returns one) */
    /* 0x6C */ Vec3 scale[6]; /* their scales (mnGetCursorposScale returns one) */
    /* 0xB4 */ s8 idx;   /* its index in mainmenu.cursorpos.gobj[] (mnCreateCursorpos) */
    /* 0xB5 */ s8 option_num;           /* how many of the 6 options are shown (mnInitOptionVisibility); picks the open / close anims [it - 1] */
    /* 0xB6 */ s8 state; /* mnAnimateOptionsReturn / mnAnimateOptionsEnter start 1, mnAnimateOptionsBack / mnAnimateOptionsLeave start 2; 0 idle */
    /* 0xB7 */ s8 timer; /* frames left (4; mnCursorposThink counts it down, then stops the anims and clears state) */
} MnMainMenuCursorposPanel;

/* mainmenu.oprumnocon */
typedef struct MnMainMenuOprumnoconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* the controller port without a pad (mnCreateOprumnocon's i); placed at mnGetOprumpanelPos(port) */
} MnMainMenuOprumnoconPanel;

/* result.allrank (mnSkipResultAllrankIntro .. mnCreateResultAllrank): mnCreateResultAllrank creates it (j[0..3]);
 * the proc mnResultAllrankThink keeps pos[0..1] / scl[0..1] at the world positions / scales of j[0] / j[1]. Once
 * `delay` runs out the proc (or mnSkipResultAllrankIntro at once) puts up the record text at the slot's position: a
 * time (min / sec / csec through mnCreateResultAllrankTimeText, which clamps to 99:59:99) or a distance (dist through
 * mnCreateResultAllrankDistText), as `kind` says; `show` 0 prints dashes. mnSetResultAllrankTime /
 * mnSetResultAllrankDist set them (the same code as result.allrank2's, whose names these follow; a separate set). */
typedef struct MnResultAllrankPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* j[4];
    /* 0x1C */ Vec3 pos[2];
    /* 0x34 */ Vec3 scl[2];
    /* 0x4C */ s8 slot;     /* the result.allrank.gobj index */
    /* 0x4D */ s8 var_player;
    /* 0x4E */ s8 var_color;
    /* 0x4F */ s8 var_placement;
    /* 0x50 */ s8 min;
    /* 0x51 */ s8 sec;
    /* 0x52 */ s8 csec;
    u8 pad53[0x58 - 0x53];
    /* 0x58 */ f32 dist;
    /* 0x5C */ s8 kind;     /* 0: time, 1: distance */
    /* 0x5D */ s8 show;
    /* 0x5E */ s16 delay;   /* frames until the text appears (slot * 10 + 0x41) */
} MnResultAllrankPanel;

/* result.allrank2 (mnSkipResultAllrank2Intro .. mnCreateResultAllrank2): mnCreateResultAllrank2 creates it (j[0..3]); the proc keeps pos[0..1] / scl[0..1] at
 * the world positions / scales of j[0] / j[1]. Once `delay` runs out the proc puts up the record text at the slot's
 * position: a time (min / sec / csec through mnCreateResultAllrank2TimeText, which clamps to 99:59:99) or a distance (dist through
 * mnCreateResultAllrank2DistText, printed in feet), as `kind` says; `show` 0 prints dashes. mnSetResultAllrank2Time / mnSetResultAllrank2Dist set them.
 * Same shape as MnResultAllrankPanel, kept separate (another set). */
typedef struct MnResultAllrank2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* j[4];
    /* 0x1C */ Vec3 pos[2];
    /* 0x34 */ Vec3 scl[2];
    /* 0x4C */ s8 slot;     /* the result.allrank2.gobj index */
    /* 0x4D */ s8 var_player;
    /* 0x4E */ s8 var_color;
    /* 0x4F */ s8 var_placement;
    /* 0x50 */ s8 min;
    /* 0x51 */ s8 sec;
    /* 0x52 */ s8 csec;
    u8 pad53[0x58 - 0x53];
    /* 0x58 */ f32 dist;
    /* 0x5C */ s8 kind;     /* 0: time, 1: distance */
    /* 0x5D */ s8 show;
    /* 0x5E */ s16 delay;   /* frames until the text appears (slot * 10 + 0x41) */
} MnResultAllrank2Panel;

/* result.bgA4 */
typedef struct MnResultBgA4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; the proc sets 1 when it ends (or the skip function at
                     * once) and loops anim 1 of result.bgA4.scene_models (selply.pstart's name) */
} MnResultBgA4Panel;

/* result.bgB4 */
typedef struct MnResultBgB4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 intro_done; /* 0: the intro animation (anim 0) plays; the proc sets 1 when it ends (or the skip function at
                     * once) and loops anim 1 of result.bgB4.scene_models (selply.pstart's name) */
} MnResultBgB4Panel;

/* result.kicon (mnCreateResultKiconBoard: the big one at gobj[4]; mnCreateResultKiconAllrank: gobj[slot]; element data
 * 0x6E) */
typedef struct MnResultKiconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot;  /* its result.kicon.gobj index (4 for mnCreateResultKiconBoard's); mnGetResultAllrankKiconPos / mnGetResultAllrankKiconScale place and scale it */
    /* 0x0D */ s8 kind;  /* the player's kind (ply_desc byte 1: the gm's d[1] / ent[1]); the anim, frame color + kind * 10 */
    /* 0x0E */ s8 color; /* the player's colour (gmGetColorAnimFrame(ply_desc colour)) */
} MnResultKiconPanel;

/* result.kicon2 */
typedef struct MnResultKicon2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* its result.kicon2.gobj index: i (proc mnResultKicon2AllrankThink:
                     * mnGetResultAllrank2KiconPos(slot)) or i + 4 (mnResultKicon2BoardThink:
                     * mnGetResultBoard2KiconPos(slot - 4)) */
    /* 0x0D */ s8 kind; /* the player's kind (ply_desc byte 1); the anim / frame is color + kind * 10 (result.kicon's) */
    /* 0x0E */ s8 color; /* the player's colour (gmGetColorAnimFrame(ply_desc colour)) */
} MnResultKicon2Panel;

/* result.kicon4 */
typedef struct MnResultKicon4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the element's slot: the creator's i; the proc places it at mnGetResult4BoardKiconPos(slot) */
    /* 0x0D */ s8 kind; /* the player's kind (ply_desc byte 1); the anim / frame is color + kind * 10 (result.kicon's) */
    /* 0x0E */ s8 color; /* the player's colour (gmGetColorAnimFrame(ply_desc colour)) */
} MnResultKicon4Panel;

/* result.na4 */
typedef struct MnResultNa4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the element's slot (the creator's i) */
} MnResultNa4Panel;

/* result.plynum */
typedef struct MnResultPlynumPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* the player's port (AirRideResult_CreateResultPlayer's port: the stadium result gm's i): the texture frame */
    /* 0x0D */ s8 color; /* the player's colour (gmGetColorAnimFrame(ply_desc colour)): the material frame */
} MnResultPlynumPanel;

/* result.plynum2 (mnCreateResultPlynum2, gobj[2], element data 0x74) */
typedef struct MnResultPlynum2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot;  /* the board slot (the gm's n): mnResultPlynum2Think places it at mnGetResultBoard2PlynumPos(slot) */
    /* 0x0D */ s8 port;  /* the player's port (the gm's i): the texture frame */
    /* 0x0E */ s8 color; /* the player's colour (gmGetColorAnimFrame(ply_desc colour)): the material frame */
} MnResultPlynum2Panel;

/* result.ready2 (mnCreateResultReady2, gobj[2], element data 0x76) */
typedef struct MnResultReady2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* its result.ready2.gobj index; mnResultReady2Think places it at mnGetResultPos2Pos(slot) */
} MnResultReady2Panel;

/* result.rank2 */
typedef struct MnResultRank2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the element's slot: the creator's i; the proc places it at mnGetResultPos2Pos(slot) */
    /* 0x0D */ s8 rank; /* the rank (mnSetResultRank2Rank; 0 at creation): mnOpenResultRank2 plays anim rank * 2, mnCloseResultRank2 / mnSkipResultRank2Intro rank * 2 + 1 (resultct.rank twin) */
} MnResultRank2Panel;

/* result.ready4 */
typedef struct MnResultReady4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the element's slot (the creator's i) */
} MnResultReady4Panel;

/* result.retire2 (mnCreateResultRetire2, gobj[2], element data 0x7C) */
typedef struct MnResultRetire2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* its result.retire2.gobj index; mnResultRetire2Think places it at mnGetResultPos2Pos(slot) (result.ready2's) */
} MnResultRetire2Panel;

/* result.retire4 */
typedef struct MnResultRetire4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the element's slot (the creator's i) */
} MnResultRetire4Panel;

/* result.sicon (mnCreateResultSicon, element data 0x6D, proc mnResultSiconThink) */
typedef struct MnResultSiconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* its result.sicon.gobj index; mnGetResultAllrankSiconPos / mnGetResultAllrankSiconScale place and scale it */
    /* 0x0D */ s8 icon; /* the icon (the anim; the gm's id: Machine_GetCKind for kind 0, 0x12 / 0x13 for 1 / 2; -1 creates nothing) */
} MnResultSiconPanel;

/* result.sicon2 */
typedef struct MnResultSicon2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the element's slot: the creator's i; the proc places it at mnGetResultAllrank2SiconPos(slot) */
    /* 0x0D */ s8 icon; /* the icon (the anim; the result gm's id through AirRideResult_CreateResultAllrank2Row; -1 creates nothing) */
} MnResultSicon2Panel;

/* result.siconbig */
typedef struct MnResultSiconbigPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* its result.siconbig.gobj index (always 0) */
    /* 0x0D */ s8 icon; /* the icon (the result gm's id: 0x12 / 0x13 pick frame color + 0x14 / + 0x1E, else the frame is the icon; -1 creates nothing) */
    /* 0x0E */ s8 color; /* the player's colour (gmGetColorAnimFrame(ply_desc colour)) */
} MnResultSiconbigPanel;

/* result.siconbig2 */
typedef struct MnResultSiconbig2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the element's slot: the creator's i; the proc places it at mnGetResultBoard2SiconbigPos(slot) */
    /* 0x0D */ s8 icon; /* the icon (the result gm's id: 0x12 / 0x13 pick frame color + 0x14 / + 0x1E, else the frame is the icon; -1 creates nothing) */
    /* 0x0E */ s8 color; /* the player's colour (gmGetColorAnimFrame(ply_desc colour)) */
} MnResultSiconbig2Panel;

/* result.siconbig4 */
typedef struct MnResultSiconbig4Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* the element's slot: the creator's i; the proc places it at mnGetResult4BoardSiconbigPos(slot) */
    /* 0x0D */ s8 icon; /* the icon (the result gm's id: 0x12 / 0x13 pick frame color + 0x14 / + 0x1E, else the frame is the icon; -1 creates nothing) */
    /* 0x0E */ s8 color; /* the player's colour (gmGetColorAnimFrame(ply_desc colour)) */
} MnResultSiconbig4Panel;

/* resultct.kicon (mnCreateResultKiconCtBoard / mnCreateResultKiconCtAllrank, procs mnResultKiconCtBoardThink / mnResultKiconCtAllrankThink) */
typedef struct MnResultCtKiconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 idx;     /* the slot (kicon.gobj[idx]) */
    /* 0x0D */ s8 mode; /* the board layout (ResultScreen_CreateResultPlayerCt's b: the ResultCt gm passes 1 / 2 by board): <= 1 one position, 2 / else per-slot (mnGetResultBoard2CtKiconPos / mnGetResultBoard4CtKiconPos) */
    /* 0x0E */ s8 kind; /* the rider's kind (the gm's rider_kind); the anim / frame is kind * 10 + color (result.kicon's) */
    /* 0x0F */ s8 color; /* the player's colour (gmGetColorAnimFrame(color)) */
} MnResultCtKiconPanel;

/* resultct.sicon (mnCreateResultSiconCt, element data 0x8F, proc mnResultSiconCtThink) */
typedef struct MnResultCtSiconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 slot; /* its resultct.sicon.gobj index (ResultScreen_CreateResultAllrankCtRow's row); mnGetResultAllrankCtSiconPos / mnGetResultAllrankCtSiconScale place and scale it */
    u8 padD;
    /* 0x0E */ s8 icon; /* the icon, the anim (the gm's id: Machine_GetCKind for rider kind 0, else -1; -1 creates nothing) */
} MnResultCtSiconPanel;

/* resultct.na (mnCreateResultNaCt, element data 0x99, for a slot with no player: ResultScreen_SetResultBoard4CtNa; the
 * creator still stores through a u8 view) */
typedef struct MnResultCtNaPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 player; /* the player slot; mnResultNaCtThink places it at mnGetResultPosCtPos(player) (resultct.rank's) */
} MnResultCtNaPanel;

/* resultct.siconbig */
typedef struct MnResultCtSiconbigPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 idx;     /* the slot (siconbig.gobj[idx]); the board entry mnResultSiconbigCtThink positions the element on */
    /* 0x0D */ s8 mode; /* the board layout (ResultScreen_CreateResultPlayerCt's b: the ResultCt gm passes 1 / 2 by board): <= 1 one position, 2 / else per-slot (mnGetResultBoard2CtSiconbigPos / mnGetResultBoard4CtSiconbigPos) */
    /* 0x0E */ s8 icon; /* the icon (the gm's: Machine_GetCKind for rider kind 0, 0x12 / 0x13 pick frame color + 0x14 / + 0x1E; -1 creates nothing) */
    /* 0x0F */ s8 color; /* the player's colour (gmGetColorAnimFrame(color)) */
} MnResultCtSiconbigPanel;

/* sboard.bg */
typedef struct MnSboardBgPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[4];
} MnSboardBgPanel;

/* sboard.num */
typedef struct MnSboardNumPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[10];
    /* 0x34 */ HSD_JObj* var_new_record_jobj;/* joint 1: shown while the row's record has new_record set */
} MnSboardNumPanel;

/* sboard.pos */
typedef struct MnSboardPosPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[10];
} MnSboardPosPanel;

/* selply.entry */
typedef struct MnSelplyEntryPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* xC;
    /* 0x10 */ HSD_JObj* player_icon; /* joint 2; its texture frame is port (selply.cursor1's name) */
    /* 0x14 */ s8 port; /* the creator's port (selplyct.entry twin): player_icon's frame (JObj_SetFrameAndRateTOBJ); >= 2 loops anim 3 instead of 1 */
    /* 0x15 */ s8 intro_done; /* 0: the intro animation plays; the proc sets 1 when it ends and loops anim 1 / 3 (selply.pstart's name) */
} MnSelplyEntryPanel;

/* selply.handi */
typedef struct MnSelplyHandiPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 idx; /* its board: gobj[idx][mode] (mnSetSelplyHandiLevel); the proc places it by
                     * mnGetSelplyBoardHandicapPos / mnGetSelplyBoardCpuLevelPos(idx) (selplym2d.handi twin) */
    /* 0x0D */ s8 mode; /* the second gobj index: the row of the 3-frame table mnSelplyHandiFrameTable, and 0 places it at the board's pos[1] */
    /* 0x0E */ s8 level; /* the shown handicap level 0..8 (mnSetSelplyHandiLevel / mnRaiseSelplyHandiLevel) */
    /* 0x0F */ s8 timer; /* frames left of the pips' 3-frame animation (mnRaiseSelplyHandiLevel sets 2, mnSelplyHandiThink counts it down) */
    /* 0x10 */ u16 mask; /* the pips the animation sets (bit i = jobjs[i]; mnRaiseSelplyHandiLevel) */
    u8 pad12[0x14 - 0x12];
    /* 0x14 */ HSD_JObj* jobjs[9];
} MnSelplyHandiPanel;

/* selply.hnum */
typedef struct MnSelplyHnumPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 port; /* the port (CSS_airRide_CreateSelplyHnum from CSS_airRide_CpuSettingInput); AirRideSelect_GetCursorPos(port, 8 / 12) places it */
    /* 0x0D */ s8 digit; /* which of the port's two numbers (0: position 8, 1: position 12); the hnum.gobj[port][digit] slot */
    /* 0x0E */ s8 value; /* the number shown, the anim (the handicap or the CPU level + 1) */
    /* 0x0F */ s8 timer; /* 30 at creation (mnCreateSelplyHnum); mnSelplyHnumThink frees the GObj when it runs out */
} MnSelplyHnumPanel;

/* selply.sicon */
typedef struct MnSelplySiconPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 ckind; /* the icon's machine kind (CSS_airRide_CreateSelplySicon from the air_ride_sel gm: icon_ckind[n] = Icon_GetCKind): the anim */
    /* 0x0D */ s8 icon; /* the icon index (its selply.sicon.gobj slot; AirRideSelect_GetIconPos places it); the proc
                       * cycles the ports whose selply.cursor5 is on it (mnGetSelplyCursor5Icon) */
    /* 0x0E */ s8 slots[4];
    /* 0x12 */ s8 cur;
    /* 0x13 */ s8 timer;
} MnSelplySiconPanel;

/* selstadium.newmark */
typedef struct MnSelstadiumNewmarkPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ u8 visible;  /* 1 / 0 from mnInitSelstadiumNewMask's mask bit (1 << idx); mnShowSelstadiumMarkedNew shows the panels whose visible is set */
    /* 0x0D */ s8 idx; /* s8 (the creator stores its s8 i without a clrlwi); the creator's i (mnCreateSelstadiumNew: its newmark.gobj slot); mnSelstadiumNewThink places it at StadiumSelect_GetSelstadiumPosPos(idx) */
} MnSelstadiumNewmarkPanel;

/* clearchecker.cell[i]: one grid tile (mnclearchecker_RefreshGridTileModels) */
typedef struct MnClearcheckerCellPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ u8 tile_kind; /* the tile's kind + 1 (0: none) */
} MnClearcheckerCellPanel;

/* clearchecker.cross: the marker on the cursor's tile (mnClearcheckerCrossThink follows the
 * MnClearcheckerPanel col / row / cursor into its own col / row / cursor, -0x7F = not shown), set up by
 * mnclearchecker_CreateScreenAndSisResources */
typedef struct MnClearcheckerCrossPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[3]; /* joints 2, 3, 4 */
    /* 0x18 */ u8 timer; /* 20 frames of animation after a move */
    /* 0x19 */ s8 col;
    /* 0x1A */ s8 row;
    /* 0x1B */ s8 cursor;
} MnClearcheckerCrossPanel;

/* clearchecker.prize1: the prize text of the cursor's tile (mnClearcheckerPrize1Think) */
typedef struct MnClearcheckerPrize1Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ struct HSD_Text* text;
    /* 0x10 */ s8 prize; /* the shown prize, -1 = none (prize2 follows it) */
    /* 0x11 */ u8 box; /* box index, 0xFF = none */
    /* 0x12 */ u8 frame; /* frame counter */
} MnClearcheckerPrize1Panel;

/* clearchecker.prize2: the prize icon (mnClearcheckerPrize2Think follows prize1's prize) */
typedef struct MnClearcheckerPrize2Panel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ HSD_JObj* jobj[2]; /* joints 1, 2 */
    /* 0x14 */ s8 prize; /* prize1's prize, -1 = none */
    /* 0x15 */ u8 var_box; /* 0xFF at create, as prize1's box (0xFF = none); no reader */
} MnClearcheckerPrize2Panel;

/* clearchecker.cursor: the grid cursor; its proc (mnClearcheckerCursolThink) follows the
 * MnClearcheckerPanel col / row, -0x7F = not placed yet */
typedef struct MnClearcheckerCursorPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 col;
    /* 0x0D */ s8 row;
} MnClearcheckerCursorPanel;

/* clearchecker.ctrl's element data (mnAddElementData(g, 0xB9) in mnclearchecker.c's cursor setup): its proc
 * mnclearchecker_ProcShakeCamera eases the camera eye / interest x for 0x16 frames, then frees the GObj */
typedef struct MnClearcheckerCtrlPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s32 frame; /* zeroed by the setup, pre-incremented by the proc each frame */
} MnClearcheckerCtrlPanel;

/* clearchecker.bg's element data, the clear checker's main state (mnClearcheckerBgThink is its proc;
 * mnclearchecker_CreateScreenAndSisResources builds it).  col / row are the grid cursor (-0x7F = off the grid). */
typedef struct MnClearcheckerPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ struct HSD_Text* text;       /* the cell's reward description */
    /* 0x10 */ struct HSD_Text* count_text; /* cleared-cell count (updateCount) */
    /* 0x14 */ u8 type;                     /* clear checker type (gmGetClearcheckerTypeP) */
    /* 0x15 */ u8 state;                    /* mnclearchecker_GetState */
    /* 0x16 */ u8 confirm;                      /* the confirm popup's choice (0 / 1) */
    /* 0x17 */ s8 col;
    /* 0x18 */ s8 row;
    /* 0x19 */ s8 cursor;                      /* hammer / mark cursor, < the type's cursor_num */
    u8 pad1A[2];
    /* 0x1C */ s32 timer;
} MnClearcheckerPanel;

/* clearchecker.pos's element data: the grid layout (cell (col, row) at origin + (col * pitch_x, row * pitch_y)) and the
 * purple marks' column (mark i at (mark_x, mark_y + i * mark_pitch)). */
typedef struct MnClearcheckerPosPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ f32 origin_x;
    /* 0x10 */ f32 origin_y;
    /* 0x14 */ f32 pitch_x;
    /* 0x18 */ f32 pitch_y;
    /* 0x1C */ f32 mark_x;
    /* 0x20 */ f32 mark_y;
    /* 0x24 */ f32 mark_pitch;
} MnClearcheckerPosPanel;

/* resultct.rank (mnCreateResultRankCt allocates kind 0x97: player index, layout mode (<= 1: centred), rank anim:
 * mnSkipResultRankCtIntro / mnCloseResultRankCt restart anim rank * 2 + 1, mnOpenResultRankCt anim rank * 2) */
typedef struct MnResultCtRankPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 player; /* the player index (mnGetResultPosCtPos(player) places it) */
    /* 0x0D */ s8 mode; /* the layout mode (<= 1: centred) */
    /* 0x0E */ s8 rank; /* the rank anim */
} MnResultCtRankPanel;

/* resultct.ready (mnCreateResultReadyCt allocates kind 0x98) */
typedef struct MnResultCtReadyPanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 in_intro; /* 1 until the intro anim ends (mnResultReadyCtThink then loops anim 1) */
    /* 0x0D */ s8 player; /* the player index (mnGetResultPosCtPos(player) places it) */
    /* 0x0E */ s8 mode; /* the layout mode (<= 1: centred) */
} MnResultCtReadyPanel;

/* resultct.retire (mnCreateResultRetireCt allocates kind 0x9A) */
typedef struct MnResultCtRetirePanel {
    /* 0x00 */ MnObjHead head;
    /* 0x0C */ s8 player; /* the player index (mnGetResultPosCtPos(player) places it) */
    /* 0x0D */ s8 mode; /* the layout mode (<= 1: centred) */
} MnResultCtRetirePanel;

#endif

