#include "types.h"
#include "game/dbmenu.h"
#include "game/gmmain.h"
#include "game/camera.h"

MenuItem dbSyncTestMenuItems[] = {
    { 0, NULL, "< Sync Test >" },
    { 3, NULL, "Shoriochi :", NULL, &var_gmForceSingleFrame, 0.0f, 1.0f, 1.0f },
    { 3, NULL, "Shoribou :", NULL, &var_gmStepAtSceneInit, 0.0f, 1.0f, 1.0f },
    { 10 },
};

s32 dbSyncTestMenuCallback(s32 ev) {
    if (ev == 0) {
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    return 0;
}
