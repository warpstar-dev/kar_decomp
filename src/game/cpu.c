#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "msl/math.h"
#include "msl/runtime.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/grlib.h"
#include "game/cpwork.h"
#include "game/stage.h"
#include "game/hitcoll.h"
#include "game/emwork.h"
#include "game/cpdata.h"
#include "game/rdwork.h"
#include "game/vcwork.h"
#include "game/itwork.h"
#include "game/wnwork.h"
#include "game/gmglobal.h"
#include "game/lbvector.h"
#include "game/cmlib.h"
#include "game/lbairride.h"
#include "game/mpcoll.h"
#include "game/lbkdcoll.h"
#include "game/grkdtree.h"
#include "game/plclearchecker.h"
#include "game/grcoursespline.h"
#include "game/machine.h"
#include "game/cpmapdata.h"
#include "game/gryakulib.h"
#include "game/grglobal.h"
#include "game/plwork.h"
#include "game/grrangespline.h"
#include "game/lbspline.h"
#include "game/ground.h"
#include "game/rdstate.h"
#include "game/vecinline.h"

void cpInitJumpZones(void) {
    s32 n;
    s32 cnt;
    s32 i;
    s32 k;
    Vec3 pos;

    cpGlobal.cpuBuffNum = 0;
    n = grGetZoneNum();
    cnt = 0;
    for (i = 0; i < n; i++) {
        if (grIsSuperJumpZone(i) != 0 || grIsJumpZone(i) != 0) {
            cnt++;
        }
    }
    if (cnt > 0) {
        cpGlobal.zones = HSD_Alloc(cnt * sizeof(CpZone));
        cnt = 0;
        for (i = 0; i < n; i++) {
            if (grIsSuperJumpZone(i) != 0) {
                k = 1;
            } else if (grIsJumpZone(i) != 0) {
                k = 0;
            } else {
                continue;
            }
            cpGlobal.zones[cnt].id = i;
            cpGlobal.zones[cnt].flag = (k != 0);
            grGetZoneTranslate(i, &pos);
            cpGlobal.zones[cnt].pos = pos;
            cnt++;
        }
        cpGlobal.entry_num = cnt;
    } else {
        cpGlobal.zones = NULL;
        cpGlobal.entry_num = 0;
    }
}

typedef struct CpRoutePos {
    s32 id;
    f32 t;
    f32 speed;
} CpRoutePos;
/* 80266584: cpProfile, cpu.c's per-frame copy of the rider's machine profile row (Rider_CPUBeginFrame: cpmapdata_GetCurrentProfile*) */
typedef struct CpProfile {
    f32 str_cos;         /* Rider_CPUClassifyRoute: a route corner whose cosine exceeds it is straight ("str") */
    f32 sl_cos;          /* Rider_CPUClassifyRoute: above it a bend ("l" / "r"), at or below it the sharp class ("sl" / "sr", "cl" / "cr") */
    f32 pushdrift_angle; /* Rider_CPUCheckPushDrift: forward-to-route angle beyond which push-drift is wanted */
} CpProfile;
s32 Rider_CPUWalkRoute(RdWork* o, CpRoutePos* in, CpRoutePos* out, HSD_Spline* (*getSpline)(s32), f32 minDot, f32 dist);
CpGlobal cpGlobal;
s32 cpMachineSplineId[23];
Vec3 cpLookAheadPos;
Vec3 cpPointGoalPos;
Vec3 cpAirGoalPos;
Vec3 cpRecoPos;
Vec3 cpRockPos;
char cpRangePath[0x7D0];
CpProfile cpProfile;
CpContactList cpContactList;
Vec3 cpDededeEscapePos;
CpTargetList cpTargetList;
CpRoute cpRoute;
/* never called: makes mwcc emit the .bss objects in address order; dead-stripped by mwld */
void w53g_bssorder(void** o) {
    o[0] = (void*)&cpGlobal;
    o[1] = (void*)&cpMachineSplineId;
    o[2] = (void*)&cpLookAheadPos;
    o[3] = (void*)&cpPointGoalPos;
    o[4] = (void*)&cpAirGoalPos;
    o[5] = (void*)&cpRecoPos;
    o[6] = (void*)&cpRockPos;
    o[7] = (void*)&cpRangePath;
    o[8] = (void*)&cpProfile;
    o[9] = (void*)&cpContactList;
    o[10] = (void*)&cpDededeEscapePos;
    o[11] = (void*)&cpTargetList;
    o[12] = (void*)&cpRoute;
}
s32 cpMachineScanSlot;

/* The helpers that are plain `static` in this file are compiled ahead of the functions that use them: that is why their
 * constants stand in front of the file's other literals. The linker drops their out-of-line copies. */
static void wiggle(RdWork* gobj)
{
    if (HSD_Randf() > 0.5f) {
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x81);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_Wait, 1);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x7F);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_Wait, 1);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x81);
        cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_End);
    } else {
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x7F);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_Wait, 1);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x81);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_Wait, 1);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x7F);
        cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_End);
    }
}

void Rider_InitCPU(RdWork* p, s32 mode, s32 level) {
    CpWork* c;
    u32 i;

    if (p->cpu == NULL) {
        CpGlobal* m = &cpGlobal;
        CpWork* buf;
        if (m->cpuBuffNum == Cp_Cpu_Max) {
            __assert("cpu.c", 0xE5, "cpGlobal.cpuBuffNum!=Cp_Cpu_Max");
        }
        buf = HSD_Alloc(sizeof(CpWork));
        cpGlobal.cpuBuff[m->cpuBuffNum] = buf;
        m->cpuBuffNum++;
        p->cpu = buf;
    }
    c = p->cpu;
    if (mode == 0) {
        c->mode = cpdata_GetDefaultMode(p);
    } else {
        c->mode = mode;
    }
    c->rule = gmGetRule();
    c->stage_kind = stGetCurrentStageKind();
    c->nav_target_pos.x = c->nav_target_pos.y = c->nav_target_pos.z = 0.0f;
    c->stickX = 0;
    c->stickY = 0;
    c->buttons = 0;
    c->level = level;
    c->skill_rand = HSD_Randf();
    c->tlv = 0;
    c->frame = 0;
    c->base_action = Cp_Action_Run;
    c->action = Cp_Action_Run;
    if (grHasRangeData() != 0) {
        grFindNearestRangePosition(&p->pos, &c->id, &c->param);
    } else {
        c->id = -1;
    }
    c->dir = 0.0f;
    c->br = -1;
    c->target_item = 0;
    c->target_machine = 0;
    c->rival_ply = 5;
    c->waypoint = 0;
    c->goal_pos = 0;
    c->rock_pos = 0;
    c->kd_query = fn_grkdtree_AllocQueryObject();
    c->target_zone = -1;
    c->count = 0;
    c->path.flags.valid = 0;
    c->stuck_pos.x = c->stuck_pos.y = c->stuck_pos.z = 0.0f;
    c->stuck_pos_frames = 0;
    c->ignore = -1;
    c->panel = -1;
    c->stuck_dir_frames = 0;
    c->stutter_step = 0;
    c->city_frames = 0;
    c->status_flags.var_dedede_chase = 0;
    c->phase_timer = 1200;
    cpcmdscript_ResetCommandStreamState(p);
    c->br_off_timer = 0;
    cpMachineScanSlot = 0;
    for (i = 0; (s32) i < 23; i++) {
        cpMachineSplineId[i] = -1;
    }
}

static f32 cpVec_Normalize(Vec3* in, Vec3* out) {
    f32 len = PSVECMag((Vec3*)in);
    f32 inv;
    f32 one;
    if (len < 1e-5f) {
        return 0.0f;
    }
    one = 1.0f;
    inv = one / len;
    out->x = in->x * inv;
    out->y = in->y * inv;
    out->z = in->z * inv;
    if (out->x >= one) {
        out->x = one;
        out->y = 0.0f;
        out->z = 0.0f;
    } else if (out->x <= -1.0f) {
        out->x = -1.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else if (out->y >= one) {
        out->x = 0.0f;
        out->y = one;
        out->z = 0.0f;
    } else if (out->y <= -1.0f) {
        out->x = 0.0f;
        out->y = -1.0f;
        out->z = 0.0f;
    } else if (out->z >= one) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = one;
    } else if (out->z <= -1.0f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = -1.0f;
    }
    return len;
}

/* a plain static here and not next to its caller Rider_CPURivalSelect: the constant stands at this place of the pool (the linker drops
 * the out-of-line copy) */
static BOOL isBehindDedede(CpWork* o)
{
    if (o->mode == Cp_Mode_Dedede) {
        return 0;
    }
    if (gmGetStadiumHpRatioGap() < -0.15f) {
        return 1;
    }
    return 0;
}

static inline Vec3 getForward(RdWork* self)
{
    Vec3 p;
    HSD_GObj* g = self->machine_gobj;
    if (g != NULL) {
        p = ((VcWork*)g->user_data)->base_forward;
    } else {
        p = self->forward;
    }
    return p;
}

static inline void clearTargets(CpWork* q)
{
    q->target_item = 0;
    q->target_machine = 0;
    q->target_enemy = 0;
    q->waypoint = 0;
}

static void backOff(RdWork* o, CpWork* q, s32 cur) {
    f32 s;
    Vec3 dir;
    Vec3 pt;
    Vec3 ofs;
    s32 id;
    f32 t;
    q->tlv = 0;
    clearTargets(q);
    dir = getForward(o);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    for (s = 10.0f; s < 200.0f; s += 10.0f) {
        ofs.x = dir.x * s;
        ofs.y = dir.y * s;
        ofs.z = dir.z * s;
        pt.x = o->pos.x + ofs.x;
        pt.y = o->pos.y + ofs.y;
        pt.z = o->pos.z + ofs.z;
        if (grFindNearestRangePosition(&pt, &id, &t) != 0 && id != -1 && id != cur) {
            q->ignore = cur;
            q->ignore_ofs = ofs;
            q->id = -1;
            q->br = -1;
            return;
        }
    }
}

static s32 isStuckPos(RdWork* k)
{
    CpWork* c = k->cpu;

    if (k->race_started && PSVECSquareDistance(&k->pos, &c->stuck_pos) < 16.0f) {
        c->stuck_pos_frames++;
        if (c->stuck_pos_frames > 0xF0) {
            c->stuck_pos_frames = 0;
            return 1;
        }
    } else {
        c->stuck_pos = k->pos;
        c->stuck_pos_frames = 0;
    }
    return 0;
}

static s32 isStuckDir(RdWork* k)
{
    CpWork* c = k->cpu;
    Vec3 v;
    Vec3 n;

    if (k->machine_gobj != NULL) {
        MachineGObj_GetPosDelta(k->machine_gobj, &v);
    } else {
        v = k->vel;
    }
    n = getForward(k);
    if (k->race_started && (PSVECMag(&v) < 0.1f ||
                      v.x * n.x + v.y * n.y + v.z * n.z < 0.0f)) {
        c->stuck_dir_frames++;
        if (c->stuck_dir_frames > 0x3C) {
            c->stuck_dir_frames = 0;
            return 1;
        }
    } else {
        c->stuck_dir_frames = 0;
    }
    return 0;
}

static void Rider_CPUResolveTargetPos(RdWork* obj, s32 id, f32 t, Vec3* out)
{
    Vec3 dir;
    Vec3 v;
    Vec3 p;
    f32 d[4];
    CpWork* kart;
    GrRangeSpline* sp;
    HSD_Spline* s2;
    f32 step;
    s32 sgn;
    s32 i;
    s32 best;
    f32 m;
    f32 dot;

    kart = obj->cpu;
    if (id == -1) {
        return;
    }
    sp = grGetRangeSpline(id);
    if (sp == NULL) {
        OSReport("can t get sp (id=%d)\n", id);
        __assert("cpu.c", 0x3F2, "sp");
    }
    sgn = 0;
    step = 100.0f / sp->spline.totalLength;
    if (kart->path.flags.valid) {
        for (i = 0; i < kart->path.flags.cnt; i++) {
            if (kart->path.slots[i].id == id) {
                if (kart->path.slots[i].dir == 0) {
                    sgn = 1;
                } else {
                    sgn = -1;
                }
                break;
            }
        }
    }
    if (sgn == 0) {
        dir.x = kart->nav_target_pos.x - obj->pos.x;
        dir.y = kart->nav_target_pos.y - obj->pos.y;
        dir.z = kart->nav_target_pos.z - obj->pos.z;
        cpVec_Normalize(&dir, &dir);
        splArcLengthTangent(&v, &sp->spline, t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t));
        cpVec_Normalize(&v, &v);
        dot = vlInner(&dir, &v);
        if (dot > 0.7f) {
            sgn = 1;
        } else if (dot < -0.7f) {
            sgn = -1;
        } else {
            s2 = grGetLeftRangeSpline(id);
            if (sp == NULL) {
                OSReport("can t get sp (id=%d)\n", id);
                __assert("cpu.c", 0x421, "sp");
            }
            splArcLengthTangent(&v, s2, 0.0f);
            v.x = -v.x;
            v.y = -v.y;
            v.z = -v.z;
            if (cpVec_Normalize(&v, &v) > 1e-5f) {
                d[0] = vlInner(&dir, &v);
            } else {
                d[0] = 0.0f;
            }
            splArcLengthTangent(&v, s2, 1.0f);
            if (cpVec_Normalize(&v, &v) > 1e-5f) {
                d[1] = vlInner(&dir, &v);
            } else {
                d[1] = 0.0f;
            }
            s2 = grGetRightRangeSpline(id);
            if (sp == NULL) {
                OSReport("can t get sp (id=%d)\n", id);
                __assert("cpu.c", 0x439, "sp");
            }
            splArcLengthTangent(&v, s2, 0.0f);
            v.x = -v.x;
            v.y = -v.y;
            v.z = -v.z;
            if (cpVec_Normalize(&v, &v) > 1e-5f) {
                d[2] = vlInner(&dir, &v);
            } else {
                d[2] = 0.0f;
            }
            splArcLengthTangent(&v, s2, 1.0f);
            if (cpVec_Normalize(&v, &v) > 1e-5f) {
                d[3] = vlInner(&dir, &v);
            } else {
                d[3] = 0.0f;
            }
            m = -1.0f;
            for (i = 0; i < 4; i++) {
                if (d[i] > m) {
                    best = i;
                    m = d[i];
                }
            }
            if (best == 0 || best == 2) {
                sgn = -1;
            } else {
                sgn = 1;
            }
        }
    }
    if (sgn > 0) {
        if (t + step <= 1.0f) {
            splArcLengthPoint(&p, &sp->spline, t + step);
        } else {
            splArcLengthPoint(&p, &sp->spline, 1.0f);
        }
    } else {
        if (t - step >= 0.0f) {
            splArcLengthPoint(&p, &sp->spline, t - step);
        } else {
            splArcLengthPoint(&p, &sp->spline, 0.0f);
        }
    }
    *out = p;
}

static void steerToNearestZone(RdWork* o, CpGlobal* mm) {
    CpWork* q3;
    Vec3* best;
    CpZone* e;
    s32 n;
    f32 bestd;
    f32 dist;
    f32 dy;
    f32 zero;
    f32 lim;
    q3 = o->cpu;
    if ((gmIsInStadium() != 0 || gmIsInCity() != 0) && o->machine_gobj != NULL &&
        q3->nav_target_pos.y - o->pos.y > 15.0f) {
        best = NULL;
        zero = 0.0f;
        lim = 2.0f;
        for (n = 0; n < mm->entry_num; n++) {
            e = &mm->zones[n];
            dy = e->pos.y - o->pos.y;
            if (dy < zero) {
                dy = -dy;
            }
            if (dy < lim) {
                dist = PSVECSquareDistance(&e->pos, &o->pos);
                if (dist < 62500.0f && (best == NULL || bestd > dist)) {
                    bestd = dist;
                    best = &mm->zones[n].pos;
                }
            }
        }
        if (best != NULL) {
            q3->steer_target_pos = *best;
        }
    }
}

static void setLookAheadWaypoint(RdWork* gobj) {
    CpWork* q = gobj->cpu;
    HSD_Spline* spl;
    f32 span;
    f32 t0;
    f32 t1;
    Vec3 a, b, d;

    if (gobj->course_pos.id == -1) {
        q->waypoint = NULL;
        return;
    }
    spl = grGetConnectSpline(gobj->course_pos.id);
    if (spl != NULL) {
        span = 40.0f;
        span /= spl->totalLength;
        if (span > 0.5f) {
            span = 0.5f;
        }
        t0 = gobj->course_pos.t;
        t1 = t0 + span;
        if (t1 > 1.0f) {
            t0 = 1.0f - span;
            t1 = 1.0f;
        }
        splArcLengthPoint(&a, spl, t0);
        splArcLengthPoint(&b, spl, t1);
        d.x = b.x - a.x;
        d.y = b.y - a.y;
        d.z = b.z - a.z;
        if (cpVec_Normalize(&d, &d) > 1e-5f) {
            vecScaleAdd(&cpLookAheadPos, &d, 200.0f, &gobj->pos);
            q->waypoint = &cpLookAheadPos;
            return;
        }
        q->waypoint = NULL;
        return;
    }
    q->waypoint = NULL;
}

static inline BOOL isMachineAirborne(RdWork* p) {
    if (((void*)p->machine_gobj) != NULL) {
        if (MachineGObj_IsFlying(((void*)p->machine_gobj)) != 0 || MachineGObj_IsJumping(((void*)p->machine_gobj)) != 0) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}
static inline f32 fn_getRiseSpeed(RdWork* p) {
    HSD_GObj* g = p->machine_gobj;
    if (g != NULL) {
        VcWork* u = g->user_data;
        if (u->kind == 0) {
            if (u->star.air_noise_level > u->move_delta.y) {
                return u->star.air_noise_level;
            }
            return u->move_delta.y;
        }
        return u->move_delta.y;
    }
    return 0.0f;
}
s32 Rider_CPUSelectPanel(RdWork* p) {
    Vec3 pos;
    s32 idx[5];
    s32 val[5];
    s32 best = -1;
    s32 n;
    s32 t;
    BOOL flag;
    s32 i;
    s32 cnt;
    s32 r;
    s32 k;

    t = 5.0f - 2.0f * cpdata_GetLevelSkillFactor(p);
    n = (t < 1) ? 1 : ((t > 5) ? 5 : t);
    flag = isMachineAirborne(p) != 0;
    for (i = 0; i < n; i++) {
        idx[i] = -1;
        val[i] = -1;
    }
    cnt = grGetPointStrikePanelNum();
    for (i = 0; i < cnt; i++) {
        if (flag) {
            if (fn_getRiseSpeed(p) < 0.01f) {
                grGetPointStrikePanelPos(i, &pos);
                if (pos.y - p->pos.y > 20.0f) {
                    continue;
                }
            }
        }
        r = grGetPointStrikePanelScore(i);
        for (k = 0; k < n; k++) {
            if (val[k] < r) break;
        }
        if (k < n) {
            idx[k] = i;
            val[k] = r;
            if (best < k) {
                best = k;
            }
        }
    }
    if (best != -1) {
        return idx[HSD_Randi(best + 1)];
    }
    return -1;
}

static f32 getSpeed(HSD_GObj* p)
{
    if (p != NULL) {
        VcWork* r = p->user_data;
        if (r->kind == 0) {
            if (r->star.air_noise_level > r->move_delta.y) {
                return r->star.air_noise_level;
            }
            return r->move_delta.y;
        }
        return r->move_delta.y;
    }
    return 0.0f;
}

static void updatePointGoal(RdWork* o)
{
    CpWork* b = o->cpu;
    Vec3* t = &cpPointGoalPos;
    t->x = 640.0f;
    t->y = 80.0f;
    t->z = 0.0f;
    if (o->pos.x > 0.0f) {
        if (b->panel == -1 || !grGetPointStrikePanelScore(b->panel)) {
            b->panel = Rider_CPUSelectPanel(o);
        }
        if (b->panel != -1) {
            grGetPointStrikePanelPos(b->panel, &cpPointGoalPos);
            if (isMachineAirborne(o) && t->y - o->pos.y > 20.0f) {
                if (getSpeed(o->machine_gobj) < 0.01f) {
                    b->panel = Rider_CPUSelectPanel(o);
                }
            }
        }
        if (b->panel != -1) {
            grGetPointStrikePanelPos(b->panel, &cpPointGoalPos);
        }
    }
    b->goal_pos = &cpPointGoalPos;
}

static void updateAirGoal(RdWork* o)
{
    CpWork* b = o->cpu;
    Vec3* t = &cpAirGoalPos;
    *t = o->pos;
    if (b->stage_kind == 14 || b->stage_kind == 15) {
        cpAirGoalPos.z -= 1000.0f;
    } else if (b->stage_kind == 16) {
        if (t->x < -1960.0f) {
            t->x += 1000.0f;
        } else if (t->x < -1880.0f) {
            t->y += 267.0f;
            t->x += 1000.0f;
        } else if (t->x < -1865.0f) {
            t->y += 577.0f;
            t->x += 1000.0f;
        } else if (t->x < -1840.0f) {
            t->y += 1000.0f;
            t->x += 1000.0f;
        } else {
            t->x += 1000.0f;
        }
    }
    b->goal_pos = &cpAirGoalPos;
}

static inline f32 absf(f32 x) {
    return (x < 0.0f) ? -x : x;
}

static BOOL isSteep(RdWork* p, ItWork* u) {
    f32 d = PSVECDistance(&p->pos, &u->pos);
    f32 dy;
    f32 lim;
    if (d < 5.0f) {
        return FALSE;
    }
    dy = p->pos.y - u->pos.y;
    lim = 0.3f * d;
    if (lim > absf(dy)) {
        return FALSE;
    }
    return TRUE;
}

static f32 snapToSeg(CpRouteSeg* r, f32 t)
{
    f32 v;
    f32 best = 3.4028235e+38f;
    f32 res = t;
    s32 i;
    f32 d;

    for (i = 0; i < r->n; ++i) {
        if (r->lo[i] > t) {
            v = r->lo[i];
            d = v - t;
        } else if (r->hi[i] < t) {
            v = r->hi[i];
            d = t - v;
        } else {
            return t;
        }
        { if (best > d) {
            best = d;
            res = v;
        } }
    }
    return res;
}

/* plain statics here and not next to their callers Rider_CPUGetTraceDir and Rider_CPUEmitAbilityAction: the constants stand at
 * this place of the pool (the linker drops the out-of-line copies) */
static BOOL isAlongUp(f32 d)
{
    return d > 0.866f;
}

static f32 rateDiff(f32 b, f32 a)
{
    f32 d = b - a;
    if (d > 0.5f) {
        d -= 1.0f;
    } else if (d < -0.5f) {
        d += 1.0f;
    }
    return d;
}

static BOOL isOutsideCone(Vec3* d, Vec3* rel)
{
    return d->x * rel->x + d->y * rel->y + d->z * rel->z < 0.866f;
}

static inline BOOL fn_isIsolatedRange(s32 k) {
    if ((u32)(k - 0x2D7) <= 1 || k == 0x2F4) {
        return TRUE;
    }
    return FALSE;
}
static void* Rider_CPUScanMachines(RdWork* p, Vec3* pos, f32 maxDist) {
    Vec3 v;
    void* objs[5];
    s32 scores[5];
    CpWork* c;
    BOOL special;
    f32 r;
    s32 i;
    s32 j;
    s32 n;
    s32 k;
    s32 score;
    HSD_GObj* obj;
    f32 d;
    f32 dy;
    f32 dd;

    c = p->cpu;
    special = fn_isIsolatedRange(c->id);
    r = maxDist * maxDist;
    for (i = 0; i < 5; i++) {
        objs[i] = NULL;
        scores[i] = 0;
    }
    for (i = 0; i < 23; i++) {
        obj = vcGetSlotGObj(i);
        if (obj == NULL) continue;
        if (MachineGObj_IsAdhered(obj) != 0) continue;
        MachineGObj_GetPos(obj, &v);
        if (v.y > 150.0f) continue;
        k = cpMachineSplineId[i];
        if (k == -1) continue;
        if (!special) {
            if (fn_isIsolatedRange(k)) continue;
        }
        if (k == 0x29D && c->id != k) continue;
        if (maxDist > 0.0f) {
            d = PSVECSquareDistance((Vec3*)pos, (Vec3*)&v);
            if (d > r) continue;
        } else {
            d = 1.0f;
        }
        score = cpdata_GetMachineScore(obj);
        if (score == 0) continue;
        if (d < 1600.0f) {
            score += 10;
        } else if (d < 10000.0f) {
            score += 1;
        } else if (d < 250000.0f) {
            score -= 10;
        }
        dy = v.y - p->pos.y;
        if (absf(dy) > 15.0f) {
            dd = PSVECDistance(&p->pos, (Vec3*)&v);
            if (dd > 1e-5f) {
                if (dy / dd > 0.5f) continue;
            }
            score -= 50;
        }
        for (j = 0; j < 5; j++) {
            if (objs[j] == NULL || scores[j] < score) {
                for (n = 4; n > j; n--) {
                    objs[n] = objs[n - 1];
                    scores[n] = scores[n - 1];
                }
                objs[j] = obj;
                scores[j] = score;
                break;
            }
        }
    }
    for (n = c->tlv; n > 0 && objs[n] == NULL; n--) {
    }
    return objs[n];
}

/* plain statics here and not next to their caller Rider_CPUDecideCity: the constants stand at this place of the pool (the linker drops
 * the out-of-line copies) */
static Vec3* findRecoPos(RdWork* o)
{
    if ((fn_grYakuFindRecoveryZonePos(&o->pos, (Vec3*)&cpRecoPos) != 0 || fn_grYakuFindLighthouseLightPos(&o->pos, (Vec3*)&cpRecoPos) != 0) &&
        PSVECSquareDistance(&o->pos, (Vec3*)&cpRecoPos) < 160000.0f) {
        return (Vec3*)&cpRecoPos;
    }
    return NULL;
}

static Vec3* findRockPos(RdWork* o)
{
    if (fn_grYakuFindActiveRockPos(&cpRockPos) != 0 && PSVECSquareDistance(&o->pos, &cpRockPos) < 90000.0f) {
        return &cpRockPos;
    }
    return NULL;
}

static HSD_GObj* Rider_CPUScanItems(RdWork* p, Vec3* pos, Vec3* v, f32 maxDist) {
    Vec3 dir;
    HSD_GObj* objs[5];
    s32 scores[5];
    f32 dists[5];
    CpWork* c;
    HSD_GObj* g;
    ItWork* u;
    s32 score;
    f32 len;
    f32 r;
    s32 i;
    s32 j;
    s32 n;

    r = maxDist * maxDist;
    c = p->cpu;
    for (i = 0; i < 5; i++) {
        objs[i] = NULL;
        scores[i] = 0;
        dists[i] = 0.0f;
    }
    for (g = HSD_GObjPLinkHead[13]; g != NULL; g = g->next) {
        u = g->user_data;
        if (cpdata_IsItemPickupCandidate(u) == 0) continue;
        score = cpdata_GetItemScore(p, u->kind);
        if (score < 1) continue;
        if (isSteep(p, u)) continue;
        dir.x = u->pos.x - pos->x;
        dir.y = u->pos.y - pos->y;
        dir.z = u->pos.z - pos->z;
        len = cpVec_Normalize(&dir, &dir);
        if (len > r) continue;
        if (v != NULL) {
            if (dir.x * v->x + dir.y * v->y + dir.z * v->z < 0.707f) {
                score += 5;
            }
        }
        if (len < 50.0f) {
            score += 10;
        } else if (len < 200.0f) {
            score += 5;
        } else if (len < 500.0f) {
            score += 1;
        }
        for (i = 0; i < 5; i++) {
            if (objs[i] == NULL || scores[i] < score || (score == scores[i] && dists[i] > len)) {
                for (j = 4; j > i; j--) {
                    objs[j] = objs[j - 1];
                    scores[j] = scores[j - 1];
                    dists[j] = dists[j - 1];
                }
                objs[i] = g;
                scores[i] = score;
                dists[i] = len;
                break;
            }
        }
    }
    for (n = c->tlv; n > 0 && objs[n] == NULL; n--) {
    }
    return objs[n];
}

/* a plain static here and not next to its caller Rider_CPUDecideCity: the constants stand at this place of the pool (the linker drops
 * the out-of-line copy) */
static HSD_GObj* scanItemsAhead(RdWork* o, Vec3* fwd)
{
    HSD_GObj* t = Rider_CPUScanItems(o, &o->pos, fwd, 700.0f);
    if (t == NULL) {
        t = Rider_CPUScanItems(o, &o->pos, fwd, 100000.0f);
    }
    return t;
}

static void Rider_CPUScanEnemies(RdWork* p) {
    Vec3 dir;
    f32 dot;
    CpWork* out = p->cpu;
    Vec3 d;
    HSD_GObj* g;
    s32 score;
    s32 bestScore;
    f32 len;
    f32 dy;
    HSD_GObj* best = NULL;
    EmWork* q;

    if (p->machine_gobj != NULL) {
        dir = ((VcWork*)p->machine_gobj->user_data)->base_forward;
    } else {
        dir = p->forward;
    }
    for (g = HSD_GObjPLinkHead[12]; g != NULL; g = g->next) {
        q = g->user_data;
        if (q == NULL) continue;
        if (cpIsTargetActorIgnored(q) != 0) continue;
        d.x = q->pos.x - p->pos.x;
        d.y = q->pos.y - p->pos.y;
        d.z = q->pos.z - p->pos.z;
        len = cpVec_Normalize(&d, &d);
        score = 10;
        if (p->copy_kind == COPYKIND_NONE) {
            score = cpdata_GetEnemyInhaleScore(q) + 10;
        }
        if (absf(q->pos.y - p->pos.y) > 15.0f) score -= 2;
        if (len > 15.0f) score--;
        if (len > 30.0f) score--;
        if (len > 500.0f) score--;
        dot = dir.x * d.x + dir.y * d.y + dir.z * d.z;
        if (dot < 0.5f) score--;
        if (dot < 0.0f) score--;
        if (best == NULL || bestScore < score) {
            best = g;
            bestScore = score;
        }
    }
    if (best != NULL) {
        EmWork* bu = best->user_data;
        out->target_enemy = best;
        out->target_enemy_pos = bu->pos;
    } else {
        out->target_enemy = NULL;
    }
}

static void Rider_CPURivalSelect(RdWork* self)
{
    s32 ok;
    CpWork* o;
    s32* p;
    s32 add;
    f32 d;
    s32 i;
    s32 st;
    HSD_GObj* g;
    s32 max;
    RdWork* pl;
    s32 best;
    s32 a;
    s32 sc;
    Vec3 pos;
    s32 s[5];

    o = self->cpu;
    ok = isBehindDedede(o);
    add = ok ? 5 : 1;
    if (o->rival_ply != 5 && o->rival_timer > 0) {
        o->rival_timer--;
        return;
    }
    p = s;
    for (i = 0; i < 5; i++) {
        sc = 0;
        if ((s32)o->rule == 0x12) {
            if (i == 4) {
                sc = 1;
            } else {
                sc = 0;
            }
        } else if ((pl = (RdWork*)plGetRiderGObj(i)) != NULL && plIsKO(i) == 0 && self->player != i) {
            pl = ((HSD_GObj*)pl)->user_data;
            plGetPosition(i, &pos);
            d = PSVECSquareDistance(&self->pos, &pos);
            if (d < 2500.0f) {
                sc = 3;
            } else if (d < 10000.0f) {
                sc = 2;
            } else if (d < 40000.0f) {
                sc = 1;
            }
            st = pl->copy_kind;
            if (st == 3 || st == 6 || st == 1 || st == 8) {
                ok = 1;
            } else {
                ok = 0;
            }
            if (!ok) {
                sc += 2;
            }
            if (st == -1) {
                sc += 1;
            }
            if (pl->cpu == NULL) {
                sc += 2;
            }
            if (gmIsDamageEnabled() != 0) {
                a = plGetHp(i);
                if ((f32)(a / (s32)plGetHpMax(i)) < 0.5f) {
                    sc += add;
                }
            }
        }
        p[i] = sc;
    }
    best = -1;
    for (i = 0; i < 5; i++) {
        if (best == -1 || (p[i] > 0 && max < p[i])) {
            best = i;
            max = p[i];
        }
    }
    if (best == -1 || best == self->player) {
        o->rival_ply = 5;
        o->rival_timer = 30;
        return;
    }
    o->rival_ply = best;
    o->rival_timer = HSD_Randi(60) + 60;
}

static void findItemTarget(RdWork* gobj)
{
    CpWork* q = gobj->cpu;
    Vec3 a;
    HSD_GObj* t;

    if (gobj->copy_kind != COPYKIND_NONE || gobj->powerup_kind != -1) {
        q->target_item = NULL;
        return;
    }
    if (gobj->machine_gobj != NULL) {
        a = ((VcWork*)gobj->machine_gobj->user_data)->base_forward;
    } else {
        a = gobj->forward;
    }
    if (q->target_item != NULL) {
        t = Rider_CPUScanItems(gobj, &q->target_item_pos, NULL, 2.0f);
    } else {
        t = NULL;
        if (q->frame % 300 == 0) {
            f32 r = 0.75f * cpdata_GetLevelSkillFactor(gobj) + 0.05f;
            if (r > HSD_Randf()) {
                t = Rider_CPUScanItems(gobj, &gobj->pos, &a, 20.0f);
                if (t == NULL) {
                    t = Rider_CPUScanItems(gobj, &gobj->pos, &a, 100.0f);
                }
            }
        }
    }
    if (t != NULL) {
        q->target_item_pos = ((ItWork*)t->user_data)->pos;
        q->target_item = t;
    } else {
        q->target_item = NULL;
    }
}

static inline f32 clampf(f32 x, f32 lo, f32 hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}
static inline void splArcLengthPointClamped(Vec3* out, HSD_Spline* spl, f32 u)
{
    splArcLengthPoint(out, spl, clampf(u, 0.0f, 1.0f));
}
static inline s32 findNavTargetSpline(RdWork* obj, CpWork* kart, s32* idp, f32* tp)
{
    Vec3 pos;
    s32 ok;
        if (obj->cpu->ignore != -1) {
        pos.x = kart->nav_target_pos.x + obj->cpu->ignore_ofs.x;
        pos.y = kart->nav_target_pos.y + obj->cpu->ignore_ofs.y;
        pos.z = kart->nav_target_pos.z + obj->cpu->ignore_ofs.z;
    } else {
        pos = kart->nav_target_pos;
    }
    ok = cpmapdata_FindCourseAreaForPosition(&pos);
    if (ok != -1) {
        HSD_Spline* s = grGetLeftRangeSpline(ok);
        *idp = ok;
        *tp = splArcLengthNearestParameter(s, &pos, 0);
        return 1;
    } else {
        s32 r = grFindNearestRangePosition(&pos, idp, tp);
        if (grGetCurrentCourseKind() == Gr_Kind_Ice1 && pos.y > 180.0f && (*idp == 0x41 || *idp == 0x42)) {
            pos.y += 10.0f;
            r = grFindNearestRangePosition(&pos, idp, tp);
        }
        return r;
    }
}
static s32 Rider_CPUSortNextRoutes(RdWork* obj, s32* ids, s32* dirs, s32 n)
{
    f32 d[10];
    Vec3 v;
    Vec3 p;
    Vec3 dir;
    s32 id;
    f32 t;
    CpWork* kart;
    s32 cur;
    s32 i;
    s32 j;
    s32 f;
    GrRangeSpline* spl;
    f32 u;
    f32 tmp;

    kart = obj->cpu;
    if (n == 0) {
        return 0;
    }
    if (cpdata_FindPreferredRoute(obj, ids, n, &id) != 0) {
        cur = id;
    } else if (findNavTargetSpline(obj, kart, &id, &t)) {
        cur = id;
    } else {
        cur = -1;
    }
    for (i = 0; i < n; i++) {
        f = 0;
        if (!kart->behavior_flags.allow_backward && dirs[i] == 1) {
            f = 1;
        }
        if (f || cur != ids[i]) {
            if (f) {
                for (j = n - 1; j > i; j--) {
                    if (dirs[j] == 0) {
                        ids[i] = ids[j];
                        dirs[i] = dirs[j];
                        break;
                    }
                }
                n = j;
            }
        }
    }
    if (n > 1) {
        dir.x = kart->nav_target_pos.x - obj->pos.x;
        dir.y = kart->nav_target_pos.y - obj->pos.y;
        dir.z = kart->nav_target_pos.z - obj->pos.z;
        cpVec_Normalize(&dir, &dir);
        for (i = 0; i < n; i++) {
            if (cur == ids[i]) {
                d[i] = 1.0f;
            } else {
                spl = grGetRangeSpline(ids[i]);
                u = 100.0f / spl->spline.totalLength;
                if (dirs[i] == 0) {
                    u = u;
                } else {
                    u = 1.0f - u;
                }
                splArcLengthPointClamped(&p, &spl->spline, u);
                v.x = p.x - obj->pos.x;
                v.y = p.y - obj->pos.y;
                v.z = p.z - obj->pos.z;
                cpVec_Normalize(&v, &v);
                d[i] = dir.x * v.x + dir.y * v.y + dir.z * v.z;
            }
        }
        for (i = 0; i < n - 1; i++) {
            for (j = i + 1; j < n; j++) {
                tmp = d[i];
                if (tmp < d[j]) {
                    s32 k;
                    d[i] = d[j];
                    d[j] = tmp;
                    k = ids[i];
                    ids[i] = ids[j];
                    ids[j] = k;
                    k = dirs[i];
                    dirs[i] = dirs[j];
                    dirs[j] = k;
                }
            }
        }
    }
    return n;
}

static inline void cpVec_ProjectOnPlane(Vec3* out, Vec3* v, Vec3* n)
{
    f32 d = -vlInner(v, n);
    out->x = v->x + n->x * d;
    out->y = v->y + n->y * d;
    out->z = v->z + n->z * d;
}
static inline f32 clamp01(f32 t) { return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); }
/* the spline parameter of the end a rider with this speed runs into */
static inline f32 getEndParam(f32 speed)
{
    f32 t = 0.0f;

    if (speed > 0.0f) {
        t = 1.0f;
    }
    return t;
}

