#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itPlasmaCopy_StateTable[] = {
    { -1, { itPlasmaCopySpawn_Anim, itPlasmaCopySpawn_Phys, itPlasmaCopySpawn_Coll, NULL } },
    { 0, { itPlasmaCopyGround_Anim, itPlasmaCopyGround_Phys, itPlasmaCopyGround_Coll, itPlasmaCopyGround_PostColl } },
    { 0, { itPlasmaCopyFall_Anim, itPlasmaCopyFall_Phys, itPlasmaCopyFall_Coll, itPlasmaCopyFall_PostColl } },
};

ItKindDesc itPlasmaCopy_KindDesc = {
    itPlasmaCopy_StateTable, NULL, itPlasmaCopy_Create, itPlasmaCopy_CopyAttr, itPlasmaCopy_ReloadParam, itPlasmaCopy_Free, itPlasmaCopySpawn_Enter,
};

void itPlasmaCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itPlasmaCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itPlasmaCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itPlasmaCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itPlasmaCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itPlasmaCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itPlasmaCopyGround_Enter(g);
        return;
    }
    itPlasmaCopyFall_Enter(g);
}

void itPlasmaCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itPlasmaCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itPlasmaCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itPlasmaCopyGround_Anim(HSD_GObj* gobj)
{
}

void itPlasmaCopyGround_Phys(HSD_GObj* gobj)
{
}

void itPlasmaCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itPlasmaCopyFall_Enter);
}

void itPlasmaCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itPlasmaCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itPlasmaCopyFall_Anim(HSD_GObj* gobj)
{
}

void itPlasmaCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itPlasmaCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itPlasmaCopyGround_Enter);
}

void itPlasmaCopyFall_PostColl(HSD_GObj* gobj)
{
}
