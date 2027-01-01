#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/lbfade.h"
#include "game/cpdata.h"
#include "game/lbkdcoll.h"
#include "game/plclearchecker.h"
#include "game/lbnet.h"
#include "game/ifwork.h"
#include "game/cmlib.h"
#include "game/gmmain.h"

void gmReplayExitThink(void) {
    GmGlobal* g = gmGetGlobalP();
    s32 i;
    s32 flag;

    if (g->race.replay_exit_timer >= 0) {
        if (g->race.replay_exit_timer > 0) {
            g->race.replay_exit_timer--;
        }
        if (g->race.replay_exit_timer == 0) {
            gmStoreDirection(0x100);
            gmExitMinor();
            lbaudio_StopBGM();
            lbaudio_StopAllFGM();
            lbStopRumbleAll();
        }
    } else {
        flag = 0;
        if (cpIsInputSampleBufferFinished() != 0) {
            flag = 1;
        } else if (gmGetPlayTime() >= 0x4632) {
            flag = 1;
        } else {
            for (i = 0; i < 4; i++) {
                if (gmGetPlyPKind(i) == 0 &&
                    (HSD_PadCopyStatus[(u8)i].trigger & 0x1000)) {
                    lbaudio_PlayKetteiSFX();
                    flag = 1;
                }
            }
        }
        if (flag != 0) {
            g->race.replay_exit_timer = 0x1E;
            if (lbfade_IsFinished(1) != 0) {
                lbfade_FadeOutToWhite(1, 0x1D);
            }
        }
    }
}

static inline void updateQuit(void) {
    GmGlobal* g = gmGetGlobalP();
    s32 i;
    s32 flag;

    if (g->race.title_exit_timer >= 0) {
        if (g->race.title_exit_timer > 0) {
            g->race.title_exit_timer--;
        }
        if (g->race.title_exit_timer == 0) {
            gmExitMinor();
            lbaudio_StopBGM();
            lbaudio_StopAllFGM();
            lbStopRumbleAll();
        }
    } else {
        flag = 0;
        if (gmGetPlayTime() >= 0x3C0) {
            gmStoreDirection(0x200);
            flag = 1;
        } else {
            for (i = 0; i < 4; i++) {
                if (HSD_PadCopyStatus[(u8)i].trigger & 0x1100) {
                    lbaudio_PlayKetteiSFX();
                    gmStoreDirection(0x100);
                    flag = 1;
                }
            }
        }
        if (flag != 0) {
            g->race.title_exit_timer = 0x1E;
            if (lbfade_IsFinished(1) != 0) {
                lbfade_FadeOutToBlack(1, 0x1D);
            }
        }
    }
}

static inline BOOL checkPause(u8 port) {
    if (gmGetIntroState()) {
        return FALSE;
    }
    if (DbLevel >= 3) {
        if ((HSD_PadCopyStatus[port].button & 0x20) && (HSD_PadCopyStatus[port].trigger & 4)) {
            return TRUE;
        }
    } else if (HSD_PadCopyStatus[port].trigger & 0x1000) {
        return TRUE;
    }
    return FALSE;
}

static inline s32 getFreezeKind(void) {
    s32 k;
    if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 2) {
        k = 2;
    } else if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 1) {
        k = 2;
    } else {
        k = 1;
    }
    return k;
}

static inline void unpause(void) {
    GmGlobal* g;
    lbaudio_ResumeAllSFX();
    lbaudio_RaiseBGMVolume();
    g = gmGetGlobalP();
    g->race.pause_wait = 0x10;
    g->race.pause_cursor = -1;
    gmUnsetFreezeGameFlag(getFreezeKind());
    ifUnpause();
    ifShowAllPlayerPanels();
    camEndPauseAll();
}

static inline void quitGame(s32 arg) {
    gmStoreDirection(arg);
    gmExitMinor();
    lbaudio_StopBGM();
    lbaudio_StopAllFGM();
    lbaudio_PlayKetteiSFX();
    lbaudio_ResumeAllSFX();
    lbaudio_RaiseBGMVolume();
    lbStopRumbleAll();
}

