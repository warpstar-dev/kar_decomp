#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itAttackUp_StateTable[] = {
    { -1, { itAttackUpSpawn_Anim, itAttackUpSpawn_Phys, itAttackUpSpawn_Coll, NULL } },
    { 0, { itAttackUpGround_Anim, itAttackUpGround_Phys, itAttackUpGround_Coll, itAttackUpGround_PostColl } },
    { 0, { itAttackUpFall_Anim, itAttackUpFall_Phys, itAttackUpFall_Coll, itAttackUpFall_PostColl } },
};

ItKindDesc itAttackUp_KindDesc = {
    itAttackUp_StateTable, NULL, itAttackUp_Create, itAttackUp_CopyAttr, itAttackUp_ReloadParam, itAttackUp_Free, itAttackUpSpawn_Enter,
};

void itAttackUp_Create(HSD_GObj* g) {
    ItWork* ip = g->user_data;
    if (ip->kind_group == 0x18) {
        Item_SetVanishOnPickup(ip);
    }
}

void itAttackUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itAttackUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itAttackUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itAttackUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itAttackUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itAttackUpGround_Enter(g);
        return;
    }
    itAttackUpFall_Enter(g);
}

void itAttackUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itAttackUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itAttackUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itAttackUpGround_Anim(HSD_GObj* gobj)
{
}

void itAttackUpGround_Phys(HSD_GObj* gobj)
{
}

void itAttackUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itAttackUpFall_Enter);
}

void itAttackUpGround_PostColl(HSD_GObj* gobj)
{
}

void itAttackUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itAttackUpFall_Anim(HSD_GObj* gobj)
{
}

void itAttackUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itAttackUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itAttackUpGround_Enter);
}

void itAttackUpFall_PostColl(HSD_GObj* gobj)
{
}