/* a random one of the sorted next routes: the higher the level, the fewer of them */
static inline s32 chooseRoute(RdWork* o, s32* ids, s32* dirs, s32 count)
{
    CpWork* cpu = o->cpu;
    s32 num = Rider_CPUSortNextRoutes(o, ids, dirs, count);
    s32 k = num - (f32) num * cpu->level / 8.0f;

    return HSD_Randi(k < 0 ? 0 : k > num ? num : k);
}

s32 Rider_CPUWalkRoute(RdWork* o, CpRoutePos* in, CpRoutePos* out, HSD_Spline* (*getSpline)(s32), f32 minDot, f32 dist)
{
    CpWork* d;
    f32 s2;
    f32 t2;
    f32 trav2;
    HSD_Spline* sp;
    s32 id;
    s32 result;
    s32 n;
    s32 last;
    s32 k;
    f32 outT;
    f32 speed;
    f32 spd;
    f32 t;
    f32 step;
    f32 trav;
    s32 ids[10];
    f32 lim;
    f32 s;
    s32 dirs[10];
    Vec3 fwd;
    Vec3 tan;
    Vec3 cur2;
    Vec3 cur;
    Vec3 up;

    d = o->cpu;
    result = 0;
    sp = getSpline(in->id);
    splArcLengthTangent(&tan, sp, clamp01(in->t));
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    cpVec_ProjectOnPlane(&fwd, &tan, &up);
    if (cpVec_Normalize(&fwd, &fwd) < 1e-5f) {
        OSReport("spl_id=%d param=%f v=%f,%f,%f slope=%f,%f,%f\n", in->id, in->t, tan.x, tan.y, tan.z, fwd.x, fwd.y, fwd.z);
        __assert("cpu.c", 0xA41, "0");
        return 1;
    }
    trav = 0.0f;
    t = in->t;
loop1:
    if (10.0f + trav < dist) {
        s = 10.0f;
        last = 0;
    } else {
        s = dist - trav;
        last = 1;
    }
    spd = in->speed;
    trav += s;
    t += spd * s / sp->totalLength;
    if (t < 0.0f || t > 1.0f) {
        if (d->br == in->id) {
            speed = spd;
            id = in->id;
            outT = getEndParam(speed);
            result = 1;
            goto done;
        }
        if (d->br == -1) {
            n = grGetConnectedRanges(in->id, spd > 0.0f ? 1 : 0, ids, dirs);
            if (n == 0) {
                speed = in->speed;
                id = in->id;
                outT = getEndParam(in->speed);
                result = 1;
                goto done;
            }
            k = chooseRoute(o, ids, dirs, n);
            d->br = ids[k];
            d->br_dir = dirs[k];
        }
        lim = 0.2f;
        id = d->br;
        trav2 = dist - lim;
        sp = getSpline(id);
        if (d->br_dir == 0) {
            speed = 1.0f;
            t2 = 0.0f;
        } else {
            speed = -1.0f;
            t2 = 1.0f;
        }
        step = 0.2f;
    loop2:
        if (trav2 + step < dist) {
            s2 = step;
            last = 0;
        } else {
            s2 = dist - trav2;
            if (lim < 0.0f) {
                lim = 0.0f;
            } else if (lim > step) {
                lim = step;
            }
            last = 1;
        }
        trav2 += s2;
        t2 += speed * s2 / sp->totalLength;
        if (t2 < 0.0f) {
            outT = 0.0f;
            result = 1;
        } else if (t2 > 1.0f) {
            outT = 1.0f;
            result = 1;
        } else {
            if (last != 0) {
                goto tail2;
            }
            splArcLengthTangent(&cur2, sp, clamp01(t2));
            cpVec_ProjectOnPlane(&cur2, &cur2, &up);
            cpVec_Normalize(&cur2, &cur2);
            if (vlInner(&cur2, &fwd) < minDot) {
            tail2:
                outT = t2;
                goto done;
            }
            step = 10.0f;
            goto loop2;
        }
    } else {
        if (last == 0) {
            splArcLengthTangent(&cur, sp, clamp01(t));
            cpVec_ProjectOnPlane(&cur, &cur, &up);
            cpVec_Normalize(&cur, &cur);
            if (!(vlInner(&cur, &fwd) < minDot)) {
                goto loop1;
            }
        }
        outT = t;
        id = in->id;
        speed = in->speed;
    }
done:
    out->id = id;
    out->t = outT;
    out->speed = speed;
    return result;
}

static inline f32 dotUp(Vec3* v, f32 x, f32 y)
{
    return v->x * x + v->y * y + v->z * x;
}
/* the range spline at pos (moved by ignore_ofs while a route is ignored) */
static inline s32 findPosSpline(RdWork* obj, Vec3* in, s32* idp, f32* tp)
{
    Vec3 pos;
    s32 ok;
    s32 r;

    if (obj->cpu->ignore != -1) {
        pos.x = in->x + obj->cpu->ignore_ofs.x;
        pos.y = in->y + obj->cpu->ignore_ofs.y;
        pos.z = in->z + obj->cpu->ignore_ofs.z;
    } else {
        pos = *in;
    }
    ok = cpmapdata_FindCourseAreaForPosition(&pos);
    if (ok != -1) {
        HSD_Spline* s = grGetLeftRangeSpline(ok);
        *idp = ok;
        *tp = splArcLengthNearestParameter(s, &pos, 0);
        return 1;
    }
    r = grFindNearestRangePosition(&pos, idp, tp);
    if (grGetCurrentCourseKind() == Gr_Kind_Ice1 && pos.y > 180.0f && (*idp == 0x41 || *idp == 0x42)) {
        pos.y += 10.0f;
        r = grFindNearestRangePosition(&pos, idp, tp);
    }
    return r;
}

/* the same, and is pos within 5 units of the height of one of its three lines? */
static inline s32 probeSplineLevel(RdWork* obj, Vec3* pos, s32* outId, f32* outT)
{
    Vec3 q;
    HSD_Spline* spl;
    s32 id;
    f32 t;
    f32 h;

    h = dotUp(pos, 0.0f, 1.0f);
    if (findPosSpline(obj, pos, &id, &t)) {
        *outId = id;
        *outT = t;
        spl = grGetLeftRangeSpline(id);
        splArcLengthPoint(&q, spl, t);
        if (absf(h - dotUp(&q, 0.0f, 1.0f)) < 5.0f) {
            return 1;
        }
        spl = grGetRightRangeSpline(id);
        splArcLengthPoint(&q, spl, t);
        if (absf(h - dotUp(&q, 0.0f, 1.0f)) < 5.0f) {
            return 1;
        }
        spl = &grGetRangeSpline(id)->spline;
        splArcLengthPoint(&q, spl, t);
        if (absf(h - dotUp(&q, 0.0f, 1.0f)) < 5.0f) {
            return 1;
        }
        return 0;
    }
    *outT = 0.0f;
    *outId = -1;
    return 0;
}

static s32 Rider_CPUFindSplinePos(RdWork* obj, Vec3* pos, s32* outId, f32* outT)
{
    s32 id0;
    f32 t0;
    s32 id;
    f32 t;
    Vec3 v;

    if (probeSplineLevel(obj, pos, &id0, &t0)) {
        *outId = id0;
        *outT = t0;
        return 1;
    }
    v.x = 20.0f + pos->x;
    v.y = pos->y;
    v.z = pos->z;
    if (probeSplineLevel(obj, &v, &id, &t)) {
        *outId = id;
        *outT = t;
        return 1;
    }
    v.x = pos->x - 20.0f;
    if (probeSplineLevel(obj, &v, &id, &t)) {
        *outId = id;
        *outT = t;
        return 1;
    }
    v.x = pos->x;
    v.z = 20.0f + pos->z;
    if (probeSplineLevel(obj, &v, &id, &t)) {
        *outId = id;
        *outT = t;
        return 1;
    }
    v.z = pos->z - 20.0f;
    if (probeSplineLevel(obj, &v, &id, &t)) {
        *outId = id;
        *outT = t;
        return 1;
    }
    if (id0 != -1) {
        *outId = id0;
        *outT = t0;
        return 1;
    }
    return 0;
}

/* Rider_CPUBuildRoute's debug print, defined here: .data holds it between Rider_CPUWalkRoute's and Rider_CPUBuildRangePath's literals (as a
 * literal at its use it lands behind "range->data" / "warning: Cp_Split_Line_Max over!\n") */
char String__FormaterStr_Id_b_r0_l_r[] = "id=%d b=%d r0=%d l=%d r=%d\n";

/* the connecting points of a range spline */
static inline s32 getRangeStartCtPoint(GrRange* range, s32 id)
{
    s32 ct_point;

    if (range->data == NULL) {
        __assert("cpu.c", 0xCAE, "range->data");
    }
    ct_point = range->data->pair[id].ct0;
    return ct_point;
}

static inline s32 getRangeEndCtPoint(GrRange* range, s32 id)
{
    s32 ct_point;

    if (range->data == NULL) {
        __assert("cpu.c", 0xCBB, "range->data");
    }
    ct_point = range->data->pair[id].ct1;
    return ct_point;
}

static f32 Rider_CPUBuildRangePath(CpPath* out, s32 range_id, s32 dir, s32 from, s32 a4, s32 to)
{
    f32 sum;
    s32 id;
    s32* ids;
    s32 n;
    CpSlot* e;
    s32 v;
    s32 i;
    s32 cnt;
    s32 cur;

    n = grGetRangeRoute(from, to, ((s32*)cpRangePath));
    if (n == -1) {
        out->flags.valid = 0;
        return 0.0f;
    }
    if (((s32*)cpRangePath)[0] == range_id) {
        out->flags.valid = 0;
        return 0.0f;
    }
    out->slots[0].id = range_id;
    cur = from;
    sum = 0.0f;
    /* e straddles two slots (the original's pointer: its dir is the next slot's id, e[1].id that slot's dir) */
    e = (CpSlot*)&out->slots[0].dir;
    out->slots[0].dir = dir;
    cnt = 1;
    for (i = 0; i < n; i++) {
        if (cnt < 5) {
            e->dir = ((s32*)cpRangePath)[i];
            v = getRangeStartCtPoint(&grGlobalP->range, ((s32*)cpRangePath)[i]);
            if (cur == v) {
                e[1].id = 0;
                cur = getRangeEndCtPoint(&grGlobalP->range, ((s32*)cpRangePath)[i]);
            } else {
                cur = v;
                e[1].id = 1;
            }
            e++;
            cnt++;
        }
        sum += grGetRangeSpline(((s32*)cpRangePath)[i])->spline.totalLength;
    }
    out->flags.cnt = cnt;
    out->flags.valid = 1;
    out->flags.var_complete = (i >= n);
    return sum;
}

/* the shorter of the two paths from the range spline idx, run in direction dir, to the ends of cur */
static inline void findShorterPath(CpPath* best, f32* len, s32 idx, s32 dir, s32 cur)
{
    CpPath p0;
    CpPath p1;
    s32 start = getRangeStartCtPoint(&grGlobalP->range, cur);
    s32 end = getRangeEndCtPoint(&grGlobalP->range, cur);
    s32 from = dir ? getRangeEndCtPoint(&grGlobalP->range, idx) : getRangeStartCtPoint(&grGlobalP->range, idx);
    f32 len1;

    *len = Rider_CPUBuildRangePath(&p0, idx, dir, from, cur, start);
    len1 = Rider_CPUBuildRangePath(&p1, idx, dir, from, cur, end);
    if (*len < len1) {
        *best = p0;
    } else {
        *best = p1;
        *len = len1;
    }
}

static void Rider_CPUPlanPath(RdWork* gobj, s32 idx, Vec3* pos, f32 thr)
{
    CpPath best1;
    CpPath best2;
    Vec3 v;
    s32 cur;
    f32 t;
    GrRangeSpline* info;
    f32 a;
    f32 d1;
    f32 d2;
    f32 diff;
    CpWork* o;
    f32 b;
    u32 dir1;

    o = gobj->cpu;
    o->path.flags.valid = 0;
    o->path.flags.cnt = 0;
    if (idx == -1) {
        return;
    }
    if (Rider_CPUFindSplinePos(gobj, pos, &cur, &t) == 0) {
        return;
    }
    if (idx == cur) {
        if (t > thr) {
            thr = 1.0f;
        } else {
            thr = -1.0f;
        }
    } else {
        thr = 0.0f;
    }
    info = grGetRangeSpline(idx);
    a = splArcLengthNearestPoint(&info->spline, &gobj->pos, &v, 0);
    b = PSVECDistance(&gobj->pos, &v);
    if (-1.0f != thr) {
        f32 len;

        findShorterPath(&best1, &len, idx, 1, cur);
        d1 = info->spline.totalLength * (1.0f - a) + b + len;
    } else {
        best1.flags.valid = 0;
    }
    if (1.0f != thr) {
        f32 len;

        findShorterPath(&best2, &len, idx, 0, cur);
        d2 = info->spline.totalLength * a + b + len;
    } else {
        best2.flags.valid = 0;
    }
    if (best1.flags.valid) {
        if (best2.flags.valid) {
            dir1 = best1.flags.var_complete;
            if ((dir1 && best2.flags.var_complete) || (!dir1 && !best2.flags.var_complete)) {
                diff = absf(d2 - d1);
                if (diff < 100.0f) {
                    if (o->dir > 0.0f) {
                        o->path = best1;
                    } else {
                        o->path = best2;
                    }
                } else if (d1 < d2) {
                    o->path = best1;
                } else {
                    o->path = best2;
                }
            } else if (dir1) {
                o->path = best1;
            } else {
                o->path = best2;
            }
        } else {
            o->path = best1;
        }
    } else if (best2.flags.valid) {
        o->path = best2;
    }
    if (o->path.flags.cnt > 1) {
        o->br = o->path.slots[1].id;
        o->br_dir = o->path.slots[1].dir;
    } else {
        o->br = -1;
    }
}

/* cpCalcLineClosestParam's helper, a plain static defined here: -1e-5f is pooled ahead of Rider_CPUClassifyRoute's 25.0f */
static BOOL isNearZero(f32 x)
{
    if (x < 1e-5f && x > -1e-05f) {
        return TRUE;
    }
    return FALSE;
}
static void Rider_CPUClassifyRoute(CpRoute* c)
{
    Vec3 n;
    Vec3 p1;
    Vec3 p2;
    Vec3 x;
    f32 d;
    s32 r0;
    s32 r1;
    s32 r2;

    c->d[0].x = c->a[1].x - c->a[0].x;
    c->d[0].y = c->a[1].y - c->a[0].y;
    c->d[0].z = c->a[1].z - c->a[0].z;
    cpVec_Normalize(&c->d[0], &c->d[0]);
    c->d[1].x = c->a[2].x - c->a[1].x;
    c->d[1].y = c->a[2].y - c->a[1].y;
    c->d[1].z = c->a[2].z - c->a[1].z;
    cpVec_Normalize(&c->d[1], &c->d[1]);
    c->d[2].x = c->a[3].x - c->a[2].x;
    c->d[2].y = c->a[3].y - c->a[2].y;
    c->d[2].z = c->a[3].z - c->a[2].z;
    cpVec_Normalize(&c->d[2], &c->d[2]);

    n.x = c->n[0].x + c->n[1].x;
    n.y = c->n[0].y + c->n[1].y;
    n.z = c->n[0].z + c->n[1].z;
    cpVec_Normalize(&n, &n);
    cpVec_ProjectOnPlane(&p1, &c->d[0], &n);
    cpVec_Normalize(&p1, &p1);
    cpVec_ProjectOnPlane(&p2, &c->d[1], &n);
    cpVec_Normalize(&p2, &p2);
    d = vlInner(&p1, &p2);
    if (d > cpProfile.str_cos) {
        r0 = 0;
    } else if (d > cpProfile.sl_cos) {
        x = vecCross(&p1, &p2);
        if (vlInner(&x, &n) > 0.0f) {
            r0 = 1;
        } else {
            r0 = -1;
        }
    } else {
        x = vecCross(&p1, &p2);
        if (vlInner(&x, &n) > 0.0f) {
            r0 = 2;
        } else {
            r0 = -2;
        }
    }

    n.x = c->n[1].x + c->n[2].x;
    n.y = c->n[1].y + c->n[2].y;
    n.z = c->n[1].z + c->n[2].z;
    cpVec_Normalize(&n, &n);
    cpVec_ProjectOnPlane(&p1, &c->d[1], &n);
    cpVec_Normalize(&p1, &p1);
    cpVec_ProjectOnPlane(&p2, &c->d[2], &n);
    cpVec_Normalize(&p2, &p2);
    if (vlInner(&p1, &p2) > cpProfile.str_cos) {
        r1 = 0;
    } else {
        x = vecCross(&p1, &p2);
        if (vlInner(&x, &n) > 0.0f) {
            r1 = 2;
        } else {
            r1 = -2;
        }
    }

    if (PSVECSquareDistance(&c->a[1], &c->a[2]) > 25.0f) {
        r2 = 0;
    } else {
        n.x = c->n[2].x + c->n[0].x;
        n.y = c->n[2].y + c->n[0].y;
        n.z = c->n[2].z + c->n[0].z;
        cpVec_Normalize(&n, &n);
        cpVec_ProjectOnPlane(&p1, &c->d[0], &n);
        cpVec_Normalize(&p1, &p1);
        cpVec_ProjectOnPlane(&p2, &c->d[2], &n);
        cpVec_Normalize(&p2, &p2);
        if (vlInner(&p1, &p2) > cpProfile.str_cos) {
            r2 = 0;
        } else {
            x = vecCross(&p1, &p2);
            if (vlInner(&x, &n) > 0.0f) {
                r2 = 2;
            } else {
                r2 = -2;
            }
        }
    }

    if (r0 == 2 && r1 < 0) {
        c->kind = Cp_Route_CL;
        c->side[3] = 1.0f;
        c->side[2] = 1.0f;
        c->side[1] = -1.0f;
        c->side[0] = -1.0f;
    } else if (r0 == -2 && r1 > 0) {
        c->kind = Cp_Route_CR;
        c->side[3] = -1.0f;
        c->side[2] = -1.0f;
        c->side[1] = 1.0f;
        c->side[0] = 1.0f;
    } else if (r0 == 1 || r1 == 1 || r1 == 2) {
        c->kind = Cp_Route_L;
        c->side[3] = -1.0f;
        c->side[2] = -1.0f;
        c->side[1] = -1.0f;
        c->side[0] = -1.0f;
    } else if (r0 == 2 || r2 == 2) {
        c->kind = Cp_Route_SL;
        c->side[3] = -1.0f;
        c->side[2] = -1.0f;
        c->side[1] = -1.0f;
        c->side[0] = -1.0f;
    } else if (r0 == -1 || r1 == -1 || r1 == -2) {
        c->kind = Cp_Route_R;
        c->side[3] = 1.0f;
        c->side[2] = 1.0f;
        c->side[1] = 1.0f;
        c->side[0] = 1.0f;
    } else if (r0 == -2 || r2 == -2) {
        c->kind = Cp_Route_SR;
        c->side[3] = 1.0f;
        c->side[2] = 1.0f;
        c->side[1] = 1.0f;
        c->side[0] = 1.0f;
    } else {
        c->kind = Cp_Route_Str;
        c->side[3] = 0.0f;
        c->side[2] = 0.0f;
        c->side[1] = 0.0f;
        c->side[0] = 0.0f;
    }
}

