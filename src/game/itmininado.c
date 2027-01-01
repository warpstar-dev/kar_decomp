#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itMininado_StateTable[] = {
    { -1, { itMininadoSpawn_Anim, itMininadoSpawn_Phys, itMininadoSpawn_Coll, NULL } },
    { 0, { itMininadoGround_Anim, itMininadoGround_Phys, itMininadoGround_Coll, itMininadoGround_PostColl } },
    { 0, { itMininadoFall_Anim, itMininadoFall_Phys, itMininadoFall_Coll, itMininadoFall_PostColl } },
};

ItKindDesc itMininado_KindDesc = {
    itMininado_StateTable, NULL, itMininado_Create, itMininado_CopyAttr, itMininado_ReloadParam, itMininado_Free, itMininadoSpawn_Enter,
};

void itMininado_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itMininado_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMininado_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMininado_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itMininadoSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itMininadoSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itMininadoGround_Enter(g);
        return;
    }
    itMininadoFall_Enter(g);
}

void itMininadoSpawn_Phys(HSD_GObj* gobj)
{
}

void itMininadoSpawn_Coll(HSD_GObj* gobj)
{
}

void itMininadoGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itMininadoGround_Anim(HSD_GObj* gobj)
{
}

void itMininadoGround_Phys(HSD_GObj* gobj)
{
}

void itMininadoGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itMininadoFall_Enter);
}

void itMininadoGround_PostColl(HSD_GObj* gobj)
{
}

void itMininadoFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itMininadoFall_Anim(HSD_GObj* gobj)
{
}

void itMininadoFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itMininadoFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itMininadoGround_Enter);
}

void itMininadoFall_PostColl(HSD_GObj* gobj)
{
}
