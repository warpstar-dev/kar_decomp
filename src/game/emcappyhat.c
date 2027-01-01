#include "types.h"
#include "game/flagbits.h"
#include "game/emwork.h"
#include "game/empass.h"

static void emCappyHat_CopyAttr(EmWork* p) {
    *p->kind_work.cappyHat = *p->data->params.cappyHat;
}

static void emCappyHat_ReloadParam(EmWork* p) {
    *p->kind_work.cappyHat = *p->data->params.cappyHat;
}

static void emCappyHat_OnCapture(EmWork* p)
{
}

static void emCappyHatFall_Enter(EmWork* p) {
    p->ground_or_air = 1;
    Enemy_ActionStateChange(p, 0xE, 0.0f, 0, 1.0f, 0.0f);
    EnemyPath_FollowUpdate(p, 1);
    p->ground_offset = 0.1f;
    p->kind_tail.cappyHat.timer = 0;
}

static void emCappyHatFall_Anim(EmWork* p) {
    EmCappyHatParams* t = p->data->params.cappyHat;
    p->kind_tail.cappyHat.timer++;
    if (p->kind_tail.cappyHat.timer >= t->life_frames) {
        Enemy_ClearAccelAndVelocity(p);
        Enemy_EnterRemoved(p);
    }
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

static inline f32 absf(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

static void emCappyHatFall_Phys(EmWork* p) {
    if (p->kind_tail.cappyHat.landed == 0) {
        p->vel.y -= absf(p->attr.gravity);
        if (p->vel.y <= -ABS(p->attr.max_fall_speed)) {
            p->vel.y = -absf(p->attr.max_fall_speed);
        }
    }
}

static void emCappyHat_Land(EmWork* p) {
    p->kind_tail.cappyHat.timer = 1000;
    p->kind_tail.cappyHat.landed++;
}

static void emCappyHatFall_Coll(EmWork* a) {
    Enemy_AirEnvColl(a, emCappyHat_Land);
}

/* the kind's state rows and its EmKindDesc (emKindDescTable[kind] points here) */
EmStateDesc emCappyHat_StateTable[] = {
    { -1, { emCappyHatFall_Anim, emCappyHatFall_Phys, emCappyHatFall_Coll, NULL } },
};

EmKindDesc emCappyHat_KindDesc = {
    emCappyHat_StateTable, NULL, NULL, emCappyHat_CopyAttr, emCappyHat_ReloadParam, NULL, emCappyHatFall_Enter, emCappyHat_OnCapture, NULL, NULL,
};
