/* the KirbyNormal state: the star on the ground, charging and dashing (its class: game/a2d_kirby.h) */
#include "game/a2d_rumbleinfo.h"
#include "types.h"
#include "game/sfxid.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_kirby.h"
#include "game/colldobjdesc.h"
#include "game/a2d_effector.h"
#include "game/a2d_effectlists.h"
#include "msl/trig_inline.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_gamesession.h"
#include "sysdolphin/baselib/aobj.h"
#include "dolphin/mtx.h"
#include "game/fl_jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_effect.h"
#include "msl/string.h"
#include "game/a2d_base.h"
#include "msl/math.h"
#include "game/a2d_unit.h"
#include "game/a2d_kirbystate_inl.h"

inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
inline ItemMgr* GetItemMgr() { return dynamic_cast<ItemMgr*>(Singleton<ItemMgr>::instance); }
inline ItemMgr::Item* FirstItem() { return dynamic_cast<ItemMgr::Item*>(ObjCollect<ItemMgr::Item>::head); }

extern "C" {
/* KirbyNormal's animation table (KirbyWork::anims, set by the ctor): name, length in frames, blend */
KirbyAnimEntry KirbyNormal_AnimTable[17] = {
    {"AC_RUN_LOOP", 0x0, 8},
    {"AC_RUN_LOOP", 0x50, 8},
    {"AC_RUN_R", 0x14, 8},
    {"AC_RUN_L", 0x14, 8},
    {"AC_RUN_R_END", 0x50, 8},
    {"AC_RUN_L_END", 0x50, 8},
    {"AC_PUSH_START", 0x4, 4},
    {"AC_PUSH", 0x12, 4},
    {"AC_RUN_PUSH_R", 0x14, 4},
    {"AC_RUN_PUSH_L", 0x14, 4},
    {"AC_RUN_PUSH_R_END", 0x12, 4},
    {"AC_RUN_PUSH_L_END", 0x12, 4},
    {"AC_DUSH_1", 0x8, 0},
    {"AC_DUSH_2", 0x19, 0},
    {"AC_DUSH_3", 0x34, 0},
    {"AC_JUMP_START", 0x11, 1},
    {"AC_JUMP_END", 0x9, 1},
};
}
extern "C" KirbyAnimEntry KirbyNormal_AnimTable[17];

KirbyNormal::KirbyNormal(KirbyWork* work) : KirbyOperate(work)
{
    this->work->anims = KirbyNormal_AnimTable;
    if (this->work->pushing) {
        void* info = dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance);
        this->work->rumble.play(RumbleInfo_GetByName(info, "\x83\x76\x83\x62\x83\x56\x83\x85" /* push */), 1);
        this->work->rumble.setScale(0.0f);
    }
}

/* a tuning curve at a speed or an angle */
static inline f32 speedCurve(KirbyHermitCurve* curve, f32 handicap, f32 boost, F32Value speed) { return KirbyHermitCurve_EvalKmh(curve, speed, handicap, boost); }
static inline f32 angleCurve(KirbyHermitCurve* curve, f32 handicap, f32 boost, F32Value turn) { return KirbyHermitCurve_EvalDeg(curve, turn, handicap, boost); }
static inline f32 chargeSpeed(KirbyHermitCurve* curve, f32 handicap, f32 boost, const F32Value& turn) { return KirbyHermitCurve_EvalDeg(curve, turn, handicap, boost); }
/* the two curves of the acceleration; how deep the calls stand decides the order of CalcAccel's stack slots */
static inline f32 evalAngle(KirbyHermitCurve* curve, const F32Value& turn, f32 handicap, f32 boost) { return KirbyHermitCurve_EvalDeg(curve, turn, handicap, boost); }
static inline f32 evalAngle2(KirbyHermitCurve* curve, const F32Value& turn, f32 handicap, f32 boost) { return evalAngle(curve, turn, handicap, boost); }
static inline f32 evalAngle3(KirbyHermitCurve* curve, const F32Value& turn, f32 handicap, f32 boost) { return evalAngle2(curve, turn, handicap, boost); }
static inline f32 accelCurve(KirbyHermitCurve* curve, f32 handicap, f32 boost, F32Value turn) { return evalAngle3(curve, turn, handicap, boost); }
static inline f32 evalRate(KirbyHermitCurve* curve, const F32Value& rate, f32 handicap, f32 boost) { return fn_KirbyHermitCurve_EvalDegPerSec(curve, rate, handicap, boost); }
static inline f32 evalRate2(KirbyHermitCurve* curve, const F32Value& rate, f32 handicap, f32 boost) { return evalRate(curve, rate, handicap, boost); }
static inline f32 rateCurve(KirbyHermitCurve* curve, f32 handicap, f32 boost, F32ValueCopy rate) { return evalRate2(curve, rate, handicap, boost); }

