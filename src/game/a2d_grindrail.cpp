/* RTTI records, class names, base lists and virtual tables of the classes this file is the first to use. */

/* The grind rails of BG8000: GrindElem (one rail element, its four runner slots) and GrindRail (the rail with its two
 * elements, open / close state step); GrindElem_MoveRider moves a rider along an element. The GrindElem members at the head
 * (ctor, ResetPart, ResetSeg, attach) and fobjValue / track / the km/h conversion before GrindElem_MoveRider are plain
 * functions, so their literals take their pool slots there; the linker strips their out-of-line copies. The C-named
 * functions are extern "C". */
#include "types.h"
#include "game/kar_vec.h"
#include "game/colldobjdesc.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/fobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/spline.h"
#include "dolphin/mtx.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/fl_jobj.h"
#include "game/lbvector.h"
#include "game/a2d_grindrail.h"
#include "game/a2d_kirby.h"
#include "game/heap.h"
#include "game/kar_cpp.h"
#include "msl/string.h"
#include "game/a2d_refract.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_cpuobstaclehandle.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/a2d_base.h"
#include "game/a2d_sheettexmgr.h"
/* jobj.h's HSD_JObjGetRotation with this file's strings (C, like the header inline) */
static inline void getRotation(HSD_JObj* jobj, Quaternion* rotate)
{
    HSD_ASSERTSTR("jobj.h", 0x2DD, jobj, "jobj");
    HSD_ASSERTSTR("jobj.h", 0x2DE, rotate, "rotate");
    rotate->x = jobj->rotate.x;
    rotate->y = jobj->rotate.y;
    rotate->z = jobj->rotate.z;
    rotate->w = jobj->rotate.w;
}

extern "C" {
extern char String__VECMag_target_slope[24];
}

extern "C" {
void __construct_array(void*, void (*)(void*), void* (*)(void**, s16), u32, u32);

extern char String___MODEL[8];
extern char String__endnull[8];
extern char String___GRIND[7];
extern char String__LIGHT[7];
extern char var_grindRailAnySuffix[3];
extern char String__A[2];
extern char String__A__1[3];
extern char String___NULL[7];
}

extern "C" {
extern char String__a2d_grindrail_cpp[];
extern char a2d_grindrail_assert_zero[2];
extern char var_grindRailNoName[1];
}

/* the GrindElem members: their literals open the pool (0, 300, 16, 1, -1, 30, 17, 48); inlined into __ct__9GrindRailFlP7FL_JObj /
 * OnGroundHit__9GrindRailFP11GroundQuery, the out-of-line copies are not in the DOL */
