#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itMikeCopy_StateTable[] = {
    { -1, { itMikeCopySpawn_Anim, itMikeCopySpawn_Phys, itMikeCopySpawn_Coll, NULL } },
    { 0, { itMikeCopyGround_Anim, itMikeCopyGround_Phys, itMikeCopyGround_Coll, itMikeCopyGround_PostColl } },
    { 0, { itMikeCopyFall_Anim, itMikeCopyFall_Phys, itMikeCopyFall_Coll, itMikeCopyFall_PostColl } },
};

ItKindDesc itMikeCopy_KindDesc = {
    itMikeCopy_StateTable, NULL, itMikeCopy_Create, itMikeCopy_CopyAttr, itMikeCopy_ReloadParam, itMikeCopy_Free, itMikeCopySpawn_Enter,
};

void itMikeCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itMikeCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMikeCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMikeCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itMikeCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itMikeCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itMikeCopyGround_Enter(g);
        return;
    }
    itMikeCopyFall_Enter(g);
}

void itMikeCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itMikeCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itMikeCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itMikeCopyGround_Anim(HSD_GObj* gobj)
{
}

void itMikeCopyGround_Phys(HSD_GObj* gobj)
{
}

void itMikeCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itMikeCopyFall_Enter);
}

void itMikeCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itMikeCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itMikeCopyFall_Anim(HSD_GObj* gobj)
{
}

void itMikeCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itMikeCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itMikeCopyGround_Enter);
}

void itMikeCopyFall_PostColl(HSD_GObj* gobj)
{
}
