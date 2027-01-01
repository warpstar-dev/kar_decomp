#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/controller.h"
#include "game/lbnet.h"
#include "game/gmlanmenu.h"
#include "game/gmscene.h"
#include "game/gmglobal.h"
#include "game/lbdvd.h"
#include "game/lbmemcard.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/effect.h"
#include "game/cpdata.h"
#include "game/lbaudio.h"
#include "game/gmmain.h"

LanMenu gmLanMenuState;

const LanMenu var_lanMenuStateInit = {
    1, 1, 0, 0, 0, 0, { 0, 0 }, /* connect_count, gc_count */
    0, 0, 0, 0, { 0, 0 },
    2, 2, /* state, next_state */
    1, 0, 0, 0, 0, 0, 1, 0 /* the cursors; the enter and the quit dialog start on "no" */
};

void LAN_MajorEnter(void) {
    if ((s32)lbNetIsLinked() == 0) {
        gmLanMenuState = var_lanMenuStateInit;
    }
}

void LAN_MajorExit(void) {
    if (gmLanMenuState.var_to_settings != 0) {
        gmLanMenuState.var_to_settings = 0;
        gmLanMenuState.var_in_settings = 1;
        return;
    }
    if (gmLanMenuState.var_in_settings != 0) {
        gmSetNextMinor(0x28);
        gmLanMenuState.var_in_settings = 0;
    }
}

void LAN_MinorLoad(void) {
    LanMenu* p = &gmLanMenuState;
    mnInitLan();
    mnCreateLan();
    mnInitLanSis();
    mnHideLanBg();
    mnHideLanNumber();
    mnHideLanDialogue();
    mnHideLanConnect();
    mnHideLanWait();
    mnHideLanSelect();
    mnHideLanAirride();
    mnHideLanCity();
    mnHideLanTime();
    mnLanSetDialogueText(7);
    mnLanSetDescriptionText(7);
    mnLanSetNumberText(7);
    mnLanSetDialogueFirstChoiceText(7);
    mnLanSetDialogueSecondChoiceText(7);
    mnLanShowConnectOne();
    lbDvd_ResetGameCacheAndWait();
    lbDvd_ClearMenuFilesAndWait();
    ghClearRecorder();
    cpClearInputSampleBuffer();
    if (gmLanMenuState.state == 2 && lbMemCardIsInserted() == 0) {
        p->state = 1;
    }
}

void LAN_MinorExit(void) {
    mnExitLan();
}

static void LAN_EnterDialogThink(void) {
    LanMenu* m = &gmLanMenuState;
    s32 i;
    u32 held;
    u32 pressed;

    pressed = 0;
    held = 0;
    for (i = 0; i < 20; i++) {
        held |= HSD_PadCopyStatus[(u8)i].trigger;
        pressed |= HSD_PadCopyStatus[(u8)i].repeat;
    }
    if (pressed & 0x40001) {
        if (m->enter_cursor > 0) {
            lbaudio_PlayCursorSFX(pressed & 0x40001);
            m->enter_cursor--;
        }
    } else if (pressed & 0x80002) {
        if (m->enter_cursor < 1) {
            lbaudio_PlayCursorSFX(pressed & 0x80002);
            m->enter_cursor++;
        }
    } else if (held & 0x1160) {
        switch (m->enter_cursor) {
        case 0:
            lbaudio_PlayKetteiSFX();
            gmLanMenuState.state = 2;
            break;
        case 1:
            lbaudio_PlayCancelSFX();
            gmSetNextMajor(3);
            gmExitMinor();
            gmExitMajor();
            break;
        default:
            __assert("gmlanmenu.c", 0x241, "0");
            break;
        }
    } else if (held & 0x200) {
        lbaudio_PlayCancelSFX();
        gmSetNextMajor(3);
        gmExitMinor();
        gmExitMajor();
    }
}

