#include "game/enemy.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "types.h"
#include "game/emwork.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/random.h"
#include "game/hitcoll.h"
#include "game/empass.h"

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emCodayl_StateTable[] = {
    { -1, { emCodaylSpawn_Anim, NULL, NULL, NULL } },
    { 14, { emCodaylRise_Anim, NULL, NULL, NULL } },
    { 15, { emCodaylSwing_Anim, NULL, NULL, NULL } },
    { 16, { emCodaylFall_Anim, NULL, NULL, NULL } },
};

EmKindDesc emCodayl_KindDesc = {
    emCodayl_StateTable, NULL, emCodayl_Create, emCodayl_CopyAttr, emCodayl_ReloadParam, emCodayl_Free, emCodaylRise_Enter, emCodayl_OnCapture, emCodayl_OnDamage, fn_emCodayl_Resume,
};

void emCodayl_Create(EmWork* p) {
    p->damage_cb = p->var_default_damage_cb = emCodayl_OnDamage;
}

void emCodayl_CopyAttr(EmWork* p) {
    *p->kind_work.codayl = *p->data->params.codayl;
}

void emCodayl_ReloadParam(EmWork* p) {
    *p->kind_work.codayl = *p->data->params.codayl;
}

void emCodayl_Free(EmWork* p) {
    Enemy_ReleaseSpawnHandle(p);
}

void emCodayl_OnCapture(EmWork* p)
{
}

void fn_emCodayl_Resume(EmWork* p) {
    emCodaylFall_Enter(p);
}

void emCodayl_OnDamage(EmWork* p, HitDamage* damage) {
    Enemy_EnterRemoved(p);
}

void emCodaylSpawn_Anim(EmWork* p) {
    if (fn_Enemy_IsSpawnDone(p) != 0) {
        emCodaylRise_Enter(p);
    }
}

void emCodaylRise_Enter(EmWork* p) {
    EmCodaylParams* prm;
    f32 s;
    f32 t;
    f32 n;

    prm = p->data->params.codayl;
    Enemy_ActionStateChange(p, 0xF, 0.0f, 0, 1.0f, 0.0f);
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    Enemy_ClearAccelAndVelocity(p);
    s = p->coll_scale;
    t = prm->rise_fwd_speed * s;
    p->vel.x = p->dir.x * t;
    p->vel.y = p->dir.y * t;
    p->vel.z = p->dir.z * t;
    p->vel.x += s * (p->up.x * prm->rise_speed);
    p->vel.y += s * (p->up.y * prm->rise_speed);
    p->vel.z += s * (p->up.z * prm->rise_speed);
    p->accel.x = s * (p->up.x * -prm->rise_decel);
    p->accel.y = s * (p->up.y * -prm->rise_decel);
    p->accel.z = s * (p->up.z * -prm->rise_decel);
    n = (prm->rise_speed * s) / (prm->rise_decel * s);
    p->kind_tail.codayl.countdown = (s32)n;
    p->accel.x += p->dir.x * -(prm->rise_fwd_speed / n);
    p->accel.y += p->dir.y * -(prm->rise_fwd_speed / n);
    p->accel.z += p->dir.z * -(prm->rise_fwd_speed / n);
}

void emCodaylRise_Anim(EmWork* p) {
    p->kind_tail.codayl.countdown--;
    if (p->kind_tail.codayl.countdown < 0) {
        emCodaylSwing_Enter(p);
    }
}

void emCodaylSwing_Enter(EmWork* p) {
    EmCodaylParams* prm;

    prm = p->data->params.codayl;
    Enemy_ActionStateChange(p, 0x10, 0.0f, 0, 0.25f, 0.0f);
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    Enemy_ClearAccelAndVelocity(p);
    p->accel.x = p->coll_scale * (p->up.x * -prm->swing_accel);
    p->accel.y = p->coll_scale * (p->up.y * -prm->swing_accel);
    p->accel.z = p->coll_scale * (p->up.z * -prm->swing_accel);
    p->kind_tail.codayl.timer = 0;
    p->kind_tail.codayl.countdown = (s32)(prm->swing_speed / prm->swing_accel);
}

void emCodaylSwing_Anim(EmWork* p) {
    EmCodaylParams* prm = p->data->params.codayl;
    p->kind_tail.codayl.countdown--;
    if (p->kind_tail.codayl.countdown <= 0) {
        p->kind_tail.codayl.countdown = (s32)(prm->swing_speed / prm->swing_accel) << 1;
        p->accel.x = -p->accel.x;
        p->accel.y = -p->accel.y;
        p->accel.z = -p->accel.z;
    }
    p->kind_tail.codayl.timer++;
    if (p->kind_tail.codayl.timer > prm->swing_frames) {
        emCodaylFall_Enter(p);
    }
}

void emCodaylFall_Enter(EmWork* p) {
    EmCodaylParams* prm;
    f32 s;
    f32 r;
    f32 d;

    prm = p->data->params.codayl;
    Enemy_ActionStateChange(p, 0x11, 0.0f, 0, 1.0f, 0.0f);
    HurtData_BeginIntangibility(p->coll);
    EventActor_DisableRendering(p->gobj);
    p->kind_tail.codayl.timer = 0;
    r = HSD_Randf();
    d = prm->fall_gravity_max - prm->fall_gravity_min;
    s = prm->fall_gravity_min + d * r;
    s *= -p->attr.gravity;
    p->accel.x = var_emUpVec.x * s;
    p->accel.y = var_emUpVec.y * s;
    p->accel.z = var_emUpVec.z * s;
}

void emCodaylFall_Anim(EmWork* p) {
    EmCodaylParams* prm = p->data->params.codayl;
    p->kind_tail.codayl.timer++;
    if (p->kind_tail.codayl.timer > prm->fall_frames) {
        Enemy_EnterRemoved(p);
    }
}
