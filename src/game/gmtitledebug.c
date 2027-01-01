#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/vi.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/sislib.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/gmglobal.h"
#include "msl/string.h"
#include "game/lbdvd.h"
#include "game/lbhvqm.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbaudio.h"
#include "game/lbfade.h"
#include "game/plclearchecker.h"
#include "game/machine.h"
#include "game/rider.h"
#include "game/plwork.h"
#include "game/effect.h"
#include "game/cpdata.h"
#include "game/gmmain.h"
#include "game/lbmemcard.h"
#include "game/gmscene.h"

static HSD_Text* gmTitleDebugText;
static s32 gmTitleDebugCanvas;
static struct HSD_GObj* gmTitleOpMovieCam;
static struct HSD_GObj* gmTitleOpMovieGObj;
static LbMovie* gmTitleOpMovie;

/* The title screen's movie and debug-text part: TitleScreen_Think, TitleScreen_MinorLoad, TitleScreen_MovieGX */

/* .data: the title movie's camera (an ortho 640 x 480 view, as lbfade.c's) */
static HSD_WObjDesc gmTitleOpMovieCamEye = { NULL, { 0.0f, 0.0f, 1.0f }, NULL };
static HSD_WObjDesc gmTitleOpMovieCamInterest = { NULL, { 0.0f, 0.0f, 0.0f }, NULL };
static HSD_CameraDescFrustum gmTitleOpMovieCamDesc = {
    NULL, 0, 3, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &gmTitleOpMovieCamEye, &gmTitleOpMovieCamInterest, 0.0f, NULL,
    0.0f, 32768.0f, 0.0f, 480.0f, 0.0f, 640.0f,
};

/* Inlined into TitleScreen_Think and TitleScreen_MinorLoad; as a plain static defined here its literals ("%s", 10.0f,
 * 0.5f, 26.0f) take their pool slots ahead of TitleScreen_MovieGX's. */
static void createDebugText(void) {
    s32 idx;

    gmTitleDebugText = HSD_SisLib_Create(0, gmTitleDebugCanvas);
    idx = HSD_SisLib_AddSubtext(gmTitleDebugText, 10.0f, 10.0f, "%s", db_build_timestamp);
    HSD_SisLib_SetScale(gmTitleDebugText, idx, 0.5f, 0.5f);
    idx = HSD_SisLib_AddSubtext(gmTitleDebugText, 10.0f, 26.0f, "%s", gmRomInfoText);
    HSD_SisLib_SetScale(gmTitleDebugText, idx, 0.5f, 0.5f);
    gmTitleDebugText->default_kerning = 1;
}

void TitleScreen_MovieGX(HSD_GObj* gobj, u32 pass) {
    u8* a;
    s32 b;
    s32 c;

    if (HSD_GObj_GetRenderMask(pass) == 2 &&
        gmTitleOpMovie != 0)
    {
        lbhvqm_GetPicture(gmTitleOpMovie, &a, &b, &c);
        lbhvqm_DrawPicture(a, b, c, 0, 0, 0.0f, 0.0f, 640.0f, 480.0f);
    }
}

