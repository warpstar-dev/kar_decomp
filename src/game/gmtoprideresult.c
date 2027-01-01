#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/mnlib.h"
#include "game/plclearchecker.h"
#include "game/gmlib.h"
#include "game/lbmemcard.h"
#include "game/lbfade.h"
#include "game/plwork.h"
#include "game/lbrumble.h"
#include "game/gmscene.h"
#include "game/lbkdcoll.h"

static inline void joinPlayer(s8 i) {
    GmGlobalBlock2B8* s = &gmGetGlobalP()->top_ride_result;
    fn_TopRideResult_CloseResultBoardm2d(i);
    s->timer[i] = 5;
    s->joined |= 1 << i;
    s->state[i] = 2;
}

static inline void quitPlayer(s8 i) {
    GmGlobalBlock2B8* s = &gmGetGlobalP()->top_ride_result;
    fn_TopRideResult_ReopenResultBoardm2d(i);
    s->timer[i] = 0xF;
    s->joined &= ~(1 << i);
    s->state[i] = 1;
}

static inline GmGlobalBlock2B8* resultOf(GmGlobalBlock2B8* r) { return r; }
static inline void resetPlayer(s8 i) {
    GmGlobal* g = gmGetGlobalP();
    fn_TopRideResult_SkipResultBoardm2dIntro(i);
    resultOf(&g->top_ride_result)->timer[i] = 0;
}

static inline void resetAll(void) {
    s32 j;
    GmGlobalBlock2B8* s = &gmGetGlobalP()->top_ride_result;
    TopRideResult_SkipResultm2dIntro();
    for (j = 0; j < 4; j++) {
        plEndAnim(j);
    }
    s->timer[0] = 0;
    s->timer[1] = 0;
    s->timer[2] = 0;
    s->timer[3] = 0;
}

void TopRideResult_Think(void) {
    GmGlobal* g;
    GmGlobalBlock2B8* s;
    GmGlobalBlock2B8* t;
    s32 i;
    u32 buttons;
    s8 st;

    g = gmGetGlobalP();
    s = &g->top_ride_result;
    if (g->top_ride_result.fade_from_white == 1) {
        if (gmIsBeforeMinorFrame(0x19) == 1) {
            return;
        }
    } else if (gmIsBeforeMinorFrame(5) == 1) {
        return;
    }
    if (gmGetMinorExitTimer() != 0xFFFFFFFF) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirection(0x1000);
            gmExitMinor();
        }
        return;
    }
    if (s->delay > 0) {
        if (--s->delay <= 0) {
            gmStoreDirection(0x1000);
            gmExitMinor();
        }
        return;
    }
    for (i = 0, t = s; i < 4; i++, t = (GmGlobalBlock2B8*)((u8*)t + 2)) {
        if (s->active & (1 << i)) {
            buttons = HSD_PadCopyStatus[(u8)i].trigger;
            if (t->timer[0] > 0) {
                t->timer[0]--;
                if (buttons & 0x1160) {
                    st = s->state[i];
                    if (st == 0) {
                        resetAll();
                        return;
                    }
                    if (st == 1) {
                        resetPlayer(i);
                    }
                }
            } else if (s->joined & (1 << i)) {
                if (buttons & 0x200) {
                    lbaudio_PlayCancelSFX();
                    quitPlayer(i);
                }
            } else if (buttons & 0x1000) {
                lbaudio_PlayKetteiSFX();
                joinPlayer(i);
            }
        }
    }
    if (s->active == s->joined) {
        for (i = 0; i < 4; i++) {
            if (s->kind[i] == 1) {
                joinPlayer(i);
            }
        }
        s->delay = 0x14;
    }
}

void TopRideResult_SetFadeFromWhite(void) {
    GmGlobal* g = gmGetGlobalP();
    g->top_ride_result.fade_from_white = 1;
}

