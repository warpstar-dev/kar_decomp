#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/controller.h"
#include "game/lbaudio.h"
#include "game/endingcity.h"
#include "game/lbfade.h"
#include "game/effect.h"
#include "game/gmglobal.h"
#include "game/gmscene.h"
#include "game/lbshadow.h"

void EndingCity_PlaySwishSFX(s32 frame) {
    s32 a;
    s32 b;

    a = lbaudio_AllocMultiTrack();
    b = lbaudio_AllocDefaultEmitter();
    switch (HSD_Randi(4)) {
    case 0:
        lbaudio_StartTrack(SFX_city_ending_swish1, a, b);
        return;
    case 1:
        lbaudio_StartTrack(SFX_city_ending_swish2, a, b);
        return;
    case 2:
        lbaudio_StartTrack(SFX_city_ending_swish3, a, b);
        return;
    case 3:
        lbaudio_StartTrack(SFX_city_ending_swish4, a, b);
        return;
    }
}

void EndingCity_DisableGroundShadowCallback(s32 frame) {
    EndingCity_DisableGroundShadow();
}

void EndingCity_EnableGroundShadowCallback(s32 frame) {
    EndingCity_EnableGroundShadow();
}

void EndingCity_HideKirbyCallback(s32 frame) {
    EndingCity_HideKirby();
}

void EndingCity_SwitchToMachineShadow(s32 frame) {
    EndingCity_DeactivateKirbyShadow();
    EndingCity_ActivateMachineShadow(7);
}

static s32 var_endingCityTimerWasRunning;

void EndingCity_MinorLoad(void) {
    var_endingCityTimerWasRunning = 0;
    efInitEnding();
    lbShadow_Init();
    EndingCity_LoadArchive();
    EndingCity_CreateCamera();
    EndingCity_CreateLights();
    EndingCity_CreateModels(1);
    lbaudio_ResetForEnding();
    lbaudio_PlayPrimaryBGM(0x2C);
    lbaudio_LoadMapCity1FGMSync();
    lbfade_Init();
}

void EndingCity_MinorExit(void) {
    lbaudio_StopBGM();
    if (gmGetCurrentMajor() == 0xC) {
        gmSetNextMajor(0x10);
        gmExitMajor();
    }
}

/* a camera-frame event of the ending: at camera frame `frame` call `func`, show model `show` and hide model `hide`
 * (EndingCity machine_gobjs[] indices; 17 = none); the table ends at a negative frame */
typedef struct EndingCameraEvent {
    s32 frame;
    void (*func)(s32);
    s32 show;               /* EndingCity_ResumeMachine + EndingCity_ShowMachine (clears the joints' hidden flag) */
    s32 hide;               /* EndingCity_PauseMachine + EndingCity_HideMachine */
} EndingCameraEvent;