void TitleScreen_Think(void) {
    GmGlobal* gp;
    u32 buttons;
    s32 i;
    BOOL dbg;
    u32 dbgmask;
    u32 confirm;
    u32 pressed;
    u8 state;

    gp = gmGetGlobalP();
    if (gmIsBeforeMinorFrame(0x1E) == 1) {
        return;
    }
    buttons = 0;
    for (i = 0; i < 20; i++) {
        buttons |= HSD_PadCopyStatus[(u8)i].trigger;
    }
    if (DbLevel >= 3) {
        dbg = TRUE;
        dbgmask = 0x400;
        confirm = 0x1100;
    } else {
        dbg = FALSE;
        dbgmask = 0;
        confirm = 0x1100;
    }
    if (dbg) {
        if (buttons & dbgmask) {
            lbaudio_PlayKetteiSFX();
            gp->title_state = 5;
            gmSetNextMajor(0x10);
            gmExitMinor();
            gmExitMajor();
            lbaudio_StopBGM();
            lbaudio_StopAllFGM();
        }
        if (buttons & 0x800) {
            if (gmTitleDebugText != NULL) {
                HSD_SisLib_Destroy(gmTitleDebugText);
                gmTitleDebugText = NULL;
            } else {
                createDebugText();
            }
        }
    }
    gp->title_timer++;
    switch (gp->title_state) {
    case 0:
        if (buttons & confirm) {
            gp->title_state = 3;
            gp->title_timer = 0;
            TitleScreen_Create();
            gp->var_title_player_created = 1;
            plCreateTitlePlayer();
            lbaudio_PlayKetteiSFX();
            return;
        }
        if (gp->title_timer > 0x8B9) {
            gp->title_state = 1;
            TitleScreen_Create();
        }
        break;
    case 1:
        pressed = buttons & confirm;
        if (pressed != 0 || gp->title_timer > 0x9AB) {
            gp->title_timer = 0;
            gp->var_title_player_created = 1;
            plCreateTitlePlayer();
            if (pressed != 0) {
                lbaudio_PlayKetteiSFX();
                gp->title_state = 3;
            } else {
                gp->title_state = 2;
            }
        }
        break;
    case 2:
        if ((buttons & confirm) || gp->title_timer > 0xA0) {
            gp->title_state = 3;
            gp->title_timer = 0;
        }
        break;
    case 3:
        lbhvqm_ExitMovie(gmTitleOpMovie);
        if (gp->title_timer > 0x1E0) {
            gp->title_state = 4;
            gp->title_timer = 0;
            lbfade_FadeOutToBlack(1, 0x1E);
        }
        break;
    case 4:
        if (lbfade_IsFinished(1) != 0) {
            gmStoreDirection(0x10);
            gmExitMinor();
        }
        break;
    }
    state = gp->title_state;
    if (state >= 3 && (buttons & confirm)) {
        lbaudio_PlayKetteiSFX();
        lbaudio_StopBGM();
        MainMenu_InitAllVariables();
        gmStoreDirection(0x100);
        gmExitMinor();
        return;
    }
    switch (state) {
    case 2:
        break;
    case 4:
        break;
    case 3:
        if ((buttons & 0x200) && gmGetCurrentMinor() == 0) {
            lbaudio_PlayCancelSFX();
            gmStoreDirection(0x200);
            gmExitMinor();
        }
        break;
    }
}

/* the title demo's rider 0 (Kirby on machine 0) at the origin */
static inline void startDemoRider(void) {
    Vec3 pos = { 0.0f, 0.0f, 0.0f };
    Vec3 forward = { 0.0f, 0.0f, 1.0f };
    Vec3 up = { 0.0f, 1.0f, 0.0f };

    ghClearRecorder();
    cpClearInputSampleBuffer();
    fn_gmInitTitleObjects();
    plStorePosition(0, &pos);
    plStoreForwardAndUpVector(0, &forward, &up);
    plSetControllerIndex(0, 0);
    plSetPKind(0, 2);
    plSetRiderKind(0, 0);
    plSetIsBike(0, 0);
    plSetMachineKind(0, 0);
    plSetColor(0, 0);
    plSetOwnLod(0, 0);
    plSetOtherLod(0, 0);
    fn_rdLoadKindFiles(0, 1, 0);
    Machine_LoadVehicleArchive(0, 0);
}

