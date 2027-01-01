#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itNeedleCopy_StateTable[] = {
    { -1, { itNeedleCopySpawn_Anim, itNeedleCopySpawn_Phys, itNeedleCopySpawn_Coll, NULL } },
    { 0, { itNeedleCopyGround_Anim, itNeedleCopyGround_Phys, itNeedleCopyGround_Coll, itNeedleCopyGround_PostColl } },
    { 0, { itNeedleCopyFall_Anim, itNeedleCopyFall_Phys, itNeedleCopyFall_Coll, itNeedleCopyFall_PostColl } },
};

ItKindDesc itNeedleCopy_KindDesc = {
    itNeedleCopy_StateTable, NULL, itNeedleCopy_Create, itNeedleCopy_CopyAttr, itNeedleCopy_ReloadParam, itNeedleCopy_Free, itNeedleCopySpawn_Enter,
};

void itNeedleCopy_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itNeedleCopy_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itNeedleCopy_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itNeedleCopy_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itNeedleCopySpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itNeedleCopySpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itNeedleCopyGround_Enter(g);
        return;
    }
    itNeedleCopyFall_Enter(g);
}

void itNeedleCopySpawn_Phys(HSD_GObj* gobj)
{
}

void itNeedleCopySpawn_Coll(HSD_GObj* gobj)
{
}

void itNeedleCopyGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itNeedleCopyGround_Anim(HSD_GObj* gobj)
{
}

void itNeedleCopyGround_Phys(HSD_GObj* gobj)
{
}

void itNeedleCopyGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itNeedleCopyFall_Enter);
}

void itNeedleCopyGround_PostColl(HSD_GObj* gobj)
{
}

void itNeedleCopyFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itNeedleCopyFall_Anim(HSD_GObj* gobj)
{
}

void itNeedleCopyFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itNeedleCopyFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itNeedleCopyGround_Enter);
}

void itNeedleCopyFall_PostColl(HSD_GObj* gobj)
{
}
