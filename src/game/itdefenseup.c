#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itDefenseUp_StateTable[] = {
    { -1, { itDefenseUpSpawn_Anim, itDefenseUpSpawn_Phys, itDefenseUpSpawn_Coll, NULL } },
    { 0, { itDefenseUpGround_Anim, itDefenseUpGround_Phys, itDefenseUpGround_Coll, itDefenseUpGround_PostColl } },
    { 0, { itDefenseUpFall_Anim, itDefenseUpFall_Phys, itDefenseUpFall_Coll, itDefenseUpFall_PostColl } },
};

ItKindDesc itDefenseUp_KindDesc = {
    itDefenseUp_StateTable, NULL, itDefenseUp_Create, itDefenseUp_CopyAttr, itDefenseUp_ReloadParam, itDefenseUp_Free, itDefenseUpSpawn_Enter,
};

void itDefenseUp_Create(HSD_GObj* g) {
    ItWork* ip = g->user_data;
    if (ip->kind_group == 0x18) {
        Item_SetVanishOnPickup(ip);
    }
}

void itDefenseUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itDefenseUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itDefenseUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itDefenseUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itDefenseUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itDefenseUpGround_Enter(g);
        return;
    }
    itDefenseUpFall_Enter(g);
}

void itDefenseUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itDefenseUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itDefenseUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itDefenseUpGround_Anim(HSD_GObj* gobj)
{
}

void itDefenseUpGround_Phys(HSD_GObj* gobj)
{
}

void itDefenseUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itDefenseUpFall_Enter);
}

void itDefenseUpGround_PostColl(HSD_GObj* gobj)
{
}

void itDefenseUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itDefenseUpFall_Anim(HSD_GObj* gobj)
{
}

void itDefenseUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itDefenseUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itDefenseUpGround_Enter);
}

void itDefenseUpFall_PostColl(HSD_GObj* gobj)
{
}