void TopRideResult_MinorLoad(void) {
    GmGlobalBlock2B8* ms = gmGetTopRideResult();
    s8 count = 0;
    Vec3 pos = { 0.0f, 0.0f, 0.0f };
    Vec3 forward = { 0.0f, 0.0f, 1.0f };
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    s32 i;
    s32 j;
    s8 best;
    s8 flag;
    s32 t;
    s32 h;
    u8 wins[4];

    mnInitResultm2d();
    mnCreateResultm2d();
    mnInitResultm2dSis();
    ms->joined = 0;
    ms->active = 0;
    ms->delay = 0;
    ms->timer[0] = 0x5F;
    ms->state[0] = 0;
    ms->timer[1] = 0x5F;
    ms->state[1] = 0;
    ms->timer[2] = 0x5F;
    ms->state[2] = 0;
    ms->timer[3] = 0x5F;
    ms->state[3] = 0;
    for (i = 0; i < 4; i++) {
        ms->placement[i] = gmGetTopRideResultRank(i);
        switch (gmGetTopRidePlayerKind(i)) {
        case 0:
            ms->kind[i] = 0;
            if (ms->placement[i] == 0) {
                gmAddTopRideWin(i);
            }
            count++;
            ms->active |= 1 << i;
            break;
        case 1:
            ms->kind[i] = 1;
            break;
        case 2:
            ms->kind[i] = 2;
            break;
        }
        wins[i] = 0;
    }
    TopRideResult_SetResultMapm2dCourse(gmGetTopRideCourse());
    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 4; j++) {
            if (ms->kind[i] != 2 && ms->kind[j] != 2) {
                if (ms->placement[i] == ms->placement[j]) {
                    if (ms->kind[j] == 0 && ms->kind[i] == 1) {
                        wins[i]++;
                    } else {
                        wins[j]++;
                    }
                } else if (ms->placement[i] < ms->placement[j]) {
                    wins[j]++;
                } else {
                    wins[i]++;
                }
            }
        }
    }
    ms->rank[0] = wins[0];
    ms->rank[1] = wins[1];
    ms->rank[2] = wins[2];
    ms->rank[3] = wins[3];
    if (gmGetTopRideCourseSelect() != 2 || count <= 1) {
        gmSetTopRideLoserPort(-1);
    } else {
        best = -1;
        for (i = 0; i < 4; i++) {
            if (best == -1) {
                if (ms->kind[i] == 0) {
                    best = i;
                }
            } else if (ms->kind[i] == 0 && ms->rank[i] >= ms->rank[best]) {
                best = i;
            }
        }
        gmSetTopRideLoserPort(best);
    }
    for (i = 0; i < 4; i++) {
        if (ms->kind[i] == 2) {
            TopRideResult_SetResultBoardm2dKind(i, 2, 0);
        } else {
            TopRideResult_SetResultBoardm2dKind(i, ms->kind[i], gmGetColorAnimFrame(gmGetTopRideColor(i)));
            TopRideResult_CreateResultRankm2d(i, ms->placement[i]);
            t = gmGetTopRideRaceFrames(i);
            h = t / 3600;
            if (h > 99) {
                TopRideResult_SetResultBoardm2dTime(i, 99, 59, 99);
            } else {
                TopRideResult_SetResultBoardm2dTime(i, h, (t / 60) % 60, (s8)(s32)(99.0f * (f32)(t % 60) / 59.0f));
            }
            if (ms->kind[i] == 0) {
                TopRideResult_SetResultBoardm2dWinCount(i, gmGetTopRideWinCount(i));
            }
        }
    }
    fn_TopRideResult_StartResultBoardm2dIntro();
    gmInitMenuObjects();
    for (i = 0; i < 4; i++) {
        if (ms->kind[i] != 2) {
            plStorePosition(i, &pos);
            plStoreForwardAndUpVector(i, &forward, &up);
            plSetControllerIndex(i, i);
            plSetPKind(i, 2);
            plSetRiderKind(i, 0);
            plSetIsBike(i, 0);
            if (gmGetTopRideMachine(i) == 0) {
                plSetMachineKind(i, 0xF);
            } else {
                plSetMachineKind(i, 0x10);
            }
            plSetColor(i, gmGetTopRideColor(i));
            plSetOwnLod(i, 0);
            plSetOtherLod(i, 0);
            plCreateResultPlayer(i, ms->rank[i]);
        }
    }
    flag = 0;
    if (ms->kind[0] == 0 && ms->placement[0] == 0) {
        flag = 1;
    }
    if (ms->kind[1] == 0 && ms->placement[1] == 0) {
        flag = 1;
    }
    if (ms->kind[2] == 0 && ms->placement[2] == 0) {
        flag = 1;
    }
    if (ms->kind[3] == 0 && ms->placement[3] == 0) {
        flag = 1;
    }
    if (flag) {
        mnCreateResultm2dFog();
        mnRequestResultm2dEffect();
        for (i = 0; i < 4; i++) {
            if (ms->kind[i] == 0 && gmGetRumble(i) != 0) {
                lbRumbleAdd(i, i, 0x1D, -2);
            }
        }
    }
    if (ms->fade_from_white == 1) {
        lbfade_FadeInFromWhite(1, 0x14);
    }
    lbaudio_PlayPrimaryBGM(7);
    lbMemCardReqSave();
}

void TopRideResult_MinorExit(void) {
    mnExitResultm2d();
    gmFreeShadowsAndStage();
    lbStopRumbleAll();
    lbaudio_StopBGM();
}

void TopRideResult_MinorThink(void) {
    TopRideResult_Think();
}