/* the tuning values of pushing, dashing and the blast (KirbyPerform) */
static inline f32 pushRepeatTime(KirbyPerform* kp, f32 handicap, f32 boost) { return blendTriple(kp->pushRepeatTime, handicap, boost); }
static inline f32 dashAddSpeed(KirbyPerform* kp, f32 handicap, f32 boost, F32Value charge) { return KirbyHermitCurve_EvalPercent(kp->dashAddSpeed, charge, handicap, boost); }
static inline f32 dashAddSpeedFix(KirbyPerform* kp, f32 handicap, f32 boost, const F32Value& speed) { return KirbyHermitCurve_EvalKmh(kp->dashAddSpeedFix, speed, handicap, boost); }
static inline f32 dashFactor(KirbyPerform* kp, f32 handicap, const f32& boost, const F32Value& turn) { return KirbyHermitCurve_EvalDeg(kp->dashFactor, turn, handicap, boost); }
static inline f32 dashAngleFix(KirbyPerform* kp, f32 handicap, const f32& boost, F32Value turn) { return KirbyHermitCurve_EvalDeg(kp->dashAngleFix, turn, handicap, boost); }
static inline f32 spreadTime(KirbyPerform* kp, const f32& handicap, f32 boost) { return blend(kp->blast.spreadTime, handicap, boost); }
static inline F32ValueOut blowForce(KirbyPerformBlast* blast, f32 handicap, f32 boost, f32 rate) { return KirbyPerformBlast_CalcForce(blast, handicap, boost, rate); }

/* how far the star leans at a speed */
static inline f32 starTilt(F32ValueOut speed)
{
    KirbyPerform* kp = Kirby_GetParam();
    HermitCurve curve;
    f32 unit = unitKmPerHour();
    curve.key = kp->starTilt.key;
    curve.n = 5;
    return curve.Eval(speed.v / unit);
}

static inline RumbleInfo* getRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }
static inline LinearCurve rumble(const char* name) { return RumbleInfo_GetByName(getRumbleInfo(), name); }

