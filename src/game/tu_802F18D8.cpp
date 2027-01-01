/* Kirby states: the spin attack and the states of a hit Kirby */
#include "types.h"
#include "game/sfxid.h"
#include "game/a2d_rumbleinfo.h"
#include "game/kar_vec.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/a2d_commicsign.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_effectlists.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/objcollect.h"
#include "game/a2d_rumble.h"
#include "game/a2d_kirby.h"
#include "game/a2d_base.h"
#include "game/a2d_effector.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/random.h"
#include "game/heap.h"
#include "game/a2d_math.h"
#include "game/a2d_sound.h"
#include "game/fl_jobj.h"
#include "msl/math.h"
#include "game/a2d_unit.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_route.h"

/* Its class records stand behind the effect lists' */
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }

#include "game/a2d_gamesession.h"
#include "game/a2d_kirbystate.h"
#include "game/a2d_sector.h"
#include "game/a2d_topride.h"
#include "sysdolphin/baselib/aobj.h"
#include "msl/math_ppc.h"
extern "C" f32 KirbyDamage_cos(f32 x);
extern "C" f32 KirbyDamage_sin(f32 x);

#include "game/a2d_kirbystate_inl.h"
#include "msl/trig_inline.h"

inline CurveRumbleHandle::CurveRumbleHandle(s32 port) : RumbleMgr::Handle(port) { reset(); }
inline CurveRumbleHandle::~CurveRumbleHandle() {}

static inline void setSpinAnim(KirbyJointAnim* anim, bool right) { KirbyJointAnim_SetAnim(anim, right ? "AC_SPINATTACK_R_START" : "AC_SPINATTACK_L_START", 0); }
static inline f32 blowSpeed(KirbyPerform* kp, f32 handicap, f32 boost) { return blend(kp->quickSpin.blowSpeed, handicap, boost); }

KirbyQuickSpin::KirbyQuickSpin(KirbyWork* w) : KirbyNormal(w), angle(0.0f), var_turn_positive(atLeast(work->turn_speed.v, F32ValueOut(0.0f)))
{
    setSpinAnim(work->jointAnim.get(), work->turn_speed > F32ValueOut(1.0f));
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, 0.0f);
    KirbyWork_ResetBoostAnims(work, 0.0f);
    stopFlash(work);
    KirbyPerform* kp = Kirby_GetParam();
    spin.owner = work->owner->GetPlayer();
    spin.knockStun = (u32)inFrames(UnitFrame(blend(kp->quickSpin.blowStun, handicapClamped(work), boost(work))));
    s32 hitSpin = (s32)inRev(UnitRev(blendTriple(kp->quickSpin.hitSpinCount, handicapClamped(work), boost(work))));
    if (work->turn_speed > F32ValueOut(0.0f)) {
        hitSpin = -hitSpin;
    }
    spin.knockSpeed.v = get(UnitKmPerHour(blowSpeed(kp, handicapClamped(work), boost(work))));
    spin.hitSpin = hitSpin;
    HSD_JObjSetupMatrix(work->rotate);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob2300.get(), 0), work->rotate->mtx);
    work->ob2300->anim();
}
/* KirbyQuickSpin: inside the invincible window [invincibleStart, invincibleStart + invincibleTime) */
bool KirbyQuickSpin::IsInvincible()
{
    KirbyPerform* kp = Kirby_GetParam();
    if ((u32)inFrames(UnitFrame(blend(kp->quickSpin.invincibleStart, handicapClamped(work), boost(work)))) <= work->state_frame && work->state_frame < (u32)inFrames(UnitFrame(blend(kp->quickSpin.invincibleStart, handicapClamped(work), boost(work)))) + (u32)inFrames(UnitFrame(blend(kp->quickSpin.invincibleTime, handicapClamped(work), boost(work))))) {
        return true;
    }
    return false;
}

static inline f32 spinTime(KirbyPerform* kp, f32 handicap, f32 boost) { return blend(kp->quickSpin.spinTime, handicap, boost); }
bool KirbyQuickSpin::IsFinished()
{
    if (work->state_frame >= (u32)inFrames(UnitFrame(spinTime(Kirby_GetParam(), handicapClamped(work), boost(work))))) {
        set(work->charge, set(work->prev_charge, set(work->dash_charge, UnitPercent(0.0f))));
        work->dash_frame = 0xFFFF;
        work->push_frame = 0xFFFF;
        return true;
    }
    return false;
}

/* the tuning values of the spin attack */
static inline f32 spinOffsetZ(KirbyPerform* kp, f32 handicap, f32 boost) { return blend(kp->quickSpin.offsetZ, handicap, boost); }
static inline f32 spinRadius(KirbyPerform* kp, f32 handicap, f32 boost) { return blend(kp->quickSpin.attackRadius, handicap, boost); }
static inline f32 spinHitStop(KirbyPerform* kp, f32 handicap, f32 boost) { return blend(kp->quickSpin.hitStop, handicap, boost); }
static inline f32 spinCount(KirbyPerform* kp, f32 handicap, f32 boost) { return blend(kp->quickSpin.spinCount, handicap, boost); }

