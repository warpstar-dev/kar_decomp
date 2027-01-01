#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itSpeedUp_StateTable[] = {
    { -1, { itSpeedUpSpawn_Anim, itSpeedUpSpawn_Phys, itSpeedUpSpawn_Coll, NULL } },
    { 0, { itSpeedUpGround_Anim, itSpeedUpGround_Phys, itSpeedUpGround_Coll, itSpeedUpGround_PostColl } },
    { 0, { itSpeedUpFall_Anim, itSpeedUpFall_Phys, itSpeedUpFall_Coll, itSpeedUpFall_PostColl } },
};

ItKindDesc itSpeedUp_KindDesc = {
    itSpeedUp_StateTable, NULL, itSpeedUp_Create, itSpeedUp_CopyAttr, itSpeedUp_ReloadParam, itSpeedUp_Free, itSpeedUpSpawn_Enter,
};

void itSpeedUp_Create(HSD_GObj* g) {
    ItWork* ip = g->user_data;
    if (ip->kind_group == 0x18) {
        Item_SetVanishOnPickup(ip);
    }
}

void itSpeedUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSpeedUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSpeedUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itSpeedUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itSpeedUpGround_Enter(g);
        return;
    }
    itSpeedUpFall_Enter(g);
}

void itSpeedUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itSpeedUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itSpeedUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedUpGround_Anim(HSD_GObj* gobj)
{
}

void itSpeedUpGround_Phys(HSD_GObj* gobj)
{
}

void itSpeedUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itSpeedUpFall_Enter);
}

void itSpeedUpGround_PostColl(HSD_GObj* gobj)
{
}

void itSpeedUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedUpFall_Anim(HSD_GObj* gobj)
{
}

void itSpeedUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itSpeedUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itSpeedUpGround_Enter);
}

void itSpeedUpFall_PostColl(HSD_GObj* gobj)
{
}
