#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itAttackUpT_StateTable[] = {
    { -1, { itAttackUpTSpawn_Anim, itAttackUpTSpawn_Phys, itAttackUpTSpawn_Coll, NULL } },
    { 0, { itAttackUpTGround_Anim, itAttackUpTGround_Phys, itAttackUpTGround_Coll, itAttackUpTGround_PostColl } },
    { 0, { itAttackUpTFall_Anim, itAttackUpTFall_Phys, itAttackUpTFall_Coll, itAttackUpTFall_PostColl } },
};

ItKindDesc itAttackUpT_KindDesc = {
    itAttackUpT_StateTable, NULL, itAttackUpT_Create, itAttackUpT_CopyAttr, itAttackUpT_ReloadParam, itAttackUpT_Free, itAttackUpTSpawn_Enter,
};

void itAttackUpT_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itAttackUpT_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itAttackUpT_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itAttackUpT_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itAttackUpTSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itAttackUpTSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itAttackUpTGround_Enter(g);
        return;
    }
    itAttackUpTFall_Enter(g);
}

void itAttackUpTSpawn_Phys(HSD_GObj* gobj)
{
}

void itAttackUpTSpawn_Coll(HSD_GObj* gobj)
{
}

void itAttackUpTGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itAttackUpTGround_Anim(HSD_GObj* gobj)
{
}

void itAttackUpTGround_Phys(HSD_GObj* gobj)
{
}

void itAttackUpTGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itAttackUpTFall_Enter);
}

void itAttackUpTGround_PostColl(HSD_GObj* gobj)
{
}

void itAttackUpTFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itAttackUpTFall_Anim(HSD_GObj* gobj)
{
}

void itAttackUpTFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itAttackUpTFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itAttackUpTGround_Enter);
}

void itAttackUpTFall_PostColl(HSD_GObj* gobj)
{
}