void KirbyQuickSpin::Update(u8 push, F32Value speed, bool move, f32 f)
{
    spin.armed = IsInvincible();
    spin.SetCenter(work->pos + work->dir * inM(UnitM(spinOffsetZ(Kirby_GetParam(), handicapClamped(work), boost(work)))));
    spin.SetRadius(inM(UnitM(spinRadius(Kirby_GetParam(), handicapClamped(work), boost(work)))));
    void* hit = KirbyEffector_Effector_PopHit(&spin, 0);
    if (hit != NULL && hit != work->owner) {
        work->hit_stop = inFrames(UnitFrame(spinHitStop(Kirby_GetParam(), handicapClamped(work), boost(work))));
    }
    if (work->hit_stop == 0) {
        KirbyNormal::Update(push, speed, move, f);
    } else {
        KirbyWork_Update(work);
    }
    f32 frames = inFrames(UnitFrame(spinTime(Kirby_GetParam(), handicapClamped(work), boost(work))));
    f32 last = angle;
    f32 t = pow((f32)work->state_frame / frames, 0.3f);
    f32 turns = inRev(UnitRev(spinCount(Kirby_GetParam(), handicapClamped(work), boost(work))));
    angle += 3.1415927f * (2.0f * turns) * t - angle;
    if ((u32)(angle / 2.0f / 3.1415927f) > (u32)(last / 2.0f / 3.1415927f)) {
        SoundHandle_Play(&work->sound_handle, SFX_a2d_spin_atk, 0);
    }
}

void KirbyQuickSpin::UpdateModel(u8 a, f32 x)
{
    if (work->hit_stop == 0) {
        UpdateStarTilt(a, x);
        f32 scale = work->scale * Kirby_GetParam()->scale;
        HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
        UpdateModelTransform();
        KirbyWork_ResetBoostAnims(work, 0.0f);
        if (work->hit_stop == 0) {
            work->model->anim();
            UpdateLandEffect();
            HSD_JObjSetupMatrix(work->rotate);
            HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob2300.get(), 0), work->rotate->mtx);
            work->ob2300->anim();
        }
    }
}

void KirbyQuickSpin::UpdateJointAnim()
{
    if (work->state_frame == 5) {
        KirbyJointAnim_SetAnim(work->jointAnim.get(), work->turn_speed > F32ValueOut(1.0f) ? "AC_SPINATTACK_R_LOOP" : "AC_SPINATTACK_L_LOOP", 0);
        FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
        KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, 0.0f);
    }
    u32 frames = (u32)inFrames(UnitFrame(spinTime(Kirby_GetParam(), handicapClamped(work), boost(work))));
    if (work->state_frame == frames - 12) {
        KirbyJointAnim_SetAnim(work->jointAnim.get(), work->turn_speed > F32ValueOut(1.0f) ? "AC_SPINATTACK_R_END" : "AC_SPINATTACK_L_END", 0);
        FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    }
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

void KirbyQuickSpin::Draw()
{
    if (work->blink_time == 0 || (work->blink_time & 1)) {
        work->newArrow->flags |= 0x10;
        work->model->disp();
        if (work->land_frame < 14) {
            work->ob2500->disp();
        }
    }
    work->ob2300->disp();
}

char String__BodyLOD1M__1[] = "BodyLOD1M"; /* named: read by the Kirby status code too */

KirbyTransparent::KirbyTransparent(KirbyWork* w) : KirbyNormal(w)
{
    f32 (*mtx)[4] = FL_JObj_FindJoint(work->anim_model.get(), String__BodyLOD1M__1)->mtx;
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob1300.get(), 0), mtx);
    FL_JObj_AddAnimByIndex(work->ob1300.get(), 0, 1);
    HSD_ForeachAnim(work->ob1300->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob1300->anim();
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_kie_get, 0);
}

KirbyTransparent::~KirbyTransparent()
{
    setDisplay(work, 0);
    HSD_JObjClearFlagsAll(work->dushNull, 0x10);
    HSD_JObjClearFlagsAll(FL_JObj_FindJoint(work->model.get(), "boost_effect_model"), 0x10);
    HSD_JObjClearFlagsAll(FL_JObj_FindJoint(work->model.get(), "STAR_GLOW"), 0x10);
    HSD_JObjClearFlagsAll(FL_JObj_FindJoint(work->model.get(), "NozzuleLOD1M"), 0x10);
}

