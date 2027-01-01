#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itWingCopy_StateTable[] = {
    { -1, { itWingCopySpawn_Anim, itWingCopySpawn_Phys, itWingCopySpawn_Coll, NULL } },
    { 0, { itWingCopyGround_Anim, itWingCopyGround_Phys, itWingCopyGround_Coll, itWingCopyGround_PostColl } },
    { 0, { itWingCopyFall_Anim, itWingCopyFall_Phys, itWingCopyFall_Coll, itWingCopyFall_PostColl } },
};

ItKindDesc itWingCopy_KindDesc = {
    itWingCopy_StateTable, NULL, itWingCopy_Create, itWingCopy_CopyAttr, itWingCopy_ReloadParam, itWingCopy_Free, itWingCopySpawn_Enter,
};

void itWingCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itWingCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itWingCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itWingCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itWingCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itWingCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itWingCopyGround_Enter(g);
        return;
    }
    itWingCopyFall_Enter(g);
}

void itWingCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itWingCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itWingCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itWingCopyGround_Anim(HSD_GObj* gobj)
{
}

void itWingCopyGround_Phys(HSD_GObj* gobj)
{
}

void itWingCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itWingCopyFall_Enter);
}

void itWingCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itWingCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itWingCopyFall_Anim(HSD_GObj* gobj)
{
}

void itWingCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itWingCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itWingCopyGround_Enter);
}

void itWingCopyFall_PostColl(HSD_GObj* gobj)
{
}
