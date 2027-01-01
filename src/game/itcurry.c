#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itCurry_StateTable[] = {
    { -1, { itCurrySpawn_Anim, itCurrySpawn_Phys, itCurrySpawn_Coll, NULL } },
    { 0, { itCurryGround_Anim, itCurryGround_Phys, itCurryGround_Coll, itCurryGround_PostColl } },
    { 0, { itCurryFall_Anim, itCurryFall_Phys, itCurryFall_Coll, itCurryFall_PostColl } },
};

ItKindDesc itCurry_KindDesc = {
    itCurry_StateTable, NULL, itCurry_Create, itCurry_CopyAttr, itCurry_ReloadParam, itCurry_Free, itCurrySpawn_Enter,
};

void itCurry_Create(HSD_GObj* gobj)
{
}

void itCurry_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itCurry_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itCurry_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itCurrySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itCurrySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itCurryGround_Enter(g);
        return;
    }
    itCurryFall_Enter(g);
}

void itCurrySpawn_Phys(HSD_GObj* gobj)
{
}

void itCurrySpawn_Coll(HSD_GObj* gobj)
{
}

void itCurryGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itCurryGround_Anim(HSD_GObj* gobj)
{
}

void itCurryGround_Phys(HSD_GObj* gobj)
{
}

void itCurryGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itCurryFall_Enter);
}

void itCurryGround_PostColl(HSD_GObj* gobj)
{
}

void itCurryFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itCurryFall_Anim(HSD_GObj* gobj)
{
}

void itCurryFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itCurryFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itCurryGround_Enter);
}

void itCurryFall_PostColl(HSD_GObj* gobj)
{
}