void KirbyNormal::Update(u8 push, F32Value speed, bool move, f32 x)
{
    F32Value ang;

    KirbyWork_Update(work);
    if (work->hit_stop != 0) {
        return;
    }
    Vec dir = work->vel;
    dir.y = 0.0f;
    f32 mag = PSVECMag(&dir);
    if (mag != 0.0f) {
        PSVECNormalize(&dir, &dir);
    }
    if (move) {
        ang = PSVECMag(&dir) != 0.0f ? UnitScalar(angleOf(PSVECDotProduct(&work->dir, &dir))) : UnitScalar(0.0f);
    } else {
        ang = UnitDeg(90.0f);
    }
    const Vec& side = Vec(cross(dir, work->dir));
    if (side.y > 0.0f) {
        ang = F32ValueOut(-ang.v);
    }
    if (!work->pushing) {
        if (push) {
            work->pushing = 1;
            if ((f32)work->prev_push_frame < pushRepeatTime(Kirby_GetParam(), handicap(work), boost(work))) {
                f32 r = inKmPerHour(UnitKmPerHour(pushRepeatTime(Kirby_GetParam(), handicap(work), boost(work)))) / inKmPerHour(UnitMPerFrame(mag));
                if (r < 1.0f) {
                    PSVECScale(&work->vel, &work->vel, 1.0f - r);
                }
            }
            work->prev_push_frame = work->push_frame;
            work->push_frame = 0;
            work->rumble.play(rumble("\x83\x76\x83\x62\x83\x56\x83\x85" /* push */), 1);
        }
    } else if (!push) {
        work->dash_charge.v = work->charge.v;
        work->pushing = 0;
        work->can_charge = 0;
        work->dash_frame = 0;
        Vec d2(work->vel.x, 0.0f, work->vel.y);
        work->dash_factor = dashAddSpeedFix(Kirby_GetParam(), handicap(work), boost(work), UnitMPerFrame(PSVECMag(&d2)));
        if (PSVECMag(&d2) > 0.0f) {
            f32 a;
            f32 dp = PSVECDotProduct(&work->dir, &dir);
            if (dp >= 1.0f) {
                a = 0.0f;
            } else if (dp <= -1.0f) {
                a = 3.1415927f;
            } else {
                a = acos(dp);
            }
            work->dash_factor *= dashFactor(Kirby_GetParam(), work->owner->GetHandicap(), work->owner->GetBoost(), UnitScalar(a));
        }
        KirbySound_PlayDash(&work->sound, work->dash_charge);
        work->rumble.play(rumble("\x83\x5F\x83\x62\x83\x56\x83\x85" /* dash */), 0);
        f32 dash = work->dash_charge.v;
        work->rumble.setScale(inScalar(dash));
    }
    if (push && work->can_charge) {
        f32 ratio = inPercent(work->charge);
        work->charge += F32ValueOut(mulU(UnitPercentPerSec(chargeSpeed(Kirby_GetParam()->chargeSpeed, handicap(work), boost(work), ang)).v, UnitFrame(1.0f))) * GetChargeSpeedScale();
        work->charge.v = min(work->charge, UnitPercent(100.0f)).v;
        if (ratio < 100.0f) {
            if (inPercent(work->charge) == 100.0f) {
                work->attack_rumble.play(rumble("\x8D\xC5\x91\xE5\x83\x60\x83\x83\x81\x5B\x83\x57" /* max charge */), 0);
                work->attack_rumble.setScale(1.0f);
                KirbySound_PlayFullCharge(&work->sound);
                work->max_charge_frame = 0;
            }
        }
    } else {
        work->charge -= UnitPercent(100.0f / (f32)GetDashTime());
        work->charge.v = max(work->charge, UnitPercent(0.0f)).v;
        if (work->charge == F32ValueOut(0.0f)) {
            work->can_charge = 1;
        }
    }
    KirbySound_UpdateCharge(&work->sound, work->pushing, work->charge);
    if (work->pushing) {
        f32 charge = work->charge.v;
        work->rumble.setScale(inScalar(charge));
    }
    Vec mv(0.0f, 0.0f, 0.0f);
    if (move) {
        mv = work->vel - work->carry_vel;
        work->vel = CalcVelocity(mv, speed, ang, x) + work->carry_vel + work->blow_vel;
        PSVECAdd(&work->pos, &work->vel, &work->pos);
    } else {
        work->vel = Vec(0.0f, 0.0f, 0.0f);
    }
    if (work->airborne && work->owner->GetGroundHit()) {
        work->airborne = 0;
        work->air_frame = 0;
    }
    if (work->land_frame == 2) {
        work->attack_rumble.play(rumble("\x92\x85\x92\x6E" /* landing */), 0);
    }
    work->turn_speed.v = CalcTurnSpeed(mv, ang, x).v;
    rotate(&work->dir, Vec(0.0f, -1.0f, 0.0f), inScalar(mulU(work->turn_speed.v, UnitFrame(1.0f))));
    work->dir.y = 0.0f;
    PSVECNormalize(&work->dir, &work->dir);
    ApplyBlast();
    work->blow_vel = Vec(0.0f, 0.0f, 0.0f);
}

Vec KirbyNormal::CalcVelocity(const Vec& vel, F32Value speed, F32Value turn, f32 x) const
{
    Vec r;
    r = vel + CalcDriveForce(vel, speed, turn);
    r = ApplyTurnFix(r, turn);
    r = ApplySpeedLimit(r);
    return r;
}

Vec KirbyNormal::CalcDriveForce(const Vec& vel, F32Value speed, F32Value turn) const
{
    Vec n = cross(cross(Vec(0.0f, 1.0f, 0.0f), work->dir), work->ground_normal);
    PSVECNormalize(&n, &n);
    f32 accel = mul(CalcAccel(vel, speed, turn), UnitFrame(1.0f));
    Vec v = Vec(work->dir) * inMPerFrame(accel);
    v -= CalcDrag(vel);
    return v;
}

/* The 1.0f that CalcAccel__11KirbyNormalCFRC3Vec8F32Value8F32Value lerps towards and the ObjCollect<KirbyHandle> /
 * KirbyHandle RTTI records (ApplyBlast__11KirbyNormalFv passes them to __dynamic_cast) */
extern "C" {
f32 CONST_VALUE_1 = 1.0f;
}

template <> F32ValueResult FL_Abs<MPerFrame>(F32Value in);

