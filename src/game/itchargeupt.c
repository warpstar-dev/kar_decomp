#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itChargeUpT_StateTable[] = {
    { -1, { itChargeUpTSpawn_Anim, itChargeUpTSpawn_Phys, itChargeUpTSpawn_Coll, NULL } },
    { 0, { itChargeUpTGround_Anim, itChargeUpTGround_Phys, itChargeUpTGround_Coll, itChargeUpTGround_PostColl } },
    { 0, { itChargeUpTFall_Anim, itChargeUpTFall_Phys, itChargeUpTFall_Coll, itChargeUpTFall_PostColl } },
};

ItKindDesc itChargeUpT_KindDesc = {
    itChargeUpT_StateTable, NULL, itChargeUpT_Create, itChargeUpT_CopyAttr, itChargeUpT_ReloadParam, itChargeUpT_Free, itChargeUpTSpawn_Enter,
};

void itChargeUpT_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itChargeUpT_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itChargeUpT_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itChargeUpT_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itChargeUpTSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeUpTSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itChargeUpTGround_Enter(g);
        return;
    }
    itChargeUpTFall_Enter(g);
}

void itChargeUpTSpawn_Phys(HSD_GObj* gobj)
{
}

void itChargeUpTSpawn_Coll(HSD_GObj* gobj)
{
}

void itChargeUpTGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeUpTGround_Anim(HSD_GObj* gobj)
{
}

void itChargeUpTGround_Phys(HSD_GObj* gobj)
{
}

void itChargeUpTGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itChargeUpTFall_Enter);
}

void itChargeUpTGround_PostColl(HSD_GObj* gobj)
{
}

void itChargeUpTFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeUpTFall_Anim(HSD_GObj* gobj)
{
}

void itChargeUpTFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itChargeUpTFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itChargeUpTGround_Enter);
}

void itChargeUpTFall_PostColl(HSD_GObj* gobj)
{
}