/* Rider_CPUCutRouteCorners calls it out of line (auto-inlined there the caller grows from 0x510 to 0xC10 bytes) */
static s32 cpCalcLineClosestParam(Vec3* a0, Vec3* a1, Vec3* b0, Vec3* b1, f32* out)
{
    Vec3 d0;
    Vec3 d1;
    Vec3 v;
    Vec3 w;
    Vec3 nw;
    f32 len1;
    f32 c;
    f32 den;

    d1.x = b1->x - b0->x;
    d1.y = b1->y - b0->y;
    d1.z = b1->z - b0->z;
    len1 = cpVec_Normalize(&d1, &d1);
    if (len1 < 1e-5f) {
        *out = 0.0f;
        return 1;
    }
    d0.x = a1->x - a0->x;
    d0.y = a1->y - a0->y;
    d0.z = a1->z - a0->z;
    if (cpVec_Normalize(&d0, &d0) < 1e-5f) {
    v.x = a0->x - b0->x;
    v.y = a0->y - b0->y;
    v.z = a0->z - b0->z;
        if (PSVECMag(&v) < 1e-5f) {
            *out = 0.0f;
            return 1;
        }
        *out = vlInner(&v, &d1) / len1;
        return 1;
    }
    c = vlInner(&d0, &d1);
    den = 1.0f - c * c;
    if (isNearZero(den)) {
        return 0;
    }
    w.x = b0->x - a0->x;
    w.y = b0->y - a0->y;
    w.z = b0->z - a0->z;
    nw.x = -w.x;
    nw.y = -w.y;
    nw.z = -w.z;
    *out = (c * vlInner(&d0, &w) + vlInner(&d1, &nw)) / den / len1;
    return 1;
}

static s32 cpCalcLineLineParams(Vec3* a0, Vec3* a1, Vec3* b0, Vec3* b1, f32* outA, f32* outB)
{
    Vec3 da;
    Vec3 db;
    Vec3 d3;
    Vec3 d4;
    f32 lenA;
    f32 lenB;
    f32 d;
    f32 det;
    f32 e;
    f32 t;

    vecSub(&da, a1, a0);
    lenA = cpVec_Normalize(&da, &da);
    vecSub(&db, b1, b0);
    lenB = cpVec_Normalize(&db, &db);
    if (lenA < 1e-5f) {
        if (lenB < 1e-5f) {
            *outA = 0.0f;
            *outB = 0.0f;
            return 1;
        }
        vecSub(&d3, a0, b0);
        if (cpVec_Normalize(&d3, &d3) > 1e-5f) {
            *outB = vlInner(&d3, &db) / lenB;
        } else {
            *outB = 0.0f;
        }
        *outA = 0.0f;
        return 1;
    }
    if (lenB < 1e-5f) {
        vecSub(&d4, b0, a0);
        if (cpVec_Normalize(&d4, &d4) > 1e-5f) {
            *outA = vlInner(&d4, &da) / lenA;
        } else {
            *outA = 0.0f;
        }
        *outB = 0.0f;
        return 1;
    }
    d = vlInner(&da, &db);
    det = 1.0f - d * d;
    if (isNearZero(det)) {
        return 0;
    }
    {
        Vec3 v;
        vecSub(&v, b0, a0);
        e = vlInner(&da, &v);
        t = (d * e + (db.x * -v.x + db.y * -v.y + db.z * -v.z)) / det;
    }
    *outB = t / lenB;
    *outA = (d * t + e) / lenA;
    return 1;
}

static inline void lerpVec(Vec3* out, Vec3* a, Vec3* b, f32 t)
{
    f32 dx = b->x - a->x;
    f32 dy = b->y - a->y;
    f32 dx2 = dx;
    f32 dz = b->z - a->z;
    {
        f32 ax = a->x;
        out->x = dx2 * t + ax;
    }
    out->y = dy * t + a->y;
    out->z = dz * t + a->z;
}

static inline void clampInPlace(f32* px, f32 lo, f32 hi)
{
    if (*px < lo) {
        *px = lo;
    } else if (*px > hi) {
        *px = hi;
    }
}

static inline void lerpP(Vec3* out, Vec3* a, Vec3* b, f32 t, f32* pdx, f32* pdy, f32* pdz)
{
    *pdx = b->x - a->x;
    *pdy = b->y - a->y;
    *pdz = b->z - a->z;
    out->x = *pdx * t + a->x;
    out->y = *pdy * t + a->y;
    out->z = *pdz * t + a->z;
}
static inline void clampSnapLerp(CpRouteSeg* rs, Vec3* out, Vec3* a, Vec3* b, f32* pt, f32 lo, f32 hi, f32* pdx, f32* pdy, f32* pdz)
{
    f32 x;
    x = *pt;
    clampInPlace(&x, lo, hi);
    *pt = x;
    x = snapToSeg(rs, x);
    *pt = x;
    lerpP(out, a, b, x, pdx, pdy, pdz);
}

static inline void clampLerp(Vec3* out, Vec3* a, Vec3* b, f32* pt, f32 lo, f32 hi, f32* pdx, f32* pdy, f32* pdz)
{
    f32 x;
    x = *pt;
    clampInPlace(&x, lo, hi);
    *pt = x;
    lerpP(out, a, b, x, pdx, pdy, pdz);
}
static inline void cornerSpan(f32 skill, f32 mid, f32* lo, f32* hi)
{
    f32 w = mid * (0.49999997f * skill + 0.4f);
    *hi = mid + w;
    *lo = mid - w;
}
static void Rider_CPUCutRouteCorners(RdWork* p, CpRoute* c)
{
    s32 kind;
    f32 w;
    f32 hi;
    f32 lo;
    f32 t;
    Vec3 tgt;
    f32 dx, dy, dz;

    kind = c->kind;
    cornerSpan(cpdata_GetLevelSkillFactor(p), 0.5f, &lo, &hi);
    if ( 2 == kind || kind == 4 || kind == 7 )  {
        lerpVec(&tgt, &c->p1[3], &c->p0[3], hi);
    } else if (kind == 3 || kind == 5 || kind == 6) lerpP(&tgt, &c->p1[3], &c->p0[3], lo, &dx, &dy, &dz); else {
        tgt = c->mid[3];
    }
    { __typeof__(p) cxp_c3755 = p; if (cpCalcLineClosestParam(&cxp_c3755->pos, &tgt, &c->p1[2], &c->p0[2], &t) != 0) {
        clampSnapLerp(&c->seg[2], &c->a[3], &c->p1[3], &c->p0[3], &t, lo, hi, &dx, &dy, &dz);
    } else {
        c->a[2] = tgt;
    } }
    if (cpCalcLineClosestParam(&p->pos, &c->a[3], &c->p1[2], &c->p0[2], &t) != 0) {
        clampSnapLerp(&c->seg[1], &c->a[2], &c->p1[2], &c->p0[2], &t, lo, hi, &dx, &dy, &dz);
    } else {
        { c->a[2] = c->mid[2]; }
    }
    if (cpCalcLineClosestParam(&p->pos, &c->a[2], &c->p1[1], &c->p0[1], &t) != 0) {
        clampSnapLerp(&c->seg[0], &c->a[1], &c->p1[1], &c->p0[1], &t, lo, hi, &dx, &dy, &dz);
    } else {
        c->a[1] = c->mid[1];
    }
    if (cpCalcLineClosestParam(&p->pos, &c->a[1], &c->p1[0], &c->p0[0], &t) != 0) {
        clampLerp(&c->a[0], &c->p1[0], &c->p0[0], &t, lo, hi, &dx, &dy, &dz);
    } else {
        c->a[0] = c->mid[0];
    }
}

static void cpCutSegByTriangle(CpRouteSeg* seg, Vec3* a, Vec3* b, Vec3* c)
{
    f32 h[6];
    f32 s;
    f32 t;
    s32 cnt;
    s32 i;
    s32 n;

    cnt = 0;
    if (cpCalcLineLineParams(&seg->p0, &seg->p1, a, b, &s, &t) &&
        t >= 0.0f && t <= 1.0f) {
        cnt = 1;
        h[0] = s;
    }
    if (cpCalcLineLineParams(&seg->p0, &seg->p1, b, c, &s, &t) &&
        t >= 0.0f && t <= 1.0f) {
        h[cnt++] = s;
    }
    if (cpCalcLineLineParams(&seg->p0, &seg->p1, c, a, &s, &t) &&
        t >= 0.0f && t <= 1.0f) {
        h[cnt++] = s;
    }
    if (cnt != 2) {
        return;
    }
    for (i = 0; i < (n = seg->n);) {
        if (h[0] < seg->lo[i]) {
            if (h[1] >= seg->hi[i]) {
                if (i < seg->n - 1) {
                    seg->lo[i] = seg->lo[seg->n - 1];
                    seg->hi[i] = seg->hi[seg->n - 1];
                }
                seg->n--;
                continue;
            }
            if (h[1] > seg->lo[i]) {
                seg->lo[i] = h[1];
            }
        } else if (h[0] > seg->hi[i]) {
            if (h[1] <= seg->lo[i]) {
                if (i < seg->n - 1) {
                    seg->lo[i] = seg->lo[seg->n - 1];
                    seg->hi[i] = seg->hi[seg->n - 1];
                }
                seg->n--;
                continue;
            }
            if (h[1] < seg->hi[i]) {
                seg->hi[i] = h[1];
            }
        } else if (h[1] <= seg->lo[i]) {
            seg->lo[i] = h[0];
        } else if (h[1] >= seg->hi[i]) {
            seg->hi[i] = h[0];
        } else {
            if (n == 16) {
                OSReport("warning: Cp_Split_Line_Max over!\n");
                return;
            }
            if (h[1] > h[0]) {
                seg->lo[seg->n] = h[1];
                seg->hi[seg->n] = seg->hi[i];
                seg->hi[i] = h[0];
            } else {
                seg->lo[seg->n] = h[0];
                seg->hi[seg->n] = seg->hi[i];
                seg->hi[i] = h[1];
            }
            seg->n++;
            return;
        }
        i++;
    }
}

static inline void subScaledUp(Vec3* v, f32 d, f32 x, f32 y) {
    f32 t = -d;
    v->x = v->x + x * t;
    v->y = v->y + y * t;
    v->z = v->z + x * t;
}
static inline void shrinkSegmentsBySkill(CpRouteSeg* sg, RdWork* gobj) {
    s32 i;
    f32 s = 0.49999997f * cpdata_GetLevelSkillFactor(gobj) + 0.4f;
    for (i = 0; i < sg->n; i++) {
        f32 mid = 0.5f * (sg->hi[i] + sg->lo[i]);
        sg->lo[i] = s * (sg->lo[i] - mid) + mid;
        sg->hi[i] = s * (sg->hi[i] - mid) + mid;
    }
}
static inline void addScaledUp(Vec3* v, f32 t, f32 x, f32 y) {
    v->x = v->x + x * t;
    v->y = v->y + y * t;
    v->z = v->z + x * t;
}
static inline void dropShortSegments(CpRouteSeg* s) {
    s32 i;
    s32 j;
    Vec3 dv;
    f32 len2;
    dv.x = s->p1.x - s->p0.x;
    dv.y = s->p1.y - s->p0.y;
    dv.z = s->p1.z - s->p0.z;
    len2 = dv.x * dv.x + dv.y * dv.y + dv.z * dv.z;
    for (i = 0, j = 0; i < s->n; i++) {
        f32 d = s->hi[i] - s->lo[i];
        if (len2 * (d * d) > 1.0f) {
            if (i != j) {
                s->lo[j] = s->lo[i];
                s->hi[j] = s->hi[i];
            }
            j++;
        }
    }
    s->n = j;
}
static void Rider_CPURouteClipRough(RdWork* gobj, CpRoute* c, s32 flag) {
    LbKdColl* grp = (gobj->cpu)->kd_query;
    Vec3 tri[6];
    Vec3 v;
    f32 nx;
    f32 y;
    f32 t;
    f32 x;
    f32 d;
    Vec3 t0;
    f32 max;
    s32 id;
    f32 ny;
    Vec3 t1;
    f32 min;
    Vec3 t2;

    c->seg[0].lo[0] = 0.0f;
    c->seg[0].hi[0] = 1.0f;
    c->seg[0].n = 1;
    c->seg[1].lo[0] = 0.0f;
    c->seg[1].hi[0] = 1.0f;
    c->seg[1].n = 1;
    c->seg[2].lo[0] = 0.0f;
    c->seg[2].hi[0] = 1.0f;
    c->seg[2].n = 1;
    if (flag == 0) {
        return;
    }

    v = c->p1[1];
    d = dotUp(&v, 0.0f, 1.0f);
    max = min = d;
    subScaledUp(&v, d, 0.0f, 1.0f);
    c->seg[0].p0 = v;

    v = c->p0[1];
    d = dotUp(&v, 0.0f, 1.0f);
    if (max < d) {
        max = d;
    } else if (min > d) {
        min = d;
    }
    nx = 0.0f;
    ny = 1.0f;
    addScaledUp(&v, -d, nx, ny);
    c->seg[0].p1 = v;

    v = c->p1[2];
    d = dotUp(&v, nx, ny);
    if (max < d) {
        max = d;
    } else if (min > d) {
        min = d;
    }
    nx = 0.0f;
    ny = 1.0f;
    addScaledUp(&v, -d, nx, ny);
    c->seg[1].p0 = v;

    v = c->p0[2];
    d = dotUp(&v, nx, ny);
    if (max < d) {
        max = d;
    } else if (min > d) {
        min = d;
    }
    nx = 0.0f;
    ny = 1.0f;
    addScaledUp(&v, -d, nx, ny);
    c->seg[1].p1 = v;

    v = c->p1[3];
    d = dotUp(&v, nx, ny);
    if (max < d) {
        max = d;
    } else if (min > d) {
        min = d;
    }
    nx = 0.0f;
    ny = 1.0f;
    addScaledUp(&v, -d, nx, ny);
    c->seg[2].p0 = v;

    v = c->p0[3];
    d = dotUp(&v, nx, ny);
    if (max < d) {
        max = d;
    } else if (min > d) {
        min = d;
    }
    nx = 0.0f;
    ny = 1.0f;
    addScaledUp(&v, -d, nx, ny);
    c->seg[2].p1 = v;

    max += 10.0f;
    min += -10.0f;

    grkdtree_ResetQueryIterator(grp);
    x = 0.0f;
    y = 1.0f;
    for (;;) {
        id = grkdtree_NextQueryObjectIdForKind(grp, 2);
        if (id == -1) {
            break;
        }
        fn_grGetRoughVertices(id, tri);
        t0 = tri[0];
        d = dotUp(&t0, x, y);
        if (d > max || d < min) {
            continue;
        }
        subScaledUp(&t0, d, x, y);
        t1 = tri[1];
        d = dotUp(&t1, x, y);
        if (d > max || d < min) {
            continue;
        }
        subScaledUp(&t1, d, x, y);
        t2 = tri[2];
        d = dotUp(&t2, x, y);
        if (d > max || d < min) {
            continue;
        }
        subScaledUp(&t2, d, x, y);
        cpCutSegByTriangle(&c->seg[0], &t0, &t1, &t2);
        cpCutSegByTriangle(&c->seg[1], &t0, &t1, &t2);
        cpCutSegByTriangle(&c->seg[2], &t0, &t1, &t2);
    }

    shrinkSegmentsBySkill(&c->seg[0], gobj);
    dropShortSegments(&c->seg[0]);
    dropShortSegments(&c->seg[1]);
    dropShortSegments(&c->seg[2]);
}

static s32 Rider_CPUCollectRiderHazards(RdWork* self, CpContactList* list, Vec3* pos, Vec3* dir, Vec3* up, f32 extra)
{
    f32 rad;
    HitCapsule* el;
    HSD_GObj* node;
    f32 r;
    f32 dot2;
    Vec3 diff;
    s32 i;
    RdWork* obj;
    Vec3 vel;
    f32 rr;
    s32 hit;
    f32 dist2;
    Vec3 n;
    f32 dot;
    Vec3 n2;
    f32 dist2b;
    f32 rr2;
    s32 hit2;

    for (node = HSD_GObjPLinkHead[10]; node != NULL; node = node->next) {
        obj = node->user_data;

        if (obj == NULL || self == obj) {
            continue;
        }
        vel.x = obj->pos.x - obj->prev_pos.x;
        vel.y = obj->pos.y - obj->prev_pos.y;
        vel.z = obj->pos.z - obj->prev_pos.z;
        {
            f32 neg = -1.0f;
            vel.x = dir->x * neg + vel.x;
            vel.y = dir->y * neg + vel.y;
            vel.z = dir->z * neg + vel.z;
        }
        for (i = 0; i < obj->coll->nSlots; i++) {
            el = &obj->coll->slots[i];
            if (el->state != 0 && (el->init.target_kinds & 3) &&
                ((el->init.hits_air && self->ground_or_air == 1) || (el->init.hits_ground && self->ground_or_air == 0))) {
                diff.x = el->pos.x - pos->x;
                diff.y = el->pos.y - pos->y;
                diff.z = el->pos.z - pos->z;
                r = obj->coll->slots[i].init.scale;
                rad = r;
                if (!el->init.ignore_scale) {
                    rad = r * obj->coll->scale;
                }
                dist2 = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                if (dist2 > 10000.0f) {
                    hit = 0;
                } else {
                    rr = 1.0f + (rad + extra);
                    rr = rr * rr;
                    if (dist2 < rr) {
                        hit = 1;
                    } else if (isNearZero(cpVec_Normalize(&vel, &n))) {
                        hit = 0;
                    } else {
                        dot = diff.x * n.x + diff.y * n.y + diff.z * n.z;
                        if (dot > 0.0f) {
                            hit = 0;
                        } else if (dist2 - dot * dot > rr) {
                            hit = 0;
                        } else {
                            hit = 1;
                        }
                    }
                }
                if (hit) {
                    list->e[list->n].em = NULL;
                    list->e[list->n].rider = obj;
                    list->e[list->n].weapon = NULL;
                    list->e[list->n].machine = NULL;
                    list->e[list->n].pos = el->pos;
                    list->e[list->n].diff = diff;
                    list->e[list->n].vel = vel;
                    list->e[list->n].rad = rad;
                    list->e[list->n].obstacle = 0;
                    list->n++;
                    if (list->n == 8) {
                        return 0;
                    }
                }
            }
        }
        diff.x = obj->pos.x - pos->x;
        diff.y = obj->pos.y - pos->y;
        diff.z = obj->pos.z - pos->z;
        rad = obj->base_scale;
        dist2b = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
        if (dist2b > 10000.0f) {
            hit2 = 0;
        } else {
            rr2 = 1.0f + (rad + extra);
            rr2 = rr2 * rr2;
            if (dist2b < rr2) {
                hit2 = 1;
            } else if (isNearZero(cpVec_Normalize(&vel, &n2))) {
                hit2 = 0;
            } else {
                dot2 = diff.x * n2.x + diff.y * n2.y + diff.z * n2.z;
                if (dot2 > 0.0f) {
                    hit2 = 0;
                } else if (dist2b - dot2 * dot2 > rr2) {
                    hit2 = 0;
                } else {
                    hit2 = 1;
                }
            }
        }
        if (hit2) {
            list->e[list->n].em = NULL;
            list->e[list->n].rider = obj;
            list->e[list->n].weapon = NULL;
            list->e[list->n].machine = NULL;
            list->e[list->n].pos = obj->pos;
            list->e[list->n].diff = diff;
            list->e[list->n].vel = vel;
            list->e[list->n].rad = rad;
            list->e[list->n].obstacle = 0;
            list->n++;
            if (list->n == 8) {
                return 0;
            }
        }
    }
    return 1;
}

static s32 Rider_CPUCollectMachineHazards(RdWork* self, CpContactList* list, Vec3* pos, Vec3* dir, Vec3* up, f32 extra)
{
    s32 hit2;
    HitCapsule* el;
    CpWork* aux;
    f32 dot;
    f32 r;
    Vec3 diff;
    f32 dot2;
    HSD_GObj* node;
    s32 i;
    f32 dist2;
    Vec3 vel;
    f32 rr;
    f32 dist2b;
    f32 rrb;
    f32 rr2;
    s32 hit;
    f32 rad;
    VcWork* obj;
    Vec3 n2;
    Vec3 n;

    aux = self->cpu;
    rrb = 1.0f + (4.0f + extra);
    for (node = HSD_GObjPLinkHead[9]; node != NULL; node = node->next) {
        obj = node->user_data;
        if (obj == NULL || node == self->machine_gobj || node == aux->target_machine) {
            continue;
        }
        vel.x = obj->pos.x - obj->prev_pos.x;
        vel.y = obj->pos.y - obj->prev_pos.y;
        vel.z = obj->pos.z - obj->prev_pos.z;
        {
            f32 neg = -1.0f;
            vel.x = dir->x * neg + vel.x;
            vel.y = dir->y * neg + vel.y;
            vel.z = dir->z * neg + vel.z;
        }
        if (cpdata_IsMachineKindSlotFilled(node) != 0) {
            diff.x = obj->pos.x - pos->x;
            diff.y = obj->pos.y - pos->y;
            diff.z = obj->pos.z - pos->z;
            dist2b = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
            if (dist2b > 10000.0f) {
                hit2 = 0;
            } else {
                rr2 = rrb;
                rr2 *= rr2;
                if (dist2b < rr2) {
                    hit2 = 1;
                } else if (isNearZero(cpVec_Normalize(&vel, &n2))) {
                    hit2 = 0;
                } else {
                    dot2 = diff.x * n2.x + diff.y * n2.y + diff.z * n2.z;
                    if (dot2 > 0.0f) {
                        hit2 = 0;
                    } else if (dist2b - dot2 * dot2 > rr2) {
                        hit2 = 0;
                    } else {
                        hit2 = 1;
                    }
                }
            }
            if (hit2) {
                list->e[list->n].em = NULL;
                list->e[list->n].rider = NULL;
                list->e[list->n].weapon = NULL;
                list->e[list->n].machine = obj;
                list->e[list->n].pos = obj->pos;
                list->e[list->n].diff = diff;
                list->e[list->n].vel = vel;
                list->e[list->n].rad = 4.0f;
                list->e[list->n].obstacle = 0;
                list->n++;
                if (list->n == 8) {
                    return 0;
                }
            }
        }
        for (i = 0; i < obj->coll->nSlots; i++) {
            el = &obj->coll->slots[i];
            if (el->state != 0 && el->init.attack_kind != 9 && (el->init.target_kinds & 3) &&
                ((el->init.hits_air && self->ground_or_air == 1) || (el->init.hits_ground && self->ground_or_air == 0))) {
                diff.x = el->pos.x - pos->x;
                diff.y = el->pos.y - pos->y;
                diff.z = el->pos.z - pos->z;
                {
                    f32 t = obj->coll->slots[i].init.scale;
                    rad = t;
                    if (!el->init.ignore_scale) {
                        rad = t * obj->coll->scale;
                    }
                }
                dist2 = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                if (dist2 > 10000.0f) {
                    hit = 0;
                } else {
                    rr = 1.0f + (rad + extra);
                    rr = rr * rr;
                    if (dist2 < rr) {
                        hit = 1;
                    } else if (isNearZero(cpVec_Normalize(&vel, &n))) {
                        hit = 0;
                    } else {
                        dot = diff.x * n.x + diff.y * n.y + diff.z * n.z;
                        if (dot > 0.0f) {
                            hit = 0;
                        } else if (dist2 - dot * dot > rr) {
                            hit = 0;
                        } else {
                            hit = 1;
                        }
                    }
                }
                if (hit) {
                    list->e[list->n].em = NULL;
                    list->e[list->n].rider = NULL;
                    list->e[list->n].weapon = NULL;
                    list->e[list->n].machine = obj;
                    list->e[list->n].pos = el->pos;
                    list->e[list->n].diff = diff;
                    list->e[list->n].vel = vel;
                    list->e[list->n].rad = rad;
                    list->e[list->n].obstacle = 0;
                    list->n++;
                    if (list->n == 8) {
                        return 0;
                    }
                }
            }
        }
    }
    return 1;
}

static s32 Rider_CPUCollectWeaponHazards(RdWork* self, CpContactList* list, Vec3* pos, Vec3* dir, Vec3* up, f32 extra)
{
    HitCapsule* el;
    HSD_GObj* node;
    f32 rad;
    s32 i;
    WnWork* obj;
    Vec3 diff;
    Vec3 vel;
    Vec3 n;
    f32 rr;
    f32 dist2;
    f32 dot;
    s32 hit;

    for (node = HSD_GObjPLinkHead[14]; node != NULL; node = node->next) {
        obj = node->user_data;

        if (obj == NULL || obj->owner == self->gobj) {
            continue;
        }
        vel.x = obj->pos.x - obj->prev_pos.x;
        vel.y = obj->pos.y - obj->prev_pos.y;
        vel.z = obj->pos.z - obj->prev_pos.z;
        {
            f32 neg = -1.0f;
            vel.x = dir->x * neg + vel.x;
            vel.y = dir->y * neg + vel.y;
            vel.z = dir->z * neg + vel.z;
        }
        for (i = 0; i < obj->coll->nSlots; i++) {
            el = &obj->coll->slots[i];
            if (el->state != 0 && (el->init.target_kinds & 3) &&
                ((el->init.hits_air && self->ground_or_air == 1) || (el->init.hits_ground && self->ground_or_air == 0))) {
                diff.x = el->pos.x - pos->x;
                diff.y = el->pos.y - pos->y;
                diff.z = el->pos.z - pos->z;
                {
                    f32 t = obj->coll->slots[i].init.scale;
                    rad = t;
                    if (!el->init.ignore_scale) {
                        rad = t * obj->coll->scale;
                    }
                }
                dist2 = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                if (dist2 > 10000.0f) {
                    hit = 0;
                } else {
                    rr = 1.0f + (rad + extra);
                    rr = rr * rr;
                    if (dist2 < rr) {
                        hit = 1;
                    } else if (isNearZero(cpVec_Normalize(&vel, &n))) {
                        hit = 0;
                    } else {
                        dot = diff.x * n.x + diff.y * n.y + diff.z * n.z;
                        if (dot > 0.0f) {
                            hit = 0;
                        } else if (dist2 - dot * dot > rr) {
                            hit = 0;
                        } else {
                            hit = 1;
                        }
                    }
                }
                if (hit) {
                    list->e[list->n].em = NULL;
                    list->e[list->n].rider = NULL;
                    list->e[list->n].weapon = obj;
                    list->e[list->n].machine = NULL;
                    list->e[list->n].pos = el->pos;
                    list->e[list->n].diff = diff;
                    list->e[list->n].vel = vel;
                    list->e[list->n].rad = rad;
                    list->e[list->n].obstacle = 0;
                    list->n++;
                    if (list->n == 8) {
                        return 0;
                    }
                }
            }
        }
    }
    return 1;
}