static void LAN_PlayerCountThink(void) {
    LanMenu* m = &gmLanMenuState;
    s32 i;
    u32 held;
    u32 pressed;

    pressed = 0;
    held = 0;
    for (i = 0; i < 20; i++) {
        held |= HSD_PadCopyStatus[(u8)i].trigger;
        pressed |= HSD_PadCopyStatus[(u8)i].repeat;
    }
    if (pressed & 0x10008) {
        lbaudio_PlayCursorSFX(pressed & 0x10008);
        if (m->count_cursor == 0) {
            m->count_cursor = 2;
        } else {
            m->count_cursor--;
        }
    } else if (pressed & 0x20004) {
        lbaudio_PlayCursorSFX(pressed & 0x20004);
        if (m->count_cursor == 2) {
            m->count_cursor = 0;
        } else {
            m->count_cursor++;
        }
    } else if (held & 0x1160) {
        lbaudio_PlayKetteiSFX();
        switch (m->count_cursor) {
        case 0:
            gmLanMenuState.state = 3;
            break;
        case 1:
            gmLanMenuState.state = 3;
            break;
        case 2:
            gmLanMenuState.state = 3;
            break;
        default:
            __assert("gmlanmenu.c", 0x29D, "0");
            break;
        }
    } else if (held & 0x200) {
        lbaudio_PlayCancelSFX();
        m->count_cursor = 0;
        gmSetNextMajor(3);
        gmExitMinor();
        gmExitMajor();
    }
}

static void LAN_ConnectDialogThink(void) {
    LanMenu* m = &gmLanMenuState;
    s32 i;
    u32 held;
    u32 pressed;

    pressed = 0;
    held = 0;
    for (i = 0; i < 20; i++) {
        held |= HSD_PadCopyStatus[(u8)i].trigger;
        pressed |= HSD_PadCopyStatus[(u8)i].repeat;
    }
    if (pressed & 0x40001) {
        if (m->connect_cursor > 0) {
            lbaudio_PlayCursorSFX(pressed & 0x40001);
            m->connect_cursor--;
        }
    } else if (pressed & 0x80002) {
        if (m->connect_cursor < 1) {
            lbaudio_PlayCursorSFX(pressed & 0x80002);
            m->connect_cursor++;
        }
    } else if (held & 0x1160) {
        switch (m->connect_cursor) {
        case 0:
            lbaudio_PlayKetteiSFX();
            lbNetInit();
            gmLanMenuState.state = 4;
            break;
        case 1:
            lbaudio_PlayCancelSFX();
            gmLanMenuState.state = 2;
            break;
        default:
            __assert("gmlanmenu.c", 0x309, "0");
            break;
        }
    } else if (held & 0x200) {
        lbaudio_PlayCancelSFX();
        gmLanMenuState.state = 2;
    }
}

static void LAN_OKToConnectThink(void)
{
    LanMenu* m = &gmLanMenuState;
    u32 buttons = 0;
    s32 i;
    s32 r;

    for (i = 0; i < 20; i++) {
        buttons |= HSD_PadCopyStatus[(u8)i].button;
    }
    if (lbNetIsDisconnectStarted() == 1) {
        if (lbNetIsDisconnectFinished() == 1) {
            lbNetExit();
            lbNetInit();
        } else {
            return;
        }
    }
    r = lbNetGetError();
    m->error = r;
    if (r != 0) {
        switch (r) {
        case 1: case 2: case 3: case 4: case 5: case 6: case 7:
            lbNetStartDisconnect();
            break;
        default:
            __assert("gmlanmenu.c", 0x377, "0");
            break;
        }
        gmLanMenuState.state = 0xb;
        return;
    }
    if (buttons & 0x200) {
        if (++m->b_hold_frames > 0x2d) {
            lbaudio_PlayCancelSFX();
            m->b_hold_frames = 0;
            m->next_state = 3;
            gmLanMenuState.state = 0xc;
            lbNetStartDisconnect();
            return;
        }
    } else {
        m->b_hold_frames = 0;
    }
    if (fn_lbNetIsReady() == 1) {
        switch (m->count_cursor) {
        case 0:
            m->connect_count = 2;
            break;
        case 1:
            m->connect_count = 3;
            break;
        case 2:
            m->connect_count = 4;
            break;
        default:
            __assert("gmlanmenu.c", 0x39a, "0");
            break;
        }
        mnLanSetConnectIndicatorNum(m->connect_count);
        mnLanShowConnectOne();
        lbNetStartConnect(m->connect_count, 0xb4);
        gmLanMenuState.state = 5;
    }
}

