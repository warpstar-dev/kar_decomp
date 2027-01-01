#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itTornadoCopy_StateTable[] = {
    { -1, { itTornadoCopySpawn_Anim, itTornadoCopySpawn_Phys, itTornadoCopySpawn_Coll, NULL } },
    { 0, { itTornadoCopyGround_Anim, itTornadoCopyGround_Phys, itTornadoCopyGround_Coll, itTornadoCopyGround_PostColl } },
    { 0, { itTornadoCopyFall_Anim, itTornadoCopyFall_Phys, itTornadoCopyFall_Coll, itTornadoCopyFall_PostColl } },
};

ItKindDesc itTornadoCopy_KindDesc = {
    itTornadoCopy_StateTable, NULL, itTornadoCopy_Create, itTornadoCopy_CopyAttr, itTornadoCopy_ReloadParam, itTornadoCopy_Free, itTornadoCopySpawn_Enter,
};

void itTornadoCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itTornadoCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTornadoCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTornadoCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itTornadoCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itTornadoCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itTornadoCopyGround_Enter(g);
        return;
    }
    itTornadoCopyFall_Enter(g);
}

void itTornadoCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itTornadoCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itTornadoCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itTornadoCopyGround_Anim(HSD_GObj* gobj)
{
}

void itTornadoCopyGround_Phys(HSD_GObj* gobj)
{
}

void itTornadoCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itTornadoCopyFall_Enter);
}

void itTornadoCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itTornadoCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itTornadoCopyFall_Anim(HSD_GObj* gobj)
{
}

void itTornadoCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itTornadoCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itTornadoCopyGround_Enter);
}

void itTornadoCopyFall_PostColl(HSD_GObj* gobj)
{
}
