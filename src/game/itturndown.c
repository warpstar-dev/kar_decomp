#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itTurnDown_StateTable[] = {
    { -1, { itTurnDownSpawn_Anim, itTurnDownSpawn_Phys, itTurnDownSpawn_Coll, NULL } },
    { 0, { itTurnDownGround_Anim, itTurnDownGround_Phys, itTurnDownGround_Coll, itTurnDownGround_PostColl } },
    { 0, { itTurnDownFall_Anim, itTurnDownFall_Phys, itTurnDownFall_Coll, itTurnDownFall_PostColl } },
};

ItKindDesc itTurnDown_KindDesc = {
    itTurnDown_StateTable, NULL, itTurnDown_Create, itTurnDown_CopyAttr, itTurnDown_ReloadParam, itTurnDown_Free, itTurnDownSpawn_Enter,
};

void itTurnDown_Create(HSD_GObj* gobj)
{
}

void itTurnDown_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTurnDown_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTurnDown_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itTurnDownSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itTurnDownSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itTurnDownGround_Enter(g);
        return;
    }
    itTurnDownFall_Enter(g);
}

void itTurnDownSpawn_Phys(HSD_GObj* gobj)
{
}

void itTurnDownSpawn_Coll(HSD_GObj* gobj)
{
}

void itTurnDownGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itTurnDownGround_Anim(HSD_GObj* gobj)
{
}

void itTurnDownGround_Phys(HSD_GObj* gobj)
{
}

void itTurnDownGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itTurnDownFall_Enter);
}

void itTurnDownGround_PostColl(HSD_GObj* gobj)
{
}

void itTurnDownFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itTurnDownFall_Anim(HSD_GObj* gobj)
{
}

void itTurnDownFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itTurnDownFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itTurnDownGround_Enter);
}

void itTurnDownFall_PostColl(HSD_GObj* gobj)
{
}
