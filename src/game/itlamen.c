#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itLamen_StateTable[] = {
    { -1, { itLamenSpawn_Anim, itLamenSpawn_Phys, itLamenSpawn_Coll, NULL } },
    { 0, { itLamenGround_Anim, itLamenGround_Phys, itLamenGround_Coll, itLamenGround_PostColl } },
    { 0, { itLamenFall_Anim, itLamenFall_Phys, itLamenFall_Coll, itLamenFall_PostColl } },
};

ItKindDesc itLamen_KindDesc = {
    itLamen_StateTable, NULL, itLamen_Create, itLamen_CopyAttr, itLamen_ReloadParam, itLamen_Free, itLamenSpawn_Enter,
};

void itLamen_Create(HSD_GObj* gobj)
{
}

void itLamen_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itLamen_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itLamen_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itLamenSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itLamenSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itLamenGround_Enter(g);
        return;
    }
    itLamenFall_Enter(g);
}

void itLamenSpawn_Phys(HSD_GObj* gobj)
{
}

void itLamenSpawn_Coll(HSD_GObj* gobj)
{
}

void itLamenGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itLamenGround_Anim(HSD_GObj* gobj)
{
}

void itLamenGround_Phys(HSD_GObj* gobj)
{
}

void itLamenGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itLamenFall_Enter);
}

void itLamenGround_PostColl(HSD_GObj* gobj)
{
}

void itLamenFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itLamenFall_Anim(HSD_GObj* gobj)
{
}

void itLamenFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itLamenFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itLamenGround_Enter);
}

void itLamenFall_PostColl(HSD_GObj* gobj)
{
}
