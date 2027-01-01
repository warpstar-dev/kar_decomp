#include "types.h"
#include "game/padalarm.h"
#include "sysdolphin/baselib/controller.h"
#include "game/lbnet.h"
#include "game/lbaudio.h"
#include "game/gmglobal.h"
#include "msl/runtime.h"
#include "game/lbhvqm.h"

s32 var_lbNetError[2];

BOOL lbNetCheckError(void) {
    s32* p = var_lbNetError;
    s32 st;

    if (var_lbNetError[0] == -1) {
        st = lbNetGetError();
        if (st == 11 || ((s32)lbNetIsLinked() && st != 0)) {
            switch (st) {
            case 2:
                st = 6;
                break;
            case 3:
            case 4:
            case 5:
                st = 7;
                break;
            case 7:
                st = 8;
                break;
            case 10:
                st = 9;
                break;
            case 11:
                st = 10;
                break;
            default:
                st = 12;
                break;
            }
            p[0] = st;
            lbaudio_StopAllFGM();
            lbaudio_StopBGM();
            PadAlarm_SetReqPeriod(__cvt_dbl_usll((1.0f / 60.0f) * (f32)(*(u32*)0x800000F8 / 4)));
            PadAlarm_ApplyReqPeriod();
            if ((s32)lbNetIsLinked()) {
                lbNetUnlink();
            }
            lbNetStartDisconnect();
            lbErrorText_Create(st);
        }
    }
    return p[0] != -1;
}

static inline u32 padButtons(s32 i) {
    return HSD_PadCopyStatus[i].trigger;
}

static inline u32 getButtons(void) {
    u32 b = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        b |= padButtons(i);
    }
    return b;
}

s32 lbNetErrorThink(void) {
    s32* p = var_lbNetError;
    s32 i;
    s32 n;
    s32 ret = 0;
    s32 done;
    s32* q;

    if (HSD_PadGetResetSwitch()) {
        ret = 1;
        gmResetState.reset_request = 1;
        var_lbNetError[0] = -1;
    } else {
        n = PadAlarm_GetPadQueueNum();
        if (n) {
            for (i = 0; i < n; i++) {
                PadAlarm_RenewMasterStatus();
                PadAlarm_RenewCopyStatus();
                if (PadAlarm_IsTimerElapsed(0)) {
                    q = var_lbNetError;
                    done = 0;
                    if (var_lbNetError[0] != 11) {
                        if (getButtons() & 0x1100) {
                            lbaudio_PlayKetteiSFX();
                            q[0] = 11;
                            lbErrorText_Set(11, 11);
                            q[1] = 60;
                        }
                    } else {
                        if (q[1] != 0) {
                            q[1]--;
                        }
                        if (lbNetIsDisconnectFinished() && q[1] == 0) {
                            lbNetExit();
                            var_lbNetError[0] = -1;
                            done = 1;
                            gmResetState.reset_request = 2;
                        }
                    }
                    if (done) {
                        ret = 1;
                        break;
                    }
                }
            }
        }
        lbErrorText_Draw(p[0]);
    }
    return ret;
}

void lbNetShutdown(void) {
    s32* p = var_lbNetError;

    if ((s32)lbNetIsInitialized()) {
        lbaudio_StopAllFGM();
        lbaudio_StopBGM();
        PadAlarm_SetReqPeriod(__cvt_dbl_usll((1.0f / 60.0f) * (f32)(*(u32*)0x800000F8 / 4)));
        PadAlarm_ApplyReqPeriod();
        if ((s32)lbNetIsLinked()) {
            lbNetUnlink();
        }
        lbNetStartDisconnect();
        lbErrorText_Create(11);
        p[1] = 60;
        do {
            PadAlarm_ReceiveMessage(0);
            if (p[1] != 0) {
                p[1]--;
            }
            lbErrorText_Draw(11);
        } while (!lbNetIsDisconnectFinished() || p[1] != 0);
        lbNetExit();
    }
}

void lbNetInitError(void) {
    var_lbNetError[0] = -1;
}
