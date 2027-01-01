#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itBombCopy_StateTable[] = {
    { -1, { itBombCopySpawn_Anim, itBombCopySpawn_Phys, itBombCopySpawn_Coll, NULL } },
    { 0, { itBombCopyGround_Anim, itBombCopyGround_Phys, itBombCopyGround_Coll, itBombCopyGround_PostColl } },
    { 0, { itBombCopyFall_Anim, itBombCopyFall_Phys, itBombCopyFall_Coll, itBombCopyFall_PostColl } },
};

ItKindDesc itBombCopy_KindDesc = {
    itBombCopy_StateTable, NULL, itBombCopy_Create, itBombCopy_CopyAttr, itBombCopy_ReloadParam, itBombCopy_Free, itBombCopySpawn_Enter,
};

void itBombCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itBombCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itBombCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itBombCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itBombCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itBombCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itBombCopyGround_Enter(g);
        return;
    }
    itBombCopyFall_Enter(g);
}

void itBombCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itBombCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itBombCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itBombCopyGround_Anim(HSD_GObj* gobj)
{
}

void itBombCopyGround_Phys(HSD_GObj* gobj)
{
}

void itBombCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itBombCopyFall_Enter);
}

void itBombCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itBombCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itBombCopyFall_Anim(HSD_GObj* gobj)
{
}

void itBombCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itBombCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itBombCopyGround_Enter);
}

void itBombCopyFall_PostColl(HSD_GObj* gobj)
{
}
