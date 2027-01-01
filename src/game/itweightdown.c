#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itWeightDown_StateTable[] = {
    { -1, { itWeightDownSpawn_Anim, itWeightDownSpawn_Phys, itWeightDownSpawn_Coll, NULL } },
    { 0, { itWeightDownGround_Anim, itWeightDownGround_Phys, itWeightDownGround_Coll, itWeightDownGround_PostColl } },
    { 0, { itWeightDownFall_Anim, itWeightDownFall_Phys, itWeightDownFall_Coll, itWeightDownFall_PostColl } },
};

ItKindDesc itWeightDown_KindDesc = {
    itWeightDown_StateTable, NULL, itWeightDown_Create, itWeightDown_CopyAttr, itWeightDown_ReloadParam, itWeightDown_Free, itWeightDownSpawn_Enter,
};

void itWeightDown_Create(HSD_GObj* gobj)
{
}

void itWeightDown_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itWeightDown_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itWeightDown_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itWeightDownSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itWeightDownSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itWeightDownGround_Enter(g);
        return;
    }
    itWeightDownFall_Enter(g);
}

void itWeightDownSpawn_Phys(HSD_GObj* gobj)
{
}

void itWeightDownSpawn_Coll(HSD_GObj* gobj)
{
}

void itWeightDownGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itWeightDownGround_Anim(HSD_GObj* gobj)
{
}

void itWeightDownGround_Phys(HSD_GObj* gobj)
{
}

void itWeightDownGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itWeightDownFall_Enter);
}

void itWeightDownGround_PostColl(HSD_GObj* gobj)
{
}

void itWeightDownFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itWeightDownFall_Anim(HSD_GObj* gobj)
{
}

void itWeightDownFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itWeightDownFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itWeightDownGround_Enter);
}

void itWeightDownFall_PostColl(HSD_GObj* gobj)
{
}
