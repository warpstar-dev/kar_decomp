#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"
#include "game/itmap.h"

static void itDragoonParts_Create(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_SetVanishOnPickup(p);
    Item_SetDespawnPauseFlag(p);
    itSetBounceStraight(p);
}

static void itDragoonParts_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

static void itDragoonParts_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

static void itDragoonParts_Free(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itClearLegendaryPiece(p->kind);
    itReleaseCitySpawn(g);
}

void itDragoonPartsSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itDragoonPartsGround_Enter(HSD_GObj* g);

void itDragoonPartsSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itDragoonPartsGround_Enter(g);
        return;
    }
    itDragoonPartsFall_Enter(g);
}

void itDragoonPartsSpawn_Phys(HSD_GObj* gobj)
{
}

void itDragoonPartsSpawn_Coll(HSD_GObj* gobj)
{
}

void itDragoonPartsGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itDragoonParts_Land(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 8, 0.0f, 1.0f, 0.0f);
}

void itDragoonPartsGround_Anim(HSD_GObj* gobj)
{
}

void itDragoonPartsGround_Phys(HSD_GObj* gobj)
{
}

void itDragoonPartsGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itDragoonPartsFall_Enter);
}

void itDragoonPartsGround_PostColl(HSD_GObj* gobj)
{
}

void itDragoonPartsFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itDragoonPartsFall_Anim(HSD_GObj* gobj)
{
}

void itDragoonPartsFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itDragoonPartsFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itDragoonParts_Land);
}

void itDragoonPartsFall_PostColl(HSD_GObj* gobj)
{
}

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itDragoonParts_StateTable[] = {
    { -1, { itDragoonPartsSpawn_Anim, itDragoonPartsSpawn_Phys, itDragoonPartsSpawn_Coll, NULL } },
    { 0, { itDragoonPartsGround_Anim, itDragoonPartsGround_Phys, itDragoonPartsGround_Coll, itDragoonPartsGround_PostColl } },
    { 0, { itDragoonPartsFall_Anim, itDragoonPartsFall_Phys, itDragoonPartsFall_Coll, itDragoonPartsFall_PostColl } },
};

ItKindDesc itDragoonParts_KindDesc = {
    itDragoonParts_StateTable, NULL, itDragoonParts_Create, itDragoonParts_CopyAttr, itDragoonParts_ReloadParam, itDragoonParts_Free, itDragoonPartsSpawn_Enter,
};
