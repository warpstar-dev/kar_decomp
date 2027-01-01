#ifndef GAME_GMLANMENU_H
#define GAME_GMLANMENU_H

/*
 * Prototypes of the gmlanmenu functions.
 */

#include "types.h"

void mnLanSetDialogueText(s8 idx); /* 0x8017C90C */

/* the LAN menu state, gmLanMenuState (gmlanmenu.c's .bss block 0x80537430; member names from the units' views;
 * LAN_MajorEnter resets it from var_lanMenuStateInit) */
typedef struct LanMenu {
    /* 0x00 */ u8 connect_count; /* 2..4 from the player-count choice (count_cursor); mnLanSetConnectIndicatorNum, lbNetStartConnect(connect_count, 180) */
    /* 0x01 */ u8 gc_count;             /* lbNetGetGcCount() last seen; LAN_MinorThink updates the screen when it changes */
    /* 0x02 */ u8 var_connect_wait;         /* LAN_ConnectWaitThink: frames since the connection finished; lbNetJoinConnect after 40 */
    /* 0x03 */ u8 b_hold_frames; /* frames B (0x200) has been held; > 45 quits the connect wait */
    /* 0x04 */ u8 timer;
    /* 0x05 */ u8 var_seed_restored;
    u8 pad6[0x8 - 0x6];
    /* 0x08 */ s32 network_joined;      /* 1 between lbNetJoinNetwork and lbNetExit (LAN_MinorThink) */
    /* 0x0C */ s32 error; /* lbNetGetError() result; assert "p->error != LbNetError_None" (LAN_ErrorDialogThink) */
    /* 0x10 */ s8 var_in_settings; /* LAN_MajorExit sets it when var_to_settings was set, then calls gmSetNextMinor(0x28) and clears it */
    /* 0x11 */ s8 var_to_settings;   /* set as the LAN menu opens the Air Ride / City settings (minor 3 / 5) */
    u8 pad12[0x14 - 0x12];
    /* 0x14 */ s32 state;
    /* 0x18 */ s32 next_state; /* the state LAN_MinorThink's state 12 (disconnect wait) enters after lbNetExit: 3 (B held while connecting) or 2 (error dialog "no") */
    /* 0x1C */ s32 enter_cursor; /* state 1, the first yes/no dialog (LAN_EnterDialogThink; drawn by mnlandialogue_SelectYes / mnlandialogue_SelectNo): 0 goes on to the player-count choice (state 2), 1 leaves the LAN menu */
    /* 0x20 */ s32 count_cursor; /* state 2: player-count choice 0..2 (2..4 consoles, see connect_count) */
    /* 0x24 */ s32 connect_cursor; /* state 3, the connect yes/no dialog over the count panel: 0 lbNetInit + state 4, 1 back to state 2; the session end (state 10) resets it to 0 */
    /* 0x28 */ s32 select_cursor; /* state 6 (LAN_SelectThink): 0 Air Ride -> state 7, 1 City -> state 8, 2 -> state 9 */
    /* 0x2C */ s32 airride_cursor; /* state 7 (LAN_AirRideThink): 0 start, 1 settings (gmSetNextMinor(3)) */
    /* 0x30 */ s32 city_cursor; /* state 8 (LAN_CityThink): 0..2 gmSetCityMode(cursor), 3 settings */
    /* 0x34 */ s32 quit_cursor; /* state 9, LAN_QuitDialogThink (select panel B / choice 2): 0 ends the session (state 10 -> lbNetExit), 1 back */
    /* 0x38 */ s32 error_cursor; /* state 11, the error dialog (LAN_ErrorDialogThink asserts p->error != LbNetError_None; LAN_DrawErrorDialog draws it) */
} LanMenu; /* 0x3C */

extern LanMenu gmLanMenuState;

#endif
