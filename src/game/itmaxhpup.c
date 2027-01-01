#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itMaxHpUp_StateTable[] = {
    { -1, { itMaxHpUpSpawn_Anim, itMaxHpUpSpawn_Phys, itMaxHpUpSpawn_Coll, NULL } },
    { 0, { itMaxHpUpGround_Anim, itMaxHpUpGround_Phys, itMaxHpUpGround_Coll, itMaxHpUpGround_PostColl } },
    { 0, { itMaxHpUpFall_Anim, itMaxHpUpFall_Phys, itMaxHpUpFall_Coll, itMaxHpUpFall_PostColl } },
};

ItKindDesc itMaxHpUp_KindDesc = {
    itMaxHpUp_StateTable, NULL, itMaxHpUp_Create, itMaxHpUp_CopyAttr, itMaxHpUp_ReloadParam, itMaxHpUp_Free, itMaxHpUpSpawn_Enter,
};

void itMaxHpUp_Create(HSD_GObj* gobj)
{
}

void itMaxHpUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMaxHpUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMaxHpUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itMaxHpUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itMaxHpUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itMaxHpUpGround_Enter(g);
        return;
    }
    itMaxHpUpFall_Enter(g);
}

void itMaxHpUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itMaxHpUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itMaxHpUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itMaxHpUpGround_Anim(HSD_GObj* gobj)
{
}

void itMaxHpUpGround_Phys(HSD_GObj* gobj)
{
}

void itMaxHpUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itMaxHpUpFall_Enter);
}

void itMaxHpUpGround_PostColl(HSD_GObj* gobj)
{
}

void itMaxHpUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itMaxHpUpFall_Anim(HSD_GObj* gobj)
{
}

void itMaxHpUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itMaxHpUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itMaxHpUpGround_Enter);
}

void itMaxHpUpFall_PostColl(HSD_GObj* gobj)
{
}