EndingCameraEvent var_EndingCity_CameraEventTable[] = {
    { 0, NULL, 7, 17 },
    { 220, EndingCity_SwitchToMachineShadow, 17, 17 },
    { 265, NULL, 10, 17 },
    { 288, EndingCity_PlaySwishSFX, 17, 17 },
    { 300, NULL, 14, 17 },
    { 340, EndingCity_HideKirbyCallback, 17, 17 },
    { 350, NULL, 17, 7 },
    { 354, EndingCity_PlaySwishSFX, 17, 17 },
    { 370, NULL, 17, 10 },
    { 448, EndingCity_PlaySwishSFX, 17, 17 },
    { 476, NULL, 9, 17 },
    { 574, EndingCity_PlaySwishSFX, 17, 17 },
    { 640, NULL, 5, 17 },
    { 654, NULL, 17, 14 },
    { 718, EndingCity_PlaySwishSFX, 17, 17 },
    { 800, NULL, 17, 5 },
    { 820, NULL, 12, 17 },
    { 850, NULL, 17, 9 },
    { 888, EndingCity_PlaySwishSFX, 17, 17 },
    { 900, NULL, 13, 17 },
    { 1057, NULL, 17, 12 },
    { 1075, NULL, 6, 17 },
    { 1105, EndingCity_PlaySwishSFX, 17, 17 },
    { 1158, EndingCity_PlaySwishSFX, 17, 17 },
    { 1170, NULL, 17, 13 },
    { 1180, NULL, 17, 6 },
    { 1215, NULL, 2, 17 },
    { 1316, EndingCity_PlaySwishSFX, 17, 17 },
    { 1370, NULL, 17, 2 },
    { 1380, NULL, 0, 17 },
    { 1438, EndingCity_PlaySwishSFX, 17, 17 },
    { 1560, NULL, 17, 0 },
    { 1710, NULL, 16, 17 },
    { 1760, NULL, 3, 17 },
    { 1818, EndingCity_PlaySwishSFX, 17, 17 },
    { 1840, NULL, 17, 16 },
    { 1988, EndingCity_PlaySwishSFX, 17, 17 },
    { 2010, NULL, 17, 3 },
    { 2200, NULL, 11, 17 },
    { 2200, NULL, 8, 17 },
    { 2250, EndingCity_DisableGroundShadowCallback, 17, 17 },
    { 2308, EndingCity_PlaySwishSFX, 17, 17 },
    { 2350, EndingCity_EnableGroundShadowCallback, 17, 17 },
    { 2330, NULL, 17, 11 },
    { 2388, EndingCity_PlaySwishSFX, 17, 17 },
    { 2400, NULL, 15, 17 },
    { 2410, NULL, 17, 8 },
    { 2548, EndingCity_PlaySwishSFX, 17, 17 },
    { 2570, NULL, 17, 15 },
    { 2870, NULL, 4, 17 },
    { 2908, EndingCity_PlaySwishSFX, 17, 17 },
    { 2930, NULL, 17, 4 },
    { 2980, NULL, 1, 17 },
    { 3168, EndingCity_PlaySwishSFX, 17, 17 },
    { 3190, NULL, 17, 1 },
    { -1, NULL, 17, 17 },
};

static inline void fn_8004F454_inline(void)
{
    EndingCameraEvent* a;
    s32 idx = (s32) EndingCity_GetCameraFrame();

    if (EndingCity_IsTimerRunning() == 0) {
        a = var_EndingCity_CameraEventTable;
        idx++;
        for (; 0 <= a->frame; a++) {
            if (idx == a->frame) {
                if (a->func != 0) {
                    a->func(idx);
                }
                if (a->show != 17) {
                    EndingCity_ResumeMachine(a->show);
                    EndingCity_ShowMachine(a->show);
                }
            }
            if (idx == a->frame) {
                if (a->hide != 17) {
                    EndingCity_PauseMachine(a->hide);
                    EndingCity_HideMachine(a->hide);
                }
            }
        }
    }
}

void EndingCity_MinorThink(void)
{
    if (EndingCity_IsTimerRunning()) {
        if (var_endingCityTimerWasRunning == 0) {
            EndingCity_PauseAll();
        }
        if (EndingCity_TickTimer() == 0) {
            EndingCity_ResumeAll();
        }
        var_endingCityTimerWasRunning = 1;
    } else {
        var_endingCityTimerWasRunning = 0;
    }

    fn_8004F454_inline();
    if (EndingCity_IsFading() == 0) {
        if (HSD_PadCopyStatus[0].trigger & 0x1000) {
            EndingCity_StartFadeOut(60);
        }
        if (EndingCity_IsCameraAnimDone() != 0) {
            EndingCity_StartFadeOut(60);
        }
    } else if (EndingCity_IsFadeFinished() != 0) {
        gmSetNextMinor(-1);
        gmExitMinor();
    }
}

void EndingCity_DrawPre(void) {
    lbShadow_RenderAll();
}
