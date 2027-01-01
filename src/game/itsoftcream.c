#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itSoftcream_StateTable[] = {
    { -1, { itSoftcreamSpawn_Anim, itSoftcreamSpawn_Phys, itSoftcreamSpawn_Coll, NULL } },
    { 0, { itSoftcreamGround_Anim, itSoftcreamGround_Phys, itSoftcreamGround_Coll, itSoftcreamGround_PostColl } },
    { 0, { itSoftcreamFall_Anim, itSoftcreamFall_Phys, itSoftcreamFall_Coll, itSoftcreamFall_PostColl } },
};

ItKindDesc itSoftcream_KindDesc = {
    itSoftcream_StateTable, NULL, itSoftcream_Create, itSoftcream_CopyAttr, itSoftcream_ReloadParam, itSoftcream_Free, itSoftcreamSpawn_Enter,
};

void itSoftcream_Create(HSD_GObj* gobj)
{
}

void itSoftcream_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSoftcream_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itSoftcream_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itSoftcreamSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itSoftcreamSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itSoftcreamGround_Enter(g);
        return;
    }
    itSoftcreamFall_Enter(g);
}

void itSoftcreamSpawn_Phys(HSD_GObj* gobj)
{
}

void itSoftcreamSpawn_Coll(HSD_GObj* gobj)
{
}

void itSoftcreamGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itSoftcreamGround_Anim(HSD_GObj* gobj)
{
}

void itSoftcreamGround_Phys(HSD_GObj* gobj)
{
}

void itSoftcreamGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itSoftcreamFall_Enter);
}

void itSoftcreamGround_PostColl(HSD_GObj* gobj)
{
}

void itSoftcreamFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itSoftcreamFall_Anim(HSD_GObj* gobj)
{
}

void itSoftcreamFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itSoftcreamFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itSoftcreamGround_Enter);
}

void itSoftcreamFall_PostColl(HSD_GObj* gobj)
{
}