void KirbyTransparent::Update(u8 push, F32Value speed, bool move, f32 f)
{
    if (work->state_frame == 0x13) {
        HSD_JObjSetFlagsAll(work->dushNull, 0x10);
        HSD_JObjSetFlagsAll(FL_JObj_FindJoint(work->model.get(), "boost_effect_model"), 0x10);
        HSD_JObjSetFlagsAll(FL_JObj_FindJoint(work->model.get(), "STAR_GLOW"), 0x10);
        HSD_JObjSetFlagsAll(FL_JObj_FindJoint(work->model.get(), "NozzuleLOD1M"), 0x10);
        KirbyWork_ResetBoostAnims(work, 0.0f);
        setDisplay(work, 3);
        GXColor color;
        color.r = TopRideItem_GetDataBase()->dareyanen.red;
        color.g = TopRideItem_GetDataBase()->dareyanen.green;
        color.b = TopRideItem_GetDataBase()->dareyanen.blue;
        setColor(work, color);
    }
    KirbyNormal::Update(push, speed, move, f);
}

void KirbyTransparent::UpdateModel(u8 a, f32 x)
{
    UpdateStarTilt(a, x);
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &work->pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    work->model->anim();
}

void KirbyTransparent::UpdateJointAnim()
{
    KirbyNormal::UpdateJointAnim();
    f32 (*mtx)[4] = FL_JObj_FindJoint(work->anim_model.get(), String__BodyLOD1M__1)->mtx;
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob1300.get(), 0), mtx);
    if (work->state_frame < 0x13) {
        work->ob1300->anim();
    }
}

void KirbyTransparent::Draw()
{
    if (work->blink_time == 0 || (work->blink_time & 1)) {
        work->newArrow->flags |= 0x10;
        work->model->disp();
        if (work->land_frame < 14) {
            work->ob2500->disp();
        }
    }
    if (work->state_frame < 0x13) {
        work->ob1300->disp();
    }
}

static inline const f32& greater(const f32& a, const f32& b) { return (a < b) ? b : a; }
/* the share of the hit's time a stick turned at full speed takes off; the share of its speed a hit Kirby keeps */
static inline f32 mashRecover(KirbyPerform* kp, f32 handicap, const f32& boost) { return blend(kp->mashRecover, handicap, boost); }
static inline f32 speedKeep(KirbyPerform* kp, f32 handicap, const f32& boost) { return blend(kp->hitSpeedKeep, handicap, boost); }

KirbyDamage::KirbyDamage(KirbyWork* w, const char* rumbleName) : KirbyNormal(w), rumble((s32)work->owner->GetPlayer())
{
    KirbyWork_ResetBoostAnims(work, 0.0f);
    KirbySound_StopAll(&work->sound);
    work->rumble.reset();
    work->attack_rumble.reset();
    flash(work, 5);
    set(work->charge, set(work->prev_charge, set(work->dash_charge, UnitPercent(0.0f))));
    work->dash_frame = 0xFFFF;
    work->push_frame = 0xFFFF;
    if (rumbleName) {
        RumbleInfo* info = GetRumbleInfo();
        rumble.play(RumbleInfo_GetByName(info, rumbleName), 0);
    }
    KirbyWork_SetFaceAnimFrame(work, 3);
    KirbyWork_SetColorAnimFrame(work, 3);
}

void KirbyDamage::ApplyGravity()
{
    F32Value frame = UnitFrame(1.0f);
    F32Value dt = frame;
    f32 gravity = Kirby_GetParam()->hitGravity;
    f32 accel = gravity * unitMPerSecSq();
    gravity = accel * dt.v;
    work->vel.y -= inMPerFrame(gravity);
    f32 damp = Kirby_GetParam()->hitDamp;
    PSVECScale(&work->vel, &work->vel, damp);
    ApplySpeedLimit();
}

/* the fastest a hit Kirby may be at its time in the state (KirbyPerform::hitSpeedLimit) */
static inline f32 hitSpeedLimit(F32ValueOut time)
{
    KirbyPerform* kp = Kirby_GetParam();
    HermitCurve curve;
    f32 unit = unitFrame();
    curve.key = kp->hitSpeedLimit.key;
    curve.n = 5;
    return curve.Eval(time.v / unit);
}

void KirbyDamage::ApplySpeedLimit()
{
    UnitMPerFrame speed(PSVECMag(&work->vel));
    if (speed.v > get(UnitKmPerHour(hitSpeedLimit(UnitFrame((f32)work->state_frame))))) {
        if (speed.v > get(F32ValueOut(0.0f))) {
            PSVECNormalize(&work->vel, &work->vel);
            PSVECScale(&work->vel, &work->vel, inMPerFrame(UnitKmPerHour(hitSpeedLimit(UnitFrame((f32)work->state_frame))).v));
        }
    }
}

void KirbyDamage::UpdateLandEffect()
{
    HSD_ForeachAnim(work->ob2500->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob2500->anim();
    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(work->ob2500.get(), 0), 0x10);
}

KirbyPress::KirbyPress(KirbyWork* w) : KirbyDamage(w, "\222\327\202\263\202\352" /* tsubusare */)
{
    u32 n;
    holdTime = KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->debron.holdTime);
    n = holdTime;
    endFrame = n;
    KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_FLAT_START", 0);
    KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_hit_fumi, 0);
    work->scale = 1.0f;
    work->vel = Vec(0.0f, 0.0f, 0.0f);
    work->pushing = 1;
    CommicSign_Show(&work->sign, 1, 0);
}

