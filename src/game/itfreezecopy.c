#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itFreezeCopy_StateTable[] = {
    { -1, { itFreezeCopySpawn_Anim, itFreezeCopySpawn_Phys, itFreezeCopySpawn_Coll, NULL } },
    { 0, { itFreezeCopyGround_Anim, itFreezeCopyGround_Phys, itFreezeCopyGround_Coll, itFreezeCopyGround_PostColl } },
    { 0, { itFreezeCopyFall_Anim, itFreezeCopyFall_Phys, itFreezeCopyFall_Coll, itFreezeCopyFall_PostColl } },
};

ItKindDesc itFreezeCopy_KindDesc = {
    itFreezeCopy_StateTable, NULL, itFreezeCopy_Create, itFreezeCopy_CopyAttr, itFreezeCopy_ReloadParam, itFreezeCopy_Free, itFreezeCopySpawn_Enter,
};

void itFreezeCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itFreezeCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itFreezeCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itFreezeCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itFreezeCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itFreezeCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itFreezeCopyGround_Enter(g);
        return;
    }
    itFreezeCopyFall_Enter(g);
}

void itFreezeCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itFreezeCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itFreezeCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itFreezeCopyGround_Anim(HSD_GObj* gobj)
{
}

void itFreezeCopyGround_Phys(HSD_GObj* gobj)
{
}

void itFreezeCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itFreezeCopyFall_Enter);
}

void itFreezeCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itFreezeCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itFreezeCopyFall_Anim(HSD_GObj* gobj)
{
}

void itFreezeCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itFreezeCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itFreezeCopyGround_Enter);
}

void itFreezeCopyFall_PostColl(HSD_GObj* gobj)
{
}
