#include "game/mnbestrapbg.h"
#include "game/mnbestrapsicon.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"

void mnCreateBestrap(void) {
    mnBestrapBgCreate();
    mnBestrapPosCreate();
    mnBestrapNumCreate();
    mnBestrapSiconCreate();
    mnBestrapKiconCreate();
    mnInitBestrapSis();
}

void mnInitBestrapSis(void) {
    mnLoadSisBestrapData();
    mnCreateSisBestrapCanvas();
    fn_mnSisBestrapNoop();
}

void mnExitSboard(void) {
    mnFreeGlobal();
    mnBestrapBgDestroy();
    mnBestrapPosDestroy();
    mnBestrapNumDestroy();
    mnBestrapSiconDestroy();
    mnBestrapKiconDestroy();
    mnDestroyAllSisBestrapTextHandles();
}