static s32 Rider_CPUCollectEnemyHazards(RdWork* self, CpContactList* list, Vec3* pos, Vec3* dir, Vec3* up, f32 extra)
{
    HitCapsule* el;
    HSD_GObj* node;
    f32 rad;
    s32 i;
    EmWork* obj;
    Vec3 diff;
    Vec3 vel;
    Vec3 n;
    f32 rr;
    f32 dist2;
    f32 dot;
    s32 hit;

    for (node = HSD_GObjPLinkHead[12]; node != NULL; node = node->next) {
        obj = node->user_data;

        if (obj == NULL || cpIsTargetActorIgnored(obj) != 0) {
            continue;
        }
        vel.x = obj->pos.x - obj->prev_pos.x;
        vel.y = obj->pos.y - obj->prev_pos.y;
        vel.z = obj->pos.z - obj->prev_pos.z;
        {
            f32 neg = -1.0f;
            vel.x = dir->x * neg + vel.x;
            vel.y = dir->y * neg + vel.y;
            vel.z = dir->z * neg + vel.z;
        }
        for (i = 0; i < obj->coll->nSlots; i++) {
            el = &obj->coll->slots[i];
            if (el->state != 0 && el->init.attack_kind != 9 && (el->init.target_kinds & 3) &&
                ((el->init.hits_air && self->ground_or_air == 1) || (el->init.hits_ground && self->ground_or_air == 0))) {
                diff.x = el->pos.x - pos->x;
                diff.y = el->pos.y - pos->y;
                diff.z = el->pos.z - pos->z;
                rad = obj->coll->slots[i].init.scale;
                rad += (f32)cpdata_GetEnemyRadiusBonus(obj);
                if (!el->init.ignore_scale) {
                    rad *= obj->coll->scale;
                }
                dist2 = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                if (dist2 > 10000.0f) {
                    hit = 0;
                } else {
                    rr = 1.0f + (rad + extra);
                    rr = rr * rr;
                    if (dist2 < rr) {
                        hit = 1;
                    } else if (isNearZero(cpVec_Normalize(&vel, &n))) {
                        hit = 0;
                    } else {
                        dot = diff.x * n.x + diff.y * n.y + diff.z * n.z;
                        if (dot > 0.0f) {
                            hit = 0;
                        } else if (dist2 - dot * dot > rr) {
                            hit = 0;
                        } else {
                            hit = 1;
                        }
                    }
                }
                if (hit) {
                    list->e[list->n].em = obj;
                    list->e[list->n].rider = NULL;
                    list->e[list->n].weapon = NULL;
                    list->e[list->n].machine = NULL;
                    list->e[list->n].pos = el->pos;
                    list->e[list->n].diff = diff;
                    list->e[list->n].vel = vel;
                    list->e[list->n].rad = rad;
                    list->e[list->n].obstacle = 0;
                    list->n++;
                    if (list->n == 8) {
                        return 0;
                    }
                }
            }
        }
    }
    return 1;
}

static s32 Rider_CPUCollectObstacleHazards(RdWork* self, CpContactList* list, Vec3* p, Vec3* dir, Vec3* up, f32 extra)
{
    CpObstacle* sph;
    f32 scale;
    s32 n;
    s32 i;
    Vec3 diff;
    Vec3 vel;
    Vec3 pos;
    Vec3 nv;
    f32 rr;
    f32 dist2;
    f32 rad;
    f32 dot;
    s32 hit;

    scale = grGetStageScale();
    n = cpdata_GetObstacleTable(&sph);
    if (n == 0) {
        return 1;
    }
    for (i = 0; i < n; i++) {
        pos.x = sph->pos.x * scale;
        pos.y = sph->pos.y * scale;
        pos.z = sph->pos.z * scale;
        vel.x = -dir->x;
        vel.y = -dir->y;
        vel.z = -dir->z;
        diff.x = pos.x - p->x;
        diff.y = pos.y - p->y;
        diff.z = pos.z - p->z;
        rad = sph->r * scale;
        dist2 = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
        if (dist2 > 10000.0f) {
            hit = 0;
        } else {
            rr = 1.0f + (rad + extra);
            rr = rr * rr;
            if (dist2 < rr) {
                hit = 1;
            } else if (isNearZero(cpVec_Normalize(&vel, &nv))) {
                hit = 0;
            } else {
                dot = diff.x * nv.x + diff.y * nv.y + diff.z * nv.z;
                if (dot > 0.0f) {
                    hit = 0;
                } else if (dist2 - dot * dot > rr) {
                    hit = 0;
                } else {
                    hit = 1;
                }
            }
        }
        if (hit) {
            list->e[list->n].em = NULL;
            list->e[list->n].rider = NULL;
            list->e[list->n].weapon = NULL;
            list->e[list->n].machine = NULL;
            list->e[list->n].pos = pos;
            list->e[list->n].diff = diff;
            list->e[list->n].vel = vel;
            list->e[list->n].rad = rad;
            list->e[list->n].obstacle = 1;
            list->n++;
            if (list->n == 8) {
                return 0;
            }
        }
        sph++;
    }
    return 1;
}

static inline void maxHitRadiusFrom(int i, HitObject* list, f32* maxR, VcWork* other)
{
    f32 r;
    while (list->nSegs > i) {
        r = other->model_scale * list->segs[i].desc.size;
        *maxR = (*maxR > r) ? *maxR : r;
        i++;
    }
}
static inline void maxHitRadius(VcWork* other, f32* maxR)
{
    maxHitRadiusFrom(0, other->coll, maxR, other);
}
static s32 Rider_CPUCollectHazards(RdWork* self)
{
    Vec3 dir;
    CpContactList* res = &cpContactList;
    Vec3 up;
    Vec3 side;
    f32 maxR;
    f32 r;
    f32 len;
    f32 lim;
    f32 d;
    int ok;
    int i;
    HitObject* list;
    CpWork* o = self->cpu;

    res->n = 0;
    if (((void*)self->machine_gobj) != NULL) {
        MachineGObj_GetMoveDelta(((void*)self->machine_gobj), &dir);
    } else {
        dir = self->vel;
    }
    maxR = 0.0f;
    up.x = maxR;
    up.y = 1.0f;
    up.z = maxR;

    list = self->coll;
    for (i = 0; i < list->nSegs; i++) {
        r = self->base_scale * list->segs[i].desc.size;
        maxR = (maxR > r) ? maxR : r;
    }
    if (((void*)self->machine_gobj) != NULL) {
        maxHitRadius(self->machine_gobj->user_data, &maxR);
    }

    res->dir = dir;
    side = vecCross(&up, &dir);
    up = vecCross(&dir, &side);
    len = cpVec_Normalize(&up, &up);
    if (len < 1e-5f && len > -1e-05f) {
        ok = 1;
    } else {
        ok = 0;
    }
    if (!ok && Rider_CPUCollectRiderHazards(self, res, &self->pos, &dir, &up, maxR) != 0 &&
        Rider_CPUCollectMachineHazards(self, res, &self->pos, &dir, &up, maxR) != 0 &&
        Rider_CPUCollectObstacleHazards(self, res, &self->pos, &dir, &up, maxR) != 0 &&
        Rider_CPUCollectEnemyHazards(self, res, &self->pos, &dir, &up, maxR) != 0 && o->behavior_flags.var_weapon_hazards) {
        Rider_CPUCollectWeaponHazards(self, res, &self->pos, &dir, &up, maxR);
    }
    lim = 1e-5f;
    for (i = 0; i < res->n; i++) {
        d = PSVECMag(&res->e[i].diff);
        r = PSVECMag(&res->e[i].vel);
        if (r < lim) {
            res->e[i].in_time = 1;
            res->e[i].time = 0.0f;
        } else {
            r = d / r;
            if (r < 10.0f) {
                res->e[i].in_time = 1;
                res->e[i].time = r;
            } else {
                res->e[i].in_time = 0;
                res->e[i].time = 10000.0f;
            }
        }
    }
    return cpContactList.n;
}

static void Rider_CPUSelectDededeEscapePoint(RdWork* o) {
    CpWork* w = o->cpu;
    s32 point_max;
    s32 i;
    s32 p;
    s32 best;
    f32 bestv;
    Vec3 pos;
    Vec3 tmp;
    f32 other[10];
    f32 own[10];

    point_max = cpdata_GetDededeEscapePointNum();
    if (point_max >= Cp_TagetCourseDedede_Point_Max) {
        __assert("cpu.c", 0x1463, "point_max<Cp_TagetCourseDedede_Point_Max");
    }
    for (i = 0; i < point_max; i++) {
        other[i] = 0.0f;
        own[i] = 0.0f;
    }
    for (p = 0; p < 5; p++) {
        if (plGetRiderGObj(p) == NULL) {
            continue;
        }
        plGetPosition(p, &pos);
        if (o->player == p) {
            for (i = 0; i < point_max; i++) {
                cpmapdata_GetDededeEscapePointPosition(i, &tmp);
                own[i] = PSVECDistance(&pos, &tmp);
            }
        } else {
            for (i = 0; i < point_max; i++) {
                cpmapdata_GetDededeEscapePointPosition(i, &tmp);
                other[i] += PSVECDistance(&pos, &tmp);
            }
        }
    }
    plGetPosition(o->player, &pos);
    best = -1;
    bestv = 0.0f;
    for (i = 0; i < point_max; i++) {
        if (own[i] > 15.0f && bestv < other[i]) {
            bestv = other[i];
            best = i;
        }
    }
    if (best != -1) {
        cpmapdata_GetDededeEscapePointPosition(best, &cpDededeEscapePos);
        w->waypoint = &cpDededeEscapePos;
    } else {
        w->waypoint = NULL;
    }
}

static inline s32 isWithin20Deg(Vec3* diff, Vec3* dir) {
    Vec3 nd;
    return cpVec_Normalize(diff, &nd) < 1e-5f ? 1
           : (dir->x * nd.x + dir->y * nd.y + dir->z * nd.z > 0.93969f) ? 1 : 0;
}
static inline s32 addLookaheadZone(s32 id, Vec3* pos, Vec3* dir, CpTargetList* list) {
    s32 flag;
    Vec3 q;
    Vec3 diff;
    Vec3 tmp;

    if (grIsDashZone(id)) {
        flag = 1;
    } else if (grIsDashGateZone(id) || grIsCopyWheelZone(id)) {
        flag = 0;
    } else {
        s32 t1;
        s32 t2;
        if (grGetSwitchZoneYakuKind(id, &t1)) {
            if (!grGetSwitchZoneState(id, &t2)) {
                return 1;
            }
            if (t2 == 0) {
                return 1;
            }
            t2 = 1;
        } else {
            return 1;
        }
    }
    grGetZoneTranslate(id, &q);
    diff.x = q.x - pos->x;
    diff.y = q.y - pos->y;
    diff.z = q.z - pos->z;
    if (cpVec_Normalize(&diff, &tmp) > 100.0f) {
        return 1;
    }
    if (!isWithin20Deg(&diff, dir)) {
        return 1;
    }
    list->e[list->n].id = id;
    list->e[list->n].pos = q;
    list->e[list->n].kind = flag != 0;
    list->n++;
    if (list->n == 8) {
        return 0;
    }
    return 1;
}
static s32 Rider_CPUForwardLookahead(RdWork* gobj, CpTargetList* list, Vec3* pos, Vec3* dir, Vec3* up, Vec3* fwd, f32 rad) {
    CpWork* p = gobj->cpu;
    LbKdColl* grp = p->kd_query;
    HSD_GObj* h;
    Vec3 a, sum, d, b, c, n;
    s32 ok;
    s32 id;
    s32 cnt;
    s32 i;

    if (!p->behavior_flags.lookahead) {
        return 1;
    }
    h = gobj->machine_gobj;
    if (h != NULL) {
        a = ((VcWork*)h->user_data)->base_forward;
    } else {
        a = gobj->forward;
    }
    b = a;
    if (h != NULL) {
        MachineGObj_GetMoveDelta(h, &c);
    } else {
        c = gobj->vel;
    }
    ok = (cpVec_Normalize(&c, &n) < 1e-5f)
             ? 0
             : (sum.x = b.x + n.x, sum.y = b.y + n.y, sum.z = b.z + n.z,
                (cpVec_Normalize(&sum, &sum) > 1e-5f) ? 1 : 0);
    if (!ok) {
        return 1;
    }
    h = gobj->machine_gobj;
    if (h != NULL) {
        MachineGObj_GetPos(h, &d);
    } else {
        d = gobj->pos;
    }
    grkdtree_ResetQueryIterator(grp);
    for (;;) {
        id = grkdtree_NextQueryObjectIdForKind(grp, 1);
        if (id == -1) {
            break;
        }
        if (!addLookaheadZone(id, &d, &sum, list)) {
            break;
        }
    }
    cnt = grGetMoveZoneNum();
    for (i = 0; i < cnt; i++) {
        id = grGetMoveZoneIndex(i);
        if (!addLookaheadZone(id, &gobj->pos, &sum, list)) {
            break;
        }
    }
    return 1;
}

static s32 Rider_CPUForwardLookaheadSetup(RdWork* self)
{
    Vec3 dir;
    CpTargetList* res = &cpTargetList;
    Vec3 up;
    Vec3 side;
    Vec3 pos;
    f32 maxR;
    f32 r;
    f32 len;
    int ok;
    int i;
    HitObject* list;

    res->n = 0;
    pos = getForward(self);
    if (((void*)self->machine_gobj) != NULL) {
        MachineGObj_GetMoveDelta(((void*)self->machine_gobj), &dir);
    } else {
        dir = self->vel;
    }
    maxR = 0.0f;
    up.x = maxR;
    up.y = 1.0f;
    up.z = maxR;

    list = self->coll;
    for (i = 0; i < list->nSegs; i++) {
        r = self->base_scale * list->segs[i].desc.size;
        maxR = (maxR > r) ? maxR : r;
    }
    if (((void*)self->machine_gobj) != NULL) {
        maxHitRadius(self->machine_gobj->user_data, &maxR);
    }

    res->dir = dir;
    side = vecCross(&up, &dir);
    up = vecCross(&dir, &side);
    len = cpVec_Normalize(&up, &up);
    if (len < 1e-5f && len > -1e-05f) {
        ok = 1;
    } else {
        ok = 0;
    }
    if (!ok) {
        Rider_CPUForwardLookahead(self, res, &self->pos, &dir, &up, &pos, maxR);
    }
    return res->n;
}

static inline s32 walkBothEdges(RdWork* obj, CpRoutePos* cur, CpRoutePos* out, f32 speed)
{
    CpRoutePos a;
    CpRoutePos b;
    s32 ra;
    s32 rb;
    s32 r;

    ra = Rider_CPUWalkRoute(obj, cur, &a, grGetLeftRangeSpline, 0.0f, speed);
    rb = Rider_CPUWalkRoute(obj, cur, &b, grGetRightRangeSpline, 0.0f, speed);
    if (a.id == b.id) {
        if (a.speed > 0.0f) {
            if (a.t < b.t) {
                r = ra;
                *out = a;
            } else {
                r = rb;
                *out = b;
            }
        } else if (a.t > b.t) {
            r = ra;
            *out = a;
        } else {
            r = rb;
            *out = b;
        }
    } else if (a.id == cur->id) {
        r = ra;
        *out = a;
    } else if (b.id == cur->id) {
        r = rb;
        *out = b;
    } else {
        OSReport(String__FormaterStr_Id_b_r0_l_r, obj->cpu->id, obj->cpu->br, cur->id, a.id, b.id);
        __assert("cpu.c", 0xB08, "0");
    }
    return r;
}

static inline HSD_Spline* getShorterEdge(CpRoutePos* s)
{
    HSD_Spline* a;
    HSD_Spline* b;
    a = grGetLeftRangeSpline(s->id);
    b = grGetRightRangeSpline(s->id);
    if (a->totalLength < b->totalLength) {
        return a;
    }
    return b;
}

static inline f32 clampToOne(f32 x)
{
    f32 r = 0.0f;
    if (x < r) {
        return r;
    }
    r = 1.0f;
    if (x > r) {
        return r;
    }
    return x;
}

static inline f32 getExitParam(f32 d)
{
    f32 u = 0.0f;
    if (d > u) {
        return 1.0f;
    }
    return u;
}

static inline f32 getEntryParam(f32 d)
{
    f32 u = 0.0f;
    if (d > u) {
        return u;
    }
    return 1.0f;
}

static inline s32 isRouteReversed(s32 id, s32 next, f32 dir, f32 nd)
{
    Vec3 ta;
    Vec3 tb;
    HSD_Spline* spl;
    f32 u;

    if (id != next && id != -1 && next != -1) {
        spl = &grGetRangeSpline(id)->spline;
        splArcLengthTangent(&ta, spl, getExitParam(dir));
        spl = &grGetRangeSpline(next)->spline;
        splArcLengthTangent(&tb, spl, getEntryParam(nd));
        if (ta.x * tb.x + ta.y * tb.y + ta.z * tb.z < 0.0f) {
            return 1;
        }
    }
    return 0;
}

static s32 Rider_CPUBuildRoute(RdWork* obj, CpRoute* out, s32* flags)
{
    HSD_Spline* b;
    s32 i;
    Vec3 pos;
    Vec3 v;
    CpRoutePos seg[4];
    CpWork* kart;
    HSD_Spline* spl;
    s32 r1;
    s32 r2;
    s32 r3;
    s32 next;
    s32 cond;
    s32 id2;
    f32 dir;
    f32 cur;
    f32 mag;
    f32 d;
    f32 ad;
    f32 nd;
    f32 speed;
    f32 k;

    kart = obj->cpu;
    if (kart->id == -1) {
        return 0;
    }
    grGetRangeSpline(kart->id);
    if (kart->behavior_flags.allow_backward) {
        if (kart->path.flags.valid) {
            if (kart->path.slots[0].dir == 1) {
                dir = 1.0f;
            } else {
                dir = -1.0f;
            }
        } else {
            dir = 1.0f;
        }
        cur = kart->dir;
        if ((cur > 0.0f && dir < 0.0f) || (cur < 0.0f && dir > 0.0f)) {
            kart->br = -1;
        }
    } else {
        dir = 1.0f;
    }
    kart->dir = dir;
    if (obj->machine_gobj != NULL) {
        MachineGObj_GetMoveDelta(obj->machine_gobj, &pos);
    } else {
        pos = obj->vel;
    }
    mag = PSVECMag(&pos);
    if (mag < 0.40509257f) {
        speed = 15.0f;
    } else if (mag < 1.6203703f) {
        speed = 20.0f * ((mag - 0.40509257f) / 1.2152777f) + 15.0f;
    } else {
        speed = 35.0f;
    }
    seg[0].id = kart->id;
    seg[0].t = kart->param;
    seg[0].speed = dir;

    r1 = walkBothEdges(obj, &seg[0], &seg[1], speed);
    if (r1 != 0) {
        if (seg[0].id == seg[1].id) {
            HSD_Spline* sa1 = grGetLeftRangeSpline(seg[0].id);
            spl = grGetRightRangeSpline(seg[0].id);
            if (sa1->totalLength < spl->totalLength) {
                spl = sa1;
            }
            if (seg[0].speed > 0.0f) {
                d = 1.0f - seg[0].t;
            } else {
                d = -seg[0].t;
            }
            if (d < 0.0f) {
                ad = -d;
            } else {
                ad = d;
            }
            if (ad < 1.0f / spl->totalLength) {
                return 0;
            }
        } else {
            d = seg[1].speed;
        }
        seg[3].id = seg[1].id;
        seg[3].speed = seg[1].speed;
        seg[3].t = seg[1].t;
        seg[2].id = seg[1].id;
        seg[2].speed = seg[1].speed;
        seg[2].t = seg[1].t - 0.333f * d;
        seg[1].t = seg[1].t - 0.666f * d;
    } else {
        r2 = walkBothEdges(obj, &seg[1], &seg[2], speed);
        if (r2 != 0) {
            if (seg[1].id == seg[2].id) {
                spl = getShorterEdge(&seg[1]);
                if (seg[1].speed > 0.0f) {
                    d = 1.0f - seg[1].t;
                } else {
                    d = -seg[1].t;
                }
                if (d < 0.0f) {
                    ad = -d;
                } else {
                    ad = d;
                }
                if (ad < 1.0f / spl->totalLength) {
                    return 0;
                }
            } else {
                d = seg[2].speed;
            }
            seg[3].id = seg[2].id;
            seg[3].speed = seg[2].speed;
            seg[3].t = seg[2].t;
            seg[2].t = seg[2].t - 0.5f * d;
        } else {
            r3 = walkBothEdges(obj, &seg[2], &seg[3], speed);
            if (r3 != 0 && seg[3].id == (id2 = seg[2].id)) {
                if (id2 != seg[1].id) {
                    seg[2].t = 0.5f * seg[2].speed;
                } else if (seg[1].id != seg[0].id) {
                    d = seg[1].speed;
                    seg[2].t = seg[3].t - 0.333f * d;
                    seg[1].t = seg[3].t - 0.633f * d;
                } else {
                    spl = getShorterEdge(&seg[1]);
                    if (seg[3].speed > 0.0f) {
                        d = 1.0f - seg[0].t;
                    } else {
                        d = -seg[0].t;
                    }
                    if (d < 0.0f) {
                        ad = -d;
                    } else {
                        ad = d;
                    }
                    if (ad < 1.0f / spl->totalLength) {
                        return 0;
                    }
                    seg[2].t = seg[3].t - 0.333f * d;
                    seg[1].t = seg[3].t - 0.666f * d;
                }
            }
        }
    }

    if (kart->br_dir == 0) {
        nd = 1.0f;
    } else {
        nd = -1.0f;
    }
    next = kart->br;
    dir = kart->dir;
    cond = isRouteReversed(kart->id, next, dir, nd);
    if (cond != 0) {
        dir = getEntryParam(nd);
        spl = &grGetRangeSpline(kart->br)->spline;
        if (speed < spl->totalLength) {
            d = speed / spl->totalLength;
        } else {
            d = 1.0f;
        }
        k = nd * d;
        next = kart->br;
        seg[0].id = next;
        seg[0].t = dir;
        seg[0].speed = nd;
        seg[1].id = next;
        seg[1].t = 0.3333f * k + dir;
        seg[1].speed = nd;
        seg[2].id = next;
        seg[2].t = 0.6666f * k + dir;
        seg[2].speed = nd;
        seg[3].id = next;
        seg[3].t = dir + k;
        seg[3].t = clampToOne(seg[3].t);
        seg[3].speed = nd;
        *flags |= 2;
    }

    for (i = 0; i < 4; i++) {
        spl = grGetLeftRangeSpline(seg[i].id);
        b = grGetRightRangeSpline(seg[i].id);
        splArcLengthPoint(&out->p0[i], spl, seg[i].t);
        splArcLengthPoint(&out->p1[i], b, seg[i].t);
        out->mid[i].x = out->p0[i].x + out->p1[i].x;
        out->mid[i].y = out->p0[i].y + out->p1[i].y;
        out->mid[i].z = out->p0[i].z + out->p1[i].z;
        vecScaleBy(&out->mid[i], 0.5f);
        out->a[i] = out->mid[i];
    }
    for (i = 0; i < 3; i++) {
        out->d[i].x = out->mid[i + 1].x - out->mid[i].x;
        out->d[i].y = out->mid[i + 1].y - out->mid[i].y;
        out->d[i].z = out->mid[i + 1].z - out->mid[i].z;
        if (cpVec_Normalize(&out->d[i], &out->d[i]) < 1e-5f) {
            if (i == 0) {
                return 0;
            }
            out->d[i] = out->d[i - 1];
        }
    }
    for (i = 0; i < 3; i++) {
        if (seg[i].speed > 0.0f) {
            v.x = out->p1[i].x - out->p0[i].x;
            v.y = out->p1[i].y - out->p0[i].y;
            v.z = out->p1[i].z - out->p0[i].z;
        } else {
            v.x = out->p0[i].x - out->p1[i].x;
            v.y = out->p0[i].y - out->p1[i].y;
            v.z = out->p0[i].z - out->p1[i].z;
        }
        if (cpVec_Normalize(&v, &v) < 1e-5f) {
            return 0;
        }
        out->n[i] = vecCross(&v, &out->d[i]);
        if (cpVec_Normalize(&out->n[i], &out->n[i]) < 1e-5f) {
            return 0;
        }
    }
    return 1;
}

static s32 cpIsPosInRange(s32 id, Vec3* p, f32* out) {
    HSD_Spline* spl;
    HSD_Spline* sa;
    HSD_Spline* sb;
    f32 t;
    f32 c;
    f32 w;
    f32 u;
    f32 v;
    f32 s;
    Vec3 tan;
    Vec3 n;
    Vec3 d;
    Vec3 pa;
    Vec3 pb;
    Vec3 rel;

    spl = &grGetRangeSpline(id)->spline;
    sa = grGetLeftRangeSpline(id);
    sb = grGetRightRangeSpline(id);
    t = splArcLengthNearestParameter(spl, p, 0);
    {
        Vec3* tp = &tan;
        HSD_Spline* const sp = spl;
        f32 c;
        if (t < 0.0f) {
            c = 0.0f;
        } else if (t > 1.0f) {
            c = 1.0f;
        } else {
            c = t;
        }
        splArcLengthTangent(tp, sp, c);
    }
    if (cpVec_Normalize(&tan, &tan) < 1e-5f) {
        return 0;
    }
    splArcLengthPoint(&pa, sa, t);
    splArcLengthPoint(&pb, sb, t);
    d.x = pa.x - pb.x;
    d.y = pa.y - pb.y;
    d.z = pa.z - pb.z;
    w = cpVec_Normalize(&d, &d);
    if (w < 1e-5f) {
        return 0;
    }
    n = vecCross(&tan, &d);
    if (cpVec_Normalize(&n, &n) < 1e-5f) {
        return 0;
    }
    tan = vecCross(&d, &n);
    if (cpVec_Normalize(&tan, &tan) < 1e-5f) {
        return 0;
    }
    rel.x = p->x - pb.x;
    rel.y = p->y - pb.y;
    rel.z = p->z - pb.z;
    u = rel.x * d.x + rel.y * d.y + rel.z * d.z;
    v = rel.x * n.x + rel.y * n.y + rel.z * n.z;
    s = rel.x * tan.x + rel.y * tan.y + rel.z * tan.z;
    if (u < -5.0f || u > 5.0f + w) {
        return 0;
    }
    if (v < -5.0f || v > 5.0f) {
        return 0;
    }
    if ((t < 1e-5f && s < -1.0f) || (t > 0.99999f && s > 1.0f)) {
        return 0;
    }
    *out = t;
    return 1;
}

