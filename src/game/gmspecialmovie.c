#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/synth.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/wobj.h"
#include "game/gmglobal.h"
#include "game/gmdialoguestatus.h"
#include "game/lbaudio.h"
#include "game/mnmenu.h"
#include "game/lbmemcard.h"
#include "game/lbhvqm.h"
#include "game/lbfade.h"
#include "game/ending3d.h"
#include "game/simpleshadow.h"
#include "game/gmscene.h"
#include "game/lbdvd.h"

void gmSetSpecialMovie(u8 movie) {
    gmGetGlobalP()->special_movie = movie;
}

/* gmspecialmovie.c (the file name from SpecialMovie_MajorEnter's assert): the special-movie major (minor by gmGlobal
 * special_movie), the movie draw / think / exit and the how-to-play and special-movie minors' loads (each opens its .h4m
 * and the movie camera gmSpecialMovieCamDesc). */

void SpecialMovie_MajorEnter(void) {
    switch ((s8)gmGetGlobalP()->special_movie) {
    case 0:
        gmSetNextMinor(0x16);
        break;
    case 1:
        gmSetNextMinor(0x17);
        break;
    case 2:
        gmSetNextMinor(0x18);
        break;
    case 3:
        gmSetNextMinor(0x19);
        break;
    case 4:
        gmSetNextMinor(0x1A);
        break;
    case 5:
        gmSetNextMinor(0x1B);
        break;
    default:
        __assert("gmspecialmovie.c", 0x6E, "0");
        break;
    }
}

/* the movie camera the how-to-play / special-movie loads put in front of the movie (orthographic 640 x 480) */
static HSD_WObjDesc gmSpecialMovieCamEye = { NULL, { 0.0F, 0.0F, 1.0F }, NULL };
static HSD_WObjDesc gmSpecialMovieCamInterest = { NULL, { 0.0F, 0.0F, 0.0F }, NULL };
static HSD_CameraDescFrustum gmSpecialMovieCamDesc = {
    NULL, 0, PROJ_ORTHO, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &gmSpecialMovieCamEye, &gmSpecialMovieCamInterest, 0.0F, NULL,
    0.0F, 32768.0F, 0.0F, 480.0F, 0.0F, 640.0F,
};
HSD_GObj* gmSpecialMovieGObj;
HSD_GObj* gmSpecialMovieCam;
LbMovie* gmSpecialMovie;  /* the playing movie */

void SpecialMovie_GX(HSD_GObj* gobj, u32 pass) {
    u8* a;
    s32 b;
    s32 c;

    if (HSD_GObj_GetRenderMask(pass) == 2) {
        lbhvqm_GetPicture(gmSpecialMovie, &a, &b, &c);
        lbhvqm_DrawPicture(a, b, c, 0x46, 0, 0.0f, 0.0f, 640.0f, 480.0f);
    }
}

void SpecialMovie_MinorThink(void) {
    s32 i;

    gmGetGlobalP();
    lbhvqm_CheckDiskError();
    if (lbhvqm_IsMovieRunning(gmSpecialMovie) == 0) {
        lbhvqm_CloseMovie(gmSpecialMovie);
        gmSpecialMovie = 0;
        gmExitMinor();
        return;
    }
    for (i = 0; i < 4; i++) {
        if (gmGetCurrentMajor() == 3 || gmGetCurrentMajor() == 4 ||
            gmGetCurrentMajor() == 5 || gmGetCurrentMajor() == 6) {
            u32 b = HSD_PadCopyStatus[(u8)i].trigger;
            if (b & 0x1D60) {
                gmStoreDirection(0x100);
                lbaudio_PlayKetteiSFX();
                lbhvqm_ExitMovie(gmSpecialMovie);
                return;
            }
            if (b & 0x200) {
                gmStoreDirection(0x100);
                lbaudio_PlayCancelSFX();
                lbhvqm_ExitMovie(gmSpecialMovie);
                return;
            }
        } else if (HSD_PadCopyStatus[(u8)i].trigger & 0x1100) {
            gmStoreDirection(0x100);
            lbaudio_PlayKetteiSFX();
            lbhvqm_ExitMovie(gmSpecialMovie);
            return;
        }
    }
}

void SpecialMovie_MinorExit(void) {
    gmGetGlobalP();
    if (gmSpecialMovieCam != NULL) {
        HSD_GObjFree(gmSpecialMovieCam);
    }
    if (gmSpecialMovieGObj != NULL) {
        HSD_GObjFree(gmSpecialMovieGObj);
    }
    gmSpecialMovieGObj = NULL;
    gmSpecialMovieCam = NULL;
    lbhvqm_ExitMovieSystem();
    if (gmGetCurrentMajor() == 9) {
        gmSetNextMajor(0x10);
        gmExitMajor();
    }
}