void KirbyPress::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    f32 recover = mashRecover(Kirby_GetParam(), work->owner->GetHandicapClamped(), work->owner->GetBoost());
    endFrame -= recover * work->owner->GetStickSpeed() / (1.0f - recover);
    endFrame = greater(endFrame, recover * (f32)holdTime);
    if (work->ground_hit) {
        work->vel = work->carry_vel;
    }
    PSVECAdd(&work->pos, &work->vel, &work->pos);
}

void KirbyPress::UpdateModel(u8 a, f32 x)
{
    const Vec3& normal = ref(work->ground_normal);
    Vec side = cross(Vec(0.0f, 1.0f, 0.0f), work->dir);
    f32 dx = PSVECDotProduct(&side, &normal);
    f32 dz = PSVECDotProduct(&work->ground_normal, &work->dir);
    f32 tiltX = 3.0f * dx;
    f32 tiltZ = 3.0f * dz;
    work->star_tilt_x += 0.1f * (tiltX - work->star_tilt_x);
    work->star_tilt_z += 0.1f * (tiltZ - work->star_tilt_z);
    HSD_JObjSetTranslate(work->starControl, &Vec(work->star_tilt_x, 0.0f, work->star_tilt_z));
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &work->pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    work->model->anim();
    HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->model->anim();
    UpdateLandEffect();
}

void KirbyPress::UpdateJointAnim()
{
    if (work->state_frame == 4) {
        KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_FLAT_LOOP", 0);
        KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, 0.0f);
    }
    if ((f32)work->state_frame == endFrame - 11.0f) {
        KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_FLAT_END", 0);
    }
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

KirbyCrush::KirbyCrush(KirbyWork* w, u32 kind, const Vec& dir) : KirbyDamage(w, "\203N\203\211\203b\203V\203\205" /* kurasshu */),
    hitCount(0), hitSpinYaw(0.0f), hitSpinPitch(0.0f)
{
    KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_TOBASARE", 0);
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    KirbyCrush_Knock(this, kind, dir);
    flash(work, 5);
}

void KirbyCrush::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    f32 recover = mashRecover(Kirby_GetParam(), work->owner->GetHandicapClamped(), work->owner->GetBoost());
    endFrame -= recover * work->owner->GetStickSpeed() / (1.0f - recover);
    endFrame = greater(endFrame, recover * (f32)duration);
    PSVECAdd(&work->pos, &work->vel, &work->pos);
}

void KirbyCrush::UpdateModel(u8 a, f32 x)
{
    f32 k;
    f32 v;
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    if (endFrame > 0.0f) {
        v = 1.0f - (f32)work->state_frame / endFrame;
    } else {
        v = 0.0f;
    }
    k = 18.0f * -(v * v);
    HSD_JObjSetTranslateX(work->starControl, k * hitSpinYaw);
    HSD_JObjSetTranslateZ(work->starControl, k * hitSpinPitch);
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &work->pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    work->model->anim();
    UpdateLandEffect();
    HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
}

void KirbyCrush::UpdateJointAnim()
{
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

/* the hit-count cap: min(n, 2) binds the 2 to a reference temporary (.sdata 0x805D9824, was StructValues_21) */
static inline const s32& min_(const s32& a, const s32& b) { return (b < a) ? b : a; }

static inline f32 angleJitter(ItemInfoDrill* p, KirbyCrush* s) { return p->knockAngleJitter[s->hitCount]; }

extern "C" void KirbyCrush_Knock(KirbyCrush* self, u32 kind, const Vec& dir)
{
    f32 angle;
    f32 speed;
    Vec v(dir);
    if (kind == 0) {
        ItemInfoDrill* info = &TopRideItem_GetDataBase()->drill;
        self->duration = info->knockStun[self->hitCount];
        self->endFrame = self->duration;
        angle = info->knockAngle[self->hitCount];
        speed = info->knockSpeed[self->hitCount];
        self->hitSpinYaw = info->hitSpinYaw[self->hitCount];
        self->hitSpinPitch = info->hitSpinPitch[self->hitCount];
        rotate(&v, Vec(0.0f, 1.0f, 0.0f), (HSD_Randf() - 0.5f) * inScalar(UnitDeg(info->knockAngleJitter[self->hitCount]).v));
    } else if (kind == 1) {
        ItemInfoGikonoko* info = &TopRideItem_GetDataBase()->gikonoko;
        self->duration = info->knockStun[self->hitCount];
        self->endFrame = self->duration;
        angle = info->knockAngle[self->hitCount];
        speed = info->knockSpeed[self->hitCount];
        self->hitSpinYaw = info->hitSpinYaw[self->hitCount];
        self->hitSpinPitch = info->hitSpinPitch[self->hitCount];
    }
    angle = inScalar(UnitDeg(angle).v);
    v.y = 0.0f;
    PSVECNormalize(&v, &v);
    PSVECScale(&v, &v, KirbyDamage_cos(angle));
    v.y = KirbyDamage_sin(angle);
    PSVECScale(&v, &v, inMPerFrame(UnitKmPerHour(speed).v));
    self->work->vel = self->work->vel * speedKeep(Kirby_GetParam(), handicapClamped(self->work), boost(self->work)) + v;
    SoundHandle_Play(&self->work->sound_handle, SFX_a2d_hit_drill, 0);
    if (self->hitCount < 2) {
        SoundHandle_Play(&self->sound, SFX_a2d_futtobi_s, 0);
    } else {
        SoundHandle_Play(&self->sound, SFX_a2d_futtobi_m, 0);
    }
    self->work->state_frame = 0;
    s32 n = self->hitCount + 1;
    self->hitCount = (u8)min_(n, 2);
}

extern "C" f32 KirbyDamage_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

extern "C" f32 KirbyDamage_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

KirbyExplode::KirbyExplode(KirbyWork* w, u32 frames, const Vec& vel, u16 spinYaw, u16 spinPitch) : KirbyDamage(w, "\203N\203\211\203b\203V\203\205" /* kurasshu */),
    duration(frames), endFrame(frames), hitSpinYaw(spinYaw), hitSpinPitch(spinPitch)
{
    KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_TOBASARE", 0);
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    work->vel = vel + work->vel * speedKeep(Kirby_GetParam(), handicapClamped(work), boost(work));
    flash(work, 5);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_hit_bomb, 0);
    SoundHandle_Play(&sound, SFX_a2d_futtobi_m, 0);
}

