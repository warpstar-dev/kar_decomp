#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itSwordCopy_StateTable[] = {
    { -1, { itSwordCopySpawn_Anim, itSwordCopySpawn_Phys, itSwordCopySpawn_Coll, NULL } },
    { 0, { itSwordCopyGround_Anim, itSwordCopyGround_Phys, itSwordCopyGround_Coll, itSwordCopyGround_PostColl } },
    { 0, { itSwordCopyFall_Anim, itSwordCopyFall_Phys, itSwordCopyFall_Coll, itSwordCopyFall_PostColl } },
};

ItKindDesc itSwordCopy_KindDesc = {
    itSwordCopy_StateTable, NULL, itSwordCopy_Create, itSwordCopy_CopyAttr, itSwordCopy_ReloadParam, itSwordCopy_Free, itSwordCopySpawn_Enter,
};

void itSwordCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itSwordCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSwordCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSwordCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itSwordCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itSwordCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itSwordCopyGround_Enter(g);
        return;
    }
    itSwordCopyFall_Enter(g);
}

void itSwordCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itSwordCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itSwordCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itSwordCopyGround_Anim(HSD_GObj* gobj)
{
}

void itSwordCopyGround_Phys(HSD_GObj* gobj)
{
}

void itSwordCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itSwordCopyFall_Enter);
}

void itSwordCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itSwordCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itSwordCopyFall_Anim(HSD_GObj* gobj)
{
}

void itSwordCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itSwordCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itSwordCopyGround_Enter);
}

void itSwordCopyFall_PostColl(HSD_GObj* gobj)
{
}
