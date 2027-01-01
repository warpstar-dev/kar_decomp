#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itSpeedUpT_StateTable[] = {
    { -1, { itSpeedUpTSpawn_Anim, itSpeedUpTSpawn_Phys, itSpeedUpTSpawn_Coll, NULL } },
    { 0, { itSpeedUpTGround_Anim, itSpeedUpTGround_Phys, itSpeedUpTGround_Coll, itSpeedUpTGround_PostColl } },
    { 0, { itSpeedUpTFall_Anim, itSpeedUpTFall_Phys, itSpeedUpTFall_Coll, itSpeedUpTFall_PostColl } },
};

ItKindDesc itSpeedUpT_KindDesc = {
    itSpeedUpT_StateTable, NULL, itSpeedUpT_Create, itSpeedUpT_CopyAttr, itSpeedUpT_ReloadParam, itSpeedUpT_Free, itSpeedUpTSpawn_Enter,
};

void itSpeedUpT_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itSpeedUpT_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSpeedUpT_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSpeedUpT_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itSpeedUpTSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedUpTSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itSpeedUpTGround_Enter(g);
        return;
    }
    itSpeedUpTFall_Enter(g);
}

void itSpeedUpTSpawn_Phys(HSD_GObj* gobj)
{
}

void itSpeedUpTSpawn_Coll(HSD_GObj* gobj)
{
}

void itSpeedUpTGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedUpTGround_Anim(HSD_GObj* gobj)
{
}

void itSpeedUpTGround_Phys(HSD_GObj* gobj)
{
}

void itSpeedUpTGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itSpeedUpTFall_Enter);
}

void itSpeedUpTGround_PostColl(HSD_GObj* gobj)
{
}

void itSpeedUpTFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itSpeedUpTFall_Anim(HSD_GObj* gobj)
{
}

void itSpeedUpTFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itSpeedUpTFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itSpeedUpTGround_Enter);
}

void itSpeedUpTFall_PostColl(HSD_GObj* gobj)
{
}
