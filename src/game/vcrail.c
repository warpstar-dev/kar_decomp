#include "types.h"
#include "game/vcwork.h"
#include "game/mpcoll.h"
#include "game/grlib.h"
#include "game/machine.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "game/plclearcheckerlib.h"
#include "game/vcdata.h"

s32 vcCheckRail(VcWork* p) {
    f32 x, y;
    s32 h;
    if (!p->wait_stop && !p->no_rail_attach && !p->on_rail) {
        h = mpGetSavedRailContact(p->env_sphere, &x, &y);
        if (grIsInvalidRail(h) == 0) {
            if (p->rail_exit_timer == 0 || p->var_exit_rail_group != grGetRailGroup(h)) {
                if (vcStartRail(p, h, x, y) != 0) return 1;
            }
        }
    }
    return 0;
}

s32 vcStartRail(VcWork* p, s32 rail_id, f32 param, f32 y) {
    Vec3 tan;
    Vec3 nrm;
    Vec3 pos;
    f32 d;
    f32 dx, dy, dz;
    void (*f)(VcWork*, f32);
    dx = p->pos.x - p->prev_pos.x;
    dy = p->pos.y - p->prev_pos.y;
    dz = p->pos.z - p->prev_pos.z;
    grGetRailPoint(rail_id, param, &pos, &tan, &nrm);
    d = tan.x * dx + tan.y * dy + tan.z * dz;
    if (vcAdvanceRailParam(p, &rail_id, &param, d, 0) == 0) {
        p->mv.rail.rail_id = rail_id;
        p->mv.rail.param = param;
        p->mv.rail.speed = d;
        vcUpdateRailFrame(p);
        vcUpdateLiftPos(p);
        p->mv.rail.speed = p->mv.rail.tangent.x * dx + p->mv.rail.tangent.y * dy + p->mv.rail.tangent.z * dz;
        p->mv.rail.blend_offset.x = p->pos.x - p->mv.rail.pos.x;
        p->mv.rail.blend_offset.y = p->pos.y - p->mv.rail.pos.y;
        p->mv.rail.blend_offset.z = p->pos.z - p->mv.rail.pos.z;
        p->mv.rail.blend_frames = stc_vcCommonParam->rail_blend_time;
        if (p->lift_accum < 0.0f) {
            p->lift_accum = 0.0f;
        }
        f = vcKindDescTable[p->kind]->rail_enter;
        if (f != NULL) {
            f(p, y);
        }
        vcSetGrounded(p);
        vcSetRailThrust(p);
        p->wall_turn = 0.0f;
        vcClearSkidOffset(p);
        plRecordRail(vcGetRiderPly(p), rail_id);
        return 1;
    }
    return 0;
}

void vcApplyRailDrag(VcWork* p) {
    f32 v = p->mv.rail.speed;
    f32 sq, d;
    if (v < 0.0f) {
        v = -v;
    }
    if (v > 1e-05f) {
        sq = v * v;
        d = stc_vcCommonParam->drag_scale * (sq * (p->thrust * grGetAirDensity()));
        p->drag_sum += sq;
        if (p->mv.rail.speed > 0.0f) {
            d = -d;
        }
        p->mv.rail.speed += d;
    }
}

s32 vcAdvanceRailParam(VcWork* p, s32* h, f32* x, f32 d, s32 flag) {
    s32 tbl[3];
    s32 n;
    s32 v;
    f32 len = grGetRailLength(*h);
    d = *x * len + d;
    while (1) {
        if (d > len) {
            d -= len;
            n = grGetNextRail(*h);
            if (n == -1) {
                if (flag != 0) {
                    vcLeaveRailAtEnd(p, d);
                }
                return 1;
            }
            grGetNextRails(*h, tbl);
            if (p->nml_stickY >= stc_vcCommonParam->stick_tilt_y) {
                v = tbl[2];
            } else if (p->nml_stickY <= -stc_vcCommonParam->stick_tilt_y) {
                v = tbl[0];
            } else {
                v = -1;
            }
            if (v == -1) {
                v = tbl[n];
            }
            *h = v;
            len = grGetRailLength(*h);
        } else if (d < 0.0f) {
            n = grGetPrevRail(*h);
            if (n == -1) {
                if (flag != 0) {
                    vcLeaveRailAtEnd(p, d);
                }
                return 1;
            }
            grGetPrevRails(*h, tbl);
            *h = tbl[n];
            len = grGetRailLength(*h);
            d += len;
        } else {
            break;
        }
    }
    *x = d / len;
    if (*x < 0.0f) {
        *x = 0.0f;
    } else if (*x > 1.0f) {
        *x = 1.0f;
    }
    return 0;
}

