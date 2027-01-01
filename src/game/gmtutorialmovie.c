#include "types.h"
#include "game/gmglobal.h"
#include "game/lbnet.h"

BOOL AirRide_CheckToPlayTutorialMovie(void) {
    GmGlobal* gp = gmGetGlobalP();
    GmGlobalBlock1504* p = gmGetSavedOptions();

    if ((s32)lbNetIsLinked() != 0) {
        return FALSE;
    }
    if (gmGetAirRideMode()) {
        return FALSE;
    }
    if (gp->auto_demo.tutorial_air_shown) {
        return FALSE;
    }
    return p->tutorial_air < 5;
}

void AirRide_SetTutorialMovieShown(void) {
    GmGlobal* gp = gmGetGlobalP();
    GmGlobalBlock1504* p = gmGetSavedOptions();

    gp->auto_demo.tutorial_air_shown = 1;
    if (p->tutorial_air < 5) {
        p->tutorial_air++;
    }
}

BOOL TopRide_CheckToPlayTutorialMovie(void) {
    GmGlobal* gp = gmGetGlobalP();
    GmGlobalBlock1504* p = gmGetSavedOptions();

    if (gmGetTopRideMode()) {
        return FALSE;
    }
    if (gp->auto_demo.tutorial_top_shown) {
        return FALSE;
    }
    return p->tutorial_top < 5;
}

void TopRide_SetTutorialMovieShown(void) {
    GmGlobal* gp = gmGetGlobalP();
    GmGlobalBlock1504* p = gmGetSavedOptions();

    gp->auto_demo.tutorial_top_shown = 1;
    if (p->tutorial_top < 5) {
        p->tutorial_top++;
    }
}

BOOL CityTrial_CheckToPlayTutorialMovie(void) {
    GmGlobal* gp = gmGetGlobalP();
    GmGlobalBlock1504* p = gmGetSavedOptions();

    if ((s32)lbNetIsLinked() != 0) {
        return FALSE;
    }
    if (gmGetCityMode()) {
        return FALSE;
    }
    if (gp->auto_demo.tutorial_city_shown) {
        return FALSE;
    }
    return p->tutorial_city < 5;
}

void CityTrial_SetTutorialMovieShown(void) {
    GmGlobal* gp = gmGetGlobalP();
    GmGlobalBlock1504* p = gmGetSavedOptions();

    gp->auto_demo.tutorial_city_shown = 1;
    if (p->tutorial_city < 5) {
        p->tutorial_city++;
    }
}
