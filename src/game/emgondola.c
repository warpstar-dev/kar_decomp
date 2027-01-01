#include "types.h"
#include "game/emcommonstate.h"
#include "game/emwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "game/hitcoll.h"
#include "game/grlib.h"
#include "game/empass.h"

void emGondola_Enter(EmWork* p) {
    Vec3 a;
    Vec3 c;
    Vec3 b;
    p->no_lock_on = 1;
    if (p->kind < EMKIND_TAC) {
        p->ground_or_air = 1;
        Enemy_ClearAccelAndVelocity(p);
        HurtData_BeginIntangibility(p->coll);
        EventActor_DisableRendering(p->gobj);
        Enemy_ClearPassHistory(p);
        p->slide_timer = 0x1E;
        grGetYakuReferencePositionAndVectors(p->yaku_gobj, &a, &b, &c);
        p->gondola_ofs.x = p->pos.x - a.x;
        p->gondola_ofs.y = p->pos.y - a.y;
        p->gondola_ofs.z = p->pos.z - a.z;
        Enemy_ActionStateChange(p, 0xD, 0.0f, 0x11, 1.0f, 0.0f);
        if (p->linked_enemy != NULL) {
            Enemy_ActionStateChange(p->linked_enemy->user_data, 0xE, 0.0f, 0, 1.0f, 0.0f);
        }
    }
}

static inline void vsub(Vec3* v, f32 inv) {
    Vec3 d;
    d.x = v->x * inv;
    d.y = v->y * inv;
    d.z = v->z * inv;
    v->x = v->x - d.x;
    v->y = v->y - d.y;
    v->z = v->z - d.z;
}
void emGondola_Phys(EmWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    f32 t;
    grGetYakuReferencePositionAndVectors(p->yaku_gobj, &a, &b, &c);
    if (p->slide_timer != 0) {
        vsub((Vec3*)&p->gondola_ofs.x, 1.0f / (f32)p->slide_timer);
        p->slide_timer = p->slide_timer - 1;
        t = (f32)p->slide_timer / 30.0f;
    } else {
        t = 0.0f;
    }
    if (t) {
        lbvector_Slerp(&c, &p->up, t, &c);
        lbvector_Slerp(&b, &p->dir, t, &b);
    }
    Enemy_SetOrientation(p, &b, &c);
    {
        Vec3 sum;
        sum.x = a.x + p->gondola_ofs.x;
        sum.y = a.y + p->gondola_ofs.y;
        sum.z = a.z + p->gondola_ofs.z;
        p->vel.x = sum.x - p->pos.x;
        p->vel.y = sum.y - p->pos.y;
        p->vel.z = sum.z - p->pos.z;
    }
}

void emGondola_Coll(EmWork* p) {
    Enemy_AirEnvColl(p, NULL);
}
