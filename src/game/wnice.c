#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/wnlib.h"
#include "game/wnwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbvector.h"
#include "game/efrequest.h"
#include "game/rider.h"

static void wnIce_CopyAttr(WnWork* p) {
    p->params.ice->x0 = p->data->params.ice->x0;
}

static void wnIce_ReloadParam(WnWork* p) {
    p->params.ice->x0 = p->data->params.ice->x0;
}

void wnIce_OnOwnerRecover(HSD_GObj* gobj) {
    wnIceWait_Enter(gobj->user_data);
}

void fn_wnIce_StartAttack(HSD_GObj* gobj) {
    wnIceAttack_Enter(gobj->user_data);
}

void wnIce_OnOwnerDamage(HSD_GObj* g) {
    WnWork* p = g->user_data;
    if (p->state != 2) {
        wnIceDamage_Enter(p);
    }
}

static void wnIce_Create(WnWork* p) {
    p->cmd_vars[0] = 0;
    p->kind_tail.ice.effect_key = 0;
}

void wnIceWait_Enter(WnWork* p) {
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    p->kind_tail.ice.effect_key = 0;
}

void wnIceWait_Anim(WnWork* p)
{
}

void wnIceWait_Phys(WnWork* p)
{
}

void wnIceWait_Coll(WnWork* p)
{
}

void wnIceWait_PostColl(WnWork* p) {
    RiderGObj_GetCenter(p->owner, &p->pos);
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
}

void wnIceAttack_Enter(WnWork* p) {
    wnSetState(p, 1, 0, 0.0f, 1.0f, 0.0f);
    p->kind_tail.ice.effect_key = 0;
}

void wnIceAttack_Anim(WnWork* p) {
    Vec3 v;
    if (p->cmd_vars[0] != 0) {
        u8* q = (u8*)p->joints[0];
        v.x = v.y = v.z = 0.0f;
        p->kind_tail.ice.effect_key = efRequest(p->gobj, EfKind_Copyfreeze, p->ef_group[1], 0xD7, q, &v);
        p->cmd_vars[0] = 0;
    }
}

void wnIceAttack_Phys(WnWork* p)
{
}

void wnIceAttack_Coll(WnWork* p)
{
}

void wnIceAttack_PostColl(WnWork* p) {
    RiderGObj_GetCenter(p->owner, &p->pos);
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
}

void wnIceDamage_Enter(WnWork* p) {
    wnSetState(p, 2, 0, 0.0f, 1.0f, 0.0f);
    p->kind_tail.ice.effect_key = 0;
}

void fn_wnIceDamage_Anim(WnWork* p)
{
}

void fn_wnIceDamage_Phys(WnWork* p)
{
}

void fn_wnIceDamage_Coll(WnWork* p)
{
}

void wnIceDamage_PostColl(WnWork* p) {
    RiderGObj_GetCenter(p->owner, &p->pos);
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
}

static void wnIce_Free(WnWork* p) {
    if (p->kind_tail.ice.effect_key != 0) {
        efDestroyByKey(p->kind_tail.ice.effect_key);
        p->kind_tail.ice.effect_key = 0;
    }
}

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnIce_StateTable[] = {
    { 0, 0, { wnIceWait_Anim, wnIceWait_Phys, wnIceWait_Coll, wnIceWait_PostColl } },
    { 1, 0x10D, { wnIceAttack_Anim, wnIceAttack_Phys, wnIceAttack_Coll, wnIceAttack_PostColl } },
    { 2, 0xD, { fn_wnIceDamage_Anim, fn_wnIceDamage_Phys, fn_wnIceDamage_Coll, wnIceDamage_PostColl } },
};

WnKindDesc wnIce_KindDesc = {
    wnIce_StateTable, NULL, wnIce_Create, wnIce_CopyAttr, wnIce_ReloadParam, wnIce_Free, wnIceWait_Enter, NULL, NULL,
};
