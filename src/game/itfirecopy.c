#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itFireCopy_StateTable[] = {
    { -1, { itFireCopySpawn_Anim, itFireCopySpawn_Phys, itFireCopySpawn_Coll, NULL } },
    { 0, { itFireCopyGround_Anim, itFireCopyGround_Phys, itFireCopyGround_Coll, itFireCopyGround_PostColl } },
    { 0, { itFireCopyFall_Anim, itFireCopyFall_Phys, itFireCopyFall_Coll, itFireCopyFall_PostColl } },
};

ItKindDesc itFireCopy_KindDesc = {
    itFireCopy_StateTable, NULL, itFireCopy_Create, itFireCopy_CopyAttr, itFireCopy_ReloadParam, itFireCopy_Free, itFireCopySpawn_Enter,
};

void itFireCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itFireCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itFireCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itFireCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itFireCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itFireCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itFireCopyGround_Enter(g);
        return;
    }
    itFireCopyFall_Enter(g);
}

void itFireCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itFireCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itFireCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itFireCopyGround_Anim(HSD_GObj* gobj)
{
}

void itFireCopyGround_Phys(HSD_GObj* gobj)
{
}

void itFireCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itFireCopyFall_Enter);
}

void itFireCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itFireCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itFireCopyFall_Anim(HSD_GObj* gobj)
{
}

void itFireCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itFireCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itFireCopyGround_Enter);
}

void itFireCopyFall_PostColl(HSD_GObj* gobj)
{
}
