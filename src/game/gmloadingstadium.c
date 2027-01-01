#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/mnlib.h"
#include "game/gmscene.h"

void LoadingStadium_MinorLoad(void) {
    GmGlobal* g = gmGetGlobalP();
    if (gmGetCurrentCityMode() == 0) {
        if (gmIsStadiumOpen(gmGetCurrentStadiumKind()) == 0) {
            gmSetStadiumOpen(gmGetCurrentStadiumKind(), 1);
            gmSetStadiumNew(gmGetCurrentStadiumKind(), 1);
        }
    } else if (gmGetCurrentCityMode() == 1) {
        if (gmIsStadiumNew(gmGetCurrentStadiumKind()) != 0) {
            gmSetStadiumNew(gmGetCurrentStadiumKind(), 0);
        }
    }
    mnInitLoadingStadium();
    mnInitLoadingStadiumSis();
    mnLoadLoadingScene(0xA, 0);
    mnCreateLoadingStadiumCourse(gmGetCurrentStadiumKind(), 0);
    lbaudio_PlaySFXFullVolume(SFX_city_intr_std);
    g->stadium_desc_timer = 0x1E;
}

void LoadingStadium_MinorExit(void) {
    mnExitLoadingStadium();
    lbaudio_StopAllFGM();
}

static inline void stopTimer(GmGlobal* g) {
    s8 id;
    g->stadium_desc_timer = 0;
    id = StadiumSelect_GetStadiumIndex(gmGetCurrentStadiumKind());
    if (id != -1) {
        mnSetLoadingStadiumDescription(id);
    }
}

void LoadingStadium_MinorThink(void) {
    GmGlobal* g = gmGetGlobalP();
    s32 i;
    GmGlobalEntryAC8* pl;
    GmGlobal* g2;

    if (g->stadium_desc_timer > 0) {
        if (--g->stadium_desc_timer <= 0) {
            stopTimer(g);
        }
    }
    pl = gmGetGlobalP()->ply_desc;
    g2 = gmGetGlobalP();
    if (gmIsBeforeMinorFrame(0xA) == 1) {
        return;
    }
    if (gmGetMinorExitTimer() != 0xFFFFFFFF) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    }
    for (i = 0; i < 4; i++, pl++) {
        if (pl->p_kind == 0 &&
            (HSD_PadCopyStatus[(u8)i].trigger & 0x1360)) {
            lbaudio_PlayKetteiSFX();
            if (g2->stadium_desc_timer > 0) {
                stopTimer(g2);
            }
            gmStoreDirectionPort(i);
            mnSkipLoadingStadiumIntro();
            gmStoreDirection(0x100);
            gmExitMinor();
        }
    }
}