static inline void setState(s32 state)
{
    gmLanMenuState.state = state;
}

static void LAN_ConnectWaitThink(void)
{
    LanMenu* g;
    u32 held;
    s32 i;
    s32 r;

    g = &gmLanMenuState;
    held = 0;
    for (i = 0; i < 20; i++) {
        held |= HSD_PadCopyStatus[(u8)i].button;
    }
    r = lbNetGetError();
    g->error = r;
    if (r != 0) {
        switch (r) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            lbNetStartDisconnect();
            break;
        case 8:
        case 9:
            lbNetClearError();
            lbNetJoinConnect();
            break;
        default:
            __assert("gmlanmenu.c", 0x3E6, "0");
            break;
        }
        setState(0xB);
        return;
    }
    if (held & 0x200) {
        if (++g->b_hold_frames > 45) {
            lbaudio_PlayCancelSFX();
            g->b_hold_frames = 0;
            g->next_state = 3;
            setState(0xC);
            lbNetStartDisconnect();
            return;
        }
    } else {
        g->b_hold_frames = 0;
    }
    if (lbNetIsConnectFinished() == 1) {
        if (g->var_connect_wait++ >= 40) {
            g->var_connect_wait = 0;
            lbNetJoinConnect();
            gmInitSettings();
            Checklist_BuildUnlockBitfields();
            lbNetStartNetwork(gmGetUnlockBits(), 0x18);
            lbaudio_StopPrimaryBGM();
            setState(6);
            lbDvd_ResetGameCacheAndWait();
            lbDvd_ClearMenuFilesAndWait();
            ghClearRecorder();
            cpClearInputSampleBuffer();
        }
    }
}

static void LAN_SelectThink(void) {
    LanMenu* m = &gmLanMenuState;
    s32 i;
    u32 held;
    u32 pressed;

    pressed = 0;
    held = 0;
    for (i = 0; i < 20; i++) {
        held |= HSD_PadCopyStatus[(u8)i].trigger;
        pressed |= HSD_PadCopyStatus[(u8)i].repeat;
    }
    if (pressed & 0x10008) {
        lbaudio_PlayCursorSFX(pressed & 0x10008);
        if (m->select_cursor == 0) {
            m->select_cursor = 2;
        } else {
            m->select_cursor--;
        }
    } else if (pressed & 0x20004) {
        lbaudio_PlayCursorSFX(pressed & 0x20004);
        if (m->select_cursor == 2) {
            m->select_cursor = 0;
        } else {
            m->select_cursor++;
        }
    } else if (held & 0x1160) {
        lbaudio_PlayKetteiSFX();
        if (m->var_seed_restored == 0) {
            lbNetRestoreRandSeed();
            gmMergeLinkUnlockBits();
            m->var_seed_restored = 1;
        }
        switch (m->select_cursor) {
        case 0:
            gmLanMenuState.state = 7;
            break;
        case 1:
            gmLanMenuState.state = 8;
            break;
        case 2:
            gmLanMenuState.state = 9;
            break;
        default:
            __assert("gmlanmenu.c", 0x49F, "0");
            break;
        }
    } else if (held & 0x200) {
        lbaudio_PlayCancelSFX();
        gmLanMenuState.state = 9;
    }
}

