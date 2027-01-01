#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itSleepCopy_StateTable[] = {
    { -1, { itSleepCopySpawn_Anim, itSleepCopySpawn_Phys, itSleepCopySpawn_Coll, NULL } },
    { 0, { itSleepCopyGround_Anim, itSleepCopyGround_Phys, itSleepCopyGround_Coll, itSleepCopyGround_PostColl } },
    { 0, { itSleepCopyFall_Anim, itSleepCopyFall_Phys, itSleepCopyFall_Coll, itSleepCopyFall_PostColl } },
};

ItKindDesc itSleepCopy_KindDesc = {
    itSleepCopy_StateTable, NULL, itSleepCopy_Create, itSleepCopy_CopyAttr, itSleepCopy_ReloadParam, itSleepCopy_Free, itSleepCopySpawn_Enter,
};

void itSleepCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itSleepCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSleepCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSleepCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itSleepCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itSleepCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itSleepCopyGround_Enter(g);
        return;
    }
    itSleepCopyFall_Enter(g);
}

void itSleepCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itSleepCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itSleepCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itSleepCopyGround_Anim(HSD_GObj* gobj)
{
}

void itSleepCopyGround_Phys(HSD_GObj* gobj)
{
}

void itSleepCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itSleepCopyFall_Enter);
}

void itSleepCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itSleepCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itSleepCopyFall_Anim(HSD_GObj* gobj)
{
}

void itSleepCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itSleepCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itSleepCopyGround_Enter);
}

void itSleepCopyFall_PostColl(HSD_GObj* gobj)
{
}
