#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itDefenseDown_StateTable[] = {
    { -1, { itDefenseDownSpawn_Anim, itDefenseDownSpawn_Phys, itDefenseDownSpawn_Coll, NULL } },
    { 0, { itDefenseDownGround_Anim, itDefenseDownGround_Phys, itDefenseDownGround_Coll, itDefenseDownGround_PostColl } },
    { 0, { itDefenseDownFall_Anim, itDefenseDownFall_Phys, itDefenseDownFall_Coll, itDefenseDownFall_PostColl } },
};

ItKindDesc itDefenseDown_KindDesc = {
    itDefenseDown_StateTable, NULL, itDefenseDown_Create, itDefenseDown_CopyAttr, itDefenseDown_ReloadParam, itDefenseDown_Free, itDefenseDownSpawn_Enter,
};

void itDefenseDown_Create(HSD_GObj* gobj)
{
}

void itDefenseDown_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itDefenseDown_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itDefenseDown_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itDefenseDownSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itDefenseDownSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itDefenseDownGround_Enter(g);
        return;
    }
    itDefenseDownFall_Enter(g);
}

void itDefenseDownSpawn_Phys(HSD_GObj* gobj)
{
}

void itDefenseDownSpawn_Coll(HSD_GObj* gobj)
{
}

void itDefenseDownGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itDefenseDownGround_Anim(HSD_GObj* gobj)
{
}

void itDefenseDownGround_Phys(HSD_GObj* gobj)
{
}

void itDefenseDownGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itDefenseDownFall_Enter);
}

void itDefenseDownGround_PostColl(HSD_GObj* gobj)
{
}

void itDefenseDownFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itDefenseDownFall_Anim(HSD_GObj* gobj)
{
}

void itDefenseDownFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itDefenseDownFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itDefenseDownGround_Enter);
}

void itDefenseDownFall_PostColl(HSD_GObj* gobj)
{
}