static void LAN_AirRideThink(void) {
    LanMenu* m = &gmLanMenuState;
    s32 i;
    u32 held;
    u32 pressed;
    s8 port;

    MainMenu_PlayBGM();
    pressed = 0;
    held = 0;
    for (i = 0; i < 20; i++) {
        held |= HSD_PadCopyStatus[(u8)i].trigger;
        pressed |= HSD_PadCopyStatus[(u8)i].repeat;
    }
    if (pressed & 0x10008) {
        lbaudio_PlayCursorSFX(pressed & 0x10008);
        if (m->airride_cursor == 0) {
            m->airride_cursor = 1;
        } else {
            m->airride_cursor--;
        }
    } else if (pressed & 0x20004) {
        lbaudio_PlayCursorSFX(pressed & 0x20004);
        if (m->airride_cursor == 1) {
            m->airride_cursor = 0;
        } else {
            m->airride_cursor++;
        }
    } else if (held & 0x1160) {
        lbaudio_PlayKetteiSFX();
        port = 0;
        for (i = 0; i < 20; i++) {
            if (HSD_PadCopyStatus[(u8)i].trigger & 0x1160) {
                port = i;
            }
        }
        switch (m->airride_cursor) {
        case 0:
            gmSetNextMajor(4);
            gmSetAirRideMode(0);
            gmSetAirRideMenuPort(port);
            gmExitMinor();
            gmExitMajor();
            break;
        case 1:
            m->var_to_settings = 1;
            AirRideSettings_ClearLoadingLeave();
            gmSetNextMinor(3);
            gmExitMinor();
            break;
        default:
            __assert("gmlanmenu.c", 0x520, "0");
            break;
        }
    } else if (held & 0x200) {
        lbaudio_PlayCancelSFX();
        gmLanMenuState.state = 6;
        lbDvd_ResetGameCacheAndWait();
        lbDvd_ClearMenuFilesAndWait();
        ghClearRecorder();
        cpClearInputSampleBuffer();
    }
}

static void LAN_CityThink(void) {
    LanMenu* m = &gmLanMenuState;
    s32 i;
    u32 held;
    u32 pressed;

    MainMenu_PlayBGM();
    pressed = 0;
    held = 0;
    for (i = 0; i < 20; i++) {
        held |= HSD_PadCopyStatus[(u8)i].trigger;
        pressed |= HSD_PadCopyStatus[(u8)i].repeat;
    }
    if (pressed & 0x10008) {
        lbaudio_PlayCursorSFX(pressed & 0x10008);
        if (m->city_cursor == 0) {
            m->city_cursor = 3;
        } else {
            m->city_cursor--;
        }
    } else if (pressed & 0x20004) {
        lbaudio_PlayCursorSFX(pressed & 0x20004);
        if (m->city_cursor == 3) {
            m->city_cursor = 0;
        } else {
            m->city_cursor++;
        }
    } else if (held & 0x1160) {
        lbaudio_PlayKetteiSFX();
        switch (m->city_cursor) {
        case 0:
            gmSetNextMajor(6);
            gmSetCityMode(0);
            gmExitMinor();
            gmExitMajor();
            break;
        case 1:
            gmSetNextMajor(6);
            gmSetCityMode(1);
            gmExitMinor();
            gmExitMajor();
            break;
        case 2:
            gmSetNextMajor(6);
            gmSetCityMode(2);
            gmExitMinor();
            gmExitMajor();
            break;
        case 3:
            m->var_to_settings = 1;
            CitySettings_ClearLoadingLeave();
            gmSetNextMinor(5);
            gmExitMinor();
            break;
        default:
            __assert("gmlanmenu.c", 0x597, "0");
            break;
        }
    } else if (held & 0x200) {
        lbaudio_PlayCancelSFX();
        gmLanMenuState.state = 6;
        lbDvd_ResetGameCacheAndWait();
        lbDvd_ClearMenuFilesAndWait();
        ghClearRecorder();
        cpClearInputSampleBuffer();
    }
}

