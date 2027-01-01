#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itGorusenbon_StateTable[] = {
    { -1, { itGorusenbonSpawn_Anim, itGorusenbonSpawn_Phys, itGorusenbonSpawn_Coll, NULL } },
    { 0, { itGorusenbonGround_Anim, itGorusenbonGround_Phys, itGorusenbonGround_Coll, itGorusenbonGround_PostColl } },
    { 0, { itGorusenbonFall_Anim, itGorusenbonFall_Phys, itGorusenbonFall_Coll, itGorusenbonFall_PostColl } },
};

ItKindDesc itGorusenbon_KindDesc = {
    itGorusenbon_StateTable, NULL, itGorusenbon_Create, itGorusenbon_CopyAttr, itGorusenbon_ReloadParam, itGorusenbon_Free, itGorusenbonSpawn_Enter,
};

void itGorusenbon_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itGorusenbon_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itGorusenbon_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itGorusenbon_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itGorusenbonSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itGorusenbonSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itGorusenbonGround_Enter(g);
        return;
    }
    itGorusenbonFall_Enter(g);
}

void itGorusenbonSpawn_Phys(HSD_GObj* gobj)
{
}

void itGorusenbonSpawn_Coll(HSD_GObj* gobj)
{
}

void itGorusenbonGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itGorusenbonGround_Anim(HSD_GObj* gobj)
{
}

void itGorusenbonGround_Phys(HSD_GObj* gobj)
{
}

void itGorusenbonGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itGorusenbonFall_Enter);
}

void itGorusenbonGround_PostColl(HSD_GObj* gobj)
{
}

void itGorusenbonFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itGorusenbonFall_Anim(HSD_GObj* gobj)
{
}

void itGorusenbonFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itGorusenbonFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itGorusenbonGround_Enter);
}

void itGorusenbonFall_PostColl(HSD_GObj* gobj)
{
}