void HowToPlay_MinorLoad(void) {
    gmGetGlobalP();
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
    lbhvqm_InitMovieSystem();
    gmSpecialMovie = lbhvqm_OpenMovie("MvHowtoPlay.h4m", 1, 0, 0x1C, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
    if (gmSpecialMovie == 0) {
        gmExitMinor();
        return;
    }
    gmSpecialMovieGObj = GObj_Create(0x1B, 0x1A, 0);
    GObj_SetupGXLink(gmSpecialMovieGObj, SpecialMovie_GX, 0x15, 1);
    gmSpecialMovieCam = GObj_Create(5, 0x1A, 0);
    GObj_AddObject(gmSpecialMovieCam, HSD_GObj_CameraKind, HSD_CObjLoadDesc((HSD_CObjDesc*)&gmSpecialMovieCamDesc));
    GObj_SetupGXLinkMax(gmSpecialMovieCam, GObj_RenderCamera, 5);
    gmSpecialMovieCam->gxlink_prios = 0x200000;
    lbhvqm_StartMovie(gmSpecialMovie);
    gmStoreDirection(0x10);
}

void HowToAirRide_MinorLoad(void) {
    gmGetGlobalP();
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
    lbhvqm_InitMovieSystem();
    gmSpecialMovie = lbhvqm_OpenMovie("MvHowto3d.h4m", 1, 0, 0x1C, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
    if (gmSpecialMovie == 0) {
        gmExitMinor();
        return;
    }
    gmSpecialMovieGObj = GObj_Create(0x1B, 0x1A, 0);
    GObj_SetupGXLink(gmSpecialMovieGObj, SpecialMovie_GX, 0x15, 1);
    gmSpecialMovieCam = GObj_Create(5, 0x1A, 0);
    GObj_AddObject(gmSpecialMovieCam, HSD_GObj_CameraKind, HSD_CObjLoadDesc((HSD_CObjDesc*)&gmSpecialMovieCamDesc));
    GObj_SetupGXLinkMax(gmSpecialMovieCam, GObj_RenderCamera, 5);
    gmSpecialMovieCam->gxlink_prios = 0x200000;
    lbhvqm_StartMovie(gmSpecialMovie);
    gmStoreDirection(0x10);
}

void HowToTopRide_MinorLoad(void) {
    gmGetGlobalP();
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
    lbhvqm_InitMovieSystem();
    gmSpecialMovie = lbhvqm_OpenMovie("MvHowto2d.h4m", 1, 0, 0x1C, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
    if (gmSpecialMovie == 0) {
        gmExitMinor();
        return;
    }
    gmSpecialMovieGObj = GObj_Create(0x1B, 0x1A, 0);
    GObj_SetupGXLink(gmSpecialMovieGObj, SpecialMovie_GX, 0x15, 1);
    gmSpecialMovieCam = GObj_Create(5, 0x1A, 0);
    GObj_AddObject(gmSpecialMovieCam, HSD_GObj_CameraKind, HSD_CObjLoadDesc((HSD_CObjDesc*)&gmSpecialMovieCamDesc));
    GObj_SetupGXLinkMax(gmSpecialMovieCam, GObj_RenderCamera, 5);
    gmSpecialMovieCam->gxlink_prios = 0x200000;
    lbhvqm_StartMovie(gmSpecialMovie);
    gmStoreDirection(0x10);
}

void HowToCityTrial_MinorLoad(void) {
    gmGetGlobalP();
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
    lbhvqm_InitMovieSystem();
    gmSpecialMovie = lbhvqm_OpenMovie("MvHowtoCt.h4m", 1, 0, 0x1C, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
    if (gmSpecialMovie == 0) {
        gmExitMinor();
        return;
    }
    gmSpecialMovieGObj = GObj_Create(0x1B, 0x1A, 0);
    GObj_SetupGXLink(gmSpecialMovieGObj, SpecialMovie_GX, 0x15, 1);
    gmSpecialMovieCam = GObj_Create(5, 0x1A, 0);
    GObj_AddObject(gmSpecialMovieCam, HSD_GObj_CameraKind, HSD_CObjLoadDesc((HSD_CObjDesc*)&gmSpecialMovieCamDesc));
    GObj_SetupGXLinkMax(gmSpecialMovieCam, GObj_RenderCamera, 5);
    gmSpecialMovieCam->gxlink_prios = 0x200000;
    lbhvqm_StartMovie(gmSpecialMovie);
    gmStoreDirection(0x10);
}

void SpecNormal_MinorLoad(void) {
    gmGetGlobalP();
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
    lbhvqm_InitMovieSystem();
    gmSpecialMovie = lbhvqm_OpenMovie("MvSpecNormal.h4m", 1, 0, 0x1C, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
    if (gmSpecialMovie == 0) {
        gmExitMinor();
        return;
    }
    gmSpecialMovieGObj = GObj_Create(0x1B, 0x1A, 0);
    GObj_SetupGXLink(gmSpecialMovieGObj, SpecialMovie_GX, 0x15, 1);
    gmSpecialMovieCam = GObj_Create(5, 0x1A, 0);
    GObj_AddObject(gmSpecialMovieCam, HSD_GObj_CameraKind, HSD_CObjLoadDesc((HSD_CObjDesc*)&gmSpecialMovieCamDesc));
    GObj_SetupGXLinkMax(gmSpecialMovieCam, GObj_RenderCamera, 5);
    gmSpecialMovieCam->gxlink_prios = 0x200000;
    lbhvqm_StartMovie(gmSpecialMovie);
    gmStoreDirection(0x10);
}

void SpecHidden_MinorLoad(void) {
    gmGetGlobalP();
    HSD_SynthSFXWaitForLoadCompletion(lbDvdCheckDiskError);
    lbhvqm_InitMovieSystem();
    gmSpecialMovie = lbhvqm_OpenMovie("MvSpecHidden.h4m", 1, 0, 0x1C, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
    if (gmSpecialMovie == 0) {
        gmExitMinor();
        return;
    }
    gmSpecialMovieGObj = GObj_Create(0x1B, 0x1A, 0);
    GObj_SetupGXLink(gmSpecialMovieGObj, SpecialMovie_GX, 0x15, 1);
    gmSpecialMovieCam = GObj_Create(5, 0x1A, 0);
    GObj_AddObject(gmSpecialMovieCam, HSD_GObj_CameraKind, HSD_CObjLoadDesc((HSD_CObjDesc*)&gmSpecialMovieCamDesc));
    GObj_SetupGXLinkMax(gmSpecialMovieCam, GObj_RenderCamera, 5);
    gmSpecialMovieCam->gxlink_prios = 0x200000;
    lbhvqm_StartMovie(gmSpecialMovie);
    gmStoreDirection(0x10);
}
