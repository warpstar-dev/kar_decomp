#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itMaxSpeedUp_StateTable[] = {
    { -1, { itMaxSpeedUpSpawn_Anim, itMaxSpeedUpSpawn_Phys, itMaxSpeedUpSpawn_Coll, NULL } },
    { 0, { itMaxSpeedUpGround_Anim, itMaxSpeedUpGround_Phys, itMaxSpeedUpGround_Coll, itMaxSpeedUpGround_PostColl } },
    { 0, { itMaxSpeedUpFall_Anim, itMaxSpeedUpFall_Phys, itMaxSpeedUpFall_Coll, itMaxSpeedUpFall_PostColl } },
};

ItKindDesc itMaxSpeedUp_KindDesc = {
    itMaxSpeedUp_StateTable, NULL, itMaxSpeedUp_Create, itMaxSpeedUp_CopyAttr, itMaxSpeedUp_ReloadParam, itMaxSpeedUp_Free, itMaxSpeedUpSpawn_Enter,
};

void itMaxSpeedUp_Create(HSD_GObj* g) {
    ItWork* ip = g->user_data;
    if (ip->kind_group == 0x18) {
        Item_SetVanishOnPickup(ip);
    }
}

void itMaxSpeedUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMaxSpeedUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMaxSpeedUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itMaxSpeedUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itMaxSpeedUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itMaxSpeedUpGround_Enter(g);
        return;
    }
    itMaxSpeedUpFall_Enter(g);
}

void itMaxSpeedUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itMaxSpeedUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itMaxSpeedUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itMaxSpeedUpGround_Anim(HSD_GObj* gobj)
{
}

void itMaxSpeedUpGround_Phys(HSD_GObj* gobj)
{
}

void itMaxSpeedUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itMaxSpeedUpFall_Enter);
}

void itMaxSpeedUpGround_PostColl(HSD_GObj* gobj)
{
}

void itMaxSpeedUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itMaxSpeedUpFall_Anim(HSD_GObj* gobj)
{
}

void itMaxSpeedUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itMaxSpeedUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itMaxSpeedUpGround_Enter);
}

void itMaxSpeedUpFall_PostColl(HSD_GObj* gobj)
{
}
