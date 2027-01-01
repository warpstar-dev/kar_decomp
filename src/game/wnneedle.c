#include "types.h"
#include "game/wnlib.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/wnwork.h"
#include "game/lbvector.h"
#include "game/rider.h"

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
WnStateDesc wnNeedle_StateTable[] = {
    { 0, 0x10A, { wnNeedleWait_Anim, wnNeedleWait_Phys, wnNeedleWait_Coll, wnNeedleWait_PostColl } },
    { 1, 0x10B, { wnNeedleAttack_Anim, wnNeedleAttack_Phys, wnNeedleAttack_Coll, wnNeedleAttack_PostColl } },
    { 2, 0, { fn_wnNeedleDamage_Anim, fn_wnNeedleDamage_Phys, fn_wnNeedleDamage_Coll, wnNeedleDamage_PostColl } },
};

WnKindDesc wnNeedle_KindDesc = {
    wnNeedle_StateTable, NULL, wnNeedle_Create, wnNeedle_CopyAttr, wnNeedle_ReloadParam, wnNeedle_Free, wnNeedleWait_Enter, NULL, NULL,
};

void wnNeedle_CopyAttr(WnWork* p) {
    p->params.needle->x0 = p->data->params.needle->x0;
}

void wnNeedle_ReloadParam(WnWork* p) {
    p->params.needle->x0 = p->data->params.needle->x0;
}

void wnNeedle_NewAttackSerial(WnWork* p) {
    WeaponGObj_NewAttackSerial(p->gobj);
}

void wnNeedle_OnOwnerRecover(HSD_GObj* g) {
    WnWork* p = g->user_data;
    if (p->state != 0) {
        p->kind_tail.needle.state_flags = 2;
        wnNeedleWait_Enter(p);
    }
}

void wnNeedle_StartAttack(HSD_GObj* g) {
    WnWork* p = g->user_data;
    p->kind_tail.needle.state_flags = 2;
    wnNeedleAttack_Enter(p);
}

void wnNeedle_OnOwnerDamage(HSD_GObj* g) {
    WnWork* p = g->user_data;
    if (p->state != 2) {
        p->kind_tail.needle.state_flags = 0;
        wnNeedleDamage_Enter(p);
    }
}

void wnNeedle_Create(WnWork* p) {
    p->kind_tail.needle.state_flags = 0;
}

void wnNeedleWait_Enter(WnWork* p) {
    wnSetState(p, 0, p->kind_tail.needle.state_flags, 0.0f, 1.0f, 0.0f);
    p->think = wnNeedle_NewAttackSerial;
}

void wnNeedleWait_Anim(WnWork* p)
{
}

void wnNeedleWait_Phys(WnWork* p)
{
}

void wnNeedleWait_Coll(WnWork* p)
{
}

void wnNeedleWait_PostColl(WnWork* p) {
    RiderGObj_GetCenter(p->owner, &p->pos);
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
}

void wnNeedleAttack_Enter(WnWork* p) {
    wnSetState(p, 1, p->kind_tail.needle.state_flags, 0.0f, 1.0f, 0.0f);
    p->think = wnNeedle_NewAttackSerial;
}

void wnNeedleAttack_Anim(WnWork* p)
{
}

void wnNeedleAttack_Phys(WnWork* p)
{
}

void wnNeedleAttack_Coll(WnWork* p)
{
}

void wnNeedleAttack_PostColl(WnWork* p) {
    RiderGObj_GetCenter(p->owner, &p->pos);
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
}

void wnNeedleDamage_Enter(WnWork* p) {
    wnSetState(p, 2, p->kind_tail.needle.state_flags, 0.0f, 1.0f, 0.0f);
    p->think = wnNeedle_NewAttackSerial;
}

void fn_wnNeedleDamage_Anim(WnWork* p)
{
}

void fn_wnNeedleDamage_Phys(WnWork* p)
{
}

void fn_wnNeedleDamage_Coll(WnWork* p)
{
}

void wnNeedleDamage_PostColl(WnWork* p) {
    RiderGObj_GetCenter(p->owner, &p->pos);
    Rider_GetUp(p->owner, &p->up);
    Rider_GetForward(p->owner, &p->forward);
    lbvector_CrossNormalize(&p->up, &p->forward, &p->side);
}

void wnNeedle_Free(WnWork* p)
{
}
