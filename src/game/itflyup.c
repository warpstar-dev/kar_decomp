#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itFlyUp_StateTable[] = {
    { -1, { itFlyUpSpawn_Anim, itFlyUpSpawn_Phys, itFlyUpSpawn_Coll, NULL } },
    { 0, { itFlyUpGround_Anim, itFlyUpGround_Phys, itFlyUpGround_Coll, itFlyUpGround_PostColl } },
    { 0, { itFlyUpFall_Anim, itFlyUpFall_Phys, itFlyUpFall_Coll, itFlyUpFall_PostColl } },
};

ItKindDesc itFlyUp_KindDesc = {
    itFlyUp_StateTable, NULL, itFlyUp_Create, itFlyUp_CopyAttr, itFlyUp_ReloadParam, itFlyUp_Free, itFlyUpSpawn_Enter,
};

void itFlyUp_Create(HSD_GObj* g) {
    ItWork* ip = g->user_data;
    if (ip->kind_group == 0x18) {
        Item_SetVanishOnPickup(ip);
    }
}

void itFlyUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itFlyUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itFlyUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itFlyUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itFlyUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itFlyUpGround_Enter(g);
        return;
    }
    itFlyUpFall_Enter(g);
}

void itFlyUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itFlyUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itFlyUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itFlyUpGround_Anim(HSD_GObj* gobj)
{
}

void itFlyUpGround_Phys(HSD_GObj* gobj)
{
}

void itFlyUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itFlyUpFall_Enter);
}

void itFlyUpGround_PostColl(HSD_GObj* gobj)
{
}

void itFlyUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itFlyUpFall_Anim(HSD_GObj* gobj)
{
}

void itFlyUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itFlyUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itFlyUpGround_Enter);
}

void itFlyUpFall_PostColl(HSD_GObj* gobj)
{
}
