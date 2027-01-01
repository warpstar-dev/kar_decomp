#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itWheelCopy_StateTable[] = {
    { -1, { itWheelCopySpawn_Anim, itWheelCopySpawn_Phys, itWheelCopySpawn_Coll, NULL } },
    { 0, { itWheelCopyGround_Anim, itWheelCopyGround_Phys, itWheelCopyGround_Coll, itWheelCopyGround_PostColl } },
    { 0, { itWheelCopyFall_Anim, itWheelCopyFall_Phys, itWheelCopyFall_Coll, itWheelCopyFall_PostColl } },
};

ItKindDesc itWheelCopy_KindDesc = {
    itWheelCopy_StateTable, NULL, itWheelCopy_Create, itWheelCopy_CopyAttr, itWheelCopy_ReloadParam, itWheelCopy_Free, itWheelCopySpawn_Enter,
};

void itWheelCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itWheelCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itWheelCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itWheelCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itWheelCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itWheelCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itWheelCopyGround_Enter(g);
        return;
    }
    itWheelCopyFall_Enter(g);
}

void itWheelCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itWheelCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itWheelCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itWheelCopyGround_Anim(HSD_GObj* gobj)
{
}

void itWheelCopyGround_Phys(HSD_GObj* gobj)
{
}

void itWheelCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itWheelCopyFall_Enter);
}

void itWheelCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itWheelCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itWheelCopyFall_Anim(HSD_GObj* gobj)
{
}

void itWheelCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itWheelCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itWheelCopyGround_Enter);
}

void itWheelCopyFall_PostColl(HSD_GObj* gobj)
{
}