static void ResetPart(GrindElem* p);
static void ResetSeg(GrindRunner* s);
GrindElem::GrindElem(s32 kind_, s32 side_, const GrindParams& prm, HSD_JObj* a, HSD_JObj* c, HSD_JObj* b, HSD_JObj** objs) {
    this->kind = kind_;
    this->side = side_;
    this->params = prm;
    jobj = a;
    dispModel = c;
    model = b;
    HSD_JObjClearFlagsAll(dispModel, 0x10);
    for (u32 k = 0; k < 4; k++) {
        runner[k].jobj = objs[k];
        FL_JObj_SetAllAObjOnceRangeByFlags(runner[k].jobj, 0xFFFF, 0.0f, 300.0f);
    }
    animSpeed = ((HSD_JObj*) runner[0].jobj->aobj->hsd_obj)->u.spline->totalLength / 300.0f;
    ResetPart(this);
}
static void ResetPart(GrindElem* p) {
    u32 k;
    HSD_JObjSetFlagsAll(p->model, 0x10);
    FL_JObj_SetAllAObjRateByFlags(p->model, 0xFFFF, 0.0f);
    HSD_JObjSetFlagsAll(p->jobj, 0x10);
    FL_JObj_SetAllAObjRateByFlags(p->jobj, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjOnceRangeByFlags(p->dispModel, 0xFFFF, 0.0f, 16.0f);
    FL_JObj_SetAllAObjRateByFlags(p->dispModel, 0xFFFF, 1.0f);
    FL_JObj_ReqAllAObjByFlags(p->dispModel, 0xFFFF, 0.0f);
    for (k = 0; k < 4; k++) {
        ResetSeg(&p->runner[k]);
    }
}
static void ResetSeg(GrindRunner* s) {
    FL_JObj_ReqAllAObjByFlags(s->jobj, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(s->jobj, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjFrameByFlags(s->jobj, 0xFFFF, 0.0f);
    s->kirby = 0;
    s->state = 0;
    s->speed = 0.0f;
    s->x0C = 0.0f;
    s->frame = -1.0f;
}
static inline s32 freeSlot(GrindElem* e)
{
    if (e->runner[0].state == 0) {
        return 0;
    } else if (e->runner[1].state == 0) {
        return 1;
    } else if (e->runner[2].state == 0) {
        return 2;
    } else if (e->runner[3].state == 0) {
        return 3;
    }
    return -1;
}

static bool attach(GrindElem* e, KirbyHandle* kif, u8 noAnim)
{
    s32 idx = freeSlot(e);
    GrindRunner* slot;
    if (idx != -1) {
    slot = &e->runner[idx];
    if (noAnim == 0) {
        HSD_JObjClearFlagsAll(e->jobj, 0x10);
        FL_JObj_SetAllAObjRateByFlags(e->jobj, 0xFFFF, 1.0f);
        FL_JObj_ReqAllAObjByFlags(e->jobj, 0xFFFF, 0.0f);
        HSD_JObjClearFlagsAll(e->model, 0x10);
        FL_JObj_SetAllAObjOnceRangeByFlags(e->model, 0xFFFF, 1.0f, 30.0f);
        FL_JObj_SetAllAObjRateByFlags(e->model, 0xFFFF, 1.0f);
        FL_JObj_ReqAllAObjByFlags(e->model, 0xFFFF, 1.0f);
        FL_JObj_SetAllAObjOnceRangeByFlags(e->dispModel, 0xFFFF, 17.0f, 48.0f);
        FL_JObj_SetAllAObjRateByFlags(e->dispModel, 0xFFFF, 1.0f);
        FL_JObj_ReqAllAObjByFlags(e->dispModel, 0xFFFF, 17.0f);
    }
    slot->state = 1;
    const Vec& kp = kif->GetVel();
    slot->vel.x = kp.x;
    slot->vel.y = kp.y;
    slot->vel.z = kp.z;
    slot->kirby = kif;
    kif->StartGrind();
    return true;
    }
    return false;
}
/* frees a runner slot of a rail element: its path animation back to the start, no rider (Reset__18GrindRailContainerFv on all four slots
 * of both elements when the rails reset) */
extern "C" void GrindRunner_Reset(GrindElem* elem, GrindRunner* runner)
{
    FL_JObj_ReqAllAObjByFlags(runner->jobj, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(runner->jobj, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjFrameByFlags(runner->jobj, 0xFFFF, 0.0f);
    runner->kirby = 0;
    runner->state = 0;
    runner->speed = 0.0f;
    runner->x0C = 0.0f;
    runner->frame = -1.0f;
}
/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
#include "game/a2d_effectlists.h"
#include "game/a2d_nodefunc.h"
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
#include "game/a2d_stardustloops.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_maplists.h"
#include "game/a2d_rumbleinfo.h"
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"
#include "game/a2d_bg8000.h"

extern "C" {
s32 GrindElem_Update(GrindElem* elem)
{
    GrindRunner* p = elem->runner;
    s32 active = 0;
    s32 i;
    for (i = 0; i < 4; i++, p++) {
        s32 hit = -1;
        HSD_Spline* rail = ((HSD_JObj*)p->jobj->aobj->hsd_obj)->u.spline;
        if (p->kirby != NULL) {
            active = 1;
            if (!GrindElem_MoveRider(elem, p)) {
                p->kirby->EndGrind();
                FL_JObj_ReqAllAObjByFlags(p->jobj, 0xFFFF, 0.0f);
                FL_JObj_SetAllAObjRateByFlags(p->jobj, 0xFFFF, 0.0f);
                FL_JObj_SetAllAObjFrameByFlags(p->jobj, 0xFFFF, 0.0f);
                p->kirby = 0;
                p->state = 0;
                p->speed = 0.0f;
                p->x0C = 0.0f;
                p->frame = -1.0f;
            }
            {
                f32 t = p->frame;
                f32* d;
                s32 n = 0;
                if (t > 0.0f && t < 1.0f) {
                    d = rail->segLength;
                    while (d[1] < t) {
                        d++;
                        n++;
                    }
                    hit = n;
                }
            }
        }
        if (hit != -1) {
            s32 step;
            s32 j;
            switch (rail->type) {
            case 1:
                step = 3;
                break;
            default:
                step = 1;
                break;
            }
            for (j = 0; j < rail->numcv; j++) {
                Vec p = rail->cv[j * step];
                GameCamera* cam = dynamic_cast<GameCamera*>(Singleton<GameCamera>::instance);
                cam->targets.push_back(GameCameraTarget(p.x, p.y, p.z, Vec(0.0f, 0.0f, 0.0f), Vec(0.0f, 0.0f, 0.0f), 2));
            }
        }
    }
    return active;
}

}

static f32 fobjValue(HSD_FObj* fobj)
{
    f32 v = 0.0f;
    switch (fobj->op_intrp) {
    case 6:
        if (fobj->flags & 0x80) v = fobj->p0;
        break;
    case 1:
        if (fobj->time >= (f32)fobj->fterm) v = fobj->p1;
        else v = fobj->p0;
        break;
    case 2:
        v = fobj->d0 * fobj->time + fobj->p0;
        break;
    case 3:
    case 4:
    case 5:
        if (v != (f32)fobj->fterm) v = splGetHelmite(1.0f / (f32)fobj->fterm, fobj->time, fobj->p0, fobj->p1, fobj->d0, fobj->d1);
        else v = fobj->p1;
        break;
    }
    return v;
}

static f32 track(f32 cur, f32 max, f32 acc)
{
    if (cur > max) {
        cur -= 0.06f;
        if (cur > max) cur = max;
    } else {
        cur += acc;
        if (cur > max) cur = max;
    }
    return cur;
}

static f32 rateB() { return unitKmPerHour(); }
static f32 rateA() { return unitMPerFrame(); }
static f32 fromKmh(f32 v) { f32 a = v * rateB(); return a / rateA(); }

/* a2d_grindrail.cpp line 0xA5 */
static inline HSD_FObj* findFObj(HSD_FObj* fobj, u8 type)
{
    for (; fobj != 0; fobj = fobj->next) {
        if (fobj->obj_type == type) return fobj;
    }
    HSD_ASSERTSTR(String__a2d_grindrail_cpp, 0xA5, fobj, "fobj");
    return 0;
}

static inline HSD_Spline* pathSpline(HSD_JObj* jobj) { return ((HSD_JObj*)jobj->aobj->hsd_obj)->u.spline; }

static inline Vec scaled(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }

extern "C" u8 GrindElem_MoveRider(GrindElem* rail, GrindRunner* r)
{
    KirbyHandle* k = r->kirby;
    u8 free = k->IsPushing();
    f32 maxSpd = fromKmh(*rail->params.maxSpeed);
    f32 minSpd = fromKmh(*rail->params.minSpeed);
    f32 acc = fromKmh(*rail->params.accel);
    f32 pushAcc = fromKmh(*rail->params.pushAccel);
    f32 pushSpd = fromKmh(*rail->params.pushSpeed);
    f32 decel = *rail->params.decel;
    f32 base = rail->animSpeed;

    switch (r->state) {
    case 1: {
        Vec3 d;
        f32 len;
        r->dir = k->GetDir();
        r->pos = k->GetPos();
        r->speed = PSVECMag(&r->vel);
        r->state = 2;
        PSVECSubtract(&r->jobj->translate, &r->pos, &d);
        len = PSVECMag(&d);
        if (len > 0.0f) {
            r->frames = len / r->speed;
        } else {
            r->frames = 0.0f;
        }
        r->count = r->frames;
        r->length = len;
    }
    case 2: {
        f32 t;
        f32 u;
        r->speed = track(r->speed, maxSpd, acc);
        Vec3 target = r->jobj->translate;
        Vec3 target_slope = { 0.0f, 0.0f, 0.0f };
        splArcLengthTangent(&target_slope, pathSpline(r->jobj), 1e-10f);
        if (!VECMag(&target_slope)) __assert(String__a2d_grindrail_cpp, 0x11B, String__VECMag_target_slope);
        PSVECNormalize(&target_slope, &target_slope);
        Vec3 cur = k->GetPos();
        Vec3 nd;
        Vec3 d;
        PSVECSubtract(&cur, &r->pos, &d);
        t = r->speed + PSVECMag(&d);
        t /= r->length;
        if (t > 1.0f) {
            u = 1.0f;
        } else {
            u = t;
        }
        Vec3 e;
        PSVECSubtract(&target, &r->pos, &e);
        PSVECScale(&e, &e, u);
        PSVECAdd(&r->pos, &e, &cur);
        lbvector_Slerp(&r->dir, &target_slope, u, &nd);
        if (t >= 1.0f) {
            t -= 1.0f;
            t *= r->length;
            t /= base;
            cur = target;
            nd = target_slope;
            r->state = 3;
            FL_JObj_SetAllAObjFrameByFlags(r->jobj, 0xFFFF, t * (r->speed / base) + 1.0f);
            FL_JObj_SetAllAObjRateByFlags(r->jobj, 0xFFFF, r->speed / base);
            HSD_JObjAnimAll(r->jobj);
        }
        k->SetPos(cur);
        k->SetDir(nd);
        break;
    }
    case 3: {
        GrindRunner* o;
        f32 next;
        u32 n;
        s32 i;
        f32 f;
        r->frame = fobjValue(findFObj(r->jobj->aobj->fobj, 4));
        next = -1.0f;
        n = 0;
        for (i = 0, o = rail->runner; i < 4; o++, i++) {
            if (o != r && o->state == 3) {
                n++;
                if (o->frame > r->frame) {
                    if (-1.0f == next) {
                        next = o->frame;
                    } else if (o->frame - r->frame < next - r->frame) {
                        next = o->frame;
                    }
                }
            }
        }
        if (n + 1 > BG8000_instance->grind.runnerMax) {
            BG8000_instance->grind.runnerMax = n + 1;
        }
        if (-1.0f != next && 300.0f * (base * (next - r->frame)) < 3.6f) {
            free = 0;
        }
        f = 0.01f * decel;
        f = 1.0f - f * (f32)(s32)n;
        if (f < 0.0f) f = 0.0f;
        if (free) {
            maxSpd += pushSpd;
            acc = pushAcc;
        }
        r->speed = track(r->speed, maxSpd * f, acc);
        if (r->speed < minSpd) r->speed = minSpd;
        FL_JObj_SetAllAObjRateByFlags(r->jobj, 0xFFFF, r->speed / base);
        if (r->frame < 1.0f && -1.0f != r->frame) {
            Vec3 target_slope = { 0.0f, 0.0f, 0.0f };
            splArcLengthTangent(&target_slope, pathSpline(r->jobj), r->frame);
            if (VECMag(&target_slope) > 0.001f) {
                Vec3 nd;
                PSVECNormalize(&target_slope, &nd);
                k->SetDir(Vec(nd));
            }
        }
        k->SetPos(r->jobj->translate);
        if (r->jobj->aobj->curr_frame >= 299.0f) {
            r->dir = k->GetDir();
            r->pos = k->GetPos();
            r->exitDir = r->dir;
            r->exitDir.y = 0.0f;
            if (0.0f == r->exitDir.x && 0.0f == r->exitDir.z) {
                r->exitDir.y = 1.0f;
            } else {
                PSVECNormalize(&r->exitDir, &r->exitDir);
            }
            r->frames = 1.0f / r->speed;
            r->count = r->frames;
            r->state = 4;
        }
        break;
    }
    case 4: {
        u32 c = r->count--;
        if ((f32)c >= 1.0f) {
            f32 w = 1.0f - (f32)r->count / r->frames;
            Vec3 e;
            Vec3 rot;
            getRotation(rail->jobj, (Quaternion*)&rot);
            Vec3 d = r->exitDir;
            Vec3 p;
            Vec3 nd;
            Vec3 s;
            Vec3 g;
            lbVector_ApplyEulerRotation(&d, &rot);
            d = k->GetDir();
            d.y = 0.0f;
            PSVECNormalize(&d, &d);
            PSVECScale(&d, &s, 1.0f);
            PSVECAdd(&s, &r->pos, &e);
            PSVECSubtract(&e, &r->pos, &g);
            PSVECScale(&g, &g, w);
            PSVECAdd(&r->pos, &g, &p);
            k->SetPos(Vec(p));
            lbvector_Slerp(&r->dir, &d, w, &nd);
            k->SetDir(Vec(nd));
            break;
        } else {
            Vec v = scaled(k->GetDir(), r->speed);
            v.y += 0.02f;
            k->SetVel(v);
            return 0;
        }
    }
    default:
        __assert(String__a2d_grindrail_cpp, 0x1FD, a2d_grindrail_assert_zero);
        break;
    }
    k->SetVel(scaled(k->GetDir(), r->speed));
    return 1;
}

static inline void addDigit(char* p, s32 d) { *p += (s8) d; }

static inline GrindRail* __irS(GrindRail* v) { return v; }
extern "C" char String__B[], String__C[];
extern "C" {
char String__a2d_grindrail_cpp[] = "a2d_grindrail.cpp";
char String__VECMag_target_slope[] = "VECMag(&target_slope)";
char String__ST_MODEL[] = "_ST_MODEL_";
char String__ED_MODEL[] = "_ED_MODEL_";
char* GrindRail_railLetters[3] = {String__A, String__B, String__C};
char String__startModel[12] = "startModel_";
char String__dispModel[] = "dispModel_";
char String__GROUND_GRIND_ST[] = "GROUND_GRIND_ST_*";
char String__modelnull[] = "modelnull";
char String__dispmodelnull[] = "dispmodelnull";
char String__objnull_j[] = "objnull[j]";

}
static inline void ResetParts(GrindRail* self) {
    for (u32 j = 0; j < 2; j++) {
        self = __irS(self);
        ResetPart(self->elems[j].get());
    }
}
char GrindRail_jointName[64];

GrindRail::GrindRail(s32 kind, FL_JObj* fl) {
    char* letter;
    GrindParams params[2];
    HSD_JObj* objnull[4];
    HSD_JObj** jp = objnull;
    s32 i;
    u32 j;

    this->kind = kind;
    letter = GrindRail_railLetters[kind];
    GrindRail_jointName[0] = 0;
    strcat(GrindRail_jointName, String___GRIND);
    strcat(GrindRail_jointName, String__ST_MODEL);
    strcat(GrindRail_jointName, letter);
    startModel_ = FL_JObj_FindJoint(fl, GrindRail_jointName);
    if (startModel_ == 0) {
        __assert(String__a2d_grindrail_cpp, 0x280, String__startModel);
    }
    GrindRail_jointName[0] = 0;
    strcat(GrindRail_jointName, String__LIGHT);
    strcat(GrindRail_jointName, letter);
    strcat(GrindRail_jointName, var_grindRailAnySuffix);
    dispModel_ = FL_JObj_FindJoint(fl, GrindRail_jointName);
    if (dispModel_ == 0) {
        __assert(String__a2d_grindrail_cpp, 0x285, String__dispModel);
    }
    HSD_JObjClearFlagsAll(dispModel_, 0x10);
    CpuObstacleHandle_SetJObj(&cpuObstacle.item, 5, dispModel_, 1.0f);
    CpuObstacleHandle_Disable(&cpuObstacle.item);
    name = FL_JObj_FindDObjNameUnder(fl, startModel_->parent, String__GROUND_GRIND_ST);

    switch (kind) {
    case 0:
        params[0].maxSpeed = &BG8000_GetInfo()->rail1AMaxSpeed;
        params[0].minSpeed = &BG8000_GetInfo()->rail1AMinSpeed;
        params[0].accel = &BG8000_GetInfo()->rail1AAccel;
        params[0].pushAccel = &BG8000_GetInfo()->rail1APushAccel;
        params[0].pushSpeed = &BG8000_GetInfo()->rail1APushSpeed;
        params[0].decel = &BG8000_GetInfo()->rail1ADecel;
        params[1].maxSpeed = &BG8000_GetInfo()->rail1BMaxSpeed;
        params[1].minSpeed = &BG8000_GetInfo()->rail1BMinSpeed;
        params[1].accel = &BG8000_GetInfo()->rail1BAccel;
        params[1].pushAccel = &BG8000_GetInfo()->rail1BPushAccel;
        params[1].pushSpeed = &BG8000_GetInfo()->rail1BPushSpeed;
        params[1].decel = &BG8000_GetInfo()->rail1BDecel;
        break;
    case 1:
        params[0].maxSpeed = &BG8000_GetInfo()->rail2AMaxSpeed;
        params[0].minSpeed = &BG8000_GetInfo()->rail2AMinSpeed;
        params[0].accel = &BG8000_GetInfo()->rail2AAccel;
        params[0].pushAccel = &BG8000_GetInfo()->rail2APushAccel;
        params[0].pushSpeed = &BG8000_GetInfo()->rail2APushSpeed;
        params[0].decel = &BG8000_GetInfo()->rail2ADecel;
        params[1].maxSpeed = &BG8000_GetInfo()->rail2BMaxSpeed;
        params[1].minSpeed = &BG8000_GetInfo()->rail2BMinSpeed;
        params[1].accel = &BG8000_GetInfo()->rail2BAccel;
        params[1].pushAccel = &BG8000_GetInfo()->rail2BPushAccel;
        params[1].pushSpeed = &BG8000_GetInfo()->rail2BPushSpeed;
        params[1].decel = &BG8000_GetInfo()->rail2BDecel;
        break;
    case 2:
        params[0].maxSpeed = &BG8000_GetInfo()->rail3AMaxSpeed;
        params[0].minSpeed = &BG8000_GetInfo()->rail3AMinSpeed;
        params[0].accel = &BG8000_GetInfo()->rail3AAccel;
        params[0].pushAccel = &BG8000_GetInfo()->rail3APushAccel;
        params[0].pushSpeed = &BG8000_GetInfo()->rail3APushSpeed;
        params[0].decel = &BG8000_GetInfo()->rail3ADecel;
        params[1].maxSpeed = &BG8000_GetInfo()->rail3BMaxSpeed;
        params[1].minSpeed = &BG8000_GetInfo()->rail3BMinSpeed;
        params[1].accel = &BG8000_GetInfo()->rail3BAccel;
        params[1].pushAccel = &BG8000_GetInfo()->rail3BPushAccel;
        params[1].pushSpeed = &BG8000_GetInfo()->rail3BPushSpeed;
        params[1].decel = &BG8000_GetInfo()->rail3BDecel;
        break;
    }

    for (i = 0; i < 2; i++) {
        HSD_JObj* endnull;
        HSD_JObj* modelnull;
        HSD_JObj* dispmodelnull;
        char* p;

        GrindRail_jointName[0] = 0;
        strcat(GrindRail_jointName, String___GRIND);
        strcat(GrindRail_jointName, String__ED_MODEL);
        strcat(GrindRail_jointName, letter);
        strcat(GrindRail_jointName, String__A);
        p = GrindRail_jointName + strlen(GrindRail_jointName);
        addDigit(&p[-1], i);
        endnull = FL_JObj_FindJoint(fl, GrindRail_jointName);
        if (endnull == 0) {
            __assert(String__a2d_grindrail_cpp, 0x2C6, String__endnull);
        }
        GrindRail_jointName[0] = 0;
        strcat(GrindRail_jointName, String___GRIND);
        strcat(GrindRail_jointName, String___MODEL);
        strcat(GrindRail_jointName, letter);
        strcat(GrindRail_jointName, String__A);
        p = GrindRail_jointName + strlen(GrindRail_jointName);
        addDigit(&p[-1], i);
        modelnull = FL_JObj_FindJoint(fl, GrindRail_jointName);
        if (modelnull == 0) {
            __assert(String__a2d_grindrail_cpp, 0x2CB, String__modelnull);
        }
        GrindRail_jointName[0] = 0;
        strcat(GrindRail_jointName, String__LIGHT);
        strcat(GrindRail_jointName, letter);
        strcat(GrindRail_jointName, String__A__1);
        p = GrindRail_jointName + strlen(GrindRail_jointName);
        addDigit(&p[-2], i);
        dispmodelnull = FL_JObj_FindJoint(fl, GrindRail_jointName);
        if (dispmodelnull == 0) {
            __assert(String__a2d_grindrail_cpp, 0x2D0, String__dispmodelnull);
        }
        for (j = 0; j < 4; j++) {
            GrindRail_jointName[0] = 0;
            strcat(GrindRail_jointName, String___GRIND);
            strcat(GrindRail_jointName, String___NULL);
            strcat(GrindRail_jointName, letter);
            strcat(GrindRail_jointName, String__A);
            strcat(GrindRail_jointName, String__A);
            p = GrindRail_jointName + strlen(GrindRail_jointName);
            addDigit(&p[-2], i);
            addDigit(&p[-1], j);
            objnull[j] = FL_JObj_FindJoint(fl, GrindRail_jointName);
            if (objnull[j] == 0) {
                __assert(String__a2d_grindrail_cpp, 0x2D6, String__objnull_j);
            }
        }
        elems[i] = kar::auto_ptr<GrindElem>((new GrindElem(this->kind, i, params[i], endnull, dispmodelnull, modelnull, jp)));
    }
    prev_elem = -1;
    repeat = 0;
    FL_JObj_SetAllAObjOnceRangeByFlags(dispModel_, 0xFFFF, 0.0f, 16.0f);
    FL_JObj_SetAllAObjRateByFlags(dispModel_, 0xFFFF, 1.0f);
    FL_JObj_ReqAllAObjByFlags(dispModel_, 0xFFFF, 0.0f);
    Close();
    ResetParts(this);
}
static inline char* getName(char** p)
{
    char* n = p[-1];
    if (n != NULL) {
        return n;
    }
    return var_grindRailNoName;
}

/* which of the two rail elements the rider is put on: a weighted coin, forced to 1 at every third pick equal to the one
 * before (a different pick does not clear the count). The last if gives 1 on both arms; the original has that dead
 * compare. */
static inline s32 pickSide(GrindRail* g)
{
    s32 result;
    f32 pct;
    switch (g->kind) {
    case 0:
        pct = BG8000_GetInfo()->rail1ARate;
        break;
    case 1:
        pct = BG8000_GetInfo()->rail2ARate;
        break;
    case 2:
        pct = BG8000_GetInfo()->rail3ARate;
        break;
    default:
        __assert(String__a2d_grindrail_cpp, 0x2F2, a2d_grindrail_assert_zero);
        break;
    }
    pct *= 0.01f;
    if (pct > HSD_Randf()) { result = 0; } else { result = 1; }
    if (result == g->prev_elem) {
        g->repeat++;
        if (g->repeat >= 3) {
            if (result == 0) { result = 1; } else { result = 1; }
            g->repeat = 0;
        }
    }
    return result;
}

void GrindRail::OnGroundHit(GroundQuery* r)
{
    KirbyHandle* kif = r->kirby;
    char* partName;
    s32 result;
    u8 noAnim;
    if (kif == NULL) {
        return;
    }
    if (kif->GetGroundDist() > 1.0f) {
        return;
    }
    if (kif->GetStateKind() == 0xE) {
        return;
    }
    if (state != 1 && state != 2) {
        return;
    }
    partName = getName(r->part->ref->src);
    if (strcmp(name, partName) != 0) {
        return;
    }
    if (state == 1) {
        result = pickSide(this);
        noAnim = 0;
        prev_elem = elem;
        elem = result;
    } else {
        noAnim = 1;
    }
    if (attach(elems[elem].get(), kif, noAnim)) {
        StartRide();
    }
}
/* closes the rail (__ct__9GrindRailFlP7FL_JObj, the ctor; Reset__18GrindRailContainerFv when the rails reset): state 0, no last element, a random wait
 * (BG8000 railAvgWait) before it opens, its joint hidden and stopped, CpuObstacleHandle_Disable on its cpuObstacle handle (its closing call) */
void GrindRail::Close()
{
    f32 r;
    state = 0;
    elem = -1;

    timer = (u32)(BG8000_GetInfo()->railAvgWait * HSD_Randf()) + 1;
    HSD_JObjSetFlagsAll(startModel_, 0x10);
    FL_JObj_SetAllAObjRateByFlags(startModel_, 0xFFFF, 0.0f);
    CpuObstacleHandle_Disable(&cpuObstacle.item);
}

void GrindRail::StartRide()
{
    state = 2;
    CpuObstacleHandle_Enable(&cpuObstacle.item);
}

/* a random count around the middle of max and min, their difference to each side */
static inline u16 randBetween(u16 max, u16 min, u16 n)
{
    return FL_RandSpread((max + min) >> 1, max - min, n);
}

void GrindRail::Update()
{
    switch (state) {
    case 0: {
        if (timer != 0) {
            timer -= 1;
            return;
        }
        {
        s32 n = 0;
        BG8000* g = BG8000_instance;
        f32 t;
        if (g->grind.railA.state != 0)
            n = 1;
        if (g->grind.railB.state != 0)
            n += 1;
        if (g->grind.railC.state != 0)
            n += 1;
        if ((u32) n < (u32) BG8000_GetInfo()->railMaxCount) {
            state = 1;
            elem = -1;
            HSD_JObjClearFlagsAll(startModel_, 0x10);
            FL_JObj_SetAllAObjRateByFlags(startModel_, 0xFFFF, 1.0f);
            FL_JObj_ReqAllAObjByFlags(startModel_, 0xFFFF, 0.0f);
            FL_JObj_SetAllAObjOnceRangeByFlags(dispModel_, 0xFFFF, 17.0f,
                        48.0f);
            FL_JObj_SetAllAObjRateByFlags(dispModel_, 0xFFFF, 1.0f);
            FL_JObj_ReqAllAObjByFlags(dispModel_, 0xFFFF, 17.0f);
            timer = randBetween(BG8000_GetInfo()->railOpenMaxTime, BG8000_GetInfo()->railOpenMinTime, 4);
            CpuObstacleHandle_Enable(&cpuObstacle.item);
            return;
        }
        state = 0;
        elem = -1;
        t = BG8000_GetInfo()->railAvgWait * HSD_Randf();
        timer = (u32) t + 1;
        HSD_JObjSetFlagsAll(startModel_, 0x10);
        FL_JObj_SetAllAObjRateByFlags(startModel_, 0xFFFF, 0.0f);
        CpuObstacleHandle_Disable(&cpuObstacle.item);
        return;
        }
    }
    case 1: {
        f32 t;
        if (timer != 0) {
            timer -= 1;
            return;
        }
        state = 0;
        elem = -1;
        t = BG8000_GetInfo()->railAvgWait * HSD_Randf();
        timer = (u32) t + 1;
        HSD_JObjSetFlagsAll(startModel_, 0x10);
        FL_JObj_SetAllAObjRateByFlags(startModel_, 0xFFFF, 0.0f);
        CpuObstacleHandle_Disable(&cpuObstacle.item);
        FL_JObj_SetAllAObjOnceRangeByFlags(dispModel_, 0xFFFF, 49.0f,
                    64.0f);
        FL_JObj_SetAllAObjRateByFlags(dispModel_, 0xFFFF, 1.0f);
        FL_JObj_ReqAllAObjByFlags(dispModel_, 0xFFFF, 49.0f);
        return;
    }
    case 2: {
        u8 any = 0;
        u32 i;
        for (i = 0; i < 2U; i++) {
            any |= GrindElem_Update(elems[i].get());
        }
        if (any == 0) {
            state = 3;
            timer = 0x1E;
            HSD_JObjSetFlagsAll(startModel_, 0x10);
            FL_JObj_SetAllAObjRateByFlags(startModel_, 0xFFFF, 0.0f);
            FL_JObj_SetAllAObjOnceRangeByFlags(dispModel_, 0xFFFF, 49.0f,
                        64.0f);
            FL_JObj_SetAllAObjRateByFlags(dispModel_, 0xFFFF, 1.0f);
            FL_JObj_ReqAllAObjByFlags(dispModel_, 0xFFFF, 49.0f);
            CpuObstacleHandle_Disable(&cpuObstacle.item);
        }
        return;
    }
    case 3: {
        GrindElem* e;
        if (timer != 0) {
            timer -= 1;
            return;
        }
        state = 4;
        timer = 0x3C;
        e = elems[elem].get();
        HSD_JObjClearFlagsAll(e->model, 0x10);
        FL_JObj_SetAllAObjOnceRangeByFlags(e->model, 0xFFFF, 31.0f,
                    60.0f);
        FL_JObj_SetAllAObjRateByFlags(e->model, 0xFFFF, 1.0f);
        FL_JObj_ReqAllAObjByFlags(e->model, 0xFFFF, 31.0f);
        CpuObstacleHandle_Disable(&cpuObstacle.item);
        return;
    }
    case 4: {
        GrindElem* e;
        GrindElem* e2;
        if (timer != 0) {
            timer -= 1;
            return;
        }
        state = 5;
        timer = 0x50;
        e = elems[elem].get();
        HSD_JObjSetFlagsAll(e->jobj, 0x10);
        FL_JObj_SetAllAObjRateByFlags(e->jobj, 0xFFFF, 0.0f);
        e2 = elems[elem].get();
        FL_JObj_SetAllAObjOnceRangeByFlags(e2->dispModel, 0xFFFF, 49.0f,
                    64.0f);
        FL_JObj_SetAllAObjRateByFlags(e2->dispModel, 0xFFFF, 1.0f);
        FL_JObj_ReqAllAObjByFlags(e2->dispModel, 0xFFFF, 49.0f);
        CpuObstacleHandle_Disable(&cpuObstacle.item);
        return;
    }
    case 5: {
        f32 t;
        if (timer != 0) {
            timer -= 1;
            return;
        }
        state = 0;
        elem = -1;
        t = BG8000_GetInfo()->railAvgWait * HSD_Randf();
        timer = (u32) t + 1;
        HSD_JObjSetFlagsAll(startModel_, 0x10);
        FL_JObj_SetAllAObjRateByFlags(startModel_, 0xFFFF, 0.0f);
        CpuObstacleHandle_Disable(&cpuObstacle.item);
        break;
    }
    }
}

/* RTTI records, class names, base lists and virtual tables of the classes this file is the first to use. */
namespace a2d_grindrail_tail_data {
extern "C" {
char a2d_grindrail_assert_zero[2] = "0";
char String___GRIND[7] = "*GRIND";
char String__LIGHT[7] = "LIGHT_";
char var_grindRailAnySuffix[3] = "_*";
char String__A[2] = "A";
char String__A__1[3] = "A*";
char String___MODEL[8] = "_MODEL_";
char String___NULL[7] = "_NULL_";
char String__B[2] = "B";
char String__C[2] = "C";
char String__endnull[8] = "endnull";
char var_grindRailNoName[4] = { 0 };
}
}
