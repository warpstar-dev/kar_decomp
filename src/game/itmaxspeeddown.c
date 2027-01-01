#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itMaxSpeedDown_StateTable[] = {
    { -1, { itMaxSpeedDownSpawn_Anim, itMaxSpeedDownSpawn_Phys, itMaxSpeedDownSpawn_Coll, NULL } },
    { 0, { itMaxSpeedDownGround_Anim, itMaxSpeedDownGround_Phys, itMaxSpeedDownGround_Coll, itMaxSpeedDownGround_PostColl } },
    { 0, { itMaxSpeedDownFall_Anim, itMaxSpeedDownFall_Phys, itMaxSpeedDownFall_Coll, itMaxSpeedDownFall_PostColl } },
};

ItKindDesc itMaxSpeedDown_KindDesc = {
    itMaxSpeedDown_StateTable, NULL, itMaxSpeedDown_Create, itMaxSpeedDown_CopyAttr, itMaxSpeedDown_ReloadParam, itMaxSpeedDown_Free, itMaxSpeedDownSpawn_Enter,
};

void itMaxSpeedDown_Create(HSD_GObj* gobj)
{
}

void itMaxSpeedDown_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMaxSpeedDown_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMaxSpeedDown_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itMaxSpeedDownSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itMaxSpeedDownSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itMaxSpeedDownGround_Enter(g);
        return;
    }
    itMaxSpeedDownFall_Enter(g);
}

void itMaxSpeedDownSpawn_Phys(HSD_GObj* gobj)
{
}

void itMaxSpeedDownSpawn_Coll(HSD_GObj* gobj)
{
}

void itMaxSpeedDownGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itMaxSpeedDownGround_Anim(HSD_GObj* gobj)
{
}

void itMaxSpeedDownGround_Phys(HSD_GObj* gobj)
{
}

void itMaxSpeedDownGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itMaxSpeedDownFall_Enter);
}

void itMaxSpeedDownGround_PostColl(HSD_GObj* gobj)
{
}

void itMaxSpeedDownFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itMaxSpeedDownFall_Anim(HSD_GObj* gobj)
{
}

void itMaxSpeedDownFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itMaxSpeedDownFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itMaxSpeedDownGround_Enter);
}

void itMaxSpeedDownFall_PostColl(HSD_GObj* gobj)
{
}
