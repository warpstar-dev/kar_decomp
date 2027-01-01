#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itOnigiri_StateTable[] = {
    { -1, { itOnigiriSpawn_Anim, itOnigiriSpawn_Phys, itOnigiriSpawn_Coll, NULL } },
    { 0, { itOnigiriGround_Anim, itOnigiriGround_Phys, itOnigiriGround_Coll, itOnigiriGround_PostColl } },
    { 0, { itOnigiriFall_Anim, itOnigiriFall_Phys, itOnigiriFall_Coll, itOnigiriFall_PostColl } },
};

ItKindDesc itOnigiri_KindDesc = {
    itOnigiri_StateTable, NULL, itOnigiri_Create, itOnigiri_CopyAttr, itOnigiri_ReloadParam, itOnigiri_Free, itOnigiriSpawn_Enter,
};

void itOnigiri_Create(HSD_GObj* gobj)
{
}

void itOnigiri_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itOnigiri_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itOnigiri_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itOnigiriSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itOnigiriSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itOnigiriGround_Enter(g);
        return;
    }
    itOnigiriFall_Enter(g);
}

void itOnigiriSpawn_Phys(HSD_GObj* gobj)
{
}

void itOnigiriSpawn_Coll(HSD_GObj* gobj)
{
}

void itOnigiriGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itOnigiriGround_Anim(HSD_GObj* gobj)
{
}

void itOnigiriGround_Phys(HSD_GObj* gobj)
{
}

void itOnigiriGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itOnigiriFall_Enter);
}

void itOnigiriGround_PostColl(HSD_GObj* gobj)
{
}

void itOnigiriFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itOnigiriFall_Anim(HSD_GObj* gobj)
{
}

void itOnigiriFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itOnigiriFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itOnigiriGround_Enter);
}

void itOnigiriFall_PostColl(HSD_GObj* gobj)
{
}
