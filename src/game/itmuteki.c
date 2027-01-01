#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itMuteki_StateTable[] = {
    { -1, { itMutekiSpawn_Anim, itMutekiSpawn_Phys, itMutekiSpawn_Coll, NULL } },
    { 0, { itMutekiGround_Anim, itMutekiGround_Phys, itMutekiGround_Coll, itMutekiGround_PostColl } },
    { 0, { itMutekiFall_Anim, itMutekiFall_Phys, itMutekiFall_Coll, itMutekiFall_PostColl } },
};

ItKindDesc itMuteki_KindDesc = {
    itMuteki_StateTable, NULL, itMuteki_Create, itMuteki_CopyAttr, itMuteki_ReloadParam, itMuteki_Free, itMutekiSpawn_Enter,
};

void itMuteki_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itMuteki_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMuteki_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itMuteki_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itMutekiSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itMutekiSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itMutekiGround_Enter(g);
        return;
    }
    itMutekiFall_Enter(g);
}

void itMutekiSpawn_Phys(HSD_GObj* gobj)
{
}

void itMutekiSpawn_Coll(HSD_GObj* gobj)
{
}

void itMutekiGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itMutekiGround_Anim(HSD_GObj* gobj)
{
}

void itMutekiGround_Phys(HSD_GObj* gobj)
{
}

void itMutekiGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itMutekiFall_Enter);
}

void itMutekiGround_PostColl(HSD_GObj* gobj)
{
}

void itMutekiFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itMutekiFall_Anim(HSD_GObj* gobj)
{
}

void itMutekiFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itMutekiFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itMutekiGround_Enter);
}

void itMutekiFall_PostColl(HSD_GObj* gobj)
{
}
