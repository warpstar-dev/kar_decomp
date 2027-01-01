#include "types.h"
#include "game/gryakubreakhpcoll.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryaku.h"
#include "dolphin/mtxtypes.h"
#include "game/lbairride.h"
#include "game/gryakulib.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuPointPanel_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
};

/* kind 62 */
GroundYakuFuncs var_grYakuPointPanel_Funcs = { var_grYakuPointPanel_StateTable, NULL, NULL, grYakuPointPanel_OnAdhere, grYakuPointPanel_GetPointCb };

struct HSD_GObj* grYakuPointPanel_Create(struct HSD_GObj* ground, s32 data_kind, s32 joint, s32 point)
{
    HSD_GObj* gobj = gryaku_CreateYakuAtPart(0x3E, data_kind, joint);
    grYakuPointPanel_Init(gobj, ground, joint, point);
    return gobj;
}

void grYakuPointPanel_Init(HSD_GObj* gobj, HSD_GObj* ground, s32 joint, s32 point)
{
    GrGlobal* gp = ground->user_data;
    GroundYaku* gyp = gobj->user_data;
    grYakuSetForceVisible(gyp);
    gyp->lc.pointPanel.coll_joint = grcoll_FindJoint(&grGlobalP->coll, gp->partsAll.parts[joint].jobj);
    gyp->lc.pointPanel.coll_joint->type = 6;
    gyp->lc.pointPanel.coll_joint->param = gyp->gobj;
    gyp->lc.pointPanel.point = point;
    grYakuPointPanelIdle_Enter(gobj);
}

void grYakuPointPanelIdle_Enter(HSD_GObj* gobj)
{
    Gr_StateChange(gobj->user_data, 0, 0, -1, 0, 0.0f, 1.0f, 0.0f);
}

void grYakuPointPanel_OnAdhere(HSD_GObj* gobj, s32 face, s32 arg)
{
    GroundYaku* data = gobj->user_data;
    if (data->state == 0) {
        Gr_StateChange(data, 1, 1, -1, 0, 0.0f, 1.0f, 0.0f);
        data->lc.pointPanel.point = 0;
    }
}

s32 grYakuPointPanel_GetPointCb(HSD_GObj* gobj, s32 face, Vec3* pos)
{
    return ((GroundYaku*)gobj->user_data)->lc.pointPanel.point;
}

s32 grYakuPointPanel_GetPoint(HSD_GObj* gobj)
{
    return ((GroundYaku*)gobj->user_data)->lc.pointPanel.point;
}

void grYakuPointPanel_GetPos(HSD_GObj* gobj, Vec3* pos)
{
    JObj_GetWorldPosition(((GroundYaku*)gobj->user_data)->lc.common.zone->jobj, NULL, pos);
}
