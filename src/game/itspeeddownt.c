#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itSpeedDownT_StateTable[] = {
    { -1, { itSpeedDownTSpawn_Anim, itSpeedDownTSpawn_Phys, itSpeedDownTSpawn_Coll, NULL } },
    { 0, { itSpeedDownTGround_Anim, itSpeedDownTGround_Phys, itSpeedDownTGround_Coll, itSpeedDownTGround_PostColl } },
    { 0, { itSpeedDownTFall_Anim, itSpeedDownTFall_Phys, itSpeedDownTFall_Coll, itSpeedDownTFall_PostColl } },
};

ItKindDesc itSpeedDownT_KindDesc = {
    itSpeedDownT_StateTable, NULL, itSpeedDownT_Create, itSpeedDownT_CopyAttr, itSpeedDownT_ReloadParam, itSpeedDownT_Free, itSpeedDownTSpawn_Enter,
};

void itSpeedDownT_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itSpeedDownT_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSpeedDownT_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSpeedDownT_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itSpeedDownTSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedDownTSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itSpeedDownTGround_Enter(g);
        return;
    }
    itSpeedDownTFall_Enter(g);
}

void itSpeedDownTSpawn_Phys(HSD_GObj* gobj)
{
}

void itSpeedDownTSpawn_Coll(HSD_GObj* gobj)
{
}

void itSpeedDownTGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedDownTGround_Anim(HSD_GObj* gobj)
{
}

void itSpeedDownTGround_Phys(HSD_GObj* gobj)
{
}

void itSpeedDownTGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itSpeedDownTFall_Enter);
}

void itSpeedDownTGround_PostColl(HSD_GObj* gobj)
{
}

void itSpeedDownTFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedDownTFall_Anim(HSD_GObj* gobj)
{
}

void itSpeedDownTFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itSpeedDownTFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itSpeedDownTGround_Enter);
}

void itSpeedDownTFall_PostColl(HSD_GObj* gobj)
{
}
