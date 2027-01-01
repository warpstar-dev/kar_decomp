#include "types.h"
#include "game/itwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itAllUp_StateTable[] = {
    { -1, { itAllUpSpawn_Anim, itAllUpSpawn_Phys, itAllUpSpawn_Coll, NULL } },
    { 0, { itAllUpGround_Anim, itAllUpGround_Phys, itAllUpGround_Coll, itAllUpGround_PostColl } },
    { 0, { itAllUpFall_Anim, itAllUpFall_Phys, itAllUpFall_Coll, itAllUpFall_PostColl } },
};

ItKindDesc itAllUp_KindDesc = {
    itAllUp_StateTable, NULL, itAllUp_Create, itAllUp_CopyAttr, itAllUp_ReloadParam, itAllUp_Free, itAllUpSpawn_Enter,
};

void itAllUp_Create(HSD_GObj* g) {
    Item_SetAttachAnim(g->user_data, 1);
}

void itAllUp_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itAllUp_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itAllUp_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itAllUpSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itAllUpSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itAllUpGround_Enter(g);
        return;
    }
    itAllUpFall_Enter(g);
}

void itAllUpSpawn_Phys(HSD_GObj* gobj)
{
}

void itAllUpSpawn_Coll(HSD_GObj* gobj)
{
}

void itAllUpGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itAllUpGround_Anim(HSD_GObj* gobj)
{
}

void itAllUpGround_Phys(HSD_GObj* gobj)
{
}

void itAllUpGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itAllUpFall_Enter);
}

void itAllUpGround_PostColl(HSD_GObj* gobj)
{
}

void itAllUpFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itAllUpFall_Anim(HSD_GObj* gobj)
{
}

void itAllUpFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itAllUpFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itAllUpGround_Enter);
}

void itAllUpFall_PostColl(HSD_GObj* gobj)
{
}
