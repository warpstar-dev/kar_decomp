#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/controller.h"
#include "game/lbhvqm.h"
#include "game/gmglobal.h"
#include "game/mnmenu.h"
#include "game/lbaudio.h"
#include "game/lbmemcard.h"
#include "game/gmscene.h"

static struct HSD_GObj* gmOpeningMovieGObj;
static struct HSD_GObj* gmOpeningMovieCam;
static LbMovie* gmOpeningMovie;

void OpeningMovie_GX(HSD_GObj* gobj, u32 pass) {
    u8* a;
    s32 b;
    s32 c;

    if (HSD_GObj_GetRenderMask(pass) == 2) {
        lbhvqm_GetPicture(gmOpeningMovie, &a, &b, &c);
        lbhvqm_DrawPicture(a, b, c, 0, 0, 0.0f, 0.0f, 640.0f, 480.0f);
    }
}

static HSD_WObjDesc gmOpeningMovieCamEye = { NULL, { 0.0f, 0.0f, 1.0f }, NULL };
static HSD_WObjDesc gmOpeningMovieCamInterest = { NULL, { 0.0f, 0.0f, 0.0f }, NULL };
static HSD_CameraDescFrustum gmOpeningMovieCamDesc = {
    NULL, 0, 3, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &gmOpeningMovieCamEye, &gmOpeningMovieCamInterest, 0.0f, NULL,
    0.0f, 32768.0f, 0.0f, 480.0f, 0.0f, 640.0f,
};

void OpeningMovie_MinorLoad(void) {
    HSD_GObj* gobj;
    HSD_CObj* cobj;

    gmGetGlobalP();
    lbhvqm_InitMovieSystem();
    gmOpeningMovie = lbhvqm_OpenMovie("MvOpening.h4m", 1, 0, 0x18, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
    if (gmOpeningMovie == NULL) {
        gmExitMinor();
        return;
    }
    gobj = GObj_Create(0x1B, 0x1A, 0);
    gmOpeningMovieGObj = gobj;
    GObj_SetupGXLink(gobj, OpeningMovie_GX, 0x15, 1);
    gmOpeningMovieCam = GObj_Create(5, 0x1A, 0);
    cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&gmOpeningMovieCamDesc);
    GObj_AddObject(gmOpeningMovieCam, HSD_GObj_CameraKind, cobj);
    GObj_SetupGXLinkMax(gmOpeningMovieCam, GObj_RenderCamera, 5);
    gmOpeningMovieCam->gxlink_prios = 0x200000;
    lbhvqm_StartMovie(gmOpeningMovie);
    gmStoreDirection(0x10);
}

void OpeningMovie_MinorExit(void) {
    gmGetGlobalP();
    if (gmOpeningMovieCam != NULL) {
        HSD_GObjFree(gmOpeningMovieCam);
    }
    if (gmOpeningMovieGObj != NULL) {
        HSD_GObjFree(gmOpeningMovieGObj);
    }
    gmOpeningMovieGObj = NULL;
    gmOpeningMovieCam = NULL;
    lbhvqm_ExitMovieSystem();
    if (gmGetCurrentMajor() == 1) {
        gmSetNextMajor(0x10);
        gmExitMajor();
    }
}

void OpeningMovie_MinorThink(void) {
    s32 i;
    u32 btn;

    gmGetGlobalP();
    lbhvqm_CheckDiskError();
    if (lbhvqm_IsMovieRunning(gmOpeningMovie) == 0) {
        lbhvqm_CloseMovie(gmOpeningMovie);
        gmOpeningMovie = NULL;
        gmExitMinor();
        return;
    }
    for (i = 0; i < 4; i++) {
        if (gmGetCurrentMajor() == 3) {
            btn = HSD_PadCopyStatus[(u8)i].trigger;
            if (btn & 0x1D60) {
                gmStoreDirection(0x100);
                lbaudio_PlayKetteiSFX();
                lbhvqm_ExitMovie(gmOpeningMovie);
                return;
            }
            if (btn & 0x200) {
                gmStoreDirection(0x100);
                lbaudio_PlayCancelSFX();
                lbhvqm_ExitMovie(gmOpeningMovie);
                return;
            }
        } else if (HSD_PadCopyStatus[(u8)i].trigger & 0x1100) {
            gmStoreDirection(0x100);
            lbaudio_PlayKetteiSFX();
            lbhvqm_ExitMovie(gmOpeningMovie);
            return;
        }
    }
}