static void LAN_QuitDialogThink(void) {
    LanMenu* m = &gmLanMenuState;
    s32 i;
    u32 held;
    u32 pressed;

    pressed = 0;
    held = 0;
    for (i = 0; i < 20; i++) {
        held |= HSD_PadCopyStatus[(u8)i].trigger;
        pressed |= HSD_PadCopyStatus[(u8)i].repeat;
    }
    if (pressed & 0x40001) {
        if (m->quit_cursor > 0) {
            lbaudio_PlayCursorSFX();
            m->quit_cursor--;
        }
    } else if (pressed & 0x80002) {
        if (m->quit_cursor < 1) {
            lbaudio_PlayCursorSFX();
            m->quit_cursor++;
        }
    } else if (held & 0x1160) {
        switch (m->quit_cursor) {
        case 0:
            lbaudio_PlayKetteiSFX();
            lbNetQuitLink();
            m->quit_cursor = 1;
            gmLanMenuState.state = 10;
            break;
        case 1:
            lbaudio_PlayCancelSFX();
            gmLanMenuState.state = 6;
            lbDvd_ResetGameCacheAndWait();
            lbDvd_ClearMenuFilesAndWait();
            ghClearRecorder();
            cpClearInputSampleBuffer();
            break;
        default:
            __assert("gmlanmenu.c", 0x608, "0");
            break;
        }
    } else if (held & 0x200) {
        lbaudio_PlayCancelSFX();
        m->quit_cursor = 1;
        gmLanMenuState.state = 6;
        lbDvd_ResetGameCacheAndWait();
        lbDvd_ClearMenuFilesAndWait();
        ghClearRecorder();
        cpClearInputSampleBuffer();
    }
}

static void LAN_ErrorDialogThink(void) {
    LanMenu* p = &gmLanMenuState;
    s32 i;
    u32 held;
    u32 pressed;

    if (p->error == LbNetError_None) {
        __assert("gmlanmenu.c", 0x68D, "p->error != LbNetError_None");
    }
    pressed = 0;
    held = 0;
    for (i = 0; i < 20; i++) {
        held |= HSD_PadCopyStatus[(u8)i].trigger;
        pressed |= HSD_PadCopyStatus[(u8)i].repeat;
    }
    if ((pressed & 0x40001) && p->error_cursor > 0) {
        lbaudio_PlayCursorSFX();
        p->error_cursor--;
    }
    if ((pressed & 0x80002) && p->error_cursor < 1) {
        lbaudio_PlayCursorSFX();
        p->error_cursor++;
    }
    if (held & 0x1160) {
        switch (p->error_cursor) {
        case 0:
            lbaudio_PlayKetteiSFX();
            switch (p->error) {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
                gmLanMenuState.state = 4;
                break;
            case 8:
            case 9:
                gmLanMenuState.state = 5;
                lbNetStartConnect(p->connect_count, 0xB4);
                break;
            default:
                __assert("gmlanmenu.c", 0x6BA, "0");
                break;
            }
            break;
        case 1:
            lbaudio_PlayCancelSFX();
            p->error_cursor = 0;
            p->next_state = 2;
            gmLanMenuState.state = 12;
            lbNetStartDisconnect();
            break;
        default:
            __assert("gmlanmenu.c", 0x6C6, "0");
            break;
        }
    }
}