static inline s32 slotActive(s32 i) {
    return HSD_PadState.port[i].a != -1;
}

void gmPauseThink(void) {
    GmGlobal* g;
    u8 port;
    u32 down;
    u32 rep;
    s32 up;
    s32 dn;
    s32 kind;
    s32 i;
    s8 a;
    s8 b;

    g = gmGetGlobalP();
    if (g->race.pause_wait > 0) {
        g->race.pause_wait--;
        return;
    }
    if (gmIsReplay()) {
        gmReplayExitThink();
        return;
    }
    if (gmIsTitleMode()) {
        updateQuit();
        return;
    }
    if (gmCheckFreezeGameFlag(4) != 0) {
        return;
    }
    if (DbIsExpoBuild != 0 && gmIsInStadium() == 1) {
        return;
    }
    if (gmGetPlyViewNum() <= 1 || DbIsExpoBuild != 0) {
        up = 0x10008;
        dn = 0x20004;
    } else {
        up = 0x40001;
        dn = 0x80002;
    }
    if (gmCheckFreezeGameFlag(1) == 0 && gmCheckFreezeGameFlag(2) == 0) {
        for (i = 0; i < 4; i++) {
            if (gmGetPlyPKind(i) == 0 && checkPause(i)) {
                GmGlobal* g2;
                lbaudio_PlayPauseSFX();
                lbaudio_PauseAllSFX();
                lbaudio_LowerBGMVolume();
                g2 = gmGetGlobalP();
                g2->race.pause_wait = 0x10;
                g2->race.pause_port = i;
                g2->race.pause_cursor = 0;
                if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 2) {
                    kind = 2;
                    fn_ifHideRoundUiWithRaceVariantToggle();
                } else if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 1) {
                    kind = 2;
                    fn_ifHideRoundUiWithRaceVariantToggle();
                } else {
                    kind = 1;
                    ifHideAllPlayerPanels();
                }
                gmSetFreezeGameFlag(kind);
                ifCreatePauseAll(*(s8*)&g2->race.pause_port);
                camStartPauseAll();
                lbStopRumbleAll();
                return;
            }
        }
        return;
    }
    port = g->race.pause_port;
    if (checkPause(port)) {
        lbaudio_PlayPauseSFX();
        unpause();
        return;
    }
    if ((s32)lbNetIsLinked() != 0 && lbNetGetGcCount() == 2) {
        a = slotActive(0);
        a += slotActive(1);
        b = slotActive(2);
        b += slotActive(3);
        if ((a == 2 && b == 0) || (a == 0 && b == 2)) {
            up = 0x50009;
            dn = 0xA0006;
        }
    }
    down = HSD_PadCopyStatus[g->race.pause_port].trigger;
    rep = HSD_PadCopyStatus[g->race.pause_port].repeat;
    if (down & 0x160) {
        switch (g->race.pause_cursor) {
        case 0:
            lbaudio_PlayKetteiSFX();
            unpause();
            return;
        case 1:
            quitGame(0x10);
            return;
        case 2:
            quitGame(0x200);
            return;
        }
    } else if (down & 0x200) {
        lbaudio_PlayCancelSFX();
        unpause();
        return;
    } else if (rep & up) {
        lbaudio_PlayCursorSFX();
        g->race.pause_cursor--;
        if (g->race.pause_cursor <= -1) {
            g->race.pause_cursor = 2;
        }
    } else if (rep & dn) {
        lbaudio_PlayCursorSFX();
        g->race.pause_cursor++;
        if (g->race.pause_cursor >= 3) {
            g->race.pause_cursor = 0;
        }
    }
    if (gmGetCurrentMajor() == 6 && (gmGetCityMode() == 0 || gmGetCityMode() == 2) && g->race.pause_cursor == 1) {
        if (rep & up) {
            g->race.pause_cursor = 0;
            return;
        }
        if (rep & dn) {
            g->race.pause_cursor = 2;
        }
    }
}