static inline void findOwnSpline(RdWork* g, CpWork* a)
{
    Vec3 pos;
    s32 ok;
    s32 id;

    if (g->cpu->ignore != -1) {
        pos.x = g->pos.x + g->cpu->ignore_ofs.x;
        pos.y = g->pos.y + g->cpu->ignore_ofs.y;
        pos.z = g->pos.z + g->cpu->ignore_ofs.z;
    } else {
        pos = g->pos;
    }
    id = cpmapdata_FindCourseAreaForPosition(&pos);
    if (id != -1) {
        HSD_Spline* s = grGetLeftRangeSpline(id);
        a->id = id;
        a->param = splArcLengthNearestParameter(s, &pos, 0);
        ok = 1;
    } else {
        ok = grFindNearestRangePosition(&pos, &a->id, &a->param);
        if (grGetCurrentCourseKind() == Gr_Kind_Ice1 && pos.y > 180.0f && (a->id == 0x41 || a->id == 0x42)) {
            pos.y += 10.0f;
            ok = grFindNearestRangePosition(&pos, &a->id, &a->param);
        }
    }
    if (ok == 0) {
        a->id = -1;
    }
}
static inline s32 getCourseKind(void) { s32 r = grGetCurrentCourseKind(); return r; }
static inline void findCourseRange(RdWork* g, CpWork* a)
{
    Vec3 pos;
    s32 ok;
    s32 id;

    if (g->cpu->ignore != -1) {
        pos.x = g->pos.x + g->cpu->ignore_ofs.x;
        pos.y = g->pos.y + g->cpu->ignore_ofs.y;
        pos.z = g->pos.z + g->cpu->ignore_ofs.z;
    } else {
        pos = g->pos;
    }
    id = cpmapdata_FindCourseAreaForPosition(&pos);
    if (id != -1) {
        HSD_Spline* s = grGetLeftRangeSpline(id);
        a->id = id;
        a->param = splArcLengthNearestParameter(s, &pos, 0);
        ok = 1;
    } else {
        ok = grFindNearestRangePosition(&pos, &a->id, &a->param);
        if (getCourseKind() == Gr_Kind_Ice1 && pos.y > 180.0f && (a->id == 0x41 || a->id == 0x42)) {
            pos.y += 10.0f;
            ok = grFindNearestRangePosition(&pos, &a->id, &a->param);
        }
    }
    if (ok == 0) {
        a->id = -1;
    }
}
static inline HSD_Spline* getRangeHsdSpline(s32 id) { HSD_Spline* r = &grGetRangeSpline(id)->spline; return r; }
static inline s32 isPosInRange(s32 id, Vec3* p, f32* t) { s32 r = cpIsPosInRange(id, p, t); return r; }
static inline s32 findNearestRange(Vec3* p, s32* id, f32* t) { s32 r = grFindNearestRangePosition(p, id, t); return r; }
static void Rider_CPUUpdateNavTarget(RdWork* gobj)
{
    RdWork* g;
    CpWork* a;
    s32 id0;
    f32 t0;
    Vec3 p2;
    f32 t;
    Vec3 p1;
    HSD_Spline* s1;
    HSD_Spline* s2;
    f32 d;
    s32 old;

    g = gobj;
    a = g->cpu;
    if (findNearestRange(&g->pos, &id0, &t0) != 0 && id0 != a->ignore) {
        a->ignore = -1;
    }
    old = a->id;
    if (old == -1) {
        findCourseRange(g, a);
    } else {
        a->param = splArcLengthNearestParameter(getRangeHsdSpline(a->id), &g->pos, 0);
        if (a->param <= 0.0f || a->param >= 1.0f) {
            findOwnSpline(g, a);
        } else {
            s1 = getRangeHsdSpline(a->id);
            s2 = grGetLeftRangeSpline(a->id);
            splArcLengthPoint(&p1, s1, a->param);
            splArcLengthPoint(&p2, s2, a->param);
            d = PSVECSquareDistance(&p2, &p1);
            if (PSVECSquareDistance(&g->pos, &p1) > d) {
                findOwnSpline(g, a);
            }
        }
    }
    if (a->id != old) {
        if (old != -1 && isPosInRange(old, &g->pos, &t) != 0) {
            a->id = old;
            a->param = t;
        } else {
            if (a->br != -1 && a->br != a->id) {
                s1 = getRangeHsdSpline(a->br);
                s2 = grGetLeftRangeSpline(a->br);
                t = splArcLengthNearestParameter(s1, &g->pos, 0);
                splArcLengthPoint(&p1, s1, t);
                splArcLengthPoint(&p2, s2, t);
                d = PSVECSquareDistance(&p2, &p1);
                if (PSVECSquareDistance(&g->pos, &p1) < d) {
                    a->id = a->br;
                    a->param = t;
                }
            }
            a->br = -1;
        }
    }
}

static inline void loadProfileAngles(RdWork* k, CpProfile* v)
{
    v->str_cos = cpGetCurrentProfileStrCos(k);
    v->sl_cos = cpGetCurrentProfileSlCos(k);
    v->pushdrift_angle = cpGetCurrentProfilePushDriftAngle(k);
}
static void Rider_CPUBeginFrame(RdWork* k)
{
    CpWork* cpu = k->cpu;
    LbKdColl* id = cpu->kd_query;
    Vec3 p;

    memset(&cpRoute, 0, 0x2F0);
    memset(&cpContactList, 0, 0x210);
    memset(&cpTargetList, 0, 0xB0);
    if (k->machine_gobj != NULL) {
        cpu->is_bike = MachineGObj_GetKind(k->machine_gobj);
    } else {
        cpu->is_bike = -1;
    }
    if (k->machine_gobj != NULL) {
        cpu->vc_kind = vcGetKind(k->machine_gobj);
    } else {
        cpu->vc_kind = -1;
    }
    vecScaleAdd(&p, &k->vel, 2.0f, &k->pos);
    grkdtree_QuerySegmentAabb(id, &k->pos, &p, 15.0f);
    loadProfileAngles(k, &cpProfile);
    cpu->status_flags.pos_stuck = isStuckPos(k);
    cpu->status_flags.var_dir_stuck = isStuckDir(k);
    cpu->stick = 0;
    cpu->frame++;
    if (cpu->br_off_timer != 0) {
        cpu->br_off_timer--;
        cpu->br = -1;
    }
}

void Rider_UpdateCPU(RdWork* p) {
    Rider_CPUBeginFrame(p);
    Rider_CPUDecideState(p);
    Rider_ProcessCPUManeuver(p);
    cpcmdscript_TickCommandStream(p);
}

void Rider_ProcessCPUManeuver(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    if (p->cmd_read_ptr == 0 && p->wait == 0) {
        cpcmdscript_BeginCommandBuffer(gobj);
        switch (p->action) {
        case Cp_Action_Run:
            Rider_CPUActionRun(gobj);
            break;
        case Cp_Action_FreeRun:
            Rider_CPUActionFreeRun(gobj);
            break;
        case Cp_Action_RunToPush:
            Rider_CPUActionRunToPush(gobj);
            break;
        case Cp_Action_RunToPass:
            Rider_CPUActionRunToPass(gobj);
            break;
        case Cp_Action_RunToWait:
        case Cp_Action_RunToReco:
            Rider_CPUActionRunToWait(gobj);
            break;
        case Cp_Action_PushDrift:
            Rider_CPUActionPushDrift(gobj);
            break;
        case Cp_Action_PushTurn:
            Rider_CPUActionPushTurn(gobj);
            break;
        case Cp_Action_Fly:
            Rider_CPUActionFly(gobj);
            break;
        case Cp_Action_Rail:
            Rider_CPUActionRail(gobj);
            break;
        case Cp_Action_AttackBox:
            Rider_CPUActionAttackBox(gobj);
            break;
        case Cp_Action_PickItem:
            Rider_CPUActionPickItem(gobj);
            break;
        case Cp_Action_Alight:
            Rider_CPUActionAlight(gobj);
            break;
        case Cp_Action_Walk:
            Rider_CPUActionWalk(gobj);
            break;
        case Cp_Action_WalkToFly:
            Rider_CPUActionWalkToFly(gobj);
            break;
        case Cp_Action_WalkFly:
            Rider_CPUActionWalkFly(gobj);
            break;
        case Cp_Action_Suikomi:
            Rider_CPUActionSuikomi(gobj);
            break;
        case Cp_Action_SpinTurn:
            Rider_CPUActionSpinTurn(gobj);
            break;
        case Cp_Action_Start:
            Rider_CPUActionStart(gobj);
            break;
        case Cp_Action_FallDown:
            Rider_CPUActionFallDown(gobj);
            break;
        default:
            Rider_CPUActionNone(gobj);
            break;
        }
        Rider_CPUEmitAbilityAction(gobj);
        cpcmdscript_FinalizeCommandBuffer(gobj);
    }
}

void Rider_CPUActionNone(RdWork* gobj) {
    s32 a;
    s32 b;
    cpdata_GetLevelStick(gobj->cpu, &a, &b);
    cpcmdscript_AppendCommandBytes3(gobj, Cp_Cmd_StickXToward, a, 0);
    cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickY, 0);
}

static inline Vec3 getUp(RdWork* g)
{
    if (g->machine_gobj != NULL) {
        return ((VcWork*)g->machine_gobj->user_data)->base_up;
    }
    return g->up;
}
static inline f32 dotVecXYZ(Vec3* v, f32 a, f32 b, f32 c)
{
    return v->x * a + v->y * b + v->z * c;
}
static inline f32 dotXYZ(f32 x, f32 y, f32 z, f32 a, f32 b, f32 c)
{
    return x * a + y * b + z * c;
}
static void Rider_CPUGetTraceDir(RdWork* g, Vec3* out, s32 ix)
{
    Vec3 up;
    s32 id;
    CpWork* a;
    Vec3 n;
    s32 i;
    s32 r;
    f32 d;
    Vec3* pt;
    f32 t;
    Vec3 pos;
    f32 dmax;
    CpRoute* tbl;

    a = g->cpu;
    if (ix >= Cp_Trace_Pos_Max-1) {
        __assert("cpu.c", 0x18AA, "ix<Cp_Trace_Pos_Max-1\000");
    }
    if ((!gmIsInCity() || (a->city_frames / 1200) % 2 != 1) && a->status_flags.has_route) {
        up = getUp(g);
        dmax = PSVECSquareDistance(&a->steer_target_pos, &g->pos);
        if (g->cpu->ignore != -1) {
            pos.x = a->steer_target_pos.x + g->cpu->ignore_ofs.x;
            pos.y = a->steer_target_pos.y + g->cpu->ignore_ofs.y;
            pos.z = a->steer_target_pos.z + g->cpu->ignore_ofs.z;
        } else {
            pos = a->steer_target_pos;
        }
        r = cpmapdata_FindCourseAreaForPosition(&pos);
        if (r != -1) {
            HSD_Spline* s = grGetLeftRangeSpline(r);
            id = r;
            t = splArcLengthNearestParameter(s, &pos, 0);
        } else {
            grFindNearestRangePosition(&pos, &id, &t);
            if (grGetCurrentCourseKind() == Gr_Kind_Ice1 && pos.y > 180.0f && (id == 0x41 || id == 0x42)) {
                pos.y += 10.0f;
                grFindNearestRangePosition(&pos, &id, &t);
            }
        }
        if (id == -1 || a->id != id) {
            dmax = 3.4028235e+38f;
        }
        tbl = &cpRoute;
        for (i = ix; i < 3; i++) {
            pt = &cpRoute.a[i + 1];
            if (PSVECSquareDistance(pt, &g->pos) > dmax) {
                out->x = a->steer_target_pos.x - g->pos.x;
                out->y = a->steer_target_pos.y - g->pos.y;
                out->z = a->steer_target_pos.z - g->pos.z;
                return;
            }
            out->x = pt->x - g->pos.x;
            out->y = pt->y - g->pos.y;
            out->z = pt->z - g->pos.z;
            if (!(cpVec_Normalize(out, &n) < 1e-5f)) {
                d = dotXYZ(n.x, n.y, n.z, up.x, up.y, up.z);
                if (d < 0.0f) {
                    d = -d;
                }
                if (!isAlongUp(d)) {
                    d = dotVecXYZ(&n, 0.0f, 1.0f, 0.0f);
                    if (d < 0.0f) {
                        d = -d;
                    }
                    if (!(d > 0.5f)) {
                        if (tbl->d[i].x * out->x + tbl->d[i].y * out->y + tbl->d[i].z * out->z > 0.0f) {
                            return;
                        }
                    }
                }
            }
        }
    }
    out->x = a->nav_target_pos.x - g->pos.x;
    out->y = a->nav_target_pos.y - g->pos.y;
    out->z = a->nav_target_pos.z - g->pos.z;
}

static inline void cpVec_CrossInto(Vec3* out, Vec3* a, Vec3* b) {
    Vec3 t;
    t.x = a->y * b->z - a->z * b->y;
    t.y = a->z * b->x - a->x * b->z;
    t.z = a->x * b->y - a->y * b->x;
    *out = t;
}
static inline void getPosDelta(RdWork* gobj, Vec3* v) {
    if (((void*)gobj->machine_gobj) != NULL) {
        MachineGObj_GetPosDelta(((void*)gobj->machine_gobj), v);
    } else {
        *v = gobj->vel;
    }
}
static inline s32 getJump1LimitX(f32* x) {
    if (grGetCurrentCourseKind() == Gr_Kind_Jump1) {
        *x = -1850.0f;
        return 1;
    }
    return 0;
}
static inline s32 getJump3LimitZ(f32* z) {
    if (grGetCurrentCourseKind() == Gr_Kind_Jump3) {
        *z = 5150.0f;
        return 1;
    }
    return 0;
}
/* a plain static: compiled at its definition, so its -1850 / 5150 are pooled ahead of Rider_CPUEmitSteerStick's own
 * literals; -inline auto expands it into Rider_CPUEmitSteerStick and mwld strips the out-of-line copy */
static s32 isNearJumpLimit(RdWork* gobj) {
    f32 x;
    f32 z;
    f32 d;
    Vec3 v1;
    Vec3 v2;
    s32 ok;

    if (getJump1LimitX(&x)) {
        d = x - gobj->pos.x;
        getPosDelta(gobj, &v1);
        if (isNearZero(v1.x)) {
            goto no;
        }
        if (!(d / v1.x < 30.0f)) {
            goto no;
        }
        ok = 1;
    } else if (getJump3LimitZ(&z)) {
        d = z - gobj->pos.z;
        getPosDelta(gobj, &v2);
        if (isNearZero(v2.z)) {
            goto no;
        }
        if (!(d / v2.z < 30.0f)) {
            goto no;
        }
        ok = 1;
    } else {
    no:
        ok = 0;
    }
    return ok;
}
static inline f32 getSkillWithRand(RdWork* o, CpWork* p) {
    f32 x = cpdata_GetLevelSkillFactor(o);
    x = 0.25f * (3.0f * x + p->skill_rand);
    return x;
}

static void Rider_CPUEmitSteerStick(RdWork* gobj, Vec3* in) {
    HSD_GObj* h;
    CpWork* p;
    s32 val;
    s32 k;
    f32 len;
    f32 ang;
    f32 maxAng;
    f32 rot;
    f32 sign;
    f32 lim;
    f32 ratio;
    s32 a;
    s32 b;
    s8 s;
    s32 r;
    Vec3 n;
    Vec3 fwd;
    Vec3 f;
    Vec3 bb;
    Vec3 v;
    Vec3 axis;
    Vec3 w;

    h = gobj->machine_gobj;
    p = gobj->cpu;
    if (h != NULL) {
        n = ((VcWork*)h->user_data)->base_up;
    } else {
        n = gobj->up;
    }
    bb = n;
    if (h != NULL) {
        fwd = ((VcWork*)h->user_data)->base_forward;
    } else {
        fwd = gobj->forward;
    }
    v = fwd;
    cpVec_ProjectOnPlane(&v, &v, &bb);
    if (cpVec_Normalize(&v, &v) < 1e-5f) {
        return;
    }
    h = gobj->machine_gobj;
    if (h != NULL) {
        MachineGObj_GetMoveDelta(h, &f);
    } else {
        f = gobj->vel;
    }
    cpVec_ProjectOnPlane(&f, &f, &bb);
    len = cpVec_Normalize(&f, &f);
    if (len < 0.60763884f) {
        f = v;
    }
    cpVec_ProjectOnPlane(&w, in, &bb);
    if (cpVec_Normalize(&w, &w) < 1e-5f) {
        w = v;
    }
    if ((s32)(gobj->cpu)->is_bike != 1 && len > 0.60763884f) {
        maxAng = 2.9670596f - lbvector_AngleBetween(&v, &w);
        ang = lbvector_AngleBetween(&w, &f);
        if (ang > 0.05235988f) {
            if (ang > 0.5235988f) {
                rot = 0.6981317f;
            } else {
                rot = 0.6981317f * ((ang - 0.05235988f) / 0.4712389f);
            }
            rot = rot < 0.0f ? 0.0f : (rot > maxAng ? maxAng : rot);
            cpVec_CrossInto(&axis, &f, &w);
            cpVec_Normalize(&axis, &axis);
            lbvector_RotateAboutAxis(&w, &axis, rot);
        }
    }
    cpdata_GetLevelStick(p, &a, &b);
    ang = lbvector_AngleBetween(&v, &w);
    cpVec_CrossInto(&axis, &v, &w);
    if (vlInner(&bb, &axis) > 0.0f) {
        sign = -1.0f;
    } else {
        sign = 1.0f;
    }
    lim = cpdata_GetInverseLevelSkillFactor(gobj);
    lim = 0.08726646f * lim + 0.08726646f;
    if (ang < 0.08726646f) {
        cpcmdscript_AppendCommandBytes3(gobj, Cp_Cmd_StickXToward, a, 0);
        p->stick = 1;
    } else if (ang < lim) {
        ratio = ang < 0.08726646f ? 0.0f : (ang > lim ? 1.0f : (ang - 0.08726646f) / (lim - 0.08726646f));
        s = (f32)(b - 60) * ratio + 60.0f;
        if (s < 0) {
            r = 0;
        } else {
            r = s;
            if (r > b) {
                r = b;
            }
        }
        s = r;
        if (sign < 0.0f) {
            s = -s;
        }
        cpcmdscript_AppendCommandBytes3(gobj, Cp_Cmd_StickXToward, a, s);
    } else if (sign > 0.0f) {
        cpcmdscript_AppendCommandBytes3(gobj, Cp_Cmd_StickXAdd, a, b);
    } else {
        cpcmdscript_AppendCommandBytes3(gobj, Cp_Cmd_StickXAdd, -a, b);
    }
    k = (gobj->cpu)->vc_kind;
    if (k == 4) {
        val = 0x40;
    } else if ((k == 2 || k == 13) && len > 0.60763884f) {
        val = -0x28;
    } else {
        val = 0;
    }
    if (isNearJumpLimit(gobj)) {
        val = -100.0f * getSkillWithRand(gobj, p);
    }
    if (p->mode == Cp_Mode_Air && gobj->machine_gobj != NULL && MachineGObj_GetKind(gobj->machine_gobj) == 1 &&
        MachineGObj_GetMachineKind(((void*)gobj->machine_gobj)) == 3) {
        val = -127.0f * (1.0f - getSkillWithRand(gobj, p));
    }
    cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickY, val);
}

static inline void removeNormalPart(Vec3* d, Vec3* n) {
    f32 dot = d->x * n->x + d->y * n->y + d->z * n->z;
    dot = -dot;
    d->x = n->x * dot + d->x;
    d->y = n->y * dot + d->y;
    d->z = n->z * dot + d->z;
}
static s32 Rider_CPUCheckPushDrift(RdWork* gobj) {
    CpRoute* st = &cpRoute;
    CpWork* p = gobj->cpu;
    s32 hit = 0;
    s32 ret = 0;
    HSD_GObj* h;
    Vec3 vel;
    Vec3 up;
    Vec3 n;
    Vec3 d;
    Vec3 a;
    Vec3 b;

    if (gobj->machine_gobj != NULL) {
        MachineGObj_GetMoveDelta(gobj->machine_gobj, &vel);
    } else {
        vel = gobj->vel;
    }
    if (!(PSVECMag(&vel) < 0.60763884f)) {
        if (st->kind == Cp_Route_SL || st->kind == Cp_Route_SR) {
            hit = 1;
        } else {
            h = gobj->machine_gobj;
            if (h != NULL) {
                a = ((VcWork*)h->user_data)->base_up;
            } else {
                a = gobj->up;
            }
            n = a;
            if (h != NULL) {
                b = ((VcWork*)h->user_data)->base_forward;
            } else {
                b = gobj->forward;
            }
            up = b;
            Rider_CPUGetTraceDir(gobj, &d, 0);
            removeNormalPart(&d, &n);
            if (!isNearZero(cpVec_Normalize(&d, &d))) {
                if (lbvector_AngleBetween(&up, &d) > cpProfile.pushdrift_angle) {
                    hit = 1;
                } else {
                    Rider_CPUGetTraceDir(gobj, &d, 1);
                    removeNormalPart(&d, &n);
                    if (!isNearZero(cpVec_Normalize(&d, &d))) {
                        if (lbvector_AngleBetween(&up, &d) > cpProfile.pushdrift_angle) {
                            hit = 1;
                        }
                    }
                }
            }
        }
    }
    if (hit) {
        p->count++;
        if (p->count > 8) {
            p->count = 0;
            ret = 1;
        }
    } else {
        p->count = 0;
    }
    return ret;
}

static s32 Rider_CPUFindInhaleEnemies(RdWork* self, EmWork** out)
{
    RdKirbyAttr* attr = self->attr.kirby; /* inhale_coll read as an RdCollDesc (scale / offset / part): RdKirbyAttr's layout */
    f32 min;
    HSD_GObj** base;
    HSD_GObj** pp;
    f32 dist;
    Vec3 wp;
    Vec3 pos;
    s32 best;
    s32 j;
    s32 k;
    s32 n = 0;
    HitCapsule big;
    HSD_GObj* p;
    HSD_GObj* list[10];
    HitInit fr;
    s32 cnt = 0;
    Vec3 d;

    Trigger_ClearParameterStruct(&fr);
    fr.scale = attr->inhale_coll.scale;
    fr.offset = attr->inhale_coll.offset;
    collision_ActivateMotionDesc(&big, &fr, self->parts[attr->inhale_coll.part].jobj);
    collision_ClearContactSlots(&big);
    collision_UpdateMotionDescFromModel(&big, self->base_scale);
    p = HSD_GObjPLinkHead[12];
    list[0] = NULL;
    list[1] = NULL;
    list[2] = NULL;
    list[3] = NULL;
    list[4] = NULL;
    list[5] = NULL;
    list[6] = NULL;
    list[7] = NULL;
    list[8] = NULL;
    list[9] = NULL;
    base = list;
    pp = base;
    while (p != NULL) {
        if (EventActor_IsInhalable(p) != 0 && collision_ResolveTwoObjectSegments(&((EmWork*)p->user_data)->trigger, &big, ((EmWork*)p->user_data)->coll_scale, self->base_scale) != 0 && n < 10) {
            *pp = p;
            pp++;
            n++;
        }
        p = p->next;
    }
    if (n != 0) {
        for (k = 0; k < 3; k++) {
            min = 3.4028235e+38f;
            pp = base;
            best = -1;
            for (j = 0; j < 10; j++, pp++) {
                if (*pp != NULL) {
                    Enemy_GetCenter(*pp, &pos);
                    JObj_GetWorldPosition(self->parts[18].jobj, NULL, &wp);
                    d.x = pos.x - wp.x;
                    d.y = pos.y - wp.y;
                    d.z = pos.z - wp.z;
                    dist = PSVECMag(&d);
                    if (dist < min) {
                        min = dist;
                        best = j;
                    }
                }
            }
            if (best != -1) {
                cnt++;
                *out = list[best]->user_data;
                list[best] = NULL;
                out++;
            }
        }
    }
    return cnt;
}

static u32 Rider_CPUResolveAvoidVector(RdWork* obj, Vec3* out, f32 angle)
{
    Vec3 p2;
    CpContactList* t;
    Vec3* up;
    f32 bestDist;
    Vec3 c2;
    f32 dist;
    Vec3 c1;
    CpWork* k;
    f32 a;
    f32 len;
    Vec3 d;
    s32 i;
    void* m;
    u32 bit;
    s32 n;
    CpContact* e;
    u32 flags;
    CpContact* best;

    k = obj->cpu;
    flags = 0;
    best = NULL;
    len = PSVECMag(out);
    p2 = getUp(obj);
    n = cpContactList.n;
    if (n != 0) {
        for (i = 0; i < n; i++) {
            e = &cpContactList.e[i];
            bit = e->in_time;
            if (bit) {
                flags |= 0x100;
            }
            m = e->em;
            {
                if (m != NULL) {
                    if (!k->status_flags.var_avoid_enemies) {
                        continue;
                    }
                    if (k->target_enemy != NULL && k->target_enemy->user_data == m) {
                        continue;
                    }
                }
            }
            if (best == NULL || (!bit && bestDist > e->time)) {
                dist = len;
                bestDist = e->time;
                best = e;
            }
        }
    }
    if (best != NULL && bestDist > 10.0f) {
        d = getForward(obj);
        a = angle + (f32)atan2(dist, best->rad);
        c1 = vecCross(&best->diff, &cpContactList.dir);
        c2 = vecCross(&best->diff, &d);
        up = &cpContactList.dir;
        if (vlInner(&c2, &c1) < 0.0f) {
            flags |= 4;
        }
        if (!isNearZero(cpVec_Normalize(&c1, &c1)) && PSVECMag(up) > 1e-5f) {
            *out = *up;
            cpVec_Normalize(&d, &d);
            out->x *= len;
            out->y *= len;
            out->z *= len;
            lbvector_RotateAboutAxis(out, &c1, a);
            if (vlInner(&p2, &c1) > 0.0f) {
                flags |= 1;
            } else {
                flags |= 2;
            }
        } else {
            *out = d;
            cpVec_Normalize(&d, &d);
            out->x *= len;
            out->y *= len;
            out->z *= len;
            if (!isNearZero(cpVec_Normalize(&c2, &c2))) {
                lbvector_RotateAboutAxis(out, &c2, a);
                if (vlInner(&p2, &c2) > 0.0f) {
                    flags |= 1;
                } else {
                    flags |= 2;
                }
            } else {
                lbvector_RotateAboutAxis(out, &p2, a);
                flags |= 1;
            }
        }
    }
    return flags;
}

static void Rider_CPUEmitSteer(RdWork* gobj, Vec3* in) {
    CpWork* p;
    s32 flag = 0;
    HSD_GObj* h;
    f32 len;
    f32 d;
    Vec3 a, n, b, v, c, f, w;

    h = gobj->machine_gobj;
    p = gobj->cpu;
    if (h != NULL) {
        n = ((VcWork*)h->user_data)->base_up;
    } else {
        n = gobj->up;
    }
    b = n;
    if (h != NULL) {
        a = ((VcWork*)h->user_data)->base_forward;
    } else {
        a = gobj->forward;
    }
    c = a;
    v = *in;
    cpVec_ProjectOnPlane(&v, &v, &b);
    if (cpVec_Normalize(&v, &v) < 1e-5f) {
        return;
    }
    h = gobj->machine_gobj;
    if (h != NULL) {
        MachineGObj_GetMoveDelta(h, &f);
    } else {
        f = gobj->vel;
    }
    len = PSVECMag(&f);
    d = vlInner(&c, &f);
    if (-d > 0.040509257f) {
        flag = 1;
    }
    if ((gobj->cpu)->is_bike != 1 && len > 0.81018513f) {
        if (d / len < 0.2f) {
            flag = 1;
        } else {
            h = gobj->machine_gobj;
            if (h != NULL) {
                a = ((VcWork*)h->user_data)->base_up;
            } else {
                a = gobj->up;
            }
            b = a;
            cpVec_ProjectOnPlane(&w, &v, &b);
            if (cpVec_Normalize(&w, &w) > 1e-5f) {
                cpVec_ProjectOnPlane(&c, &c, &b);
                if (cpVec_Normalize(&c, &c) > 1e-5f) {
                    f32 t = cpGetCurrentProfileTurnAngle(gobj);
                    if (lbvector_AngleBetween(&w, &c) > t) {
                        flag = 1;
                    }
                }
            }
        }
    }
    if (flag) {
        if ((p->frame / 4) % 2 == 0) {
            cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
        }
    }
    Rider_CPUResolveAvoidVector(gobj, &v, 0.08726646f);
    Rider_CPUEmitSteerStick(gobj, &v);
}

static s32 Rider_CPUEmitChargeStutter(RdWork* g)
{
    CpWork* cp = g->cpu;

    if (cp->status_flags.var_dir_stuck) {
        cp->stutter_step++;
        if (cp->stutter_step == 1) {
            cpcmdscript_AppendCommandByte(g, Cp_Cmd_AOn);
            return 1;
        }
        if (cp->stutter_step == 2) {
            cpcmdscript_AppendCommandBytes2(g, Cp_Cmd_AOnWait, 0x14);
            return 1;
        }
        if (cp->stutter_step == 3) {
            cpcmdscript_AppendCommandBytes2(g, Cp_Cmd_AOnWait, 0x28);
            return 1;
        }
        cp->stutter_step = 0;
        return Rider_CPUEmitChargeStutter(g);
    }
    return 0;
}