F32ValueOut KirbyNormal::CalcAccel(const Vec& vel, F32Value speed, F32Value turn) const
{
    bool low = work->pushing && work->ground_dist < 0.2f;
    KirbyPerformBasic* basic = &Kirby_GetParam()->basic[low];
    f32 accel = get(UnitMPerSecSq(accelCurve(basic->accel, handicap(work), boost(work), FL_Abs<DegreeUnit>(turn)))) * rateCurve(basic->accelTurnFactor, handicap(work), boost(work), FL_Abs<MPerFrame>(work->turn_speed));
    u32 frames = blend(basic->wallDecelTime, work->owner->GetHandicapClamped(), boost(work));
    if (work->wall_frame <= frames) {
        accel *= FL_Lerp(work->wall_accel_fix, CONST_VALUE_1, (f32)work->wall_frame / (f32)frames);
    }
    accel *= GetAccelScale();
    accel += GetExtraAccel();
    if (accel < get(F32ValueOut(0.0f))) {
        accel = UnitMPerSecSq(0.0f).v;
    }
    if (!work->pushing) {
        if (work->dash_frame < GetDashTime()) {
            accel += F32ValueOut(mulDiv(get(UnitKmPerHour(dashAddSpeed(Kirby_GetParam(), handicap(work), boost(work), work->charge)) * work->dash_factor), GetDashAccelScale(), get(UnitFrame(1.0f))));
            accel += GetExtraDashAccel();
        }
        accel += speed;
    }
    return F32ValueOut(accel);
}

Vec KirbyNormal::CalcDrag(const Vec& vel) const
{
    bool low = work->pushing && work->ground_dist < 0.2f;
    KirbyPerformBasic* basic = &Kirby_GetParam()->basic[low];
    Vec side = cross(Vec(0.0f, 1.0f, 0.0f), work->dir);
    UnitMPerFrame forwardSpeed(PSVECDotProduct(&work->dir, &vel));
    UnitMPerFrame sideSpeed(PSVECDotProduct(&side, &vel));
    f32 sideDrag = get(UnitMPerSecSq(speedCurve(basic->dragSide, handicap(work), boost(work), FL_Abs<KmPerHourUnit>(sideSpeed)))) * (atLeast(sideSpeed.v, F32ValueOut(0.0f)) ? 1.0f : -1.0f);
    f32 drag = get(UnitMPerSecSq(speedCurve(basic->dragForward, handicap(work), boost(work), FL_Abs<KmPerHourUnit>(forwardSpeed)))) * (atLeast(forwardSpeed.v, F32ValueOut(0.0f)) ? 1.0f : -1.0f);
    f32 rate = work->ground_drag[low];
    Vec res(0.0f, 0.0f, 0.0f);
    sideDrag *= rate;
    drag *= rate;
    drag *= UnitFrame(1.0f);
    res += Vec(work->dir) * inMPerFrame(drag);
    drag = sideDrag;
    drag *= UnitFrame(1.0f);
    res += side * inMPerFrame(drag);
    KirbySound_UpdateEngine(&work->sound, forwardSpeed, SFX_a2d_runnoize);
    KirbySound_UpdateSkid(&work->sound, sideSpeed, low);
    return res;
}

Vec KirbyNormal::ApplyTurnFix(const Vec& vel, F32Value turn) const
{
    bool low = work->pushing && work->ground_dist < 0.2f;
    KirbyPerformBasic* basic = &Kirby_GetParam()->basic[low];
    Vec res = vel;
    if (work->dash_frame == 0) {
        f32 fix = dashAngleFix(Kirby_GetParam(), work->owner->GetHandicapClamped(), work->owner->GetBoost(), FL_Abs<DegreeUnit>(turn));
        fix *= unitPercent();
        f32 unit = unitScalar();
        f32 angle = turn.v;
        rotate(&res, Vec(0.0f, -1.0f, 0.0f), inScalar(angle) * value(fix / unit));
    }
    f32 fix = angleCurve(basic->turnFix, work->owner->GetHandicap(), work->owner->GetBoost(), FL_Abs<DegreeUnit>(turn));
    f32 angle = turn.v;
    rotate(&res, Vec(0.0f, -1.0f, 0.0f), inScalar(angle) * value(fix));
    return res;
}

Vec KirbyNormal::ApplySpeedLimit(const Vec& vel) const
{
    bool low = work->pushing && work->ground_dist < 0.2f;
    KirbyPerformBasic* basic = &Kirby_GetParam()->basic[low];
    UnitMPerFrame speed(PSVECMag(&vel));
    Vec res(vel);
    UnitKmPerHour limit(blend(basic->speedLimit, handicap(work), boost(work)));
    speed.v = min(speed, limit).v;
    if (speed != F32ValueOut(0.0f)) {
        PSVECNormalize(&res, &res);
        PSVECScale(&res, &res, inMPerFrame(speed.v));
    }
    return res;
}

