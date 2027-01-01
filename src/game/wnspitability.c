#include "types.h"
#include "game/wnlib.h"
#include "game/wnwork.h"

/* the kind's state rows and its WnKindDesc (wnKindDescTable[kind] points here) */
/* weapon kind 11: what Kirby spits with an ability in the mouth; the star shot is the ordinary spit */
WnStateDesc var_wnSpitAbility_StateTable[] = {
    { 0, 0, { fn_wnSpitAbilityFly_Anim, fn_wnSpitAbilityFly_Phys, fn_wnSpitAbilityFly_Coll, fn_wnSpitAbilityFly_PostColl } },
};

WnKindDesc var_wnSpitAbility_KindDesc = {
    var_wnSpitAbility_StateTable, NULL, wnSpitAbility_Create, wnSpitAbility_CopyAttr, wnSpitAbility_ReloadParam, NULL, wnSpitAbility_Enter, wnSpitAbility_Hit, NULL,
};

void wnSpitAbility_Create(WnWork* p)
{
}

void wnSpitAbility_CopyAttr(WnWork* p) {
    *p->params.k11 = *p->data->params.k11;
}

void wnSpitAbility_ReloadParam(WnWork* p) {
    *p->params.k11 = *p->data->params.k11;
}

void wnSpitAbility_Enter(WnWork* p) {
    WnParams_k11* q = p->params.k11;
    f32 s;
    wnSetState(p, 0, 0, 0.0f, 1.0f, 0.0f);
    s = q->speed;
    p->vel.x = p->forward.x * s;
    p->vel.y = p->forward.y * s;
    p->vel.z = p->forward.z * s;
}

void fn_wnSpitAbilityFly_Anim(WnWork* p)
{
}

void fn_wnSpitAbilityFly_Phys(WnWork* p)
{
}

void fn_wnSpitAbilityFly_Coll(WnWork* p) {
    wnUpdateDefaultEnvColl(p);
}

void fn_wnSpitAbilityFly_PostColl(WnWork* p)
{
}

s32 wnSpitAbility_Hit(WnWork* p, HitDealt* hit) { return 1; }
