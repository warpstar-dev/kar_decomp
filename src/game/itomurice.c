#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itOmurice_StateTable[] = {
    { -1, { itOmuriceSpawn_Anim, itOmuriceSpawn_Phys, itOmuriceSpawn_Coll, NULL } },
    { 0, { itOmuriceGround_Anim, itOmuriceGround_Phys, itOmuriceGround_Coll, itOmuriceGround_PostColl } },
    { 0, { itOmuriceFall_Anim, itOmuriceFall_Phys, itOmuriceFall_Coll, itOmuriceFall_PostColl } },
};

ItKindDesc itOmurice_KindDesc = {
    itOmurice_StateTable, NULL, itOmurice_Create, itOmurice_CopyAttr, itOmurice_ReloadParam, itOmurice_Free, itOmuriceSpawn_Enter,
};

void itOmurice_Create(HSD_GObj* gobj)
{
}

void itOmurice_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itOmurice_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itOmurice_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itOmuriceSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itOmuriceSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itOmuriceGround_Enter(g);
        return;
    }
    itOmuriceFall_Enter(g);
}

void itOmuriceSpawn_Phys(HSD_GObj* gobj)
{
}

void itOmuriceSpawn_Coll(HSD_GObj* gobj)
{
}

void itOmuriceGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itOmuriceGround_Anim(HSD_GObj* gobj)
{
}

void itOmuriceGround_Phys(HSD_GObj* gobj)
{
}

void itOmuriceGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itOmuriceFall_Enter);
}

void itOmuriceGround_PostColl(HSD_GObj* gobj)
{
}

void itOmuriceFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itOmuriceFall_Anim(HSD_GObj* gobj)
{
}

void itOmuriceFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itOmuriceFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itOmuriceGround_Enter);
}

void itOmuriceFall_PostColl(HSD_GObj* gobj)
{
}
