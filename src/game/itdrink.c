#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itDrink_StateTable[] = {
    { -1, { itDrinkSpawn_Anim, itDrinkSpawn_Phys, itDrinkSpawn_Coll, NULL } },
    { 0, { itDrinkGround_Anim, itDrinkGround_Phys, itDrinkGround_Coll, itDrinkGround_PostColl } },
    { 0, { itDrinkFall_Anim, itDrinkFall_Phys, itDrinkFall_Coll, itDrinkFall_PostColl } },
};

ItKindDesc itDrink_KindDesc = {
    itDrink_StateTable, NULL, itDrink_Create, itDrink_CopyAttr, itDrink_ReloadParam, itDrink_Free, itDrinkSpawn_Enter,
};

void itDrink_Create(HSD_GObj* gobj)
{
}

void itDrink_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itDrink_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itDrink_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itDrinkSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itDrinkSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itDrinkGround_Enter(g);
        return;
    }
    itDrinkFall_Enter(g);
}

void itDrinkSpawn_Phys(HSD_GObj* gobj)
{
}

void itDrinkSpawn_Coll(HSD_GObj* gobj)
{
}

void itDrinkGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itDrinkGround_Anim(HSD_GObj* gobj)
{
}

void itDrinkGround_Phys(HSD_GObj* gobj)
{
}

void itDrinkGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itDrinkFall_Enter);
}

void itDrinkGround_PostColl(HSD_GObj* gobj)
{
}

void itDrinkFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itDrinkFall_Anim(HSD_GObj* gobj)
{
}

void itDrinkFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itDrinkFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itDrinkGround_Enter);
}

void itDrinkFall_PostColl(HSD_GObj* gobj)
{
}