KirbyScalar KirbyNormal::CalcTurnSpeed(const Vec& vel, F32Value turn, f32 x) const
{
    bool low = work->pushing && work->ground_dist < 0.2f;
    KirbyPerformBasic* basic = &Kirby_GetParam()->basic[low];
    f32 speed = UnitDegPerSec(speedCurve(basic->turnSpeed, handicap(work), boost(work), UnitMPerFrame(PSVECMag(&vel)))).v;
    speed *= x * angleCurve(basic->turnFactor, handicap(work), boost(work), FL_Abs<DegreeUnit>(turn));
    u32 frames = blend(basic->wallAngleFixTime, handicap(work), boost(work));
    if (work->wall_frame <= frames) {
        speed += UnitPerFrame(work->wall_angle_fix / frames);
    }
    return KirbyScalar(F32ValueOut(speed));
}

void KirbyNormal::ApplyBlast()
{
    KirbyPerformBlast* blast = &Kirby_GetParam()->blast;
    if ((f32)work->push_frame <= inFrames(UnitFrame(blend(blast->spreadTime, work->owner->GetHandicapClamped(), value(work->owner->GetBoost()))))) {
        for (KirbyHandle* kirby = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); kirby != NULL; kirby = kirby->nextT()) {
            if (kirby == work->owner) {
                continue;
            }
            Vec dir = kirby->GetPos() - work->owner->GetPos();
            UnitM dist(PSVECMag(&dir));
            F32Value radius;
            radius = FL_LerpValue(UnitM(0.0f),
                                     UnitM(inM(UnitM(blend(blast->radius, work->owner->GetHandicapClamped(), value(work->owner->GetBoost())))) * GetBlastRadiusScale()),
                                     (f32)work->push_frame / inFrames(UnitFrame(blend(blast->spreadTime, work->owner->GetHandicapClamped(), value(work->owner->GetBoost())))));
            if (!lessThan(dist.v, radius)) {
                continue;
            }
            PSVECScale(&dir, &dir, 1.0f / inM(dist));
            f32 fix = angleCurve(blast->blowAccelFix, work->owner->GetHandicapClamped(), boost(work), UnitScalar(angleOf(dot(work->dir, Vec(dir.x, 0.0f, dir.z)))));
            f32 fx = inScalar(UnitPercent(fix).v);
            f32 rate = inM(radius) / inM(UnitM(blend(blast->radius, work->owner->GetHandicapClamped(), value(work->owner->GetBoost()))));
            f32 knock = value(GetKnockScale());
            f32 force = blowForce(blast, work->owner->GetHandicapClamped(), boost(work), rate).v * get(UnitFrame(1.0f));
            Vec blow = dir * inMPerFrame(force) * fx * knock;
            kirby->SetBlowVel(blow);
        }
    }
}

extern "C" {
extern f32 KirbyHermitCurve_EvalScalar(KirbyHermitCurve* curve, f32 farg0, f32 farg1, f32 farg2);

F32ValueOut KirbyPerformBlast_CalcForce(KirbyPerformBlast* blast, f32 a, f32 b, f32 c)
{
    f32 v = KirbyHermitCurve_EvalScalar(blast->blowForce, c, a, b);
    return v * unitMPerSecSq();
}
} /* extern "C" */

void KirbyNormal::UpdateModel(u8 a, f32 x)
{
    UpdateStarTilt(a, x);
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    UpdateModelTransform();
    UpdateBlastAnim();
    UpdateChargeAnim();
    UpdateDashAnim();
    HSD_JObjModifyFlagsAll(FL_JObj_FindJoint(work->model.get(), 0), 8, 8);
    work->model->anim();
    UpdateLandEffect();
    if (work->land_frame == 2) {
        restartEffect(&work->var_oneshot_effect, 0x77, 2, 0, &work->pos);
    }
}

