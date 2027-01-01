#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"
#include "game/itmap.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itHydraParts_StateTable[] = {
    { -1, { itHydraPartsSpawn_Anim, itHydraPartsSpawn_Phys, itHydraPartsSpawn_Coll, NULL } },
    { 0, { itHydraPartsGround_Anim, itHydraPartsGround_Phys, itHydraPartsGround_Coll, itHydraPartsGround_PostColl } },
    { 0, { itHydraPartsFall_Anim, itHydraPartsFall_Phys, itHydraPartsFall_Coll, itHydraPartsFall_PostColl } },
};

ItKindDesc itHydraParts_KindDesc = {
    itHydraParts_StateTable, NULL, itHydraParts_Create, itHydraParts_CopyAttr, itHydraParts_ReloadParam, itHydraParts_Free, itHydraPartsSpawn_Enter,
};

void itHydraParts_Create(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_SetVanishOnPickup(p);
    Item_SetDespawnPauseFlag(p);
    itSetBounceStraight(p);
}

void itHydraParts_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itHydraParts_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itHydraParts_Free(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itClearLegendaryPiece(p->kind);
    itReleaseCitySpawn(g);
}

void itHydraPartsSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itHydraPartsSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itHydraPartsGround_Enter(g);
        return;
    }
    itHydraPartsFall_Enter(g);
}

void itHydraPartsSpawn_Phys(HSD_GObj* gobj)
{
}

void itHydraPartsSpawn_Coll(HSD_GObj* gobj)
{
}

void itHydraPartsGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itHydraParts_Land(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 8, 0.0f, 1.0f, 0.0f);
}

void itHydraPartsGround_Anim(HSD_GObj* gobj)
{
}

void itHydraPartsGround_Phys(HSD_GObj* gobj)
{
}

void itHydraPartsGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itHydraPartsFall_Enter);
}

void itHydraPartsGround_PostColl(HSD_GObj* gobj)
{
}

void itHydraPartsFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itHydraPartsFall_Anim(HSD_GObj* gobj)
{
}

void itHydraPartsFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itHydraPartsFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itHydraParts_Land);
}

void itHydraPartsFall_PostColl(HSD_GObj* gobj)
{
}
