#include "types.h"
#include "game/emcommonstate.h"
#include "game/emwork.h"
#include "game/grlib.h"
#include "game/empass.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/enemy.h"

void emRailRun_Enter(EmWork* p) {
    f32 tmp;
    f32 t;
    if (p->kind < EMKIND_TAC) {
        p->rail_phase = 1;
        p->ground_or_air = 1;
        Enemy_ClearAccelAndVelocity(p);
        Enemy_ClearPassHistory(p);
        p->saved_ground_offset = p->ground_offset;
        p->ground_offset = 0.1f;
        grGetRailPoint(p->rail_id, p->rail_t, &p->rail_pos, &p->rail_dir, &p->rail_up);
        p->rail_length = grGetRailLength(p->rail_id);
        grGetRailThrustParam(p->rail_id, &tmp, &p->var_rail_thrust, p->rail_t);
        p->rail_step = 1.0f / p->rail_length;
        p->rail_step = p->rail_step * p->attr.speed;
        t = p->saved_ground_offset;
        p->rail_ofs.x = p->pos.x - p->up.x * t;
        p->rail_ofs.y = p->pos.y - p->up.y * t;
        p->rail_ofs.z = p->pos.z - p->up.z * t;
        p->rail_ofs.x = p->rail_ofs.x - p->rail_pos.x;
        p->rail_ofs.y = p->rail_ofs.y - p->rail_pos.y;
        p->rail_ofs.z = p->rail_ofs.z - p->rail_pos.z;
        p->rail_ofs_weight = 1.0f;
        Enemy_SetOrientation(p, &p->rail_dir, &p->rail_up);
        Enemy_ActionStateChange(p, 0xC, 0.0f, 0x12, 1.0f, 0.0f);
        p->pass.fall_frames = 0;
        if (p->linked_enemy != NULL) {
            Enemy_ActionStateChange(p->linked_enemy->user_data, 0xE, 0.0f, 0, 1.0f, 0.0f);
        }
    }
}

void emRailRun_Phys(EmWork* p) {
    f32 tmp;
    f32 t;
    f32 old;
    f32 s;
    s32 idx;
    if (p->rail_phase == 1) {
        p->rail_t = p->rail_t + p->rail_step;
        t = p->rail_t * p->rail_length + p->rail_step;
        if (t > p->rail_length) {
            idx = grGetNextRail(p->rail_id);
            if (idx == -1) {
                p->pass.new_dir = 1;
                p->pass.dir = p->pass.new_dir;
                EnemyPath_FindNearestSpline(p);
                p->pass.prev_spline_idx = p->pass.spline_idx;
                if (p->kind < EMKIND_VCL_BROOM) {
                    EnemyPath_Attach(p, 0);
                    EnemyPath_ChooseDir(p);
                }
                s = p->attr.speed;
                tmp = s;
                p->vel.x = p->dir.x * s;
                p->vel.y = p->dir.y * s;
                p->vel.z = p->dir.z * s;
                Enemy_UpdateGravity(p);
                s = p->pass.gravity;
                p->accel.x = p->gravity_dir.x * s;
                p->accel.y = p->gravity_dir.y * s;
                p->accel.z = p->gravity_dir.z * s;
                p->move_target = p->pos;
                p->rail_phase = 2;
                emRailRun_End(p);
                return;
            }
            grGetNextRails(p->rail_id, p->next_rails);
            p->rail_id = p->next_rails[idx];
            old = p->rail_length;
            p->rail_length = grGetRailLength(p->rail_id);
            p->rail_t = (t - old) / p->rail_length;
            grGetRailThrustParam(p->rail_id, &tmp, &p->var_rail_thrust, p->rail_t);
            p->rail_step = 1.0f / p->rail_length;
            p->rail_step = p->rail_step * p->attr.speed;
        }
        grGetRailPoint(p->rail_id, p->rail_t, &p->rail_pos, &p->rail_dir, &p->rail_up);
        if (p->rail_ofs_weight > 0.0f) {
            s = p->rail_ofs_weight;
            p->pos.x = p->rail_ofs.x * s + p->rail_pos.x;
            p->pos.y = p->rail_ofs.y * s + p->rail_pos.y;
            p->pos.z = p->rail_ofs.z * s + p->rail_pos.z;
        } else {
            p->pos = p->rail_pos;
        }
        if (p->rail_ofs_weight > 0.0f) {
            p->rail_ofs_weight = p->rail_ofs_weight - 0.05f;
            if (p->rail_ofs_weight <= 0.0f) {
                p->rail_ofs_weight = 0.0f;
                p->rail_ofs = var_emZeroVec;
            }
        }
        Enemy_SetOrientation(p, &p->rail_dir, &p->rail_up);
        s = p->saved_ground_offset;
        p->pos.x = p->up.x * s + p->pos.x;
        p->pos.y = p->up.y * s + p->pos.y;
        p->pos.z = p->up.z * s + p->pos.z;
    }
}

void emRailRun_Coll(struct EmWork* p) {
    Enemy_UpdateEnvSphere(p);
}

void emRailRun_End(EmWork* p) {
    f32 s;
    void (*cb)(EmWork*);
    p->no_lock_on = 0;
    p->ground_offset = p->saved_ground_offset;
    p->rail_phase = 0;
    p->rail_cooldown = 0xA;
    if (p->ground_or_air == 1) {
        Enemy_UpdateGravity(p);
        s = p->attr.gravity;
        p->accel.x = p->gravity_dir.x * s;
        p->accel.y = p->gravity_dir.y * s;
        p->accel.z = p->gravity_dir.z * s;
    }
    cb = p->rail_exit_cb;
    if (cb != NULL) {
        cb(p);
    } else {
        EventActor_Destroy(p->gobj);
    }
}