void KirbyExplode::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    f32 recover = mashRecover(Kirby_GetParam(), work->owner->GetHandicapClamped(), work->owner->GetBoost());
    endFrame -= recover * work->owner->GetStickSpeed() / (1.0f - recover);
    endFrame = greater(endFrame, recover * (f32)duration);
    PSVECAdd(&work->pos, &work->vel, &work->pos);
}

void KirbyExplode::UpdateModel(u8 a, f32 x)
{
    f32 z;
    f32 k;
    f32 v;
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    v = 1.0f - (f32)work->state_frame / endFrame;
    k = 18.0f * -(v * v);
    HSD_JObjSetTranslateX(work->starControl, k * (f32)hitSpinYaw);
    z = k * (f32)hitSpinPitch; HSD_JObjSetTranslateZ(work->starControl, z);
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &work->pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    work->model->anim();
    UpdateLandEffect();
    HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
}

void KirbyExplode::UpdateJointAnim()
{
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

KirbyStrike::KirbyStrike(KirbyWork* w, u32 frames, const Vec& vel, u32 spinYaw, u32 spinPitch) : KirbyDamage(w, "\203N\203\211\203b\203V\203\205" /* kurasshu */),
    duration(frames), endFrame(frames), hitSpinYaw(spinYaw), hitSpinPitch(spinPitch)
{
    KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_TOBASARE", 0);
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    work->vel = vel + work->vel * speedKeep(Kirby_GetParam(), handicapClamped(work), boost(work));
    flash(work, 5);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_hit_drill, 0);
    SoundHandle_Play(&sound, SFX_a2d_futtobi_m, 0);
}

void KirbyStrike::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    f32 recover = mashRecover(Kirby_GetParam(), work->owner->GetHandicapClamped(), work->owner->GetBoost());
    endFrame -= recover * work->owner->GetStickSpeed() / (1.0f - recover);
    endFrame = greater(endFrame, recover * (f32)duration);
    PSVECAdd(&work->pos, &work->vel, &work->pos);
}

void KirbyStrike::UpdateModel(u8 a, f32 x)
{
    f32 z;
    f32 k;
    f32 v;
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    v = 1.0f - (f32)work->state_frame / endFrame;
    k = 18.0f * -(v * v);
    HSD_JObjSetTranslateX(work->starControl, k * (f32)hitSpinYaw);
    z = k * (f32)hitSpinPitch; HSD_JObjSetTranslateZ(work->starControl, z);
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &work->pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    work->model->anim();
    UpdateLandEffect();
    HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
}

void KirbyStrike::UpdateJointAnim()
{
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

KirbySpin::KirbySpin(KirbyWork* w, u32 frames, const Vec& vel, s16 spin) : KirbyDamage(w, "\203_\203E\203\223" /* daun */),
    duration(frames), hitSpin(spin), endFrame(frames)
{
    KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_TOBASARE", 0);
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    if (PSVECMag(&vel) > 0.0f) {
        work->vel = vel + work->vel * speedKeep(Kirby_GetParam(), handicapClamped(work), boost(work));
    }
    flash(work, 3);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_hit_normal, 0);
    SoundHandle_Play(&sound, SFX_a2d_futtobi_m, 0);
}