static void LAN_DrawErrorDialog(void) {
    LanMenu* m = &gmLanMenuState;

    mnHideLanBg();
    mnHideLanNumber();
    mnHideLanDialogue();
    mnHideLanConnect();
    mnHideLanWait();
    mnHideLanSelect();
    mnHideLanAirride();
    mnHideLanCity();
    mnHideLanTime();
    mnLanSetDialogueText(7);
    mnLanSetDescriptionText(7);
    mnLanSetNumberText(7);
    mnLanSetDialogueFirstChoiceText(7);
    mnLanSetDialogueSecondChoiceText(7);
    mnShowLanBg();
    mnlandialogue_ShowPanelAndChoiceChildJobj();
    fn_mnlandialogue_SetErrorWindow();
    switch (gmLanMenuState.error) {
    case 1:
        fn_mnlandialogue_SetAltErrorWindow();
        mnLanSetDialogueText(0x1E);
        break;
    case 2:
        mnLanSetDialogueText(0x1F);
        break;
    case 3:
        fn_mnlandialogue_SetAltErrorWindow();
        mnLanSetDialogueText(0x20);
        break;
    case 4:
        mnLanSetDialogueText(0x21);
        break;
    case 5:
        mnLanSetDialogueText(0x22);
        break;
    case 6:
        fn_mnlandialogue_SetAltErrorWindow();
        mnLanSetDialogueText(0x23);
        break;
    case 7:
        mnLanSetDialogueText(0x24);
        break;
    case 8:
        mnLanSetDialogueText(0x25);
        break;
    case 9:
        fn_mnlandialogue_SetAltErrorWindow();
        mnLanSetDialogueText(0x26);
        break;
    default:
        __assert("gmlanmenu.c", 0x703, "0");
        break;
    }
    switch (m->error_cursor) {
    case 0:
        mnlandialogue_SelectRetry();
        break;
    case 1:
        mnlandialogue_SelectCancel();
        break;
    default:
        __assert("gmlanmenu.c", 0x70E, "0");
        break;
    }
}

/* DbLevel >= 3: pad 0 X / Y step it through 1..9 (Z clears it); LAN_MinorThink then draws the error dialog
 * (LAN_DrawErrorDialog) with it standing in for LanMenu.error. 0 = off. */
s32 gmLanMenuDebugError;

static inline void lanDrawCommon(void) {
    mnHideLanBg();
    mnHideLanNumber();
    mnHideLanDialogue();
    mnHideLanConnect();
    mnHideLanWait();
    mnHideLanSelect();
    mnHideLanAirride();
    mnHideLanCity();
    mnHideLanTime();
    mnLanSetDialogueText(7);
    mnLanSetDescriptionText(7);
    mnLanSetNumberText(7);
    mnLanSetDialogueFirstChoiceText(7);
    mnLanSetDialogueSecondChoiceText(7);
    mnShowLanBg();
}