void Rider_CPUActionRun(RdWork* gobj) {
    HSD_GObj* h = gobj->machine_gobj;
    CpWork* p = gobj->cpu;
    Vec3 d;
    Vec3 a;
    Vec3 c;
    Vec3 b;
    if (h != NULL) {
        a = ((VcWork*)h->user_data)->base_forward;
    } else {
        a = gobj->forward;
    }
    b = a;
    if (h != NULL) {
        MachineGObj_GetPosDelta(h, &c);
    } else {
        c = gobj->vel;
    }
    Rider_CPUEmitChargeStutter(gobj);
    if (b.x * c.x + b.y * c.y + b.z * c.z < 0.0f) {
        p->action = Cp_Action_PushTurn;
    } else {
        Rider_CPUGetTraceDir(gobj, &d, 0);
        Rider_CPUEmitSteer(gobj, &d);
    }
}

void Rider_CPUActionFreeRun(RdWork* gobj) {
    HSD_GObj* h = gobj->machine_gobj;
    CpWork* p = gobj->cpu;
    Vec3 d;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    if (h != NULL) {
        a = ((VcWork*)h->user_data)->base_forward;
    } else {
        a = gobj->forward;
    }
    b = a;
    if (h != NULL) {
        MachineGObj_GetPosDelta(h, &c);
    } else {
        c = gobj->vel;
    }
    Rider_CPUEmitChargeStutter(gobj);
    if (b.x * c.x + b.y * c.y + b.z * c.z < 0.0f) {
        p->action = Cp_Action_PushTurn;
    } else {
        d.x = p->steer_target_pos.x - gobj->pos.x;
        d.y = p->steer_target_pos.y - gobj->pos.y;
        d.z = p->steer_target_pos.z - gobj->pos.z;
        Rider_CPUEmitSteer(gobj, &d);
    }
}

static inline Vec3 crossXYZ(f32 ax, f32 ay, f32 az, f32 bx, f32 by, f32 bz)
{
    Vec3 r;
    r.x = ay * bz - az * by;
    r.y = az * bx - ax * bz;
    r.z = ax * by - ay * bx;
    return r;
}
static void Rider_CPUGetZoneTargetPos(RdWork* g, Vec3* out)
{
    CpWork* a;
    Vec3 dir;
    Vec3 rel;
    f32 m1;
    f32 dist;
    f32 d;
    Vec3 c;
    f32 m0;
    s32 m2;
    Vec3 step;
    Vec3 p;
    Vec3 nrm;
    f32 sgn;
    f32 lim;
    f32 h;
    f32 s;
    volatile f32 y;

    a = g->cpu;
    Rider_CPUGetTraceDir(g, &dir, 0);
    if (cpVec_Normalize(&dir, &dir) < 1e-5f) {
        *out = a->target_zone_pos;
        return;
    }
    rel.x = a->target_zone_pos.x - g->pos.x;
    rel.y = a->target_zone_pos.y - g->pos.y;
    rel.z = a->target_zone_pos.z - g->pos.z;
    dist = PSVECMag(&rel);
    if (dist < 1e-5f) {
        *out = a->target_zone_pos;
        return;
    }
    if (grIsDashZone(a->target_zone) != 0) {
        d = rel.x * dir.x + rel.y * dir.y + rel.z * dir.z;
        p.x = dir.x * d + g->pos.x;
        p.y = dir.y * d + g->pos.y;
        p.z = dir.z * d + g->pos.z;
        if (grIsPointInZone(a->target_zone, &p) != 0) {
            *out = p;
            return;
        }
        grGetDashZoneParam(a->target_zone, &nrm, &m0, &m1, &m2);
        if (PSVECMag(&nrm) > 0.0f && PSVECSquareDistance(&g->pos, &a->target_zone_pos) > 1600.0f) {
            step.x = -nrm.x;
            step.y = -nrm.y;
            step.z = -nrm.z;
            if (cpVec_Normalize(&step, &step) < 1e-5f) {
                *out = a->target_zone_pos;
                return;
            }
            sgn = 3.0f;
            lim = 10.0f;
            goto walk;
        }
    }
    c = vecCross(&rel, &dir);
    if (dotVecXYZ(&c, 0.0f, 1.0f, 0.0f) > 0.0f) {
        sgn = 3.0f;
    } else {
        sgn = -3.0f;
    }
    step = crossXYZ(0.0f, 1.0f, 0.0f, dir.x, dir.y, dir.z);
    if (cpVec_Normalize(&step, &step) < 1e-5f) {
        *out = a->target_zone_pos;
        return;
    }
    d = dir.x * rel.x + dir.y * rel.y + dir.z * rel.z;
    h = dist * dist - d * d;
    if (h > 0.0f) {
        f64 guess = __frsqrte((f64)h);
        guess = 0.5 * guess * (3.0 - guess * guess * h);
        guess = 0.5 * guess * (3.0 - guess * guess * h);
        guess = 0.5 * guess * (3.0 - guess * guess * h);
        y = (f32)(h * guess);
        h = y;
    }
    lim = h;
    if (h > 10.0f) {
        lim = 10.0f;
    }
walk:
    step.x *= sgn;
    step.y *= sgn;
    step.z *= sgn;
    if (sgn < 0.0f) {
        sgn = -sgn;
    }
    p = a->target_zone_pos;
    *out = p;
    for (s = 0.0f; s < lim; s += sgn) {
        p.x += step.x;
        p.y += step.y;
        p.z += step.z;
        if (grIsPointInZone(a->target_zone, &p) == 0) {
            return;
        }
        *out = p;
    }
}

static inline BOOL isInGimmickZone(HSD_GObj* h) {
    VcWork* q;
    if (h != NULL) {
        q = h->user_data;
        if (mpGetDashZone(q->env_sphere) != -1 || mpGetSpinZone(q->env_sphere) != -1 ||
            mpGetFloorSwitchZone(q->env_sphere) != -1 || fn_mpGetTestSwitchZone(q->env_sphere) != -1) {
            return TRUE;
        }
    }
    return FALSE;
}
void Rider_CPUActionRunToPush(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    HSD_GObj* h;
    Vec3* bp;
    Vec3 a, f, dir, c, d, sum, b, e, u, b2, c2, n;

    h = gobj->machine_gobj;
    if (h != NULL) {
        a = ((VcWork*)h->user_data)->base_forward;
    } else {
        a = gobj->forward;
    }
    b = a;
    if (h != NULL) {
        MachineGObj_GetMoveDelta(h, &c);
    } else {
        c = gobj->vel;
    }
    h = gobj->machine_gobj;
    if (h != NULL) {
        MachineGObj_GetPosDelta(h, &u);
    } else {
        u = gobj->vel;
    }
    h = gobj->machine_gobj;
    if (h != NULL) {
        MachineGObj_GetPos(h, &d);
    } else {
        d = gobj->pos;
    }
    if (b.x * u.x + b.y * u.y + b.z * u.z < 0.0f) {
        p->action = Cp_Action_PushTurn;
        return;
    }
    Rider_CPUGetTraceDir(gobj, &e, 0);
    cpVec_Normalize(&e, &e);
    Rider_CPUGetZoneTargetPos(gobj, &f);

    dir.x = f.x - d.x;
    dir.y = f.y - d.y;
    dir.z = f.z - d.z;

    bp = &cpRoute.d[0];
    if (bp->x * dir.x + bp->y * dir.y + bp->z * dir.z < 0.0f) {
        p->action = p->base_action;
        return;
    }

    h = gobj->machine_gobj;
    if (h != NULL) {
        a = ((VcWork*)h->user_data)->base_forward;
    } else {
        a = gobj->forward;
    }
    b2 = a;
    if (h != NULL) {
        MachineGObj_GetMoveDelta(h, &c2);
    } else {
        c2 = gobj->vel;
    }

    {
        s32 ok;
        ok = (cpVec_Normalize(&c2, &n) < 1e-5f)
                 ? 0
                 : (sum.x = b2.x + n.x, sum.y = b2.y + n.y, sum.z = b2.z + n.z,
                    (cpVec_Normalize(&sum, &sum) > 1e-5f) ? 1 : 0);
        if (!ok) {
            p->action = p->base_action;
            return;
        }
    }

    {
        Vec3 nd;
        s32 ok;
        ok = cpVec_Normalize(&dir, &nd) < 1e-5f ? 1
             : (sum.x * nd.x + sum.y * nd.y + sum.z * nd.z > 0.93969f) ? 1 : 0;
        if (!ok) {
            Vec3 nd;
            s32 ok;
            ok = cpVec_Normalize(&dir, &nd) < 1e-5f ? 1
                 : (b.x * nd.x + b.y * nd.y + b.z * nd.z > 0.93969f) ? 1 : 0;
            if (!ok) {
                Vec3 nd;
                s32 ok;
                ok = cpVec_Normalize(&dir, &nd) < 1e-5f ? 1
                     : (e.x * nd.x + e.y * nd.y + e.z * nd.z > 0.93969f) ? 1 : 0;
                if (!ok) {
                    p->action = p->base_action;
                    return;
                }
            }
        }
    }

    if (!((gobj->cpu)->desire_flags & 0x100)) {
        s32 ok;
        h = gobj->machine_gobj;
        if (isInGimmickZone(h)) {
            ok = 1;
        } else {
            ok = 0;
        }
        if (ok) {
            s32 r;
            if ((gobj->cpu)->is_bike != 1) {
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_AOnWait, 4);
                cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOff);
            }
            p->action = p->base_action;
            r = grGetCurrentCourseKind();
            if (r == Gr_Kind_Check2) {
                r = 0x23;
            } else if (r == Gr_Kind_Desert1) {
                r = 8;
            } else {
                r = 8;
            }
            p->br_off_timer = r;
            return;
        }
    }
    Rider_CPUEmitSteer(gobj, &dir);
}

void Rider_CPUActionRunToPass(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    HSD_GObj* h;
    Vec3* bp;
    Vec3 a, f, dir, c, d, sum, b, e;
    Vec3 a2, b2, c2, n;

    h = gobj->machine_gobj;
    if (h != NULL) {
        a = ((VcWork*)h->user_data)->base_forward;
    } else {
        a = gobj->forward;
    }
    b = a;
    if (h != NULL) {
        MachineGObj_GetMoveDelta(h, &c);
    } else {
        c = gobj->vel;
    }
    h = gobj->machine_gobj;
    if (h != NULL) {
        MachineGObj_GetPos(h, &d);
    } else {
        d = gobj->pos;
    }
    Rider_CPUGetTraceDir(gobj, &e, 0);
    cpVec_Normalize(&e, &e);
    Rider_CPUGetZoneTargetPos(gobj, &f);

    dir.x = f.x - d.x;
    dir.y = f.y - d.y;
    dir.z = f.z - d.z;

    bp = &cpRoute.d[0];
    if (bp->x * dir.x + bp->y * dir.y + bp->z * dir.z < 0.0f) {
        p->action = p->base_action;
        return;
    }

    h = gobj->machine_gobj;
    if (h != NULL) {
        a2 = ((VcWork*)h->user_data)->base_forward;
    } else {
        a2 = gobj->forward;
    }
    b2 = a2;
    if (h != NULL) {
        MachineGObj_GetMoveDelta(h, &c2);
    } else {
        c2 = gobj->vel;
    }

    {
        s32 ok;
        ok = (cpVec_Normalize(&c2, &n) < 1e-5f)
                 ? 0
                 : (sum.x = b2.x + n.x, sum.y = b2.y + n.y, sum.z = b2.z + n.z,
                    (cpVec_Normalize(&sum, &sum) > 1e-5f) ? 1 : 0);
        if (!ok) {
            p->action = p->base_action;
            return;
        }
    }

    {
        Vec3 nd;
        s32 ok;
        ok = cpVec_Normalize(&dir, &nd) < 1e-5f ? 1
             : (sum.x * nd.x + sum.y * nd.y + sum.z * nd.z > 0.93969f) ? 1 : 0;
        if (ok) {
            goto success;
        }
    }

    {
        Vec3 nd;
        s32 ok;
        ok = cpVec_Normalize(&dir, &nd) < 1e-5f ? 1
             : (b.x * nd.x + b.y * nd.y + b.z * nd.z > 0.93969f) ? 1 : 0;
        if (ok) {
            goto success;
        }
    }

    {
        Vec3 nd;
        s32 ok;
        ok = cpVec_Normalize(&dir, &nd) < 1e-5f ? 1
             : (e.x * nd.x + e.y * nd.y + e.z * nd.z > 0.93969f) ? 1 : 0;
        if (ok) {
            goto success;
        }
    }

    p->action = p->base_action;
    return;

success:
    Rider_CPUEmitSteer(gobj, &dir);
}

static inline s32 isChargeReached(RdWork* gobj) {
    f32 f;
    s32 r;
    if (gobj->machine_gobj != NULL && cpGetChargeReleaseLevel(gobj->machine_gobj, &f)) {
        if (MachineGObj_GetCharge(gobj->machine_gobj) > f) {
            r = 1;
        } else {
            r = 0;
        }
    } else {
        r = 1;
    }
    return r;
}
void Rider_CPUActionPushDrift(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    Vec3 v;
    f32 f;
    Rider_CPUGetTraceDir(gobj, &v, 0);
    Rider_CPUEmitSteer(gobj, &v);
    if (p->stick && isChargeReached(gobj) &&
        (p->mode != Cp_Mode_Race || (f = cpdata_GetMachinePushDriftRelease(gobj->machine_gobj), MachineGObj_GetCharge(gobj->machine_gobj) > f))) {
        p->action = p->base_action;
        cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOff);
    } else if (p->stick && gobj->copy_kind == COPYKIND_WING) {
        p->action = p->base_action;
        cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOff);
    } else {
        cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
    }
}

void Rider_CPUActionRunToWait(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    HSD_GObj* h;
    Vec3 a;
    Vec3 d;
    Vec3 c;
    Vec3 b;
    Vec3 e;
    f32 len;
    if (PSVECSquareDistance(&gobj->pos, &p->nav_target_pos) > 2500.0f) {
        Rider_CPUActionRun(gobj);
        return;
    }
    h = gobj->machine_gobj;
    if (h != NULL) {
        a = ((VcWork*)h->user_data)->base_forward;
    } else {
        a = gobj->forward;
    }
    b = a;
    Rider_CPUGetTraceDir(gobj, &d, 0);
    cpVec_Normalize(&d, &e);
    if (b.x * e.x + b.y * e.y + b.z * e.z > 0.8f) {
        h = gobj->machine_gobj;
        if (h != NULL) {
            MachineGObj_GetMoveDelta(h, &c);
        } else {
            c = gobj->vel;
        }
        len = PSVECMag(&c);
        if (len > 1e-5f &&
            PSVECDistance(&gobj->pos, &p->nav_target_pos) / len < 5.0f) {
            cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_AOnWait, 10);
        }
    }
    Rider_CPUEmitSteer(gobj, &d);
}

void Rider_CPUActionPushTurn(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    Vec3 v;
    f32 f;
    s32 r;
    cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
    v.x = p->nav_target_pos.x - gobj->pos.x;
    v.y = p->nav_target_pos.y - gobj->pos.y;
    v.z = p->nav_target_pos.z - gobj->pos.z;
    Rider_CPUEmitSteer(gobj, &v);
    if (!p->stick) {
        if (gobj->machine_gobj != NULL && cpGetChargeReleaseLevel(gobj->machine_gobj, &f)) {
            if (MachineGObj_GetCharge(gobj->machine_gobj) > f) {
                r = 1;
            } else {
                r = 0;
            }
        } else {
            r = 1;
        }
        if (r == 0) {
            return;
        }
    }
    p->action = p->base_action;
}

static void Rider_CPUSteerFlight(RdWork* o, Vec3* in, u32 flag) {
    f32 s;
    f32 speed;
    f32 fa;
    f32 base;
    f32 t;
    f32 diff;
    CpWork* p;
    s32 m;
    f32 fb;
    s32 a;
    s32 id;
    HSD_GObj* h;
    s32 b;
    f32 r;
    f32 g;
    s32 v;
    f32 q;
    f32 dd;
    s32 k;
    Vec3 n;
    Vec3 f;
    Vec3 up;
    Vec3 vel;
    Vec3 nn;
    Vec3 fwd;
    Vec3 pf;
    Vec3 pin;
    Vec3 d;
    Vec3 c;
    Vec3 e;
    Vec3 pos;
    Vec3 end;
    Vec3 hit;
    Vec3 nrm;
    Vec3 pr;
    Vec3 c2;
    Vec3 e2;

    p = o->cpu;
    if (o->machine_gobj != NULL) {
        MachineGObj_GetMoveDelta(o->machine_gobj, &vel);
    } else {
        vel = o->vel;
    }
    h = o->machine_gobj;
    if (h != NULL) {
        n = ((VcWork*)h->user_data)->base_up;
    } else {
        n = o->up;
    }
    nn = n;
    if (h != NULL) {
        f = ((VcWork*)h->user_data)->base_forward;
    } else {
        f = o->forward;
    }
    fwd = f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    cpVec_ProjectOnPlane(&pf, &fwd, &up);
    if (cpVec_Normalize(&pf, &pf) < 1e-5f) {
        return;
    }
    cpVec_ProjectOnPlane(&pin, in, &up);
    if (cpVec_Normalize(&pin, &pin) < 1e-5f) {
        return;
    }
    cpVec_CrossInto(&c, &up, &fwd);
    if (cpVec_Normalize(&c, &c) > 1e-5f) {
        cpVec_CrossInto(&d, &fwd, &c);
        cpVec_Normalize(&d, &d);
        cpVec_CrossInto(&e, &d, &nn);
        r = PSVECMag(&e);
        if (vlInner(&fwd, &e) < 0.0f) {
            r = -r;
        }
    } else {
        r = 0.0f;
    }
    t = 0.0f;
    base = vlInner(&up, &fwd);
    dd = vlInner(&pf, &pin);
    if (dd < 0.99f) {
        q = 0.53f * ((dd - 0.99f) / (-0.29000002f)) + 0.17f;
        cpVec_CrossInto(&d, &pin, &pf);
        if (vlInner(&up, &d) < 0.0f) {
            q = -q;
        }
        t = 0.7f;
    } else {
        q = 0.0f;
    }
    speed = cpVec_Normalize(&vel, &d);
    if ((s32)p->rule != 11) {
        if (speed > 1e-5f) {
            s = 15.0f * speed;
            pos = o->pos;
            if (s > 30.0f) {
                s = 30.0f;
            }
            end.x = d.x * s + pos.x;
            end.y = d.y * s + pos.y;
            end.z = d.z * s + pos.z;
            id = EnvColl_RaycastAny(&pos, &end, &hit);
            if (id != -1) {
                grGetFaceNormal(id, &nrm);
                cpVec_ProjectOnPlane(&pr, &fwd, &nrm);
                if (cpVec_Normalize(&pr, &pr) > 1e-5f) {
                    t = vlInner(&up, &pr);
                } else {
                    t = 1.0f + base;
                }
                t = t < -1.0f ? -1.0f : (t > 1.0f ? 1.0f : t);
                cpVec_CrossInto(&c2, &up, &pr);
                if (PSVECMag(&c2) > 1e-5f) {
                    cpVec_CrossInto(&d, &pr, &c2);
                    if (cpVec_Normalize(&d, &d) > 1e-5f) {
                        q = 1.0f - vlInner(&d, &nrm);
                        cpVec_CrossInto(&e2, &d, &nrm);
                        if (vlInner(&pr, &e2) < 0.0f) {
                            q = -q;
                        }
                    } else {
                        q = 0.0f;
                    }
                } else {
                    q = 0.0f;
                }
            } else {
                t = 0.0f;
            }
        } else {
            t = 0.0f;
        }
    }
    k = (s8)p->rule;
    if (k == 8) {
        if (cpdata_GetAirGliderMachineParam(o, &fa, &fb) != 0) {
            if (vlInner(&vel, &up) > -0.1f) {
                s = getSkillWithRand(o, p);
                if (fa < 0.2617994f) {
                    g = fa - 0.2617994f; t = g * s + 0.2617994f;
                } else {
                    t = fa * s;
                }
            } else {
                t = 0.0f;
            }
        }
    } else if (k == 11) {
        if (cpdata_GetHighJumpMachineParam(o, &fa, &fb) != 0) {
            if (speed > fb) {
                s = getSkillWithRand(o, p);
                if (fa < 0.17453292f) {
                    g = fa - 0.17453292f; t = g * s + 0.17453292f;
                } else {
                    t = fa * s;
                }
            } else {
                t = 0.0f;
            }
        }
    } else if (k == 9) {
        Vec3 up2 = { 1.0f, 0.0f, 0.0f };
        Vec3 pin2;

        h = o->machine_gobj;
        if (h != NULL) {
            f = ((VcWork*)h->user_data)->base_forward;
        } else {
            f = o->forward;
        }
        fwd = f;
        cpVec_ProjectOnPlane(&fwd, &fwd, &up2);
        cpVec_ProjectOnPlane(&pin2, in, &up2);
        t = lbvector_AngleBetween(&fwd, &pin2);
        if (pin2.y < fwd.y) {
            t = -t;
        }
    }
    cpdata_GetLevelStick(p, &a, &b);
    diff = q - r;
    if (diff > 0.01f) {
        v = (f32)b * ((diff - 0.01f) / 0.04f);
        cpcmdscript_AppendCommandBytes3(o, Cp_Cmd_StickXToward, a, v < b ? v : b);
    } else if (diff < -0.01f) {
        v = (f32)b * ((-diff - 0.01f) / 0.04f);
        cpcmdscript_AppendCommandBytes3(o, Cp_Cmd_StickXToward, a, -(v < b ? v : b));
    } else {
        cpcmdscript_AppendCommandBytes3(o, Cp_Cmd_StickXToward, a, 0);
    }
    if (flag != 0) {
        cpcmdscript_AppendCommandBytes2(o, Cp_Cmd_StickY, -b);
        return;
    }
    diff = t - base;
    if (diff > 57.29578f) {
        cpcmdscript_AppendCommandBytes2(o, Cp_Cmd_StickY, -b);
    } else if (diff < -57.29578f) {
        cpcmdscript_AppendCommandBytes2(o, Cp_Cmd_StickY, b);
    } else {
        cpcmdscript_AppendCommandBytes2(o, Cp_Cmd_StickY, 0);
    }
}

/* the direction to fly: the route points from the last back: the first one not more than 10 below the rider is taken, a
 * lower one when it lies ahead along the route; as soon as the target is nearer than such a lower point, or when no
 * point is taken, it is the direction to the target itself. The last point has no d of its own: d[3] reads n[0]. */
static inline void getFlyDir(RdWork* o, Vec3* dir)
{
    CpWork* t;
    f32 dist;
    s32 i;
    Vec3* pos;
    Vec3 diff;
    Vec3 up;

    t = o->cpu;
    if (t->mode != Cp_Mode_Point && t->status_flags.has_route) {
        for (i = 3; i > 0; i--) {
            pos = &cpRoute.a[i];
            diff.x = pos->x - o->pos.x;
            diff.y = pos->y - o->pos.y;
            diff.z = pos->z - o->pos.z;
            up.x = 0.0f; up.y = 1.0f; up.z = 0.0f;
            if (vlInner(&diff, &up) > -10.0f) {
                *dir = diff;
                return;
            }
            dist = PSVECSquareDistance(pos, &o->pos);
            if (PSVECSquareDistance(&t->nav_target_pos, &o->pos) < dist) {
                dir->x = t->nav_target_pos.x - o->pos.x;
                dir->y = t->nav_target_pos.y - o->pos.y;
                dir->z = t->nav_target_pos.z - o->pos.z;
                return;
            }
            diff.x = pos->x - o->pos.x;
            diff.y = pos->y - o->pos.y;
            diff.z = pos->z - o->pos.z;
            if (cpRoute.d[i].x * diff.x + cpRoute.d[i].y * diff.y + cpRoute.d[i].z * diff.z > 0.0f) {
                *dir = diff;
                return;
            }
        }
    }
    dir->x = t->nav_target_pos.x - o->pos.x;
    dir->y = t->nav_target_pos.y - o->pos.y;
    dir->z = t->nav_target_pos.z - o->pos.z;
}

void Rider_CPUActionFly(RdWork* o) {
    Vec3 dir;
    CpWork* d;

    d = o->cpu;

    if (!isMachineAirborne(o)) {
        d->action = d->base_action;
        return;
    }
    getFlyDir(o, &dir);
    if (!(cpVec_Normalize(&dir, &dir) < 1e-5f)) {
        s32 r = Rider_CPUResolveAvoidVector(o, &dir, 0.0f);
        Rider_CPUSteerFlight(o, &dir, r);
    }
}

void Rider_CPUActionRail(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    HSD_GObj* h;
    VcWork* q;
    Vec3 c;
    Vec3 a;
    Vec3 b;
    f32 len;
    f32 t;
    f32 lim;
    f32 s10;
    s32 sC;
    s32 s8;

    h = gobj->machine_gobj;
    if ((h != NULL ? MachineGObj_IsOnRail(h) : 0) == 0) {
        p->action = p->base_action;
        return;
    }
    h = gobj->machine_gobj;
    if (h != NULL) {
        b = ((VcWork*)h->user_data)->base_forward;
    } else {
        b = gobj->forward;
    }
    a = b;
    if (h != NULL) {
        MachineGObj_GetMoveDelta(h, &c);
    } else {
        c = gobj->vel;
    }
    len = PSVECMag(&c);
    if (cpdata_MachineCanRailPush(gobj->machine_gobj) != 0) {
        if (len > 1e-5f) {
            q = gobj->machine_gobj->user_data;
            if (fn_grFindNextRailDash(q->mv.rail.rail_id, &sC, &s10, &s8, q->mv.rail.param) == 0) {
                s8 = -1;
                s10 = 1.0f;
            }
            {
                f32 cv = grGetRailLength(q->mv.rail.rail_id);
                t = cv * (s10 - q->mv.rail.param) / len;
            }
            if (sC != -1 || (s8 != -1 && t < 4.0f)) {
                if (!(p->buttons & 0x100)) {
                    lim = 0.2f * cpdata_GetLevelSkillFactor(gobj) + 0.01f;
                    if (HSD_Randf() < lim) {
                        cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
                    }
                } else {
                    cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
                }
            } else if (p->buttons & 0x100) {
                lim = 0.2f * cpdata_GetLevelSkillFactor(gobj) + 0.01f;
                if (HSD_Randf() < lim) {
                    cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOff);
                }
            } else {
                cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOff);
            }
        } else {
            cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOff);
        }
        if (c.x * a.x + c.y * a.y + c.z * a.z < 0.3f) {
            cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0);
            cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickY, 0);
            cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_AOnWait, 0x3C);
            cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_AOffWait, 0x14);
            return;
        }
    }
    cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0);
    cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickY, 0);
}

