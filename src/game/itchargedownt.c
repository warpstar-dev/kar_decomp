#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itChargeDownT_StateTable[] = {
    { -1, { itChargeDownTSpawn_Anim, itChargeDownTSpawn_Phys, itChargeDownTSpawn_Coll, NULL } },
    { 0, { itChargeDownTGround_Anim, itChargeDownTGround_Phys, itChargeDownTGround_Coll, itChargeDownTGround_PostColl } },
    { 0, { itChargeDownTFall_Anim, itChargeDownTFall_Phys, itChargeDownTFall_Coll, itChargeDownTFall_PostColl } },
};

ItKindDesc itChargeDownT_KindDesc = {
    itChargeDownT_StateTable, NULL, itChargeDownT_Create, itChargeDownT_CopyAttr, itChargeDownT_ReloadParam, itChargeDownT_Free, itChargeDownTSpawn_Enter,
};

void itChargeDownT_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itChargeDownT_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itChargeDownT_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itChargeDownT_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itChargeDownTSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeDownTSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itChargeDownTGround_Enter(g);
        return;
    }
    itChargeDownTFall_Enter(g);
}

void itChargeDownTSpawn_Phys(HSD_GObj* gobj)
{
}

void itChargeDownTSpawn_Coll(HSD_GObj* gobj)
{
}

void itChargeDownTGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeDownTGround_Anim(HSD_GObj* gobj)
{
}

void itChargeDownTGround_Phys(HSD_GObj* gobj)
{
}

void itChargeDownTGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itChargeDownTFall_Enter);
}

void itChargeDownTGround_PostColl(HSD_GObj* gobj)
{
}

void itChargeDownTFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeDownTFall_Anim(HSD_GObj* gobj)
{
}

void itChargeDownTFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itChargeDownTFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itChargeDownTGround_Enter);
}

void itChargeDownTFall_PostColl(HSD_GObj* gobj)
{
}
