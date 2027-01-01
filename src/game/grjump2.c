#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grpointstrike.h"

void grJump2_CreateYaku(HSD_GObj* gobj);

static void grJump2_Init(HSD_GObj* gobj) {
}

GrStageFuncs grJump2_StageFuncs = { grJump2_Init, grJump2_CreateYaku, NULL };

void grJump2_CreateYaku(HSD_GObj* gobj) {
    grpointstrike_InitPanelHandles(gobj->user_data);
}
