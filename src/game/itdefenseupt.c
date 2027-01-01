#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itDefenseUpT_StateTable[] = {
    { -1, { itDefenseUpTSpawn_Anim, itDefenseUpTSpawn_Phys, itDefenseUpTSpawn_Coll, NULL } },
    { 0, { itDefenseUpTGround_Anim, itDefenseUpTGround_Phys, itDefenseUpTGround_Coll, itDefenseUpTGround_PostColl } },
    { 0, { itDefenseUpTFall_Anim, itDefenseUpTFall_Phys, itDefenseUpTFall_Coll, itDefenseUpTFall_PostColl } },
};

ItKindDesc itDefenseUpT_KindDesc = {
    itDefenseUpT_StateTable, NULL, itDefenseUpT_Create, itDefenseUpT_CopyAttr, itDefenseUpT_ReloadParam, itDefenseUpT_Free, itDefenseUpTSpawn_Enter,
};

void itDefenseUpT_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itDefenseUpT_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itDefenseUpT_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itDefenseUpT_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itDefenseUpTSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itDefenseUpTSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itDefenseUpTGround_Enter(g);
        return;
    }
    itDefenseUpTFall_Enter(g);
}

void itDefenseUpTSpawn_Phys(HSD_GObj* gobj)
{
}

void itDefenseUpTSpawn_Coll(HSD_GObj* gobj)
{
}

void itDefenseUpTGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itDefenseUpTGround_Anim(HSD_GObj* gobj)
{
}

void itDefenseUpTGround_Phys(HSD_GObj* gobj)
{
}

void itDefenseUpTGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itDefenseUpTFall_Enter);
}

void itDefenseUpTGround_PostColl(HSD_GObj* gobj)
{
}

void itDefenseUpTFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itDefenseUpTFall_Anim(HSD_GObj* gobj)
{
}

void itDefenseUpTFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itDefenseUpTFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itDefenseUpTGround_Enter);
}

void itDefenseUpTFall_PostColl(HSD_GObj* gobj)
{
}
