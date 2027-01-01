#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itTenpura_StateTable[] = {
    { -1, { itTenpuraSpawn_Anim, itTenpuraSpawn_Phys, itTenpuraSpawn_Coll, NULL } },
    { 0, { itTenpuraGround_Anim, itTenpuraGround_Phys, itTenpuraGround_Coll, itTenpuraGround_PostColl } },
    { 0, { itTenpuraFall_Anim, itTenpuraFall_Phys, itTenpuraFall_Coll, itTenpuraFall_PostColl } },
};

ItKindDesc itTenpura_KindDesc = {
    itTenpura_StateTable, NULL, itTenpura_Create, itTenpura_CopyAttr, itTenpura_ReloadParam, itTenpura_Free, itTenpuraSpawn_Enter,
};

void itTenpura_Create(HSD_GObj* gobj)
{
}

void itTenpura_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTenpura_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTenpura_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itTenpuraSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itTenpuraSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itTenpuraGround_Enter(g);
        return;
    }
    itTenpuraFall_Enter(g);
}

void itTenpuraSpawn_Phys(HSD_GObj* gobj)
{
}

void itTenpuraSpawn_Coll(HSD_GObj* gobj)
{
}

void itTenpuraGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itTenpuraGround_Anim(HSD_GObj* gobj)
{
}

void itTenpuraGround_Phys(HSD_GObj* gobj)
{
}

void itTenpuraGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itTenpuraFall_Enter);
}

void itTenpuraGround_PostColl(HSD_GObj* gobj)
{
}

void itTenpuraFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itTenpuraFall_Anim(HSD_GObj* gobj)
{
}

void itTenpuraFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itTenpuraFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itTenpuraGround_Enter);
}

void itTenpuraFall_PostColl(HSD_GObj* gobj)
{
}
