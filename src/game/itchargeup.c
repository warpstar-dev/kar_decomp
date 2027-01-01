#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itChargeUp_StateTable[] = {
    { -1, { itChargeUpSpawn_Anim, itChargeUpSpawn_Phys, itChargeUpSpawn_Coll, NULL } },
    { 0, { itChargeUpGround_Anim, itChargeUpGround_Phys, itChargeUpGround_Coll, itChargeUpGround_PostColl } },
    { 0, { itChargeUpFall_Anim, itChargeUpFall_Phys, itChargeUpFall_Coll, itChargeUpFall_PostColl } },
};

ItKindDesc itChargeUp_KindDesc = {
    itChargeUp_StateTable, NULL, itChargeUp_Create, itChargeUp_CopyAttr, itChargeUp_ReloadParam, itChargeUp_Free, itChargeUpSpawn_Enter,
};

void itChargeUp_Create(HSD_GObj* g) {
    ItWork* ip = g->user_data;
    if (ip->kind_group == 0x18) {
        Item_SetVanishOnPickup(ip);
    }
}

void itChargeUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itChargeUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itChargeUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itChargeUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itChargeUpGround_Enter(g);
        return;
    }
    itChargeUpFall_Enter(g);
}

void itChargeUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itChargeUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itChargeUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeUpGround_Anim(HSD_GObj* gobj)
{
}

void itChargeUpGround_Phys(HSD_GObj* gobj)
{
}

void itChargeUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itChargeUpFall_Enter);
}

void itChargeUpGround_PostColl(HSD_GObj* gobj)
{
}

void itChargeUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeUpFall_Anim(HSD_GObj* gobj)
{
}

void itChargeUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itChargeUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itChargeUpGround_Enter);
}

void itChargeUpFall_PostColl(HSD_GObj* gobj)
{
}
