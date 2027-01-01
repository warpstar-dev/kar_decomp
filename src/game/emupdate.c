#include "game/enemy.h"
#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "game/emwork.h"
#include "game/emupdate.h"
#include "game/vecinline.h"
extern f32 K_122;

void EnemyActor_FlyForward(EmWork* p) {
    Mtx m;
    Vec3 c;
    Vec3 out;
    Vec3* a = &p->dir;
    Vec3* b = &p->up;

    c = vecCross(b, a);
    m[0][0] = c.x;
    m[1][0] = c.y;
    m[2][0] = c.z;
    m[0][1] = b->x;
    m[1][1] = b->y;
    m[2][1] = b->z;
    m[0][2] = a->x;
    m[1][2] = a->y;
    m[2][2] = a->z;
    m[0][3] = m[1][3] = m[2][3] = 0.0f;
    PSMTXMultVec(m, &p->local_move, &out);
    p->pos.x += out.x;
    p->pos.y += out.y;
    p->pos.z += out.z;
}

void EnemyActor_TurnMovement(EmWork* p) {
    Vec3 v;
    f32 s;

    if (Enemy_VecIsZero(&p->vel) != 0) {
        return;
    }
    if (0.0f != p->turn_blend) {
        p->turn_blend = p->turn_blend - 0.05f;
        if (p->turn_blend > 0.0f) {
            lbvector_Lerp(&p->turn_to_dir, &p->turn_from_dir, &v, p->turn_blend);
            if (Enemy_VecIsZero(&v) != 0) {
                v = p->turn_from_dir;
            }
            lbvector_NormalizeWithAxisFallback(&v, &v);
            Enemy_SetOrientation(p, &v, &p->up);
        } else {
            p->turn_blend = 0.0f;
            Enemy_SetOrientation(p, &p->turn_to_dir, &p->up);
        }
    }
    s = p->attr.speed;
    p->vel.x = p->dir.x * s;
    p->vel.y = p->dir.y * s;
    p->vel.z = p->dir.z * s;
}

void EnemyActor_FlyMovement(EmWork* p) {
    Vec3 t;
    Vec3 v;
    Vec3 d;
    f32 s;
    f32 m;
    HSD_JObj* jobj;

    switch (p->data->attr->motion_mode) {
    case 1:
        p->orbit_angle = p->orbit_angle + p->move_step;
        if (p->orbit_angle < 0.0f) {
            p->orbit_angle += 6.283185307179586;
        } else if (p->orbit_angle > 6.283185307179586) {
            p->orbit_angle -= 6.283185307179586;
        }
        v = p->dir_initial;
        lbvector_RotateAboutAxis(&v, &p->up_initial, p->orbit_angle);
        s = p->data->attr->fly_radius;
        p->pos.x = v.x * s + p->pos_initial.x;
        p->pos.y = v.y * s + p->pos_initial.y;
        p->pos.z = v.z * s + p->pos_initial.z;
        break;
    case 2:
        m = PSVECMag(&p->orbit_offset);
        if (m <= 0.5f) {
            s = 1.0f;
        } else {
            s = 1.1f * p->data->attr->fly_radius - m;
            if (s <= 0.2f) {
                s = 0.2f;
            } else if (s > 1.0f) {
                s = 1.0f;
            }
        }
        s = p->move_step * s;
        p->orbit_offset.x = p->move_dir.x * s + p->orbit_offset.x;
        p->orbit_offset.y = p->move_dir.y * s + p->orbit_offset.y;
        p->orbit_offset.z = p->move_dir.z * s + p->orbit_offset.z;
        if (PSVECMag(&p->orbit_offset) >= p->data->attr->fly_radius) {
            t.x = p->pos_initial.x + p->orbit_offset.x;
            t.y = p->pos_initial.y + p->orbit_offset.y;
            t.z = p->pos_initial.z + p->orbit_offset.z;
            d.x = p->pos_initial.x - t.x;
            d.y = p->pos_initial.y - t.y;
            d.z = p->pos_initial.z - t.z;
            lbvector_NormalizeWithAxisFallback(&d, &d);
            if (Enemy_VecIsZero(&d) != 0) {
                OSReport("emUpdateWaitAir    distance is Zero\n");
                __assert("emupdate.c", 0x97, "0");
            } else if (Enemy_VecEqual(&p->move_dir, &d) == 0) {
                lbvector_RotateAboutAxis(&d, &p->up_initial,
                            K_122 *
                                (2.0f * (HSD_Randf() - 0.5f)));
                p->move_dir = d;
            }
            lbvector_NormalizeWithAxisFallback(&p->move_dir, &p->move_dir);
            s = p->move_step;
            p->orbit_offset.x = p->move_dir.x * s + p->orbit_offset.x;
            p->orbit_offset.y = p->move_dir.y * s + p->orbit_offset.y;
            p->orbit_offset.z = p->move_dir.z * s + p->orbit_offset.z;
        }
        p->pos.x = p->pos_initial.x + p->orbit_offset.x;
        p->pos.y = p->pos_initial.y + p->orbit_offset.y;
        p->pos.z = p->pos_initial.z + p->orbit_offset.z;
        break;
    }
    jobj = p->joints[1];
    HSD_JObjGetTranslation(jobj, &t);
    s = p->scale;
    p->pos.x = t.x * s + p->pos.x;
    p->pos.y = t.y * s + p->pos.y;
    p->pos.z = t.z * s + p->pos.z;
}
__declspec(section ".sdata2") f32 K_122 = 1.2217305f;