void KirbyNormal::UpdateJointAnim()
{
    u32 idx;
    f32 frame = 0.0f;

    KirbyWork_SetFaceAnimFrame(work, 0);
    KirbyWork_SetColorAnimFrame(work, 0);
    if (work->airborne) {
        idx = 15;
        if ((f32)work->air_frame < (f32)work->anims[15].len) {
            KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, (f32)work->air_frame);
            FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 0.0f);
        } else {
            idx = 1;
            FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
        }
    } else if (!work->airborne && work->land_frame < work->anims[16].len) {
        idx = 16;
    } else if (work->pushing) {
        if (work->push_frame < work->anims[6].len) {
            idx = 6;
        } else if (work->turn_speed > F32ValueOut(2.0f)) {
            idx = 10;
        } else if (work->turn_speed < F32ValueOut(-2.0f)) {
            idx = 11;
        } else {
            idx = 7;
        }
    } else if (inPercent(work->dash_charge) < 50.0f && work->dash_frame < work->anims[12].len) {
        idx = 12;
        KirbyWork_SetFaceAnimFrame(work, 4);
        KirbyWork_SetColorAnimFrame(work, 5);
    } else if (50.0f <= inPercent(work->dash_charge) && inPercent(work->dash_charge) < 100.0f && work->dash_frame < work->anims[13].len) {
        idx = 13;
        KirbyWork_SetFaceAnimFrame(work, 4);
        KirbyWork_SetColorAnimFrame(work, 5);
    } else if (100.0f == inPercent(work->dash_charge) && work->dash_frame < work->anims[14].len) {
        idx = 14;
        KirbyWork_SetFaceAnimFrame(work, 4);
        KirbyWork_SetColorAnimFrame(work, 5);
    } else if (work->state_frame < work->anims[0].len) {
        idx = 0;
    } else if (inPerFrame(work->turn_speed) > 0.02f) {
        idx = 4;
    } else if (inPerFrame(work->turn_speed) > 0.01f) {
        idx = 2;
        frame = (inPerFrame(work->turn_speed) - 0.03f) / 0.01f;
    } else if (inPerFrame(work->turn_speed) < -0.02f) {
        idx = 5;
    } else if (inPerFrame(work->turn_speed) < -0.01f) {
        idx = 3;
        frame = (-inPerFrame(work->turn_speed) - 0.03f) / 0.01f;
    } else {
        idx = 1;
    }
    if (!work->jointAnim->name || strcmp(work->jointAnim->name, work->anims[idx].name)) {
        KirbyJointAnim_SetAnim(work->jointAnim.get(), work->anims[idx].name, work->anims[idx].blend);
    }
    if (0.0f != frame) {
        KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, 20.0f * frame);
    }
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
    UpdateMaxChargeFlash();
}

void KirbyNormal::UpdateStarTilt(u8 pushing, f32 x)
{
    const Vec3& normal = ref(work->ground_normal);
    Vec side = cross(Vec(0.0f, 1.0f, 0.0f), work->dir);
    f32 tiltX = 3.0f * PSVECDotProduct(&side, &normal);
    if (!pushing) {
        tiltX -= 3.0f * x * GetStarTiltScale() * starTilt(UnitMPerFrame(PSVECMag(&work->vel)));
    }
    f32 tiltZ = 3.0f * PSVECDotProduct(&work->ground_normal, &work->dir);
    tiltX += 2.0f * work->wobble_x;
    tiltZ += 2.0f * work->wobble_z;
    work->star_tilt_x += (tiltX - work->star_tilt_x) * Kirby_GetParam()->starTiltFollow;
    work->star_tilt_z += (tiltZ - work->star_tilt_z) * Kirby_GetParam()->starTiltFollow;
    HSD_JObjSetTranslate(work->starControl, &Vec(work->star_tilt_x, 0.0f, work->star_tilt_z));
}

void KirbyNormal::UpdateModelTransform()
{
    Vec pos = work->pos + Vec(0.0f, 0.25f * (1.0f - work->push_blend), 0.0f);
    if (work->pushing) {
        Vec side = cross(work->dir, Vec(0.0f, 1.0f, 0.0f));
        f32 mag = value(PSVECMag(&work->vel));
        f32 charge = work->charge.v;
        pos += side * KirbyNormal_sin(8.0f * work->travel_dist) * mag * 0.6f * inScalar(charge);
    } else if (work->dash_frame < 30) {
        Vec side = cross(work->dir, Vec(0.0f, 1.0f, 0.0f));
        f32 t = 1.0f - (f32)work->dash_frame / 30.0f;
        pos += Vec(work->dir) * KirbyNormal_sin(60.0f * t) * t * 0.25f;
    }
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    HSD_JObjSetRotationY(work->rotate, GetSpinAngle());
}

extern "C" {

f32 KirbyNormal_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}
} /* extern "C" */

