#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itFlyDown_StateTable[] = {
    { -1, { itFlyDownSpawn_Anim, itFlyDownSpawn_Phys, itFlyDownSpawn_Coll, NULL } },
    { 0, { itFlyDownGround_Anim, itFlyDownGround_Phys, itFlyDownGround_Coll, itFlyDownGround_PostColl } },
    { 0, { itFlyDownFall_Anim, itFlyDownFall_Phys, itFlyDownFall_Coll, itFlyDownFall_PostColl } },
};

ItKindDesc itFlyDown_KindDesc = {
    itFlyDown_StateTable, NULL, itFlyDown_Create, itFlyDown_CopyAttr, itFlyDown_ReloadParam, itFlyDown_Free, itFlyDownSpawn_Enter,
};

void itFlyDown_Create(HSD_GObj* gobj)
{
}

void itFlyDown_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itFlyDown_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itFlyDown_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itFlyDownSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itFlyDownSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itFlyDownGround_Enter(g);
        return;
    }
    itFlyDownFall_Enter(g);
}

void itFlyDownSpawn_Phys(HSD_GObj* gobj)
{
}

void itFlyDownSpawn_Coll(HSD_GObj* gobj)
{
}

void itFlyDownGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itFlyDownGround_Anim(HSD_GObj* gobj)
{
}

void itFlyDownGround_Phys(HSD_GObj* gobj)
{
}

void itFlyDownGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itFlyDownFall_Enter);
}

void itFlyDownGround_PostColl(HSD_GObj* gobj)
{
}

void itFlyDownFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itFlyDownFall_Anim(HSD_GObj* gobj)
{
}

void itFlyDownFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itFlyDownFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itFlyDownGround_Enter);
}

void itFlyDownFall_PostColl(HSD_GObj* gobj)
{
}