void LAN_MinorThink(void) {
    LanMenu* m = &gmLanMenuState;
    s32 state = m->state;

    switch (state) {
    case 1:
        lanDrawCommon();
        mnlandialogue_ShowPanelAndChoiceChildJobj();
        fn_mnlandialogue_SetChoiceWindow();
        mnLanSetDialogueText(0x13);
        switch (gmLanMenuState.enter_cursor) {
        case 0:
            mnlandialogue_SelectYes();
            break;
        case 1:
            mnlandialogue_SelectNo();
            break;
        default:
            __assert("gmlanmenu.c", 0x269, "0");
            break;
        }
        break;
    case 2:
        lanDrawCommon();
        mnShowLanNumber();
        mnlannumber_ShowDetailChildJobj();
        mnLanSetNumberText(0x14);
        switch (gmLanMenuState.count_cursor) {
        case 0:
            mnLanSetDescriptionText(0x10);
            mnLanSelectNumberTwo();
            break;
        case 1:
            mnLanSetDescriptionText(0x11);
            mnLanSelectNumberThree();
            break;
        case 2:
            mnLanSetDescriptionText(0x10);
            mnLanSelectNumberFour();
            break;
        default:
            __assert("gmlanmenu.c", 0x2D7, "0");
            break;
        }
        break;
    case 3:
        lanDrawCommon();
        mnlandialogue_ShowPanelAndChoiceChildJobj();
        fn_mnlandialogue_SetChoiceWindow();
        mnShowLanNumber();
        mnlannumber_HideDetailChildJobj();
        switch (gmLanMenuState.count_cursor) {
        case 0:
            mnLanSetDialogueText(0x15);
            break;
        case 1:
            mnLanSetDialogueText(0x16);
            break;
        case 2:
            mnLanSetDialogueText(0x17);
            break;
        default:
            mnLanSetDialogueText(0x15);
            break;
        }
        switch (m->connect_cursor) {
        case 0:
            mnlandialogue_SelectYes();
            break;
        case 1:
            mnlandialogue_SelectNo();
            break;
        default:
            __assert("gmlanmenu.c", 0x346, "0");
            break;
        }
        break;
    case 4:
        lanDrawCommon();
        mnlandialogue_ShowPanelAndChoiceChildJobj();
        fn_mnlandialogue_SetConnectWindow();
        mnLanHideDialogueChoices();
        mnShowLanWait();
        mnShowLanNumber();
        mnlannumber_HideDetailChildJobj();
        mnLanSetDialogueText(0x18);
        break;
    case 5: {
        u8 seconds;
        s32 v;
        lanDrawCommon();
        mnlandialogue_ShowPanelAndChoiceChildJobj();
        fn_mnlandialogue_SetConnectWindow();
        mnLanHideDialogueChoices();
        mnShowLanConnect();
        mnShowLanTime();
        mnLanSetDialogueText(0x19);
        seconds = lbNetGetConnectSecondsLeft();
        mnSetLanTime(seconds);
        v = lbNetGetGcCount();
        if (gmLanMenuState.gc_count != v) {
            m->gc_count = v;
            switch (v) {
            case 1:
                mnLanShowConnectOne();
                break;
            case 2:
                mnLanShowConnectTwo();
                break;
            case 3:
                mnLanShowConnectThree();
                break;
            case 4:
                mnLanShowConnectFour();
                break;
            default:
                mnLanShowConnectOne();
                break;
            }
        }
        break;
    }
    case 6:
        MainMenu_PlayBGM();
        lanDrawCommon();
        mnShowLanSelect();
        switch (gmLanMenuState.select_cursor) {
        case 0:
            mnSelectLanSelectAirRide();
            mnLanSetDescriptionText(8);
            break;
        case 1:
            mnSelectLanSelectCityTrial();
            mnLanSetDescriptionText(0xB);
            break;
        case 2:
            mnSelectLanSelectFinish();
            mnLanSetDescriptionText(0x12);
            break;
        default:
            __assert("gmlanmenu.c", 0x4DD, "0");
            break;
        }
        break;
    case 7:
        lanDrawCommon();
        mnShowLanAirride();
        switch (gmLanMenuState.airride_cursor) {
        case 0:
            mnSelectLanAirrideRace();
            mnLanSetDescriptionText(9);
            break;
        case 1:
            mnSelectLanAirrideRules();
            mnLanSetDescriptionText(0xA);
            break;
        default:
            __assert("gmlanmenu.c", 0x54C, "0");
            break;
        }
        break;
    case 8:
        lanDrawCommon();
        mnShowLanCity();
        switch (gmLanMenuState.city_cursor) {
        case 0:
            mnSelectLanCityCityTrial();
            mnLanSetDescriptionText(0xC);
            break;
        case 1:
            mnSelectLanCityStadium();
            mnLanSetDescriptionText(0xD);
            break;
        case 2:
            mnSelectLanCityFree();
            mnLanSetDescriptionText(0xE);
            break;
        case 3:
            mnSelectLanCityRules();
            mnLanSetDescriptionText(0xF);
            break;
        default:
            __assert("gmlanmenu.c", 0x5D4, "0");
            break;
        }
        break;
    case 9:
        lanDrawCommon();
        mnlandialogue_ShowPanelAndChoiceChildJobj();
        fn_mnlandialogue_SetChoiceWindow();
        mnLanSetDialogueText(0x1D);
        switch (gmLanMenuState.quit_cursor) {
        case 0:
            mnlandialogue_SelectYes();
            break;
        case 1:
            mnlandialogue_SelectNo();
            break;
        default:
            __assert("gmlanmenu.c", 0x632, "0");
            break;
        }
        break;
    case 10:
        lanDrawCommon();
        mnlandialogue_ShowPanelAndChoiceChildJobj();
        fn_mnlandialogue_SetWaitWindow();
        mnLanHideDialogueChoices();
        mnShowLanWait();
        mnLanSetDialogueText(0x1B);
        break;
    case 11:
        LAN_DrawErrorDialog();
        break;
    case 12:
        lanDrawCommon();
        mnlandialogue_ShowPanelAndChoiceChildJobj();
        fn_mnlandialogue_SetWaitWindow();
        mnLanHideDialogueChoices();
        mnShowLanWait();
        mnLanSetDialogueText(0x1C);
        break;
    default:
        __assert("gmlanmenu.c", 0x79B, "0");
        break;
    }

    if (gmIsBeforeMinorFrame(5) == 1) {
        return;
    }

    switch (state) {
    case 1:
        LAN_EnterDialogThink();
        break;
    case 2:
        LAN_PlayerCountThink();
        break;
    case 3:
        LAN_ConnectDialogThink();
        break;
    case 4:
        LAN_OKToConnectThink();
        break;
    case 5:
        LAN_ConnectWaitThink();
        break;
    case 6:
        LAN_SelectThink();
        break;
    case 7:
        LAN_AirRideThink();
        break;
    case 8:
        LAN_CityThink();
        break;
    case 9:
        LAN_QuitDialogThink();
        break;
    case 10: {
        LanMenu* p = &gmLanMenuState;
        if (p->timer < 0x3C) {
            p->timer++;
            break;
        }
        if (p->network_joined == 0) {
            if (lbNetIsNetworkFinished() == 0) {
                break;
            }
            p->network_joined = 1;
            lbNetJoinNetwork();
            lbNetStartDisconnect();
        }
        if (lbNetIsDisconnectFinished() != 0) {
            lbNetExit();
            p->network_joined = 0;
            p->timer = 0;
            m->state = 2;
            p->count_cursor = 0;
            p->connect_cursor = 0;
            p->select_cursor = 0;
            p->airride_cursor = 0;
            p->city_cursor = 0;
            p->quit_cursor = 1;
            gmResetState.reset_request = 2;
            gmExitMinor();
        }
        break;
    }
    case 11:
        LAN_ErrorDialogThink();
        break;
    case 12: {
        LanMenu* p = &gmLanMenuState;
        if (lbNetIsDisconnectStarted() != 1) {
            __assert("gmlanmenu.c", 0x719, "lbNetIsDisconnectStarted() == TRUE");
        }
        if (p->timer < 0x3C) {
            p->timer++;
            break;
        }
        if (lbNetIsDisconnectFinished() == 1) {
            lbNetExit();
            {
            s32 s = p->next_state;
            p->timer = 0;
            m->state = s;
            if (s == 6) {
                lbDvd_ResetGameCacheAndWait();
                lbDvd_ClearMenuFilesAndWait();
                ghClearRecorder();
                cpClearInputSampleBuffer();
            }
            }
        }
        break;
    }
    default:
        __assert("gmlanmenu.c", 0x7C9, "0");
        break;
    }

    if (DbLevel >= 3) {
        u32 held = HSD_PadCopyStatus[0].trigger;
        LanMenu* p = &gmLanMenuState;
        if (held & 0x10) {
            gmLanMenuDebugError = 0;
        } else if (held & 0x400) {
            if (++gmLanMenuDebugError > 9) {
                gmLanMenuDebugError = 0;
            }
        } else if (held & 0x800) {
            if (--gmLanMenuDebugError < 0) {
                gmLanMenuDebugError = 9;
            }
        }
        if (gmLanMenuDebugError != 0) {
            s32 save = p->error;
            p->error = gmLanMenuDebugError;
            LAN_DrawErrorDialog();
            p->error = save;
        }
    }
}
