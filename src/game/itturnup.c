#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itTurnUp_StateTable[] = {
    { -1, { itTurnUpSpawn_Anim, itTurnUpSpawn_Phys, itTurnUpSpawn_Coll, NULL } },
    { 0, { itTurnUpGround_Anim, itTurnUpGround_Phys, itTurnUpGround_Coll, itTurnUpGround_PostColl } },
    { 0, { itTurnUpFall_Anim, itTurnUpFall_Phys, itTurnUpFall_Coll, itTurnUpFall_PostColl } },
};

ItKindDesc itTurnUp_KindDesc = {
    itTurnUp_StateTable, NULL, itTurnUp_Create, itTurnUp_CopyAttr, itTurnUp_ReloadParam, itTurnUp_Free, itTurnUpSpawn_Enter,
};

void itTurnUp_Create(HSD_GObj* g) {
    ItWork* ip = g->user_data;
    if (ip->kind_group == 0x18) {
        Item_SetVanishOnPickup(ip);
    }
}

void itTurnUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTurnUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTurnUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itTurnUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itTurnUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itTurnUpGround_Enter(g);
        return;
    }
    itTurnUpFall_Enter(g);
}

void itTurnUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itTurnUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itTurnUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itTurnUpGround_Anim(HSD_GObj* gobj)
{
}

void itTurnUpGround_Phys(HSD_GObj* gobj)
{
}

void itTurnUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itTurnUpFall_Enter);
}

void itTurnUpGround_PostColl(HSD_GObj* gobj)
{
}

void itTurnUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itTurnUpFall_Anim(HSD_GObj* gobj)
{
}

void itTurnUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itTurnUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itTurnUpGround_Enter);
}

void itTurnUpFall_PostColl(HSD_GObj* gobj)
{
}