void KirbyNormal::UpdateBlastAnim()
{
    if (work->push_frame <= inFrames(UnitFrame(spreadTime(Kirby_GetParam(), handicapClamped(work), boost(work))))) {
        HSD_ForeachAnim(work->blustAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (8.0f * work->push_frame) / inFrames(UnitFrame(spreadTime(Kirby_GetParam(), handicapClamped(work), boost(work)))));
    } else {
        HSD_ForeachAnim(work->blustAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    }
}

void KirbyNormal::UpdateChargeAnim()
{
    if (work->pushing) {
        if (work->push_frame == 0) {
            restart(work->chargeAnim.get());
            setRate(work->chargeAnim.get(), 0.0);
            if (!work->owner->IsRadioControl()) {
                restartEffect(&work->charge_effect, 0, 2, 0, &work->pos);
            } else {
                restartEffect(&work->charge_effect, 2, 2, 0, &work->pos);
            }
            restart(work->boostChargeAnim.get());
            setRate(work->boostChargeAnim.get(), 0.0);
        } else if (work->max_charge_frame == 0) {
            restart(work->chargeEndAnim.get());
            setRate(work->chargeEndAnim.get(), 1.0);
            HSD_ForeachAnim(work->chargeEndAnim->jobj, 6, 0xFFFF, HSD_AObjClearFlags, 3, AOBJ_LOOP);
        } else if (work->max_charge_frame == 10) {
            restart(work->chargeEndLoopAnim.get());
            setRate(work->chargeEndLoopAnim.get(), 1.0);
            HSD_ForeachAnim(work->chargeEndAnim->jobj, 6, 0xFFFF, HSD_AObjSetFlags, 3, AOBJ_LOOP);
        } else if (inPercent(work->charge) < 100.0f) {
            HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.99f * inPercent(work->charge));
        }
    } else if (work->dash_frame == 0) {
        restart(work->chargeAnim.get());
        setRate(work->chargeAnim.get(), 0.0);
        HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
        EffectHandle_Stop(&work->charge_effect, 1);
    }
}

void KirbyNormal::UpdateDashAnim()
{
    f32 charge = work->dash_charge.v;
    f32 scale = 10.0f * inScalar(charge);
    HSD_JObjSetScale(work->dushNull, &Vec(scale, scale, scale));
    if (work->dash_frame == 0) {
        setRate(work->dushAnim.get(), 1.0);
    } else if (work->dash_frame == 10) {
        setRate(work->dushAnim.get(), 0.0);
        HSD_ForeachAnim(work->dushAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
        restart(work->boostNormalAnim.get());
    }
}

void KirbyNormal::UpdateLandEffect()
{
    f32 zero = 0.0f;
    f32 scale = 2.0f * (work->scale * Kirby_GetParam()->scale);
    Vec pos(work->pos);
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->ob2500.get(), 0), &pos);
    HSD_JObjSetScale(FL_JObj_FindJoint(work->ob2500.get(), 0), &Vec(scale, scale, scale));
    if (work->land_frame >= 2 && work->land_frame < 14 && work->ground_dist != zero) {
        HSD_ForeachAnim(work->ob2500->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, (f32)(work->land_frame - 2));
    } else {
        HSD_ForeachAnim(work->ob2500->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    }
    work->ob2500->anim();
}

void KirbyNormal::UpdateMaxChargeFlash()
{
    if (work->max_charge_frame == 0) {
        flash(work, 0);
    }
    if (!work->pushing || !work->can_charge) {
        stopFlash(work);
    }
}

/* a Kirby state's per-situation value: t[4] is an ItemInfo row (normal, boosting, handicap, handicap +
 * boosting), blended by the owner's boost and handicap */
extern "C" f32 KirbyOperate_BlendItemParam(KirbyOperate* p, f32* param)
{
    f32 s;
    f32 b;
    f32 a;
    s = p->work->owner->GetHandicap();
    a = FL_Lerp(param[2], param[3], p->work->owner->GetBoost());
    b = FL_Lerp(*param, param[1], p->work->owner->GetBoost());
    return FL_Lerp(b, a, s);
}

u32 KirbyNormal::GetKind() { return 0; }

/* the keys of the ascending run at the front of a curve (HermitCurve::GetKeyCount in place) */
static inline s32 countKeys(HermitCurve* s)
{
    s32 i;
    for (i = 1; i < s->n; i++) {
        if (s->key[i].x < s->key[i - 1].x) {
            break;
        }
    }
    return i;
}

static inline f32 getKey2(HermitCurve* s, f32 t)
{
    s32 i = s->FindKey(t);
    if (i < 0) {
        return s->key[0].y;
    }
    if (i >= countKeys(s) - 1) {
        return s->key[countKeys(s) - 1].y;
    }
    return HermitCurveCP_Eval(&s->key[i], &s->key[i + 1], t);
}

/* curve[i] at time *p / den */
static inline f32 getKey(KirbyHermitCurve* curve, const f32* p, f32 den)
{
    HermitCurve s;
    s.key = curve->key;
    s.n = 5;
    return getKey2(&s, *p / den);
}