KirbySandSpin::KirbySandSpin(KirbyWork* w, u32 frames, const Vec& vel, s16 spin) : KirbySpin(w, frames, vel, spin)
{
    restartEffect(&effect, 10, 2, 0, &work->pos);
}

KirbySpin::~KirbySpin() {}

void KirbySpin::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    f32 recover = mashRecover(Kirby_GetParam(), work->owner->GetHandicapClamped(), work->owner->GetBoost());
    endFrame -= recover * work->owner->GetStickSpeed() / (1.0f - recover);
    endFrame = greater(endFrame, recover * (f32)duration);
    PSVECAdd(&work->pos, &work->vel, &work->pos);
    rotate(&work->dir, Vec(0.0f, 1.0f, 0.0f), 2.0f * (3.1415927f * ((f32)hitSpin / endFrame)));
}

KirbyNumb::KirbyNumb(KirbyWork* w) : KirbyDamage(w, "\203r\203\212\203r\203\212" /* biribiri */),
    duration(KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->mike.stopTime)), endFrame(duration),
    x3C((work->owner->GetPlayer() & 1) ^ 1)
{
    KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_SIBIRE", 0);
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    flash(work, 5);
    UpdateJointAnim();
    restartEffect(&effect, 0xd, 2, 0, &work->pos);
    SoundHandle_Play(&sound, SFX_a2d_hit_elec, 0);
    CommicSign_Show(&work->sign, 1, 0);
}

void KirbyNumb::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    f32 recover = mashRecover(Kirby_GetParam(), work->owner->GetHandicapClamped(), work->owner->GetBoost());
    endFrame -= recover * work->owner->GetStickSpeed() / (1.0f - recover);
    endFrame = greater(endFrame, recover * (f32)duration);
    PSVECAdd(&work->pos, &work->vel, &work->pos);
}

void KirbyNumb::UpdateJointAnim()
{
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

KirbyElec::KirbyElec(KirbyWork* w, u32 frames) : KirbyDamage(w, "\203r\203\212\203r\203\212" /* biribiri */),
    endFrame(frames)
{
    KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_SIBIRE", 0);
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    work->vel = Vec(0.0f, 0.0f, 0.0f);
    SoundHandle_Play(&sound, SFX_a2d_hit_elec, 0);
    restartEffectAt(&effect, 0x10, work->pos);
}

void KirbyElec::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    PSVECAdd(&work->pos, &work->vel, &work->pos);
}

void KirbyElec::UpdateJointAnim()
{
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

/* the (u16)(u32) conversion only keeps the original's instruction order */
KirbyWhirlpool::KirbyWhirlpool(KirbyWork* w, const Vec& mid, const Vec& end, u16 leg1, u16 leg2) : KirbyDamage(w, "\221\352\222\331\212\252\202\253\215\236\202\334\202\352" /* makikomare */),
    mid(mid), end(end), start(work->pos), leg1Frames((u16)(u32)leg1), leg2Frames(leg2)
{
    work->vel = Vec(0.0f, 0.0f, 0.0f);
    work->dir = mid - start;
    work->dir.y = 0.0f;
    PSVECNormalize(&work->dir, &work->dir);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_hit_normal, 0);
}

void KirbyWhirlpool::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    if (work->state_frame < leg1Frames) {
        work->pos = Vec3_Lerp(start, mid, (f32)work->state_frame / (f32)leg1Frames);
        restartEffect(&effect, 0x2922, 1, FL_JObj_FindJoint(work->model.get(), 0), 0);
    } else if (work->state_frame == leg1Frames) {
        restartEffectAt(&effect, 0x2925, work->pos);
        SoundHandle_Play(&sound, SFX_a2d_futtobi_l, 0);
    } else {
        work->dir = end - mid;
        work->dir.y = 0.0f;
        PSVECNormalize(&work->dir, &work->dir);
        f32 t = (f32)(work->state_frame - leg1Frames) / (f32)leg2Frames;
        work->vel = work->pos;
        work->pos = Vec3_Lerp(mid, end, sqrtf(t));
        work->vel = work->pos - work->vel;
    }
}

void KirbyWhirlpool::UpdateModel(u8 a, f32 x)
{
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    if (work->state_frame < leg1Frames) {
        HSD_JObjSetTranslateZ(work->starControl, 6.0f * (18.0f * -(1.0f - (f32)work->state_frame / (f32)leg1Frames)));
    } else {
        f32 r = (f32)(work->state_frame - leg1Frames) / (f32)leg2Frames;
        HSD_JObjSetTranslateX(work->starControl, -(1.0f - 6.0f * (18.0f * sqrtf(r))));
    }
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &work->pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    work->model->anim();
    UpdateLandEffect();
    HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
}