static inline void getForwardInto(RdWork* p, Vec3* out) {
    HSD_GObj* q = p->machine_gobj;
    if (q != NULL) {
        *out = ((VcWork*)q->user_data)->base_forward;
    } else {
        *out = p->forward;
    }
}
static inline void projectOnPlaneXYZ(Vec3* v, f32 nx, f32 ny, f32 nz) {
    f32 d = -dotXYZ(v->x, v->y, v->z, nx, ny, nz);
    v->x = v->x + nx * d;
    v->y = v->y + ny * d;
    v->z = v->z + nz * d;
}
void Rider_CPUActionAttackBox(RdWork* p) {
    f32 dist;
    f32 th;
    Vec3 b;
    Vec3 a;
    Vec3 pos;
    CpWork* o;
    s32 ok;
    s32 ok2;

    o = p->cpu;
    getForwardInto(p, &pos);
    a = pos;
    projectOnPlaneXYZ(&a, 0.0f, 1.0f, 0.0f);
    if (cpVec_Normalize(&a, &a) < 1e-5f) {
        getForwardInto(p, &a);
    }
    b.x = o->target_item_pos.x - p->pos.x;
    b.y = o->target_item_pos.y - p->pos.y;
    b.z = o->target_item_pos.z - p->pos.z;
    projectOnPlaneXYZ(&b, 0.0f, 1.0f, 0.0f);
    if (cpVec_Normalize(&b, &b) < 1e-5f) {
        b = a;
    }
    dist = lbvector_AngleBetween(&b, &a);
    if (dist > 0.34906584f) {
        o->action = Cp_Action_PushTurn;
        return;
    }
    o = p->cpu;
    if (p->machine_gobj != NULL) {
        if (MachineGObj_IsFlying(p->machine_gobj) != 0 || MachineGObj_IsJumping(p->machine_gobj) != 0) {
            ok = 1;
        } else {
            ok = 0;
        }
    } else {
        ok = 0;
    }
    if (ok && p->copy_kind == COPYKIND_TORNADO) {
        ok2 = 1;
    } else {
        ok2 = !(o->desire_flags & 0x400);
    }
    if (ok2 && dist < 0.17453292f) {
        th = 0.4f * cpdata_GetLevelSkillFactor(p);
        if (HSD_Randf() < th) {
            if (HSD_Randf() > 0.5f) {
                cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickX, 0x81);
                cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_Wait, 1);
                cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickX, 0x7F);
                cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_Wait, 1);
                cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickX, 0x81);
                cpcmdscript_AppendCommandByte(p, Cp_Cmd_End);
                return;
            }
            cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickX, 0x7F);
            cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_Wait, 1);
            cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickX, 0x81);
            cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_Wait, 1);
            cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickX, 0x7F);
            cpcmdscript_AppendCommandByte(p, Cp_Cmd_End);
            return;
        }
    }
    Rider_CPUEmitSteer(p, &b);
}

void Rider_CPUActionPickItem(RdWork* p) {
    f32 f;
    Vec3 b;
    Vec3 a;
    Vec3 c;
    Vec3 pos;
    CpWork* o;
    s32 ok;

    o = p->cpu;
    getForwardInto(p, &pos);
    a = pos;
    projectOnPlaneXYZ(&a, 0.0f, 1.0f, 0.0f);
    if (cpVec_Normalize(&a, &a) < 1e-5f) {
        getForwardInto(p, &a);
    }
    b.x = o->target_item_pos.x - p->pos.x;
    b.y = o->target_item_pos.y - p->pos.y;
    b.z = o->target_item_pos.z - p->pos.z;
    projectOnPlaneXYZ(&b, 0.0f, 1.0f, 0.0f);
    if (cpVec_Normalize(&b, &b) < 1e-5f) {
        b = a;
    }
    if (lbvector_AngleBetween(&b, &a) > 0.34906584f) {
        o = p->cpu;
        cpcmdscript_AppendCommandByte(p, Cp_Cmd_AOn);
        c.x = o->nav_target_pos.x - p->pos.x;
        c.y = o->nav_target_pos.y - p->pos.y;
        c.z = o->nav_target_pos.z - p->pos.z;
        Rider_CPUEmitSteer(p, &c);
        if (!o->stick) {
            if (p->machine_gobj != NULL && cpGetChargeReleaseLevel(p->machine_gobj, &f) != 0) {
                if (MachineGObj_GetCharge(p->machine_gobj) > f) {
                    ok = 1;
                } else {
                    ok = 0;
                }
            } else {
                ok = 1;
            }
            if (!ok) {
                return;
            }
        }
        o->action = o->base_action;
    } else {
        Rider_CPUEmitSteer(p, &b);
    }
}

void Rider_CPUActionAlight(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    if (p->desire_flags & 0x01000000) {
        p->action = p->base_action;
    } else {
        cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickY, 0x81);
    }
}

void Rider_CPUActionStart(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    if (gobj->race_started && MachineGObj_GetCharge(gobj->machine_gobj) > 0.99f) {
        p->action = p->base_action;
    } else {
        cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0);
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickY, 0);
    }
}

void Rider_CPUActionFallDown(RdWork* gobj) {
    cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
    cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0);
    cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickY, 0);
}

static void Rider_CPUGetMachineWalkDir(RdWork* p, Vec3* out) {
    CpWork* u = p->cpu;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 mode;

    if (u->target_machine == NULL) {
        u->target_machine = Rider_CPUScanMachines(p, &p->pos, 50.0f);
        if (u->target_machine == NULL) {
            u->target_machine = Rider_CPUScanMachines(p, &p->pos, 100.0f);
            if (u->target_machine == NULL) {
                u->target_machine = Rider_CPUScanMachines(p, &p->pos, 200.0f);
                if (u->target_machine == NULL) {
                    u->target_machine = Rider_CPUScanMachines(p, &p->pos, -1.0f);
                    if (u->target_machine == NULL) {
                        mode = grGetCurrentCourseKind();
                        if (mode == Gr_Kind_Jump1) {
                            out->x = 1.0f;
                            out->y = 0.0f;
                            out->z = 0.0f;
                        } else if (mode == Gr_Kind_Jump3) {
                            out->x = 0.0f;
                            out->y = 0.0f;
                            out->z = -1.0f;
                        } else if (mode == Gr_Kind_Jump2) {
                            out->x = -1.0f;
                            out->y = 0.0f;
                            out->z = 0.0f;
                        } else {
                            *out = p->pos;
                            out->x = -out->x;
                            out->y = -out->y;
                            out->z = -out->z;
                            if (cpVec_Normalize(out, out) < 1e-5f) {
                                out->x = 0.0f;
                                out->y = 0.0f;
                                out->z = 1.0f;
                            }
                        }
                        return;
                    }
                }
            }
        }
        MachineGObj_GetPos(u->target_machine, &u->target_machine_pos);
    }
    dx = u->nav_target_pos.x - p->pos.x;
    dy = u->nav_target_pos.y - p->pos.y;
    dz = u->nav_target_pos.z - p->pos.z;
    if ((absf(dy) < 5.0f && dx * dx + dy * dy + dz * dz < 100.0f) || u->frame / 480 % 4 == 0) {
        out->x = dx;
        out->y = u->nav_target_pos.y - p->pos.y;
        out->z = u->nav_target_pos.z - p->pos.z;
    } else {
        Rider_CPUGetTraceDir(p, out, 0);
    }
    if (u->id == 0x2d6) {
        if (p->pos.x > -320.0f) {
            out->x = 1.0f;
            out->y = 0.0f;
            out->z = 0.0f;
        } else {
            out->x = -1.0f;
            out->y = 0.0f;
            out->z = 0.0f;
        }
        out->z = 0.5f;
        cpVec_Normalize(out, out);
        if (u->action == Cp_Action_Walk && u->frame % 300 == 0) {
            u->action = Cp_Action_WalkToFly;
        }
    }
}

void Rider_CPUActionWalk(RdWork* p) {
    Vec3 av;
    Vec3 n;
    Vec3 m;
    Vec3 r;
    Vec3 d;
    Vec3 v2;
    Vec3 v0;
    Vec3 v1;
    s32 b;
    s32 a;
    CpWork* o;
    f32 vlInner;
    f32 f31;
    f32 f30;

    o = p->cpu;
    if (p->machine_gobj != NULL) {
        o->target_machine = 0;
        o->action = o->base_action;
        return;
    }
    Rider_CPUGetMachineWalkDir(p, &av);
    if (cpVec_Normalize(&av, &n) < 1e-5f) {
        return;
    }
    Rider_CPUResolveAvoidVector(p, &n, 0.5235988f);
    o = p->cpu;
    if (!camGetGoalEye(p->player, &v0)) {
        return;
    }
    if (!camGetGoalInterest(p->player, &v1)) {
        return;
    }
    if (!camGetGoalUp(p->player, &v2)) {
        return;
    }
    d.x = v1.x - v0.x;
    d.y = v1.y - v0.y;
    d.z = v1.z - v0.z;
    r = vecCross(&d, &v2);
    if (cpVec_Normalize(&r, &r) < 1e-5f) {
        return;
    }
    if (cpVec_Normalize(&d, &d) < 1e-5f) {
        return;
    }
    vlInner = n.x * v2.x + n.y * v2.y + n.z * v2.z;
    m.x = v2.x * -vlInner + n.x;
    m.y = v2.y * -vlInner + n.y;
    m.z = v2.z * -vlInner + n.z;
    if (cpVec_Normalize(&m, &m) < 1e-5f) {
        m = r;
    }
    f30 = m.x * r.x + m.y * r.y + m.z * r.z;
    f31 = m.x * d.x + m.y * d.y + m.z * d.z;
    cpdata_GetLevelStick(o, &a, &b);
    f30 *= (f32)b;
    f31 *= (f32)b;
    cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickX, (s32)f30);
    cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickY, (s32)f31);
}
static inline void emitWalkStick(RdWork* p) {
    f32 f30;
    f32 f31;
    f32 vlInner;
    CpWork* o;
    s32 a;
    s32 b;
    Vec3 v1;
    Vec3 v0;
    Vec3 v2;
    Vec3 d;
    Vec3 r;
    Vec3 m;
    Vec3 n;
    Vec3 av;

    Rider_CPUGetMachineWalkDir(p, &av);
    if (cpVec_Normalize(&av, &n) < 1e-5f) {
        return;
    }
    Rider_CPUResolveAvoidVector(p, &n, 0.5235988f);
    o = p->cpu;
    if (!camGetGoalEye(p->player, &v0)) {
        return;
    }
    if (!camGetGoalInterest(p->player, &v1)) {
        return;
    }
    if (!camGetGoalUp(p->player, &v2)) {
        return;
    }
    d.x = v1.x - v0.x;
    d.y = v1.y - v0.y;
    d.z = v1.z - v0.z;
    r = vecCross(&d, &v2);
    if (cpVec_Normalize(&r, &r) < 1e-5f) {
        return;
    }
    if (cpVec_Normalize(&d, &d) < 1e-5f) {
        return;
    }
    vlInner = n.x * v2.x + n.y * v2.y + n.z * v2.z;
    m.x = v2.x * -vlInner + n.x;
    m.y = v2.y * -vlInner + n.y;
    m.z = v2.z * -vlInner + n.z;
    if (cpVec_Normalize(&m, &m) < 1e-5f) {
        m = r;
    }
    f30 = m.x * r.x + m.y * r.y + m.z * r.z;
    f31 = m.x * d.x + m.y * d.y + m.z * d.z;
    cpdata_GetLevelStick(o, &a, &b);
    f30 *= (f32)b;
    f31 *= (f32)b;
    cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickX, (s32)f30);
    cpcmdscript_AppendCommandBytes2(p, Cp_Cmd_StickY, (s32)f31);
}
static inline BOOL isOnGround(RdWork* p) {
    if (p->machine_gobj != NULL) {
        return !isMachineAirborne(p);
    }
    if (p->state == 0x70 || p->state == 0x77 || p->state == 0x7c) {
        return 0;
    }
    return 1;
}
void Rider_CPUActionWalkToFly(RdWork* p) {
    CpWork* o = p->cpu;
    if (p->machine_gobj != NULL) {
        o->target_machine = 0;
        o->action = o->base_action;
        return;
    }
    if ((o->frame / 2) % 2 == 0) {
        cpcmdscript_AppendCommandByte(p, Cp_Cmd_AOn);
    }
    if (!isOnGround(p)) {
        o->action = Cp_Action_WalkFly;
        o->walkfly_frames = 0;
    }
    emitWalkStick(p);
}
void Rider_CPUActionWalkFly(RdWork* p) {
    CpWork* o = p->cpu;
    Vec3 vel;
    Vec3 up;
    if (p->machine_gobj != NULL) {
        o->target_machine = 0;
        o->action = o->base_action;
        return;
    }
    o->walkfly_frames++;
    if (p->machine_gobj != NULL) {
        MachineGObj_GetMoveDelta(p->machine_gobj, &vel);
    } else {
        vel = p->vel;
    }
    up.x = 0.0f; up.y = 1.0f; up.z = 0.0f;
    if (vlInner(&vel, &up) < -0.2f && o->walkfly_frames > 10) {
        cpcmdscript_AppendCommandByte(p, Cp_Cmd_AOn);
        o->walkfly_frames = 0;
    }
    emitWalkStick(p);
    if (isOnGround(p)) {
        o->action = o->base_action;
    }
}

void Rider_CPUActionSuikomi(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
    p->action = p->base_action;
}

void Rider_CPUActionSpinTurn(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    wiggle(gobj);
    p->action = p->base_action;
}

void Rider_CPUDecideState(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    p->x18 = 0;
    p->desire_flags = 0;
    switch (p->mode) {
    case Cp_Mode_None:
        __assert("cpu.c", 0x21F1, "0");
        break;
    case Cp_Mode_Auto:
        Rider_CPUDecideAuto(gobj);
        break;
    case Cp_Mode_City:
        Rider_CPUDecideCity(gobj);
        break;
    case Cp_Mode_Batt1:
        Rider_CPUDecideBatt1(gobj);
        break;
    case Cp_Mode_Batt2:
        Rider_CPUDecideBatt2(gobj);
        break;
    case Cp_Mode_Death:
        Rider_CPUDecideDeath(gobj);
        break;
    case Cp_Mode_Point:
        Rider_CPUDecidePoint(gobj);
        break;
    case Cp_Mode_Air:
        Rider_CPUDecideAir(gobj);
        break;
    case Cp_Mode_Dedede:
        Rider_CPUDecideDedede(gobj);
        break;
    default:
        Rider_CPUDecideRace(gobj);
        break;
    }
}

static inline void updateSteerTarget(RdWork* gobj) {
    CpWork* q = gobj->cpu;
    Vec3 v;
    f32 dist;

    if (q->id != -1) {
        Rider_CPUResolveTargetPos(gobj, q->id, q->param, &v);
        dist = PSVECSquareDistance(&gobj->pos, &v);
        if (PSVECSquareDistance(&gobj->pos, &q->nav_target_pos) < dist) {
            v = q->nav_target_pos;
        } else if (q->br != -1) {
            Rider_CPUResolveTargetPos(gobj, q->br, q->br_dir == 0 ? 0.0f : 1.0f, &v);
        }
        q->steer_target_pos = v;
    }
}
static inline BOOL rebuildRoute(RdWork* gobj) {
    u32 fl = 0;
    CpRoute* g = &cpRoute;
    g->kind = Cp_Route_None;
    if (Rider_CPUBuildRoute(gobj, g, (s32*)&fl) == 0) {
        return FALSE;
    }
    Rider_CPUClassifyRoute(g);
    grkdtree_QuerySegmentAabb(gobj->cpu->kd_query, &gobj->pos, &g->a[3], 15.0f);
    Rider_CPURouteClipRough(gobj, g, !(fl & 1));
    if (!(fl & 2)) {
        Rider_CPUCutRouteCorners(gobj, g);
    }
    Rider_CPUClassifyRoute(g);
    return TRUE;
}
void Rider_CPUDecideAuto(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    p->desire_flags |= 0xF00;
    cpApplyRiderStateFlags(gobj);
    p->behavior_flags.lookahead = 1;
    p->behavior_flags.b40 = 1;
    p->behavior_flags.allow_backward = 0;
    p->behavior_flags.b10 = 0;
    p->behavior_flags.var_seek_box_item = 0;
    p->behavior_flags.b04 = 0;
    p->behavior_flags.var_weapon_hazards = 0;
    p->behavior_flags.var_push_actions = 1;
    p->status_flags.b80 = 0;
    p->status_flags.var_can_alight = 0;
    p->status_flags.var_avoid_enemies = 1;
    Rider_CPUUpdateNavTarget(gobj);
    p->target_enemy = 0;
    setLookAheadWaypoint(gobj);
    if (p->waypoint != NULL) {
        p->nav_target_pos = *p->waypoint;
    }
    updateSteerTarget(gobj);
    p->status_flags.has_route = rebuildRoute(gobj);
    Rider_CPUCollectHazards(gobj);
    Rider_CPUSelectAction(gobj);
}

#define cpLookAheadPos (*(Vec3 (*))&cpLookAheadPos)
void Rider_CPUDecideRace(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    cpApplyRiderStateFlags(gobj);
    p->behavior_flags.lookahead = 1;
    p->behavior_flags.b40 = 1;
    p->behavior_flags.allow_backward = 0;
    p->behavior_flags.b10 = 1;
    p->behavior_flags.var_seek_box_item = 0;
    p->behavior_flags.b04 = 1;
    p->behavior_flags.var_weapon_hazards = 1;
    p->behavior_flags.var_push_actions = 1;
    p->status_flags.b80 = 0;
    p->status_flags.var_can_alight = 0;
    p->status_flags.var_avoid_enemies = 1;
    Rider_CPUUpdateNavTarget(gobj);
    p->target_enemy = 0;
    setLookAheadWaypoint(gobj);
    if (p->waypoint != NULL) {
        p->nav_target_pos = *p->waypoint;
    }
    updateSteerTarget(gobj);
    p->status_flags.has_route = rebuildRoute(gobj);
    Rider_CPUCollectHazards(gobj);
    Rider_CPUForwardLookaheadSetup(gobj);
    Rider_CPUSelectAction(gobj);
}
#undef cpLookAheadPos

static inline s32 findPath(RdWork* o, s32* flp) {
    CpRoute* path;

    *flp = 1;
    path = &cpRoute;
    cpRoute.kind = Cp_Route_None;
    if (Rider_CPUBuildRoute(o, path, flp) == 0) {
        return 0;
    }
    Rider_CPUClassifyRoute(path);
    grkdtree_QuerySegmentAabb(o->cpu->kd_query, &o->pos, &path->a[3], 15.0f);
    Rider_CPURouteClipRough(o, path, !(*flp & 1));
    if (!(*flp & 2)) {
        Rider_CPUCutRouteCorners(o, path);
    }
    Rider_CPUClassifyRoute(path);
    return 1;
}
static inline void updateMachineSpline(s32 i, HSD_GObj* r) {
    Vec3 v24;
    s32 id8;
    f32 t;
    if (r != NULL && MachineGObj_IsAdhered(r) == 0) {
        MachineGObj_GetPos(r, &v24);
        if (grFindNearestRangePosition(&v24, &id8, &t) != 0) {
            cpMachineSplineId[i] = id8;
        }
    }
}
static inline void updateSlotSpline(s32 i) {
    updateMachineSpline(i, vcGetSlotGObj(i));
}
static inline void scanTargets(RdWork* o)
{
    CpWork* q;
    HSD_GObj* t;
    s32 i;
    s32 j;
    Vec3 fwd;

    q = o->cpu;
    fwd = getForward(o);
    q->reco_pos = findRecoPos(o);
    q->rock_pos = findRockPos(o);
    i = cpMachineScanSlot;
    updateSlotSpline(i);
    j = i + 1;
    if (j >= 23) {
        j = 0;
    }
    cpMachineScanSlot = j;
    if (q->target_machine != 0) {
        q->target_machine = Rider_CPUScanMachines(o, &q->target_machine_pos, 2.0f);
        if (q->target_machine != 0) {
            MachineGObj_GetPos(q->target_machine, &q->target_machine_pos);
        }
    }
    if (q->target_item != NULL) {
        t = Rider_CPUScanItems(o, &q->target_item_pos, NULL, 2.0f);
    } else {
        t = scanItemsAhead(o, &fwd);
    }
    if (t != NULL) {
        q->target_item_pos = ((ItWork*)t->user_data)->pos;
        q->target_item = t;
    } else {
        q->target_item = NULL;
    }
}

void Rider_CPUDecideCity(RdWork* o) {
    CpWork* p;
    s16 cnt;
    f32 x20;
    s32 fl1;
    s32 fl2;
    s32 id;

    p = o->cpu;
    cpApplyRiderStateFlags(o);
    p->behavior_flags.lookahead = 1;
    p->behavior_flags.b40 = 1;
    p->behavior_flags.allow_backward = 1;
    p->behavior_flags.b10 = 1;
    p->behavior_flags.var_seek_box_item = 1;
    p->behavior_flags.b04 = 1;
    p->behavior_flags.var_weapon_hazards = 1;
    p->behavior_flags.var_push_actions = 1;
    p->status_flags.b80 = 1;
    p->status_flags.var_can_alight = 1;
    p->status_flags.var_avoid_enemies = 1;
    Rider_CPUUpdateNavTarget(o);
    p->target_enemy = 0;

    scanTargets(o);

    if (p->target_machine != 0) {
        p->nav_target_pos = p->target_machine_pos;
    } else if (p->reco_pos != NULL && p->action == Cp_Action_RunToReco) {
        p->nav_target_pos = *p->reco_pos;
    } else if (p->rock_pos != NULL) {
        p->nav_target_pos = *p->rock_pos;
    } else if (p->target_item != NULL) {
        p->nav_target_pos = p->target_item_pos;
    }
    p->steer_target_pos = p->nav_target_pos;

    steerToNearestZone(o, &cpGlobal);

    Rider_CPUPlanPath(o, p->id, &p->steer_target_pos, p->param);
    if (o->machine_gobj != NULL) {
        p->status_flags.has_route = findPath(o, &fl1);
    } else {
        p->status_flags.has_route = findPath(o, &fl2);
    }
    Rider_CPUCollectHazards(o);
    Rider_CPUForwardLookaheadSetup(o);
    if (p->status_flags.pos_stuck) {
        if (p->id != -1 && cpIsPosInRange(p->id, &o->pos, &x20) == 0) {
            backOff(o, o->cpu, p->id);
        } else {
            CpWork* q2 = o->cpu;
            q2->tlv++;
            if (q2->tlv >= 5) {
                q2->tlv = 0;
            }
            clearTargets(q2);
        }
    }
    cnt = p->city_frames;
    p->city_frames = cnt + 1;
    Rider_CPUSelectAction(o);
}

void Rider_CPUDecideBatt1(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    cpApplyRiderStateFlags(gobj);
    p->behavior_flags.lookahead = 0;
    p->behavior_flags.b40 = 0;
    p->behavior_flags.allow_backward = 0;
    p->behavior_flags.b10 = 1;
    p->behavior_flags.var_seek_box_item = 0;
    p->behavior_flags.b04 = 1;
    p->behavior_flags.var_weapon_hazards = 1;
    p->behavior_flags.var_push_actions = 1;
    p->status_flags.b80 = 1;
    p->status_flags.var_can_alight = 0;
    p->status_flags.var_avoid_enemies = 0;
    p->base_action = Cp_Action_FreeRun;
    p->waypoint = 0;
    Rider_CPUScanEnemies(gobj);
    if (p->target_enemy != 0) {
        p->nav_target_pos = p->target_enemy_pos;
    } else if (p->target_machine != 0) {
        p->nav_target_pos = p->target_machine_pos;
    } else if (p->target_item != 0) {
        p->nav_target_pos = p->target_item_pos;
    }
    p->steer_target_pos = p->nav_target_pos;
    p->status_flags.has_route = 0;
    Rider_CPUCollectHazards(gobj);
    Rider_CPUForwardLookaheadSetup(gobj);
    Rider_CPUSelectAction(gobj);
}

void Rider_CPUDecideBatt2(RdWork* o) {
    CpWork* p;
    CpWork* q;
    Vec3* best;
    s32 cur;
    f32 s;
    Vec3 ofs;
    Vec3 pt;
    Vec3 dir;
    f32 x20;
    s32 fl;
    s32 x14;
    s32 id;

    p = o->cpu;
    cpApplyRiderStateFlags(o);
    p->behavior_flags.lookahead = 1;
    p->behavior_flags.b40 = 1;
    p->behavior_flags.allow_backward = 1;
    p->behavior_flags.b10 = 1;
    p->behavior_flags.var_seek_box_item = 0;
    p->behavior_flags.b04 = 1;
    p->behavior_flags.var_weapon_hazards = 1;
    p->behavior_flags.var_push_actions = 1;
    p->status_flags.b80 = 1;
    p->status_flags.var_can_alight = 0;
    p->status_flags.var_avoid_enemies = 0;
    p->base_action = Cp_Action_Run;
    Rider_CPUUpdateNavTarget(o);
    p->waypoint = 0;
    Rider_CPUScanEnemies(o);
    if (p->target_enemy != 0) {
        p->nav_target_pos = p->target_enemy_pos;
    } else if (p->target_machine != 0) {
        p->nav_target_pos = p->target_machine_pos;
    } else if (p->target_item != NULL) {
        p->nav_target_pos = p->target_item_pos;
    }
    p->steer_target_pos = p->nav_target_pos;

    steerToNearestZone(o, &cpGlobal);

    p->status_flags.has_route = findPath(o, &fl);
    Rider_CPUCollectHazards(o);
    Rider_CPUForwardLookaheadSetup(o);
    if (p->status_flags.pos_stuck) {
        if (p->id != -1 && cpIsPosInRange(p->id, &o->pos, &x20) == 0) {
            backOff(o, o->cpu, p->id);
        } else {
            CpWork* q2 = o->cpu;
            q2->tlv++;
            if (q2->tlv >= 5) {
                q2->tlv = 0;
            }
            clearTargets(q2);
        }
    } else {
        Rider_CPUSelectAction(o);
    }
}

#define cpLookAheadPos (*(Vec3 (*))&cpLookAheadPos)
static inline f32 sq(f32 x) { return x * x; }
void Rider_CPUDecidePoint(RdWork* o)
{
    CpWork* b = o->cpu;
    f32 r;
    f32 dx;
    f32 dz;

    cpApplyRiderStateFlags(o);
    b->behavior_flags.lookahead = 1;
    b->behavior_flags.b40 = 1;
    b->behavior_flags.allow_backward = 0;
    b->behavior_flags.b10 = 1;
    b->behavior_flags.var_seek_box_item = 0;
    b->behavior_flags.b04 = 1;
    b->behavior_flags.var_weapon_hazards = 0;
    b->behavior_flags.var_push_actions = 1;
    b->status_flags.b80 = 0;
    b->status_flags.var_can_alight = 1;
    b->status_flags.var_avoid_enemies = 0;
    Rider_CPUUpdateNavTarget(o);
    b->waypoint = NULL;
    b->target_enemy = 0;
    updatePointGoal(o);
    setLookAheadWaypoint(o);
    if (b->goal_pos != NULL) {
        b->nav_target_pos = *b->goal_pos;
    } else if (b->waypoint != NULL) {
        b->nav_target_pos = *b->waypoint;
    }
    b->steer_target_pos = b->nav_target_pos;
    b->status_flags.has_route = 0;
    Rider_CPUCollectHazards(o);
    Rider_CPUForwardLookaheadSetup(o);
    if (b->action != Cp_Action_FallDown) {
        if (b->nav_target_pos.y < -40.0f) {
            dx = o->pos.x - b->nav_target_pos.x;
            dz = o->pos.z - b->nav_target_pos.z;
            if (sq(dx) + sq(dz) < 3600.0f) {
                r = HSD_Randf();
                if (cpdata_GetLevelSkillFactor(o) > r) {
                    b->action = Cp_Action_FallDown;
                    return;
                }
            }
        }
    } else {
        return;
    }
    Rider_CPUSelectAction(o);
}
#undef cpLookAheadPos

#define cpLookAheadPos (*(Vec3 (*))&cpLookAheadPos)
void Rider_CPUDecideAir(RdWork* o)
{
    CpWork* b = o->cpu;

    cpApplyRiderStateFlags(o);
    b->behavior_flags.lookahead = 1;
    b->behavior_flags.b40 = 1;
    b->behavior_flags.allow_backward = 0;
    b->behavior_flags.b10 = 1;
    b->behavior_flags.var_seek_box_item = 0;
    b->behavior_flags.b04 = 1;
    b->behavior_flags.var_weapon_hazards = 0;
    b->behavior_flags.var_push_actions = 1;
    b->status_flags.b80 = 0;
    b->status_flags.var_can_alight = 1;
    b->status_flags.var_avoid_enemies = 0;
    Rider_CPUUpdateNavTarget(o);
    b->waypoint = NULL;
    b->target_enemy = 0;
    updateAirGoal(o);
    setLookAheadWaypoint(o);
    if (b->goal_pos != NULL) {
        b->nav_target_pos = *b->goal_pos;
    } else if (b->waypoint != NULL) {
        b->nav_target_pos = *b->waypoint;
    }
    b->steer_target_pos = b->nav_target_pos;
    b->status_flags.has_route = 0;
    Rider_CPUCollectHazards(o);
    Rider_CPUForwardLookaheadSetup(o);
    Rider_CPUSelectAction(o);
}
#undef cpLookAheadPos

