#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itTomato_StateTable[] = {
    { -1, { itTomatoSpawn_Anim, itTomatoSpawn_Phys, itTomatoSpawn_Coll, NULL } },
    { 0, { itTomatoGround_Anim, itTomatoGround_Phys, itTomatoGround_Coll, itTomatoGround_PostColl } },
    { 0, { itTomatoFall_Anim, itTomatoFall_Phys, itTomatoFall_Coll, itTomatoFall_PostColl } },
};

ItKindDesc itTomato_KindDesc = {
    itTomato_StateTable, NULL, itTomato_Create, itTomato_CopyAttr, itTomato_ReloadParam, itTomato_Free, itTomatoSpawn_Enter,
};

void itTomato_Create(HSD_GObj* gobj)
{
}

void itTomato_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTomato_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTomato_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itTomatoSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itTomatoSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itTomatoGround_Enter(g);
        return;
    }
    itTomatoFall_Enter(g);
}

void itTomatoSpawn_Phys(HSD_GObj* gobj)
{
}

void itTomatoSpawn_Coll(HSD_GObj* gobj)
{
}

void itTomatoGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itTomatoGround_Anim(HSD_GObj* gobj)
{
}

void itTomatoGround_Phys(HSD_GObj* gobj)
{
}

void itTomatoGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itTomatoFall_Enter);
}

void itTomatoGround_PostColl(HSD_GObj* gobj)
{
}

void itTomatoFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itTomatoFall_Anim(HSD_GObj* gobj)
{
}

void itTomatoFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itTomatoFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itTomatoGround_Enter);
}

void itTomatoFall_PostColl(HSD_GObj* gobj)
{
}
