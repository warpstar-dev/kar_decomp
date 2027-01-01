#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itAttackDown_StateTable[] = {
    { -1, { itAttackDownSpawn_Anim, itAttackDownSpawn_Phys, itAttackDownSpawn_Coll, NULL } },
    { 0, { itAttackDownGround_Anim, itAttackDownGround_Phys, itAttackDownGround_Coll, itAttackDownGround_PostColl } },
    { 0, { itAttackDownFall_Anim, itAttackDownFall_Phys, itAttackDownFall_Coll, itAttackDownFall_PostColl } },
};

ItKindDesc itAttackDown_KindDesc = {
    itAttackDown_StateTable, NULL, itAttackDown_Create, itAttackDown_CopyAttr, itAttackDown_ReloadParam, itAttackDown_Free, itAttackDownSpawn_Enter,
};

void itAttackDown_Create(HSD_GObj* gobj)
{
}

void itAttackDown_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itAttackDown_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itAttackDown_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itAttackDownSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itAttackDownSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itAttackDownGround_Enter(g);
        return;
    }
    itAttackDownFall_Enter(g);
}

void itAttackDownSpawn_Phys(HSD_GObj* gobj)
{
}

void itAttackDownSpawn_Coll(HSD_GObj* gobj)
{
}

void itAttackDownGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itAttackDownGround_Anim(HSD_GObj* gobj)
{
}

void itAttackDownGround_Phys(HSD_GObj* gobj)
{
}

void itAttackDownGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itAttackDownFall_Enter);
}

void itAttackDownGround_PostColl(HSD_GObj* gobj)
{
}

void itAttackDownFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itAttackDownFall_Anim(HSD_GObj* gobj)
{
}

void itAttackDownFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itAttackDownFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itAttackDownGround_Enter);
}

void itAttackDownFall_PostColl(HSD_GObj* gobj)
{
}
