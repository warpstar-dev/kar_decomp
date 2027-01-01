#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itWeightUp_StateTable[] = {
    { -1, { itWeightUpSpawn_Anim, itWeightUpSpawn_Phys, itWeightUpSpawn_Coll, NULL } },
    { 0, { itWeightUpGround_Anim, itWeightUpGround_Phys, itWeightUpGround_Coll, itWeightUpGround_PostColl } },
    { 0, { itWeightUpFall_Anim, itWeightUpFall_Phys, itWeightUpFall_Coll, itWeightUpFall_PostColl } },
};

ItKindDesc itWeightUp_KindDesc = {
    itWeightUp_StateTable, NULL, itWeightUp_Create, itWeightUp_CopyAttr, itWeightUp_ReloadParam, itWeightUp_Free, itWeightUpSpawn_Enter,
};

void itWeightUp_Create(HSD_GObj* g) {
    ItWork* ip = g->user_data;
    if (ip->kind_group == 0x18) {
        Item_SetVanishOnPickup(ip);
    }
}

void itWeightUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itWeightUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itWeightUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itWeightUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itWeightUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itWeightUpGround_Enter(g);
        return;
    }
    itWeightUpFall_Enter(g);
}

void itWeightUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itWeightUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itWeightUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itWeightUpGround_Anim(HSD_GObj* gobj)
{
}

void itWeightUpGround_Phys(HSD_GObj* gobj)
{
}

void itWeightUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itWeightUpFall_Enter);
}

void itWeightUpGround_PostColl(HSD_GObj* gobj)
{
}

void itWeightUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itWeightUpFall_Anim(HSD_GObj* gobj)
{
}

void itWeightUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itWeightUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itWeightUpGround_Enter);
}

void itWeightUpFall_PostColl(HSD_GObj* gobj)
{
}
