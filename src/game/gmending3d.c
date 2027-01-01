#include "types.h"
#include "game/gmglobal.h"
#include "game/mnmenu.h"
#include "game/lbaudio.h"
#include "game/lbhvqm.h"
#include "game/lbfade.h"
#include "game/ending3d.h"
#include "game/gmscene.h"

/* the 3D ending's minor. Its own file, not gmspecialmovie.c's: "MvEnding.h4m" and gmEnding3DScreen both start on a new
 * 8-byte boundary, one unused word behind the last object of gmspecialmovie.c in .data and .sbss. */
Ending3DScreen* gmEnding3DScreen;

void Ending3D_MinorThink(void) {
    lbhvqm_CheckDiskError();
    if (Ending3D_IsDone() != 0) {
        gmSetNextMinor(-1);
        gmExitMinor();
    }
}

void Ending3D_MinorLoad(void) {
    LbMovie* r;
    Ending3D_Init();
    lbhvqm_InitMovieSystem();
    lbfade_Init();
    gmEnding3DScreen = Ending3D_GetScreen();
    r = lbhvqm_OpenMovie("MvEnding.h4m", 0, 1, 0xE, lbhvqm_PauseMovie, lbhvqm_ResumeMovie);
    gmEnding3DScreen->movie = r;
    if (r == NULL) {
        gmSetNextMinor(-1);
        gmExitMinor();
    }
    lbhvqm_StartMovie(gmEnding3DScreen->movie);
    Ending3D_Create();
    lbaudio_StopBGM();
    lbaudio_PlayPrimaryBGM(0x2B);
}

void Ending3D_MinorExit(void) {
    Ending3DScreen* p = Ending3D_GetScreen();
    gmEnding3DScreen = p;
    lbhvqm_CloseMovie(p->movie);
    p = gmEnding3DScreen;
    p->movie = NULL;
    lbhvqm_ExitMovieSystem();
    lbaudio_StopBGM();
    Ending3D_Free();
    if (gmGetCurrentMajor() == 0xA) {
        gmSetNextMajor(0x10);
        gmExitMajor();
    }
}
