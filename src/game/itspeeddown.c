#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itSpeedDown_StateTable[] = {
    { -1, { itSpeedDownSpawn_Anim, itSpeedDownSpawn_Phys, itSpeedDownSpawn_Coll, NULL } },
    { 0, { itSpeedDownGround_Anim, itSpeedDownGround_Phys, itSpeedDownGround_Coll, itSpeedDownGround_PostColl } },
    { 0, { itSpeedDownFall_Anim, itSpeedDownFall_Phys, itSpeedDownFall_Coll, itSpeedDownFall_PostColl } },
};

ItKindDesc itSpeedDown_KindDesc = {
    itSpeedDown_StateTable, NULL, itSpeedDown_Create, itSpeedDown_CopyAttr, itSpeedDown_ReloadParam, itSpeedDown_Free, itSpeedDownSpawn_Enter,
};

void itSpeedDown_Create(HSD_GObj* gobj)
{
}

void itSpeedDown_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSpeedDown_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSpeedDown_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itSpeedDownSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedDownSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itSpeedDownGround_Enter(g);
        return;
    }
    itSpeedDownFall_Enter(g);
}

void itSpeedDownSpawn_Phys(HSD_GObj* gobj)
{
}

void itSpeedDownSpawn_Coll(HSD_GObj* gobj)
{
}

void itSpeedDownGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedDownGround_Anim(HSD_GObj* gobj)
{
}

void itSpeedDownGround_Phys(HSD_GObj* gobj)
{
}

void itSpeedDownGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itSpeedDownFall_Enter);
}

void itSpeedDownGround_PostColl(HSD_GObj* gobj)
{
}

void itSpeedDownFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedDownFall_Anim(HSD_GObj* gobj)
{
}

void itSpeedDownFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itSpeedDownFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itSpeedDownGround_Enter);
}

void itSpeedDownFall_PostColl(HSD_GObj* gobj)
{
}