KirbyBurn::KirbyBurn(KirbyWork* w, u32 frames, F32Value speed, u32 invincibleFrames) : KirbyDamage(w, "\203N\203\211\203b\203V\203\205" /* kurasshu */),
    endFrame(frames), duration(frames), invincibleTime(invincibleFrames)
{
    KirbyWork* m;
    KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_FIRECRASH", 0);
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, 0.0f);
    work->vel = Vec(work->vel.x * TopRideItem_GetDataBase()->fire.speedDecay, inMPerFrame(speed.v), work->vel.z * TopRideItem_GetDataBase()->fire.speedDecay);
    restartEffect(&effect, 4, 2, 0, &FL_JObj_FindJoint(work->model.get(), 0)->translate);
    flash(work, 2);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_hit_fire, 0);
    SoundHandle_Play(&sound, SFX_a2d_futtobi_s, 0);
}

void KirbyBurn::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    f32 recover = mashRecover(Kirby_GetParam(), work->owner->GetHandicapClamped(), work->owner->GetBoost());
    endFrame -= recover * work->owner->GetStickSpeed() / (1.0f - recover);
    endFrame = greater(endFrame, recover * (f32)duration);
    f32 keep = speedKeep(Kirby_GetParam(), handicapClamped(work), boost(work));
    work->pos += work->vel * keep;
    if ((f32)work->state_frame == endFrame / 2.0f) {
        restartEffect(&effect, 7, 1, FL_JObj_FindJoint(work->model.get(), 0), 0);
    }
}

void KirbyBurn::UpdateModel(u8 a, f32 x)
{
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    f32 tilt = 18.0f * -(1.0f - (f32)work->state_frame / (f32)duration) * TopRideItem_GetDataBase()->fire.hitSpinPitch;
    HSD_JObjSetTranslateZ(work->starControl, tilt);
    rotate(&work->dir, Vec(0.0f, 1.0f, 0.0f), 3.1415927f * (2.0f * TopRideItem_GetDataBase()->fire.hitSpinYaw) / endFrame);
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &work->pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    work->model->anim();
    UpdateLandEffect();
    HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
}

void KirbyBurn::UpdateJointAnim()
{
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

KirbyFreeze::KirbyFreeze(KirbyWork* w) : KirbyDamage(w, "\203N\203\211\203b\203V\203\205" /* kurasshu */),
    duration(KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->coolen.stunTime)), endFrame(duration)
{
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob2200.get(), 0), FL_JObj_FindJoint(work->model.get(), 0)->mtx);
    FL_JObj_AddAnimByIndex(work->ob2200.get(), 0, 1);
    HSD_ForeachAnim(work->ob2200->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob2200->anim();
    restartEffect(&effect, 0x69, 1, FL_JObj_FindJoint(work->anim_model.get(), 0), 0);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_hit_ice, 0);
    CommicSign_Show(&work->sign, 1, 0);
}

void KirbyFreeze::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByIndex(work->ob2200.get(), 1, 1);
    }
    KirbyWork_Update(work);
    f32 recover = mashRecover(Kirby_GetParam(), work->owner->GetHandicapClamped(), work->owner->GetBoost());
    endFrame -= recover * work->owner->GetStickSpeed() / (1.0f - recover);
    endFrame = greater(endFrame, recover * (f32)duration);
    PSVECAdd(&work->pos, &work->vel, &work->pos);
}

void KirbyFreeze::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjSetupMatrix(FL_JObj_FindJoint(work->model.get(), 0));
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob2200.get(), 0), FL_JObj_FindJoint(work->model.get(), 0)->mtx);
    work->ob2200->anim();
    UpdateLandEffect();
}

void KirbyFreeze::UpdateJointAnim()
{
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

void KirbyFreeze::Draw()
{
    if (work->blink_time == 0 || (work->blink_time & 1)) {
        work->newArrow->flags |= 0x10;
        work->model->disp();
        if (work->land_frame < 14) {
            work->ob2500->disp();
        }
    }
    work->ob2200->disp();
}

KirbyConfuse::KirbyConfuse(KirbyWork* w, u32 loopSound) : KirbyNormal(w)
{
    KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_PANIC", 10);
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
    KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, 0.0f);
    KirbyWork_ResetBoostAnims(work, 0.0f);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob2600.get(), 0), FL_JObj_FindJoint(work->model.get(), 0)->mtx);
    FL_JObj_AddAnimByIndex(work->ob2600.get(), 0, 1);
    HSD_ForeachAnim(work->ob2600->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob2600->anim();
    if ((u8)loopSound) {
        SoundHandle_Play(&sound, SFX_a2d_it_piyo_lp, 0);
    }
    KirbyWork_SetFaceAnimFrame(work, 2);
    KirbyWork_SetColorAnimFrame(work, 2);
    Vec3* pos = &work->pos;
    restartEffect(&effect, 0x79, 2, 0, pos);
}

void KirbyConfuse::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjSetupMatrix(FL_JObj_FindJoint(work->model.get(), 0));
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob2600.get(), 0), FL_JObj_FindJoint(work->model.get(), 0)->mtx);
    work->ob2600->anim();
    UpdateLandEffect();
}

void KirbyConfuse::UpdateJointAnim()
{
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
}

