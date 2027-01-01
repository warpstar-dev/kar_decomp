#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itChargeDown_StateTable[] = {
    { -1, { itChargeDownSpawn_Anim, itChargeDownSpawn_Phys, itChargeDownSpawn_Coll, NULL } },
    { 0, { itChargeDownGround_Anim, itChargeDownGround_Phys, itChargeDownGround_Coll, itChargeDownGround_PostColl } },
    { 0, { itChargeDownFall_Anim, itChargeDownFall_Phys, itChargeDownFall_Coll, itChargeDownFall_PostColl } },
};

ItKindDesc itChargeDown_KindDesc = {
    itChargeDown_StateTable, NULL, itChargeDown_Create, itChargeDown_CopyAttr, itChargeDown_ReloadParam, itChargeDown_Free, itChargeDownSpawn_Enter,
};

void itChargeDown_Create(HSD_GObj* gobj)
{
}

void itChargeDown_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itChargeDown_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itChargeDown_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itChargeDownSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeDownSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itChargeDownGround_Enter(g);
        return;
    }
    itChargeDownFall_Enter(g);
}

void itChargeDownSpawn_Phys(HSD_GObj* gobj)
{
}

void itChargeDownSpawn_Coll(HSD_GObj* gobj)
{
}

void itChargeDownGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeDownGround_Anim(HSD_GObj* gobj)
{
}

void itChargeDownGround_Phys(HSD_GObj* gobj)
{
}

void itChargeDownGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itChargeDownFall_Enter);
}

void itChargeDownGround_PostColl(HSD_GObj* gobj)
{
}

void itChargeDownFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itChargeDownFall_Anim(HSD_GObj* gobj)
{
}

void itChargeDownFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itChargeDownFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itChargeDownGround_Enter);
}

void itChargeDownFall_PostColl(HSD_GObj* gobj)
{
}
