#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itHanabi_StateTable[] = {
    { -1, { itHanabiSpawn_Anim, itHanabiSpawn_Phys, itHanabiSpawn_Coll, NULL } },
    { 0, { itHanabiGround_Anim, itHanabiGround_Phys, itHanabiGround_Coll, itHanabiGround_PostColl } },
    { 0, { itHanabiFall_Anim, itHanabiFall_Phys, itHanabiFall_Coll, itHanabiFall_PostColl } },
};

ItKindDesc itHanabi_KindDesc = {
    itHanabi_StateTable, NULL, itHanabi_Create, itHanabi_CopyAttr, itHanabi_ReloadParam, itHanabi_Free, itHanabiSpawn_Enter,
};

void itHanabi_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itHanabi_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itHanabi_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itHanabi_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itHanabiSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itHanabiSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itHanabiGround_Enter(g);
        return;
    }
    itHanabiFall_Enter(g);
}

void itHanabiSpawn_Phys(HSD_GObj* gobj)
{
}

void itHanabiSpawn_Coll(HSD_GObj* gobj)
{
}

void itHanabiGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itHanabiGround_Anim(HSD_GObj* gobj)
{
}

void itHanabiGround_Phys(HSD_GObj* gobj)
{
}

void itHanabiGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itHanabiFall_Enter);
}

void itHanabiGround_PostColl(HSD_GObj* gobj)
{
}

void itHanabiFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itHanabiFall_Anim(HSD_GObj* gobj)
{
}

void itHanabiFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itHanabiFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itHanabiGround_Enter);
}

void itHanabiFall_PostColl(HSD_GObj* gobj)
{
}
