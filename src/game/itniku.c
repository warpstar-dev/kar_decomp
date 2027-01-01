#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itwork.h"
#include "game/itdata.h"

/* the kind's state rows and its ItKindDesc (itKindDescTable[kind] points here) */
ItStateDesc itNiku_StateTable[] = {
    { -1, { itNikuSpawn_Anim, itNikuSpawn_Phys, itNikuSpawn_Coll, NULL } },
    { 0, { itNikuGround_Anim, itNikuGround_Phys, itNikuGround_Coll, itNikuGround_PostColl } },
    { 0, { itNikuFall_Anim, itNikuFall_Phys, itNikuFall_Coll, itNikuFall_PostColl } },
};

ItKindDesc itNiku_KindDesc = {
    itNiku_StateTable, NULL, itNiku_Create, itNiku_CopyAttr, itNiku_ReloadParam, itNiku_Free, itNikuSpawn_Enter,
};

void itNiku_Create(HSD_GObj* gobj)
{
}

void itNiku_CopyAttr(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itNiku_ReloadParam(HSD_GObj* g) {
    ItWork* p = g->user_data;
    *p->kind_work = *(u32*)p->data->params;
}

void itNiku_Free(HSD_GObj* gobj) {
    itReleaseCitySpawn(gobj);
}

void itNikuSpawn_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClearMotionAccelAndVelocity(p);
    fn_Item_SetMotionStateMode(g, 0);
    fn_Item_SetSpawned(p);
    Item_ActionStateChange(g, 3, 0, 0.0f, 1.0f, 0.0f);
}

void itNikuSpawn_Anim(HSD_GObj* g) {
    ItWork* p = g->user_data;
    fn_Item_ReleaseBoxGeneratorSlot(p);
    if (p->coll_mode == 0) {
        itNikuGround_Enter(g);
        return;
    }
    itNikuFall_Enter(g);
}

void itNikuSpawn_Phys(HSD_GObj* gobj)
{
}

void itNikuSpawn_Coll(HSD_GObj* gobj)
{
}

void itNikuGround_Enter(HSD_GObj* g) {
    Item_ClearMotionAccelAndVelocity(g->user_data);
    Item_ActionStateChange(g, 4, 0, 0.0f, 1.0f, 0.0f);
}

void itNikuGround_Anim(HSD_GObj* gobj)
{
}

void itNikuGround_Phys(HSD_GObj* gobj)
{
}

void itNikuGround_Coll(HSD_GObj* gobj) {
    Item_GroundEnvColl(gobj, itNikuFall_Enter);
}

void itNikuGround_PostColl(HSD_GObj* gobj)
{
}

void itNikuFall_Enter(HSD_GObj* g) {
    ItWork* p = g->user_data;
    itSetAirborne(p);
    p->accel.x = p->gravity_dir.x * itdata_GetGravity(p);
    p->accel.y = p->gravity_dir.y * itdata_GetGravity(p);
    p->accel.z = p->gravity_dir.z * itdata_GetGravity(p);
    Item_ActionStateChange(g, 5, 0, 0.0f, 1.0f, 0.0f);
}

void itNikuFall_Anim(HSD_GObj* gobj)
{
}

void itNikuFall_Phys(HSD_GObj* g) {
    ItWork* p = g->user_data;
    Item_ClampFallSpeed(p, itdata_GetMaxFallSpeed(p));
}

void itNikuFall_Coll(HSD_GObj* gobj) {
    Item_GenericEnvColl(gobj, itNikuGround_Enter);
}

void itNikuFall_PostColl(HSD_GObj* gobj)
{
}