void TitleScreen_MinorLoad(void) {
    u8* st;
    HSD_GObj* gobj;
    HSD_CObj* cobj;

    st = &gmGetGlobalP()->title_state;
    memset(st, 0, 4);
    gmTitleOpMovie = NULL;
    lbDvd_ClearMenuFilesAndWait();
    lbaudio_ResetTracksAndGroups();
    TitleScreen_Init();
    startDemoRider();
    if (TitleScreen_CheckToSkipOpMovie() == 0) {
        st[0] = 0;
        lbhvqm_InitMovieSystem();
        gmTitleOpMovieCam = NULL;
        gmTitleOpMovieGObj = NULL;
        gmTitleOpMovie = lbhvqm_OpenMovie("MvOpening.h4m", 1, 0, 0x18, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
        if (gmTitleOpMovie != NULL) {
            gobj = GObj_Create(0x26, 0x1E, 0);
            gmTitleOpMovieGObj = gobj;
            GObj_SetupGXLink(gobj, TitleScreen_MovieGX, 1, 1);
            gmTitleOpMovieCam = GObj_Create(0x28, 0x11, 0);
            cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&gmTitleOpMovieCamDesc);
            GObj_AddObject(gmTitleOpMovieCam, HSD_GObj_CameraKind, cobj);
            GObj_SetupGXLinkMax(gmTitleOpMovieCam, GObj_RenderCamera, 2);
            gmTitleOpMovieCam->gxlink_prios = 2;
            lbhvqm_StartMovie(gmTitleOpMovie);
            goto end;
        }
    }
    st[0] = 3;
    TitleScreen_Create();
    st[1] = 1;
    plCreateTitlePlayer();
    lbDvd_ClearMenuFilesAndWait();
    switch (gmGetAutoDemoKind()) {
    case 0:
    case 2:
        fn_lbDvd_PreloadAirRideDemoFiles();
        lbaudio_LoadInGameSoundBanks();
        break;
    case 1:
        fn_lbDvd_PreloadCityDemoFiles();
        lbaudio_LoadInGameSoundBanks();
        break;
    case 3:
        lbaudio_LoadTopRideSoundBanks();
        break;
    }
end:
    *(s16*)(st + 2) = 0;
    gmTitleDebugText = NULL;
    if (DbLevel >= 1) {
        gmTitleDebugCanvas = HSD_SisLib_CreateTextCanvas(0, 0, 0x29, 0x11, 0, 0x1B, 0, 5);
        createDebugText();
    }
}

/* the opening movie TitleScreen_MinorLoad opens (lbhvqm_OpenMovie) and its draw / camera GObjs */

void TitleScreen_MinorExit(void) {
    GmGlobal* gp = gmGetGlobalP();
    mnExitTitle();
    if (gp->var_title_player_created != 0) {
        gmFreeShadowsAndStage();
        gp->var_title_player_created = 0;
    }
    if (gmTitleOpMovie != NULL) {
        lbhvqm_ExitMovie(gmTitleOpMovie);
        while (lbhvqm_IsMovieRunning(gmTitleOpMovie) != 0) {
            VIWaitForRetrace();
        }
        lbhvqm_CloseMovie(gmTitleOpMovie);
        lbhvqm_ExitMovieSystem();
        gmTitleOpMovie = NULL;
        if (gmTitleOpMovieGObj != NULL) {
            HSD_GObjFree(gmTitleOpMovieGObj);
        }
        if (gmTitleOpMovieCam != NULL) {
            HSD_GObjFree(gmTitleOpMovieCam);
        }
        gmTitleOpMovieGObj = NULL;
        gmTitleOpMovieCam = NULL;
    }
    if (gmGetCurrentMajor() == 0) {
        TitleScreen_SetSkipOpMovieFlag(0);
        gmSetNextMajor(2);
        gmExitMajor();
    }
}

/* the opening movie TitleScreen_MinorLoad opens (lbhvqm_OpenMovie) and its draw / camera GObjs */

void TitleScreen_MinorThink(void) {
    gmGetGlobalP();
    lbhvqm_CheckDiskError();
    if (gmTitleOpMovie != NULL && lbhvqm_IsMovieRunning(gmTitleOpMovie) == 0) {
        lbhvqm_CloseMovie(gmTitleOpMovie);
        lbhvqm_ExitMovieSystem();
        gmTitleOpMovie = NULL;
        if (gmTitleOpMovieGObj != NULL) {
            HSD_GObjFree(gmTitleOpMovieGObj);
        }
        if (gmTitleOpMovieCam != NULL) {
            HSD_GObjFree(gmTitleOpMovieCam);
        }
        gmTitleOpMovieGObj = NULL;
        gmTitleOpMovieCam = NULL;
        lbDvd_ClearMenuFilesAndWait();
        switch (gmGetAutoDemoKind()) {
        case 0:
        case 2:
            fn_lbDvd_PreloadAirRideDemoFiles();
            lbaudio_LoadInGameSoundBanks();
            break;
        case 1:
            fn_lbDvd_PreloadCityDemoFiles();
            lbaudio_LoadInGameSoundBanks();
            break;
        case 3:
            lbaudio_LoadTopRideSoundBanks();
            break;
        }
    }
    TitleScreen_Think();
}