void vcUpdateRailPos(VcWork* p) {
    Vec3 b;
    Vec3 a;
    f32 t;
    f32 sx, sy, sz;
    if (p->mv.rail.blend_frames != 0) {
        Vec3 d;
        f32 s = 1.0f / (f32)p->mv.rail.blend_frames;
        d.x = p->mv.rail.blend_offset.x * s;
        d.y = p->mv.rail.blend_offset.y * s;
        d.z = p->mv.rail.blend_offset.z * s;
        p->mv.rail.blend_offset.x = p->mv.rail.blend_offset.x - d.x;
        p->mv.rail.blend_offset.y = p->mv.rail.blend_offset.y - d.y;
        p->mv.rail.blend_offset.z = p->mv.rail.blend_offset.z - d.z;
        p->mv.rail.blend_frames--;
        t = (f32)p->mv.rail.blend_frames / (f32)stc_vcCommonParam->rail_blend_time;
    } else {
        t = 0.0f;
    }
    vcUpdateRailFrame(p);
    vcUpdateLiftPos(p);
    if (t) {
        lbvector_Slerp(&p->mv.rail.normal, &p->up, t, &b);
        lbvector_SlerpAboutAxis(&p->mv.rail.tangent, &p->forward, &b, &a, t);
    } else {
        b = p->mv.rail.normal;
        a = p->mv.rail.tangent;
    }
    vcSetOrientation(p, &a, &b);
    sx = p->mv.rail.lift_pos.x + p->mv.rail.blend_offset.x;
    sy = p->mv.rail.lift_pos.y + p->mv.rail.blend_offset.y;
    sz = p->mv.rail.lift_pos.z + p->mv.rail.blend_offset.z;
    p->vel.x = sx - p->pos.x;
    p->vel.y = sy - p->pos.y;
    p->vel.z = sz - p->pos.z;
}

void vcAddRailVel(VcWork* p, Vec3* v) {
    p->mv.rail.speed += p->mv.rail.tangent.x * v->x + p->mv.rail.tangent.y * v->y + p->mv.rail.tangent.z * v->z;
}

void vcLeaveRailAtEnd(VcWork* p, f32 x) {
    Vec3 pos;
    Vec3 b;
    Vec3 a;
    f32 qx, qy, qz;
    f32 ax, ay, az;
    s32 h = p->mv.rail.rail_id;
    f32 t = x < 0.0f ? 0.0f : 1.0f;
    grGetRailPoint(h, t, &pos, &a, &b);
    ax = a.x * x;
    ay = a.y * x;
    az = a.z * x;
    pos.x += p->mv.rail.blend_offset.x;
    pos.y += p->mv.rail.blend_offset.y;
    pos.z += p->mv.rail.blend_offset.z;
    {
        f32 s = p->lift_accum;
        f32 bx = b.x * s;
        f32 by = b.y * s;
        f32 bz = b.z * s;
        pos.x += bx;
        pos.y += by;
        pos.z += bz;
    }
    qx = pos.x + ax;
    qy = pos.y + ay;
    qz = pos.z + az;
    p->vel.x = qx - p->pos.x;
    p->vel.y = qy - p->pos.y;
    p->vel.z = qz - p->pos.z;
    p->pos.x = qx - p->mv.rail.blend_offset.x;
    p->pos.y = qy - p->mv.rail.blend_offset.y;
    p->pos.z = qz - p->mv.rail.blend_offset.z;
    p->var_exit_rail_group = grGetRailGroup(p->mv.rail.rail_id);
    p->rail_exit_timer = 0x3C;
    vcEnterDefaultState(p);
}

void vcUpdateRailFrame(VcWork* p) {
    grGetRailPoint(p->mv.rail.rail_id, p->mv.rail.param, &p->mv.rail.pos, &p->mv.rail.tangent, &p->mv.rail.normal);
}

void vcUpdateLiftPos(VcWork* p) {
    f32 t = p->lift_accum;
    p->mv.rail.lift_pos.x = p->mv.rail.normal.x * t + p->mv.rail.pos.x;
    p->mv.rail.lift_pos.y = p->mv.rail.normal.y * t + p->mv.rail.pos.y;
    p->mv.rail.lift_pos.z = p->mv.rail.normal.z * t + p->mv.rail.pos.z;
}

void vcSetRailThrust(VcWork* p) {
    p->thrust = stc_vcCommonParam->rail_thrust;
}

void vcStartRailFromSave(VcWork* p, VcWorkSave* d) {
    void (*f)(VcWork*, f32);
    p->mv.rail.rail_id = d->mv.rail.rail_id;
    p->mv.rail.param = d->mv.rail.param;
    p->mv.rail.speed = d->mv.rail.speed;
    *&p->mv.rail.pos = d->mv.rail.pos;
    p->mv.rail.lift_pos = d->mv.rail.lift_pos;
    p->mv.rail.tangent = d->mv.rail.tangent;
    p->mv.rail.normal = d->mv.rail.normal;
    p->mv.rail.blend_offset = d->mv.rail.blend_offset;
    p->mv.rail.blend_frames = d->mv.rail.blend_frames;
    f = vcKindDescTable[p->kind]->rail_enter;
    if (f != NULL) {
        f(p, 0.0f);
    }
    vcSetGrounded(p);
    p->thrust = stc_vcCommonParam->rail_thrust;
    vcClearSkidOffset(p);
}