void KirbyConfuse::Draw()
{
    if (work->blink_time == 0 || (work->blink_time & 1)) {
        work->newArrow->flags |= 0x10;
        work->model->disp();
        if (work->land_frame < 14) {
            work->ob2500->disp();
        }
    }
    work->ob2600->disp();
}

KirbyDoodlebugOut::KirbyDoodlebugOut(KirbyWork* w, const Vec& mid, const Vec& end, u16 leg1, u16 leg2) : KirbyDamage(w, "\203N\203\211\203b\203V\203\205" /* kurasshu */),
    mid(mid), end(end), start(work->pos), leg1Frames(leg1), leg2Frames(leg2)
{
    work->vel = Vec(0.0f, 0.0f, 0.0f);
    work->dir = mid - start;
    work->dir.y = 0.0f;
    if (!(PSVECMag(&work->dir) <= 0.0f)) {
        PSVECNormalize(&work->dir, &work->dir);
    } else {
        work->dir = Vec(0.0f, 0.0f, 1.0f);
    }
}

void KirbyDoodlebugOut::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    if (work->state_frame < leg1Frames) {
        work->pos = Vec3_Lerp(start, mid, (f32)work->state_frame / (f32)leg1Frames);
    } else {
        if (work->state_frame == leg1Frames) {
            SoundHandle_Play(&sound, SFX_a2d_futtobi_l, 0);
        }
        ResultRoute a(end);
        work->dir = a.dir;
        work->dir.y = 0.0f;
        if (!(PSVECMag(&work->dir) <= 0.0f)) {
            PSVECNormalize(&work->dir, &work->dir);
        } else {
            work->dir = Vec(0.0f, 0.0f, 1.0f);
        }
        f32 f = pow((f32)(work->state_frame - leg1Frames) / (f32)leg2Frames, 0.4f);
        work->pos = HermiteVec(mid, Vec(0.0f, 40.0f, 0.0f), end, Vec(0.0f, -40.0f, 0.0f), f);
    }
}

void KirbyDoodlebugOut::UpdateModel(u8 a, f32 x)
{
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    if (work->state_frame < leg1Frames) {
        HSD_JObjSetTranslateZ(work->starControl, 3.0f * (18.0f * -(1.0f - (f32)work->state_frame / (f32)leg1Frames)));
    } else {
        f32 r = pow((f32)(work->state_frame - leg1Frames) / (f32)leg2Frames, 0.5f);
    { f32 x = 3.0f * (18.0f * -(1.0f - r)); HSD_JObjSetTranslateX(work->starControl, x); }
    }
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &work->pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    work->model->anim();
    UpdateLandEffect();
    HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
}

void KirbyGrind::Update(u8 push, F32Value speed, bool move, f32 x)
{
    work->pushing = push;
    KirbySound_UpdateEngine(&work->sound, UnitMPerFrame(PSVECMag(&work->vel)), SFX_a2d_rail_runnoize);
    if (work->pushing) {
        work->rumble.setScale(1.0f);
    } else {
        work->rumble.setScale(0.0f);
    }
}

KirbyShortcut::KirbyShortcut(KirbyWork* w, const Vec& start, const Vec& target, u16 frames) : KirbyDamage(w, 0),
    start(start), target(target), frames(frames)
{
    work->vel = Vec(0.0f, 0.0f, 0.0f);
    SoundHandle_Play(&sound, SFX_a2d_futtobi_l, 0);
}

void KirbyShortcut::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    f32 f;
    KirbyWork_Update(work);
    f = pow((f32)work->state_frame / (f32)frames, 0.8f);
    work->pos = HermiteVec(start, Vec(0.0f, 10.0f, 0.0f), target, Vec(0.0f, -10.0f, 0.0f), f);
    Vec n = target - start;
    n.y = 0.0f;
    PSVECNormalize(&n, &n);
    ResultRoute a(target);
    work->dir = Vec3_Lerp(n, a.dir, f);
    work->dir.y = 0.0f;
    PSVECNormalize(&work->dir, &work->dir);
}

void KirbyShortcut::UpdateModel(u8 a, f32 x)
{
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &work->pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0),
                         (f32)atan2(work->dir.x, work->dir.z));
    work->model->anim();
    UpdateLandEffect();
    HSD_ForeachAnim(work->chargeAnim->jobj, 6, 0xFFFF,
                HSD_AObjSetCurrentFrame, 1, 0.0);
}

/* Hermite blend of two points and their tangents (h00 p0 + h10 m0 + h01 p1 + h11 m1) */
template <class T> T HermiteVec(const T& p0, const T& m0, const T& p1, const T& m1, f32 t)
{
    f32 s;
    f32 t2;
    f32 u = t - 1.0f;
    return p0 * ((1.0f + t2) * s) + p1 * (value(3.0f - (t2 = 2.0f * t)) * value(t * t)) + m0 * (t * (s = (t - 1.0f) * (t - 1.0f))) + m1 * (t * (u * t));
}