static inline s32 canSpinTurn(RdWork* gobj)
{
    CpWork* q = gobj->cpu;
    s32 c;

    if (gobj->machine_gobj != NULL) {
        if (MachineGObj_IsFlying(gobj->machine_gobj) != 0 || MachineGObj_IsJumping(gobj->machine_gobj) != 0) {
            c = 1;
        } else {
            c = 0;
        }
    } else {
        c = 0;
    }
    if (c && gobj->copy_kind == COPYKIND_TORNADO) {
        return 1;
    }
    return !(q->desire_flags & 0x400);
}
static inline f32 maxMachineRadius(HSD_GObj* mobj, f32 m)
{
    VcWork* md = mobj->user_data;
    s32 j;

    for (j = 0; j < md->coll->nSegs; j++) {
        f32 f = md->model_scale * md->coll->segs[j].desc.size;
        m = (m > f) ? m : f;
    }
    return m;
}
/* the radius of one hit segment of a rider */
static inline f32 getSegRadius(const RdWork* o, s32 i)
{
    return o->base_scale * o->coll->segs[i].desc.size;
}

static inline void spinAtTouchingRider(RdWork* gobj)
{
    s32 i;
    f32 best = 3.4028235e+38f;
    s32 sel = 5;
    for (i = 0; i < 5; i++) {
        HSD_GObj* o;
        RdWork* od;
        Vec3 v;
        f32 d;
        f32 m;
        s32 j;
        if (gobj->player == i) {
            continue;
        }
        o = plGetRiderGObj(i);
        if (o == NULL) {
            continue;
        }
        plGetPosition(i, &v);
        d = PSVECDistance(&v, &gobj->pos);
        od = o->user_data;
        m = 0.0f;
        for (j = 0; j < od->coll->nSegs; j++) {
            f32 f = getSegRadius(od, j);
            m = (m > f) ? m : f;
        }
        if (od->machine_gobj != NULL) {
            m = maxMachineRadius(od->machine_gobj, m);
        }
        d -= m;
        if (d < -0.01f || d > 1.5f) {
            continue;
        }
        if (i == 4) {
            sel = i;
            break;
        }
        if (d < best) {
            sel = i;
            best = d;
        }
    }
    if (sel != 5) {
        f32 r = 0.79999995f * cpdata_GetLevelSkillFactor(gobj) + 0.1f;
        if (r > HSD_Randf()) {
            if (HSD_Randf() > 0.5f) {
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x81);
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_Wait, 1);
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x7F);
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_Wait, 1);
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x81);
                cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_End);
            } else {
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x7F);
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_Wait, 1);
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x81);
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_Wait, 1);
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x7F);
                cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_End);
            }
        }
    }
}
void Rider_CPUDecideDeath(RdWork* gobj)
{
    CpWork* p = gobj->cpu;

    cpApplyRiderStateFlags(gobj);
    p->behavior_flags.lookahead = 0;
    p->behavior_flags.b40 = 0;
    p->behavior_flags.allow_backward = 0;
    p->behavior_flags.b10 = 1;
    p->behavior_flags.var_seek_box_item = 1;
    p->behavior_flags.b04 = 1;
    p->behavior_flags.var_weapon_hazards = 1;
    p->behavior_flags.var_push_actions = 1;
    p->status_flags.b80 = 0;
    p->status_flags.var_can_alight = 0;
    p->status_flags.var_avoid_enemies = 0;
    p->base_action = Cp_Action_FreeRun;
    p->waypoint = 0;
    p->target_enemy = 0;
    Rider_CPURivalSelect(gobj);
    findItemTarget(gobj);
    if (p->target_item != NULL) {
        p->nav_target_pos = p->target_item_pos;
    } else if (p->rival_ply != 5) {
        plGetPosition(p->rival_ply, &p->nav_target_pos);
    }
    p->steer_target_pos = p->nav_target_pos;
    p->status_flags.has_route = 0;
    Rider_CPUCollectHazards(gobj);
    Rider_CPUForwardLookaheadSetup(gobj);
    if (canSpinTurn(gobj)) {
        spinAtTouchingRider(gobj);
    }
    Rider_CPUSelectAction(gobj);
}

static inline void tickDededeChase(RdWork* gobj) {
    CpWork* q = gobj->cpu;
    if ((q->phase_timer)-- < 0) {
        if (q->status_flags.var_dedede_chase == 0) {
            q->status_flags.var_dedede_chase = 1;
            q->phase_timer = 900;
        } else if (q->status_flags.var_dedede_chase == 1) {
            q->status_flags.var_dedede_chase = 0;
            q->phase_timer = 900;
        }
    }
}
void Rider_CPUDecideDedede(RdWork* gobj) {
    CpWork* p = gobj->cpu;
    cpApplyRiderStateFlags(gobj);
    p->behavior_flags.lookahead = 0;
    p->behavior_flags.b40 = 0;
    p->behavior_flags.allow_backward = 0;
    p->behavior_flags.b10 = 1;
    p->behavior_flags.var_seek_box_item = 0;
    p->behavior_flags.b04 = 1;
    p->behavior_flags.var_weapon_hazards = 1;
    p->behavior_flags.var_push_actions = 1;
    p->status_flags.b80 = 0;
    p->status_flags.var_can_alight = 0;
    p->status_flags.var_avoid_enemies = 0;
    p->base_action = Cp_Action_FreeRun;
    tickDededeChase(gobj);
    if (p->status_flags.var_dedede_chase == 1) {
        p->waypoint = 0;
        Rider_CPURivalSelect(gobj);
    } else if (p->status_flags.var_dedede_chase == 0) {
        Rider_CPUSelectDededeEscapePoint(gobj);
        Rider_CPURivalSelect(gobj);
    }
    if (p->waypoint != NULL) {
        p->nav_target_pos = *p->waypoint;
    } else if (p->rival_ply != 5) {
        plGetPosition(p->rival_ply, &p->nav_target_pos);
    }
    p->steer_target_pos = p->nav_target_pos;
    p->status_flags.has_route = 0;
    Rider_CPUCollectHazards(gobj);
    Rider_CPUForwardLookaheadSetup(gobj);
    Rider_CPUSelectAction(gobj);
}

static inline void pressA(RdWork* gobj)
{
    s32 r = cpdata_GetLevelPressFrames(gobj->cpu);
    if (r == 0) {
        cpcmdscript_AppendCommandByte(gobj, Cp_Cmd_AOn);
    } else {
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_AOnWait, r);
    }
}
static inline void getMoveDelta(RdWork* gobj, Vec3* vel)
{
    if (gobj->machine_gobj != NULL) {
        MachineGObj_GetMoveDelta(gobj->machine_gobj, vel);
    } else {
        *vel = gobj->vel;
    }
}
static inline f32 machineRadius(HSD_GObj* mobj, f32 m)
{
    HitObject* l;
    VcWork* md = mobj->user_data;
    s32 j;
    l = md->coll;

    for (j = 0; j < l->nSegs; j++) {
        f32 f = md->model_scale * l->segs[j].desc.size;
        m = (m > f) ? m : f;
    }
    return m;
}
static inline f32 getRiderRadius(HSD_GObj* o)
{
    RdWork* od = o->user_data;
    f32 m = 0.0f;
    s32 j;

    for (j = 0; j < od->coll->nSegs; j++) {
        f32 f = getSegRadius(od, j);
        m = (m > f) ? m : f;
    }
    if (od->machine_gobj != NULL) {
        m = machineRadius(od->machine_gobj, m);
    }
    return m;
}
static inline EmWork* findFirstContactEnemy(CpContactList* t)
{
    s32 i;
    CpContactList* u = &cpContactList;
    for (i = 0; i < t->n; i++) {
        if (u->e[i].em != NULL && u->e[i].in_time) {
            return u->e[i].em;
        }
    }
    return 0;
}
static inline s32 findFrontRider(RdWork* gobj, f32 range)
{
    s32 sel = 5;
    f32 best = 3.4028235e+38f;
    s32 i;
    Vec3 d;

    getForwardInto(gobj, &d);
    for (i = 0; i < 5; i++) {
        HSD_GObj* o;
        Vec3 pos;
        Vec3 rel;
        f32 dist;
        if (gobj->player == i) {
            continue;
        }
        o = plGetRiderGObj(i);
        if (o == NULL) {
            continue;
        }
        plGetPosition(i, &pos);
        rel.x = pos.x - gobj->pos.x;
        rel.y = pos.y - gobj->pos.y;
        rel.z = pos.z - gobj->pos.z;
        dist = cpVec_Normalize(&rel, &rel);
        if (dist < 0.0f || dist > range) {
            continue;
        }
        if (isOutsideCone(&d, &rel)) {
            continue;
        }
        dist -= getRiderRadius(o);
        if (i == 4) {
            sel = i;
            break;
        }
        if (dist < best) {
            sel = i;
            best = dist;
        }
    }
    return sel;
}
static inline s32 findNearRider(RdWork* gobj, f32 range)
{
    s32 i;
    f32 best = 3.4028235e+38f;
    s32 sel = 5;

    for (i = 0; i < 5; i++) {
        HSD_GObj* o;
        Vec3 v;
        f32 d;
        if (gobj->player == i) {
            continue;
        }
        o = plGetRiderGObj(i);
        if (o == NULL) {
            continue;
        }
        plGetPosition(i, &v);
        d = PSVECDistance(&v, &gobj->pos);
        d -= getRiderRadius(o);
        if (d < 0.0f || d > range) {
            continue;
        }
        if (i == 4) {
            sel = i;
            break;
        }
        if (d < best) {
            sel = i;
            best = d;
        }
    }
    return sel;
}
#define ABSF(x) ((x) < 0.0f ? -(x) : (x))
static inline s32 findRiderBehind(RdWork* gobj)
{
    f32 hi;
    f32 sp;
    f32 lo;
    s32 i;
    s32 sel = 5;
    f32 best = 3.4028235e+38f;
    CoursePos a;

    if (grIsCourse() == 0) {
        return 5;
    }
    sp = grGetCourseLength();
    if (sp < 1e-5f) {
        return 5;
    }
    lo = -100.0f / sp;
    hi = 0.0f / sp;
    plGetCoursePos(gobj->player, &a);
    for (i = 0; i < 5; i++) {
        CoursePos b;
        f32 d;
        if (gobj->player == i) {
            continue;
        }
        if (plGetRiderGObj(i) == NULL) {
            continue;
        }
        plGetCoursePos(i, &b);
        d = rateDiff(b.rate, a.rate);
        if (d < lo || d > hi) {
            continue;
        }
        if (best < ABSF(d)) {
            best = ABSF(d);
            sel = i;
        }
    }
    return sel;
}
#define CLAMPF(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
/* the stick swings that charge the plasma; the level reached so far, -1 = the rider does not hold plasma */
static inline s32 chargePlasma(RdWork* gobj, CpWork* q, s32 kind)
{
    s32 level;

    if (kind == COPYKIND_PLASMA) {
        level = gobj->ability.plasma.level;
    } else {
        level = -1;
    }
    if (q->stick) {
        f32 r = HSD_Randf();
        if (r < cpdata_GetLevelSkillFactor(gobj)) {
            if (q->frame & 1) {
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x7F);
            } else {
                cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x81);
            }
        }
    }
    return level;
}
static inline void emitNeedle(RdWork* gobj, CpWork* q)
{
    if (findNearRider(gobj, 4.0f) != 5) {
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_AOnWait, cpdata_GetLevelPressFrames(q) + 5);
    }
}
static inline void emitFreeze(RdWork* gobj, CpWork* q)
{
    EmWork* it = findFirstContactEnemy(&cpContactList);
    if (findNearRider(gobj, 4.0f) != 5 || (it != 0 && cpdata_EnemyAllowsAttackScript(it) != 0)) {
        cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_AOnWait, cpdata_GetLevelPressFrames(q) + 0x12);
    }
}
static inline void emitTornado(RdWork* gobj, CpWork* q)
{
    EmWork* it = findFirstContactEnemy(&cpContactList);
    if (findNearRider(gobj, 5.0f) != 5 || (it != 0 && cpdata_EnemyAllowsAttackScript(it) != 0)) {
        wiggle(gobj);
    }
}
static inline s8 cpuRule(CpWork* cp)
{
    return cp->rule;
}

s32 Rider_CPUEmitAbilityAction(RdWork* gobj)
{
    Vec3 vel;
    s32 k = gobj->kind;
    CpWork* q = gobj->cpu;
    s32 st = gobj->copy_kind;
    s32 mode = st;

    if (k == 1 || k == 2) {
        mode = COPYKIND_SWORD; /* Dedede / Meta Knight: the sword row, no ability action */
    }
    if (k == 0 && gobj->wheel_spinning) {
        if (HSD_Randf() > 0.5f) {
            pressA(gobj);
        }
    } else if (mode == COPYKIND_FIRE) {
        if (q->frame & 1) {
            s32 c = cpuRule(q);
            if (c == 0xD || c == 0xE) {
                if (HSD_Randf() > 0.7f) {
                    pressA(gobj);
                }
            } else if (findFrontRider(gobj, 50.0f) != 5 || findRiderBehind(gobj) != 5) {
                getMoveDelta(gobj, &vel);
                if (PSVECMag(&vel) > 0.81018513f && HSD_Randf() > 0.7f) {
                    pressA(gobj);
                }
            }
        }
    } else if (mode == COPYKIND_WHEEL) {
    } else if (mode == COPYKIND_SLEEP) {
        s32 n = (s32)(-9.0f * cpdata_GetLevelSkillFactor(gobj) + 10.0f);
        if ((q->frame / (s32)CLAMPF((f32)n, 1.0f, 10.0f)) & 1) {
            cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x7F);
        } else {
            cpcmdscript_AppendCommandBytes2(gobj, Cp_Cmd_StickX, 0x81);
        }
    } else if (mode == COPYKIND_SWORD) {
    } else if (mode == COPYKIND_BOMB) {
        if (q->frame % 10 == 0) {
            s32 c = cpuRule(q);
            if (c == 0xD || c == 0xE) {
                pressA(gobj);
            } else {
                getMoveDelta(gobj, &vel);
                if (PSVECMag(&vel) > 0.81018513f) {
                    pressA(gobj);
                }
            }
        }
    } else if (mode == COPYKIND_PLASMA) {
        s32 level = chargePlasma(gobj, q, st);
        EmWork* em = findFirstContactEnemy(&cpContactList);

        if (em != 0 && cpdata_EnemyAllowsAttackScript(em) != 0) {
            pressA(gobj);
        } else if (level == 0 || level == 1) {
            if (findFrontRider(gobj, 8.0f) != 5) {
                pressA(gobj);
            }
        } else if (findFrontRider(gobj, 50.0f) != 5) {
            pressA(gobj);
        }
    } else if (mode == COPYKIND_NEEDLE) {
        emitNeedle(gobj, q);
    } else if (mode == COPYKIND_MIKE) {
    } else if (mode == COPYKIND_FREEZE) {
        emitFreeze(gobj, q);
    } else if (mode == COPYKIND_TORNADO) {
        emitTornado(gobj, q);
    }
    return 0;
}

static inline s32 isOnFoot(RdWork* o)
{
    return (u32)__cntlzw((u32)o->machine_gobj) >> 5;
}
static inline s32 canInhale(RdWork* o)
{
    s32 k = o->kind;
    CpWork* d = o->cpu;
    if (k == 1 || k == 2) {
        return 0;
    }
    return !(d->desire_flags & 0x200);
}
static inline s32 fn_hasContactAbility(RdWork* o)
{
    s32 k = o->copy_kind;
    if (k == COPYKIND_SWORD || k == COPYKIND_NEEDLE || k == COPYKIND_WHEEL || k == COPYKIND_FREEZE) {
        return 1;
    }
    return 0;
}
static inline s32 pickMachineToAlight(RdWork* o, HSD_GObj** out)
{
    s32 n1;
    HSD_GObj* t;
    f32 th;

    if (o->machine_gobj != NULL && !(o->cpu->desire_flags & 0x01000000)) {
        if (MachineGObj_IsAdhered(o->machine_gobj) != 0 && HSD_Randi(100) == 0) {
            *out = 0;
            return 1;
        }
        if (cpdata_MachineCanAlight(o->machine_gobj) == 0) {
            *out = 0;
            return 0;
        }
        n1 = cpdata_GetMachineScore(o->machine_gobj);
        t = Rider_CPUScanMachines(o, &o->pos, 100.0f);
        if (t != NULL && n1 < cpdata_GetMachineScore(t)) {
            th = 0.05f * cpdata_GetLevelSkillFactor(o);
            if (HSD_Randf() < th) {
                *out = t;
                return 1;
            }
        }
    }
    return 0;
}
static inline s32 canPushStart(RdWork* o)
{
    CpWork* d = o->cpu;
    f32 r;
    if (!o->race_started && (d->mode == Cp_Mode_Race || d->mode == Cp_Mode_Air || d->mode == Cp_Mode_Point || d->mode == Cp_Mode_Zero)) {
        if (d->mode == Cp_Mode_Air && o->machine_gobj != NULL && MachineGObj_GetKind(o->machine_gobj) == 1 &&
            MachineGObj_GetMachineKind(o->machine_gobj) == 3) {
            return 0;
        }
        if (cpdata_MachineCanPush(o->machine_gobj) != 0 && d->level > 3) {
            r = HSD_Randf();
            if (r < cpdata_GetLevelSkillFactor(o)) {
                return 1;
            }
        }
    }
    return 0;
}
static inline s32 isSlowForPushDrift(RdWork* o)
{
    f32 a;
    f32 b;
    Vec3 p;
    if (o->machine_gobj != NULL && cpdata_GetMachinePushDriftGate(o->machine_gobj, &a, &b) != 0) {
        getMoveDelta(o, &p);
        if (PSVECMag(&p) < a && MachineGObj_GetCharge(o->machine_gobj) < b) {
            return 1;
        }
    }
    return 0;
}
static inline Vec3* getBoxTargetPos(RdWork* o)
{
    CpWork* d = o->cpu;
    Vec3* v = NULL;
    ItWork* h;
    if (d->rock_pos != NULL) {
        v = d->rock_pos;
    } else if (d->target_item != NULL) {
        h = d->target_item->user_data;
        if (cpdata_IsBoxItem(h->kind) != 0) {
            v = &h->pos;
        }
    }
    return v;
}
static inline s32 isBoxTargetNear(RdWork* o)
{
    Vec3* v = getBoxTargetPos(o);
    if (v != NULL && PSVECSquareDistance(&o->pos, v) < 1600.0f) {
        return 1;
    }
    return 0;
}
static inline s32 isItemTargetNear(RdWork* o)
{
    CpWork* d = o->cpu;
    ItWork* h;
    f32 t;
    s32 id;
    if (d->target_item != NULL) {
        h = d->target_item->user_data;
        if (cpdata_IsBoxItem(h->kind) == 0) {
            if (PSVECSquareDistance(&o->pos, &h->pos) < 1600.0f) {
                return 1;
            }
            if (d->id == -1) {
                return 0;
            }
            if (grFindNearestRangePosition(&h->pos, &id, &t) == 0) {
                return 0;
            }
            if (d->id == id) {
                return 1;
            }
        }
    }
    return 0;
}
static inline s32 pickNearestZone(RdWork* o, s32 type)
{
    CpTarget* e;
    CpWork* d = o->cpu;
    CpTargetList* h = &cpTargetList;
    s32 i;
    s32 bi;
    f32 best;
    f32 dist;
    f32 th;

    if (h->n > 0) {
        th = 0.2f * cpdata_GetLevelSkillFactor(o) + 0.01f;
        if (HSD_Randf() < th) {
            best = 3.4028235e+38f;
            bi = -1;
            for (i = 0; i < h->n; i++) {
                if (h->e[i].kind == type) {
                    dist = PSVECSquareDistance(&o->pos, &h->e[i].pos);
                    if (best > dist) {
                        best = dist;
                        bi = i;
                    }
                }
            }
            if (bi != -1) {
                d->target_zone = h->e[bi].id;
                d->target_zone_pos = h->e[bi].pos;
                return 1;
            }
        }
    }
    return 0;
}
static inline f32 getWheelSkid(RdWork* o)
{
    VcWork* h;
    if (o->machine_gobj != NULL) {
        h = o->machine_gobj->user_data;
        if (h->kind == 0) {
            return 0.0f;
        }
        return h->wheel.skid_level;
    }
    return 0.0f;
}
void Rider_CPUSelectAction(RdWork* o)
{
    CpWork* d;
    CpContactList* g;
    CpContact* ge;
    u32* bp;
    s32 i;
    s32 n;
    s32 k;
    s32 a;
    s32 b;
    s32 s;
    s32 atk;
    s32 flee;
    EmWork* t;
    HSD_GObj* res;
    f32 th;
    f32 fa;
    f32 fb;
    EmWork* buf[3];

    d = o->cpu;
    if (d->action == Cp_Action_Walk && (d->status_flags.pos_stuck || cpContactList.n > 0)) {
        d->action = Cp_Action_WalkToFly;
        return;
    }
    if ((o->machine_gobj != NULL ? MachineGObj_IsInSuperJump(o->machine_gobj) : 0) != 0) {
        d->action = Cp_Action_None;
        return;
    }
    s = d->action;
    if (s != Cp_Action_Walk && s != Cp_Action_WalkToFly && s != Cp_Action_WalkFly) {
        if (isOnFoot(o)) {
            d->action = Cp_Action_Walk;
            return;
        }
    } else {
        return;
    }
    if (s != Cp_Action_Fly) {
        if (isMachineAirborne(o)) {
            d->action = Cp_Action_Fly;
            return;
        }
    } else {
        return;
    }
    if (o->machine_gobj != NULL) {
        g = &cpContactList;
        atk = 0;
        flee = 0;
        if (g->n > 0 && canSpinTurn(o)) {
            for (i = 0; i < g->n; i++) {
                ge = &cpContactList.e[i];
                if ((ge->rider != NULL || ge->weapon != NULL || ge->machine != NULL) && ge->in_time) {
                    if (d->mode == Cp_Mode_Death) {
                        th = 0.3f * cpdata_GetLevelSkillFactor(o) + 0.5f;
                    } else {
                        th = 0.15f * cpdata_GetLevelSkillFactor(o);
                    }
                    if (HSD_Randf() < th) {
                        flee = 1;
                    }
                }
            }
        }
        if (flee == 0) {
            th = cpdata_GetLevelSkillFactor(o);
            if (canInhale(o)) {
                n = Rider_CPUFindInhaleEnemies(o, buf);
            } else {
                n = 0;
            }
            t = findFirstContactEnemy(g);
            if (t != 0) {
                if (fn_hasContactAbility(o) && cpdata_EnemyAllowsAttackScript(t) != 0) {
                    goto decide;
                }
                for (k = 0; k < n; k++) {
                    EmWork* v = buf[k];
                    if (v == t) {
                        a = cpdata_GetEnemyInhaleScore(t);
                        b = cpdata_GetEnemyCopyKind(t);
                        if (a > 0) {
                            if (d->mode == Cp_Mode_Batt1 || d->mode == Cp_Mode_Batt2) {
                                if (b == COPYKIND_NONE || a == 5 || th * (f32)HSD_Randi(5) < (f32)a) {
                                    atk = 1;
                                    break;
                                }
                            } else if (th * (f32)HSD_Randi(5) < (f32)a) {
                                atk = 1;
                                break;
                            }
                        }
                    }
                }
                if (canSpinTurn(o)) {
                    flee = 1;
                }
            } else if (n > 0) {
                for (k = 0; k < n; k++) {
                    a = cpdata_GetEnemyInhaleScore(buf[k]);
                    if (d->mode == Cp_Mode_Batt1 || d->mode == Cp_Mode_Batt2) {
                        if (th * (f32)HSD_Randi(4) < (f32)a) {
                            atk = 1;
                            break;
                        }
                    } else if (th * (f32)HSD_Randi(5) < (f32)a) {
                        atk = 1;
                        break;
                    }
                }
            }
        }
    decide:
        if (atk != 0) {
            d->action = Cp_Action_Suikomi;
            return;
        }
        if (flee != 0) {
            d->action = Cp_Action_SpinTurn;
            return;
        }
        if ((o->machine_gobj != NULL ? MachineGObj_IsOnRail(o->machine_gobj) : 0) != 0) {
            d->action = Cp_Action_Rail;
            return;
        }
        if (d->action != Cp_Action_Alight) {
            if (d->status_flags.var_can_alight && pickMachineToAlight(o, &res)) {
                d->target_machine = res;
                if (res != NULL) {
                    MachineGObj_GetPos(res, &d->target_machine_pos);
                }
                d->action = Cp_Action_Alight;
                return;
            }
        } else {
            return;
        }
        if (d->action != Cp_Action_Start) {
            if (canPushStart(o)) {
                d->action = Cp_Action_Start;
                return;
            }
        } else {
            return;
        }
        if (d->action != Cp_Action_PushDrift) {
            if (d->behavior_flags.var_push_actions && cpdata_MachineCanPush(o->machine_gobj) != 0 && cpdata_MachineCanPushDrift(o->machine_gobj) != 0 && isSlowForPushDrift(o)) {
                d->action = Cp_Action_PushDrift;
                return;
            }
        } else {
            return;
        }
        if (gmIsInCity()) {
            if (d->reco_pos != NULL && (fa = plGetHp(o->player), fb = plGetHpMax(o->player), fb > 1e-5f) &&
                fa / fb < 0.9f) {
                if (d->action != Cp_Action_RunToReco) {
                    d->action = Cp_Action_RunToReco;
                    return;
                } else {
                    return;
                }
            }
            if (d->action != Cp_Action_AttackBox) {
                if (d->behavior_flags.var_seek_box_item && isBoxTargetNear(o)) {
                    d->action = Cp_Action_AttackBox;
                    return;
                }
            } else {
                return;
            }
            if (d->action != Cp_Action_PickItem) {
                if (d->behavior_flags.var_seek_box_item && isItemTargetNear(o)) {
                    d->action = Cp_Action_PickItem;
                    return;
                }
            } else if (d->target_item != NULL) {
                return;
            }
        }
        if (d->action != Cp_Action_RunToPush) {
            if (d->behavior_flags.var_push_actions && pickNearestZone(o, 1)) {
                d->action = Cp_Action_RunToPush;
                return;
            }
        } else {
            return;
        }
        if (d->action != Cp_Action_RunToPass) {
            if (d->behavior_flags.var_push_actions && pickNearestZone(o, 0)) {
                d->action = Cp_Action_RunToPass;
                return;
            }
        } else {
            return;
        }
        if (d->action != Cp_Action_PushDrift) {
            if (d->behavior_flags.var_push_actions && ((cpdata_MachineCanPush(o->machine_gobj) != 0 && cpdata_MachineCanPushDrift(o->machine_gobj) != 0 && Rider_CPUCheckPushDrift(o) != 0) ||
                              getWheelSkid(o) > 0.5f)) {
                d->action = Cp_Action_PushDrift;
                return;
            }
        } else {
            return;
        }
        if (d->action == Cp_Action_PushTurn) {
            return;
        }
    }
    d->action = d->base_action;
}

void fn_cpInitCourseJumpZones(void) {
    cpInitJumpZones();
}

void fn_cpInitPlayerWork(s32 i, s32 b) {
    Rider_InitCPU(plGetRiderGObj(i)->user_data, 0, b);
}

void plEnableCPU(s32 i) {
    Rider_InitCPU(plGetRiderGObj(i)->user_data, 1, 8);
}

void fn_cpUpdateRider(RdWork* p) {
    Rider_UpdateCPU(p);
}

s32 Rider_GetCPUStickX(RdWork* rd) {
    return (s8)rd->cpu->stickX;
}

s32 Rider_GetCPUStickY(RdWork* rd) {
    return (s8)rd->cpu->stickY;
}

s32 Rider_GetCPUButtons(RdWork* rd) {
    return rd->cpu->buttons;
}
