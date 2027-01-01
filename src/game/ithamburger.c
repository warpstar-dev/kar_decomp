#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itHamburger_StateTable[] = {
    { -1, { itHamburgerSpawn_Anim, itHamburgerSpawn_Phys, itHamburgerSpawn_Coll, NULL } },
    { 0, { itHamburgerGround_Anim, itHamburgerGround_Phys, itHamburgerGround_Coll, itHamburgerGround_PostColl } },
    { 0, { itHamburgerFall_Anim, itHamburgerFall_Phys, itHamburgerFall_Coll, itHamburgerFall_PostColl } },
};

ItKindDesc itHamburger_KindDesc = {
    itHamburger_StateTable, NULL, itHamburger_Create, itHamburger_CopyAttr, itHamburger_ReloadParam, itHamburger_Free, itHamburgerSpawn_Enter,
};

void itHamburger_Create(HSD_GObj* gobj)
{
}

void itHamburger_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itHamburger_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itHamburger_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itHamburgerSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itHamburgerSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itHamburgerGround_Enter(g);
        return;
    }
    itHamburgerFall_Enter(g);
}

void itHamburgerSpawn_Phys(HSD_GObj* gobj)
{
}

void itHamburgerSpawn_Coll(HSD_GObj* gobj)
{
}

void itHamburgerGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itHamburgerGround_Anim(HSD_GObj* gobj)
{
}

void itHamburgerGround_Phys(HSD_GObj* gobj)
{
}

void itHamburgerGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itHamburgerFall_Enter);
}

void itHamburgerGround_PostColl(HSD_GObj* gobj)
{
}

void itHamburgerFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itHamburgerFall_Anim(HSD_GObj* gobj)
{
}

void itHamburgerFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itHamburgerFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itHamburgerGround_Enter);
}

void itHamburgerFall_PostColl(HSD_GObj* gobj)
{
}
