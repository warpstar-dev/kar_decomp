#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itSushi_StateTable[] = {
    { -1, { itSushiSpawn_Anim, itSushiSpawn_Phys, itSushiSpawn_Coll, NULL } },
    { 0, { itSushiGround_Anim, itSushiGround_Phys, itSushiGround_Coll, itSushiGround_PostColl } },
    { 0, { itSushiFall_Anim, itSushiFall_Phys, itSushiFall_Coll, itSushiFall_PostColl } },
};

ItKindDesc itSushi_KindDesc = {
    itSushi_StateTable, NULL, itSushi_Create, itSushi_CopyAttr, itSushi_ReloadParam, itSushi_Free, itSushiSpawn_Enter,
};

void itSushi_Create(HSD_GObj* gobj)
{
}

void itSushi_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSushi_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSushi_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itSushiSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itSushiSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itSushiGround_Enter(g);
        return;
    }
    itSushiFall_Enter(g);
}

void itSushiSpawn_Phys(HSD_GObj* gobj)
{
}

void itSushiSpawn_Coll(HSD_GObj* gobj)
{
}

void itSushiGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itSushiGround_Anim(HSD_GObj* gobj)
{
}

void itSushiGround_Phys(HSD_GObj* gobj)
{
}

void itSushiGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itSushiFall_Enter);
}

void itSushiGround_PostColl(HSD_GObj* gobj)
{
}

void itSushiFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itSushiFall_Anim(HSD_GObj* gobj)
{
}

void itSushiFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itSushiFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itSushiGround_Enter);
}

void itSushiFall_PostColl(HSD_GObj* gobj)
{
}
