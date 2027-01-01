#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/itwork.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itTikutakuBomb_StateTable[] = {
    { -1, { itTikutakuBombSpawn_Anim, itTikutakuBombSpawn_Phys, itTikutakuBombSpawn_Coll, NULL } },
    { 0, { itTikutakuBombGround_Anim, itTikutakuBombGround_Phys, itTikutakuBombGround_Coll, itTikutakuBombGround_PostColl } },
    { 0, { itTikutakuBombFall_Anim, itTikutakuBombFall_Phys, itTikutakuBombFall_Coll, itTikutakuBombFall_PostColl } },
};

ItKindDesc itTikutakuBomb_KindDesc = {
    itTikutakuBomb_StateTable, NULL, itTikutakuBomb_Create, itTikutakuBomb_CopyAttr, itTikutakuBomb_ReloadParam, itTikutakuBomb_Free, itTikutakuBombSpawn_Enter,
};

void itTikutakuBomb_Create(HSD_GObj* gobj) {
    Item_SetVanishOnPickup(gobj->user_data);
}

void itTikutakuBomb_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTikutakuBomb_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itTikutakuBomb_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itTikutakuBombSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itTikutakuBombSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itTikutakuBombGround_Enter(g);
        return;
    }
    itTikutakuBombFall_Enter(g);
}

void itTikutakuBombSpawn_Phys(HSD_GObj* gobj)
{
}

void itTikutakuBombSpawn_Coll(HSD_GObj* gobj)
{
}

void itTikutakuBombGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itTikutakuBombGround_Anim(HSD_GObj* gobj)
{
}

void itTikutakuBombGround_Phys(HSD_GObj* gobj)
{
}

void itTikutakuBombGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itTikutakuBombFall_Enter);
}

void itTikutakuBombGround_PostColl(HSD_GObj* gobj)
{
}

void itTikutakuBombFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itTikutakuBombFall_Anim(HSD_GObj* gobj)
{
}

void itTikutakuBombFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itTikutakuBombFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itTikutakuBombGround_Enter);
}

void itTikutakuBombFall_PostColl(HSD_GObj* gobj)
{
}
