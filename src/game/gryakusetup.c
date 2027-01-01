#include "types.h"
#include "game/grwork.h"
#include "game/gryakuanim.h"
#include "game/gryakulib.h"

void grYakuSetupFixed(GroundYaku* d) {
    gryakuanim_SetDisplayBboxUpdate(d, 0);
    d->var_undo_stage_scale = 1;
}

void grYakuSetupMoving(GroundYaku* d) {
    d->sync_anchor = 1;
    d->var_undo_stage_scale = 1;
}

void grYakuSetForceVisible(GroundYaku* gyp) {
    gyp->var_force_visible = 1;
}

void grYakuForceVisible(GroundYaku* d) {
    d->var_force_visible = 1;
}
