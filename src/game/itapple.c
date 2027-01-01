#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itApple_StateTable[] = {
    { -1, { itAppleSpawn_Anim, itAppleSpawn_Phys, itAppleSpawn_Coll, NULL } },
    { 0, { itAppleGround_Anim, itAppleGround_Phys, itAppleGround_Coll, itAppleGround_PostColl } },
    { 0, { itAppleFall_Anim, itAppleFall_Phys, itAppleFall_Coll, itAppleFall_PostColl } },
};

ItKindDesc itApple_KindDesc = {
    itApple_StateTable, NULL, itApple_Create, itApple_CopyAttr, itApple_ReloadParam, itApple_Free, itAppleSpawn_Enter,
};

void itApple_Create(HSD_GObj* gobj)
{
}

void itApple_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itApple_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itApple_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itAppleSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itAppleSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itAppleGround_Enter(g);
        return;
    }
    itAppleFall_Enter(g);
}

void itAppleSpawn_Phys(HSD_GObj* gobj)
{
}

void itAppleSpawn_Coll(HSD_GObj* gobj)
{
}

void itAppleGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itAppleGround_Anim(HSD_GObj* gobj)
{
}

void itAppleGround_Phys(HSD_GObj* gobj)
{
}

void itAppleGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itAppleFall_Enter);
}

void itAppleGround_PostColl(HSD_GObj* gobj)
{
}

void itAppleFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itAppleFall_Anim(HSD_GObj* gobj)
{
}

void itAppleFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itAppleFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itAppleGround_Enter);
}

void itAppleFall_PostColl(HSD_GObj* gobj)
{
}