/* KirbyPerformBlast::blowForce's four curves (KirbyPerformBlast_CalcForce) */
extern "C" f32 KirbyHermitCurve_EvalScalar(KirbyHermitCurve* curve, f32 farg0, f32 farg1, f32 farg2) {
    HermitCurve s1;
    HermitCurve s2;
    HermitCurve s3;
    HermitCurve s4;
    f32 ab;
    f32 cd;
    f32 a;
    f32 b;
    f32 c;
    f32 d;

    s1.key = curve[0].key;
    s1.n = 5;
    a = getKey2(&s1, farg0);
    s2.key = curve[1].key;
    s2.n = 5;
    b = getKey2(&s2, farg0);
    ab = FL_Lerp(a, b, farg2);
    s3.key = curve[2].key;
    s3.n = 5;
    c = getKey2(&s3, farg0);
    s4.key = curve[3].key;
    s4.n = 5;
    d = getKey2(&s4, farg0);
    cd = FL_Lerp(c, d, farg2);
    return FL_Lerp(ab, cd, farg1);
}

f32 KirbyHermitCurve_EvalPercent(KirbyHermitCurve* curve, F32Value t, f32 handicap, f32 boost) {
    f32 ab;
    f32 cd;
    f32 a;
    f32 b;
    f32 c;
    f32 d;

    a = getKey(&curve[0], &t.v, unitPercent());
    b = getKey(&curve[1], &t.v, unitPercent());
    ab = FL_Lerp(a, b, boost);
    c = getKey(&curve[2], &t.v, unitPercent());
    d = getKey(&curve[3], &t.v, unitPercent());
    cd = FL_Lerp(c, d, boost);
    return FL_Lerp(ab, cd, handicap);
}

f32 KirbyHermitCurve_EvalKmh(KirbyHermitCurve* curve, F32Value t, f32 handicap, f32 boost) {
    f32 ab;
    f32 cd;
    f32 a;
    f32 b;
    f32 c;
    f32 d;

    a = getKey(&curve[0], &t.v, unitKmPerHour());
    b = getKey(&curve[1], &t.v, unitKmPerHour());
    ab = FL_Lerp(a, b, boost);
    c = getKey(&curve[2], &t.v, unitKmPerHour());
    d = getKey(&curve[3], &t.v, unitKmPerHour());
    cd = FL_Lerp(c, d, boost);
    return FL_Lerp(ab, cd, handicap);
}

f32 KirbyHermitCurve_EvalDeg(KirbyHermitCurve* curve, F32Value t, f32 handicap, f32 boost) {
    f32 ab;
    f32 cd;
    f32 a;
    f32 b;
    f32 c;
    f32 d;

    a = getKey(&curve[0], &t.v, unitDeg());
    b = getKey(&curve[1], &t.v, unitDeg());
    ab = FL_Lerp(a, b, boost);
    c = getKey(&curve[2], &t.v, unitDeg());
    d = getKey(&curve[3], &t.v, unitDeg());
    cd = FL_Lerp(c, d, boost);
    return FL_Lerp(ab, cd, handicap);
}

F32ValueOut FL_LerpValue(const F32Value& a, const F32Value& b, f32 t)
{
    return b * t + a * (1.0f - t);
}

/* the absolute values stand between the curve functions (neighbouring instantiations come out last first) */
template F32ValueResult FL_Abs<KmPerHourUnit>(F32Value in);
template F32ValueResult FL_Abs<DegreeUnit>(F32Value in);

static inline f32 sample(KirbyHermitCurve* curve, const f32* tp)
{
    f32 t = *tp / DegreeUnit::unit();
    HermitCurve s;
    s.key = curve->key;
    s.n = 5;
    return getKey2(&s, t);
}

/* the four curves of a KirbyHermitCurve[4] set (normal, boost, handicap normal, handicap boost) at *tp, blended by
 * boost between curve[1] / curve[0] and curve[3] / curve[2], then by handicap between the two
 * (KirbyHermitCurve_EvalDeg's shape) */
f32 fn_KirbyHermitCurve_EvalDegPerSec(KirbyHermitCurve* curve, F32Value t, f32 handicap, f32 boost)
{
    f32 v1;
    f32 v2;
    f32 nb;
    f32 v3;
    f32 v4;

    v1 = sample(&curve[1], &t.v);
    v2 = sample(&curve[0], &t.v);
    nb = 1.0f - boost;
    v1 = v1 * boost + v2 * nb;
    v3 = sample(&curve[3], &t.v);
    v4 = sample(&curve[2], &t.v);
    v3 = v3 * boost + v4 * nb;
    return v3 * handicap + v1 * (1.0f - handicap);
}
