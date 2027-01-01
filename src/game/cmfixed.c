#include "types.h"
#include "game/cmwork.h"

s32 fn_camFixedThink(CmMainData* cam, u8 port) {
    return 0;
}

void fn_camFixedUpdateGoal(CmMainData* cam, s32 reset) {
}

/* camera kind 0's per-frame think (CmKindDesc.update_view): the output view is the goal view */
void fn_camFixedUpdateView(CmMainData* cam) {
    cam->kind_param = cam->goal_param;
}

/* camera kind 0's init (the kind function table's first row, CmKindDesc.init): the start argument is the view to
 * take as the goal */
void fn_camFixedInit(CmMainData* cam, CmCameraParam* arg) {
    cam->goal_param = *arg;
}

void fn_camFixedDestroy(CmMainData* cam) {
}
