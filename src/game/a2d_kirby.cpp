/* Kirby: the control step, its walls and its ground, the switches between its states, the five states without a file of
 * their own, and the pad's control policy */
#define A2D_KIRBY_CLASS             /* the class whole: game/a2d_kirbyfull.h, game/a2d_kirbystate.h */
#include "types.h"
#include "game/sfxid.h"
#include "game/a2d_vec3.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "msl/string.h"
#include "msl/runtime.h"
#include "msl/new.h"
#include "game/heap.h"
#include "game/kar_cpp.h"
#include "game/kar_vec.h"
#include "game/singleton.h"
#include "game/a2d_sound.h" /* F32Value */
#include "game/a2d_route.h"

/* ahead of UnitPow (game/a2d_math.h): the compiler writes the templates' instances in the order the templates are declared in */
struct KirbyHermitCurve;
struct F32Value;
template <class U> f32 KirbyHermitCurve_Eval(KirbyHermitCurve* row, F32Value t, f32 handicap, f32 boost);

/* a value above zero */
static inline BOOL gt(f32 a, F32Value w) { return a > w.v; }
static BOOL positive(f32 a)
{
    F32Value w;
    w.v = 0.0f;
    return gt(a, w);
}
/* a value held in the range of two others */
static inline const f32& min_(const f32& a, const f32& b) { return (b < a) ? b : a; }
static inline const f32& max_(const f32& a, const f32& b) { return (a < b) ? b : a; }

#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/fl_jobj.h"
#include "game/pobjdesc.h"
#include "game/a2d_kirby.h"
#include "game/a2d_base.h"
#include "game/a2d_effect.h"
#include "game/a2d_sector.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_rumble.h"
#include "game/a2d_rumbleinfo.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_topride.h"
#include "game/a2d_autorepeat.h"
#include "game/a2d_effector.h"
#include "game/a2d_objlist.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_kurakko.h"
#include "game/a2d_stardust.h"

/* the managers, in the order of their class records */
inline ItemMgr* GetItemMgr() { return dynamic_cast<ItemMgr*>(Singleton<ItemMgr>::instance); }
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }
#include "game/a2d_kirbyfull.h"

inline u32 Kirby::GetStateKind() const { return state->GetKind(); }
inline f32 Kirby::GetHandicapClamped() { return max_(min_(handicap, 1.0f), 0.0f); }
inline BOOL Kirby::fn_IsDashing() const
{
    BOOL dashing = FALSE;
    if (!work.pushing && positive(work.charge.v)) {
        dashing = TRUE;
    }
    return dashing;
}
inline void Kirby::ClearTurnSpeed()
{
    f32 zero = 0.0f;
    work.turn_speed.v = zero * unitPerFrame();
}
inline ItemBall* GetItemBall() { return dynamic_cast<ItemBall*>(Singleton<ItemBall>::instance); }
inline KurakkoMgr* GetKurakkoMgr() { return dynamic_cast<KurakkoMgr*>(Singleton<KurakkoMgr>::instance); }
inline KirbyHandle* FirstKirbyHandle() { return dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); }
inline AutoRepeat* GetAutoRepeat() { return dynamic_cast<AutoRepeat*>(Singleton<AutoRepeat>::instance); }
#include "game/a2d_kirbystate.h"
#include "game/a2d_controlpolicy.h"
#include "game/a2d_kirbystate_inl.h"

inline CurveRumbleHandle::~CurveRumbleHandle() {}

/* The samplers of a KirbyPerform row's four curves at t in the unit U: between [0] and [1], [2] and [3] by the boost, then by the
 * handicap. The compiler writes the instances behind all classes. */
struct Frames { static inline f32 unit() { return unitFrame(); } };
struct KmPerHour { static inline f32 unit() { return unitKmPerHour(); } };
struct Degrees { static inline f32 unit() { return unitDeg(); } };
struct Seconds { static inline f32 unit() { return 1.0f; } };

template <class U>
inline f32 KirbyHermitCurve_At(KirbyHermitCurve* p, const f32* t)
{
    HermitCurve q;
    f32 den = U::unit();
    q.key = p->key;
    q.n = 5;
    return q.Eval(*t / den);
}
template <> f32 FL_Lerp<f32>(const f32& a, const f32& b, f32 t); /* its instance stands in game/a2d_race2d.cpp */
template <class U>
f32 KirbyHermitCurve_Eval(KirbyHermitCurve* row, F32Value t, f32 handicap, f32 boost)
{
    f32 ab;
    f32 cd;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    a = KirbyHermitCurve_At<U>(&row[0], &t.v);
    b = KirbyHermitCurve_At<U>(&row[1], &t.v);
    ab = FL_Lerp(a, b, boost);
    c = KirbyHermitCurve_At<U>(&row[2], &t.v);
    d = KirbyHermitCurve_At<U>(&row[3], &t.v);
    cd = FL_Lerp(c, d, boost);
    return FL_Lerp(ab, cd, handicap);
}

/* UnitPow<3> is instantiated here; the instances of the other powers stand in files ahead of this one */
template <> f32 UnitPow<-2>(f32 x);
template <> f32 UnitPow<-1>(f32 x);
template <> f32 UnitPow<0>(f32 x);
template <> f32 UnitPow<1>(f32 x);
template <int N> f32 UnitPow(f32 x) { return UnitPower<N>::of(x); }

/* the same with the unit as a constant and the blends written out */
template <class U>
inline f32 KirbyHermitCurve_Sample(f32 x, KirbyHermitCurve* row)
{
    HermitCurve c;
    c.key = row->key;
    c.n = 5;
    return c.Eval(x);
}
inline f32 lerpBack(f32 x, f32 y, f32 t) { return x * t + y * (1.0f - t); }
template <class U>
f32 KirbyHermitCurve_EvalAt(KirbyHermitCurve* row, F32Value t, f32 handicap, f32 boost)
{
    f32 v0;
    f32 v1;
    f32 v2;
    f32 v3;
    f32 lo;
    f32 nb;
    f32 unit = U::unit();

    v0 = KirbyHermitCurve_Sample<U>(t.v / unit, &row[1]);
    v1 = KirbyHermitCurve_Sample<U>(t.v / unit, &row[0]);
    lo = v0 * boost + v1 * (nb = 1.0f - boost);
    v2 = KirbyHermitCurve_Sample<U>(t.v / unit, &row[3]);
    v3 = KirbyHermitCurve_Sample<U>(t.v / unit, &row[2]);
    return lerpBack(v2 * boost + v3 * nb, lo, handicap);
}

/* Kirby::PlayerControlPolicy slot 1 (Kirby::ControlPolicy::GetInput): the stick of the Kirby's pad as x / y (AutoRepeat::GetStickX /
 * GetStickY), the d-pad overriding it; true while A, L or R (0x160) is held */
u8 Kirby::PlayerControlPolicy::GetInput(f32* x, f32* y)
{
    u8 port = kirby->GetPlayer();
    *x = GetAutoRepeat()->GetStickX(port);
    *y = -GetAutoRepeat()->GetStickY(port);
    if (HSD_PadCopyStatus[port].button & 8) {
        *y = -1.0f;
    }
    if (HSD_PadCopyStatus[port].button & 4) {
        *y = 1.0f;
    }
    if (HSD_PadCopyStatus[port].button & 1) {
        *x = -1.0f;
    }
    if (HSD_PadCopyStatus[port].button & 2) {
        *x = 1.0f;
    }
    return (HSD_PadCopyStatus[port].button & 0x160) != 0;
}

static inline f32 zero() { return 0.0f; }

inline Stardust::Absorber::Absorber(u32 p, F32Value r) : owner(p), radius(r.v)
{
    activeTime = 30.0f * unitFrame();
    timer = zero() * unitFrame();
    starAge = zero() * unitFrame();
    suction = 100.0f * unitCubicMPerSecSq();
}
inline KirbyStarSlip::KirbyStarSlip(u32 owner)
    : owner(owner), shootSpeed(10.0f * unitKmPerHour()), airDrag(zero() * unitPerM()), spread(180.0f * unitDeg()), life(60.0f * unitFrame()),
      starRate(15.0f * unitPerSec()), frame(0)
{
}
inline SpraySubMgr::SpraySubMgr() { last = -1; cur = 0; rate = 1.0f; scale = 1.0f; accum = 0.0f; }
inline EffectRun::EffectRun(KirbyHandle* k) : model(2), kirby(k), sound(k->GetPlayer(), 0)
{
    EffectRun_Reset(this);
    EffectRun_Enable(this);
}

Kirby::Kirby(s32 player, s32 v, s32 c, s32 b, ArcHdr* arc, u8 e, const Vec* pos, const Vec* dir, f32 f)
    : player(player), color(b), startSlot(e), rank(0), resultRank(0), pickedItem(-1), lap(-1), crossedBack(0), raceFrames(0), lastLapFrames(0),
      lapFrames(-1), rankFrames(0), handicap(f), boost(0.0f), routeDist(UnitM(0.0f)), raceDist(UnitM(0.0f)), cameraTarget(1), finished(0),
      radioControl(1), racing(0), screenX(0x140), screenY(0xF0), policy(0), startPos(*pos), startDir(*dir), work(arc, v, b, c, this),
      slip(player), stardust(player, UnitM(1.0f)), absorber(UnitM(1.0f)), effectRun(this), blur(this, 0, 0)
{
    state = (KirbyOperate*)operator new(0x444);   /* room for every state */
    state = new (state) KirbyNormal(&work);
    work.pos = startPos;
    work.dir = startDir;
}

/* Kirby_DropItem (defined below): the state switches (Kirby slots 53 .. 67) call it before they replace the state, Kirby_Update too; it drops the
 * copy ability of a state of kind 0x11 .. 0x20 as an item (ItemMgr_Spawn) */

bool Kirby::StartPress()
{
    if (!IsInvincible() && dynamic_cast<KirbyPress*>(state) == NULL) {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbyPress(&work);
        return TRUE;
    }
    return FALSE;
}

/* Kirby slot 54 (vtable 804D2304): switch to KirbyBurn unless IsInvincible() or the current state is a KirbyBurn / KirbyElec */
bool Kirby::StartBurn(u32 frames, F32Value speed, u32 invincibleFrames)
{
    if (!IsInvincible() && dynamic_cast<KirbyBurn*>(state) == NULL &&
        dynamic_cast<KirbyElec*>(state) == NULL) {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbyBurn(&work, frames, speed, invincibleFrames);
        return TRUE;
    }
    return FALSE;
}

bool Kirby::StartFreeze()
{
    if (!IsInvincible() && dynamic_cast<KirbyFreeze*>(state) == NULL) {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbyFreeze(&work);
        return TRUE;
    }
    return FALSE;
}

bool Kirby::StartCrush(u32 kind, const Vec* dir)
{
    KirbyCrush* r;
    if (IsInvincible()) {
        return FALSE;
    }
    r = dynamic_cast<KirbyCrush*>(state);
    if (r != NULL) {
        KirbyCrush_Knock(r, kind, *dir);
    } else {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbyCrush(&work, kind, *dir);
    }
    return TRUE;
}

bool Kirby::StartExplode(u32 frames, const Vec& vel, u16 spinYaw, u16 spinPitch)
{
    if (!IsInvincible() && dynamic_cast<KirbyExplode*>(state) == NULL) {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbyExplode(&work, frames, vel, spinYaw, spinPitch);
        return TRUE;
    }
    return FALSE;
}

bool Kirby::StartStrike(u32 frames, const Vec& vel, u32 spinYaw, u32 spinPitch)
{
    if (!IsInvincible() && dynamic_cast<KirbyStrike*>(state) == NULL) {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbyStrike(&work, frames, vel, spinYaw, spinPitch);
        return TRUE;
    }
    return FALSE;
}

bool Kirby::StartSpin(u32 frames, const Vec& vel, s16 spin)
{
    if (!IsInvincible() && dynamic_cast<KirbySpin*>(state) == NULL) {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbySpin(&work, frames, vel, spin);
        return TRUE;
    }
    return FALSE;
}

bool Kirby::StartSandSpin(u32 frames, const Vec& vel, s16 spin)
{
    if (!IsInvincible() && dynamic_cast<KirbySpin*>(state) == NULL) {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbySandSpin(&work, frames, vel, spin);
        return TRUE;
    }
    return FALSE;
}

void Kirby::StartNumb()
{
    if (state->GetKind() != 13) {
        state->~KirbyOperate();
        new (state) KirbyNumb(&work);
    }
}

void Kirby::StartElec(u32 frames)
{
    if (state->GetKind() != 13) {
        state->~KirbyOperate();
        new (state) KirbyElec(&work, frames);
    }
}

void Kirby::StartConfuse(u32 loopSound)
{
    if (state->GetKind() != 13) {
        state->~KirbyOperate();
        new (state) KirbyConfuse(&work, loopSound);
    }
}

void Kirby::StartShortcut(const Vec& start, const Vec& target, u16 frames)
{
    if (dynamic_cast<KirbyShortcut*>(state) == NULL &&
        work.ground_dist < 1.0f) {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbyShortcut(&work, start, target, frames);
    }
}

/* Kirby slot 66 (vtable 804D2304): switch to KirbySpeedDown unless the current state is one or its BlocksSpeedDown() is set */
u8 Kirby::StartSpeedDown(const Vec* pos)
{
    if (dynamic_cast<KirbySpeedDown*>(state) == NULL && !state->BlocksSpeedDown()) {
        Kirby_DropItem(this, 1);
        state->~KirbyOperate();
        new (state) KirbySpeedDown(&work, pos, 0);
        return TRUE;
    }
    return FALSE;
}

/* Kirby slot 67 (vtable 804D2304): switch to KirbyTransparent */
bool Kirby::StartTransparent()
{
    Kirby_DropItem(this, 1);
    state->~KirbyOperate();
    new (state) KirbyTransparent(&work);
    return 1;
}

static inline bool operator>(f32 a, F32Value b) { return a > b.v; }
static inline void operator-=(f32& a, F32Value b) { a = a - b.v; }

static inline void countdown(f32& t) { if (t > F32ValueOut(0.0f)) t -= UnitFrame(1.0f); }
static inline bool active(f32 t) { return t > F32ValueOut(0.0f); }
/* a tuning value of the star slip */
static inline f32 starSlip(f32* row, f32 handicap, f32 boost) { return blend(row, handicap, boost); }
static inline f32 atFramesRef(KirbyHermitCurve* crv, const F32Value& s, f32 u, f32 t) { return KirbyHermitCurve_Eval<Frames>(crv, s, u, t); }
static inline f32 atFrames(KirbyHermitCurve* crv, f32 u, f32 t, F32Value s) { return atFramesRef(crv, s, u, t); }
static inline f32 atSpeedRef(KirbyHermitCurve* crv, const F32Value& s, f32 u, f32 t) { return KirbyHermitCurve_Eval<KmPerHour>(crv, s, u, t); }
static inline f32 atSpeed(KirbyHermitCurve* crv, f32 u, f32 t, F32Value s) { return atSpeedRef(crv, s, u, t); }
static inline f32 atTurnRef(KirbyHermitCurve* crv, const F32Value& s, f32 u, f32 t) { return KirbyHermitCurve_EvalAt<DegreeUnit>(crv, s, u, t); }
static inline f32 atTurn(KirbyHermitCurve* crv, f32 u, f32 t, F32ValueCopy s) { return atTurnRef(crv, s, u, t); }
static inline f32 atSecondsRef(KirbyHermitCurve* crv, const F32Value& s, f32 u, f32 t) { return KirbyHermitCurve_EvalAt<Seconds>(crv, s, u, t); }
static inline f32 atSeconds(KirbyHermitCurve* crv, f32 u, f32 t, F32Value s) { return atSecondsRef(crv, s, u, t); }

static inline void setSlipMode(Kirby* self)
{
    if (self->state->RepelsItems()) {
        ItemMgr_Absorber_SetMode(&self->absorber, 1);
    } else if (self->state->IsItemPickupOff()) {
        ItemMgr_Absorber_SetMode(&self->absorber, 2);
    } else {
        ItemMgr_Absorber_SetMode(&self->absorber, 0);
    }
}

/* Kirby's per-frame control step (caller: KirbyMgr_Update with KirbyMgr::phase as the mode): mode != 0 reads the control policy,
 * mode 2 also runs the stick, the quick-spin switch and the star-slip parameters; the state gets them
 * through Update / UpdateModel. */
extern "C" void Kirby_Update(Kirby* self, u32 mode)
{
    u8 ctl = 0;
    f32 x = 0.0f;
    f32 y = 0.0f;
    F32Value speed;

    self->racing = mode == 2;
    if (mode != 0) {
        if (self->policy) {
            ctl = self->policy->ReadInput(&x, &y);
        }
        if (self->state->IsInputReversed()) {
            x = -x;
            y = -y;
        }
    }
    if (mode == 2) {
        StickHist_Push(&self->stickHist, x, y);
        if (StickHist_SpinDir(&self->stickHist) != 0 && self->state->CanQuickSpin()) {
            Kirby_DropItem(self, 0);
            f32 n = StickHist_SpinDir(&self->stickHist);
            self->work.turn_speed.v = n * unitPerFrame();
            self->state->~KirbyOperate();
            new (self->state) KirbyQuickSpin(&self->work);
        }
        if (!self->finished) {
            self->raceFrames++;
            self->lapFrames++;
        }
    }
    if (self->IsHumanControlled() && !self->IsRadioControl()) {
        Vec v(x, 0.0f, y);
        if (PSVECMag(&v) > 0.0f) {
            PSVECNormalize(&v, &v);
            f32 a = angleOf(dot(v, self->GetDir()));
            f32 s;
            if (a < 0.1f) {
                s = a / 0.1f;
            } else {
                s = 1.0f;
            }
            x = cross(v, self->GetDir()).y >= 0.0f ? s : -s;
        }
    }
    speed = UnitMPerSecSq(0.0f);
    if (mode == 2 && !self->state->IsStarSlipOff()) {
        KirbyPerform* kp = Kirby_GetParam();
        self->slip.shootSpeed = get(UnitKmPerHour(starSlip(kp->starSlip.shootSpeed, self->GetHandicapClamped(), self->boost)));
        self->slip.airDrag.v = get(UnitPerM(starSlip(kp->starSlip.airDrag, self->GetHandicapClamped(), self->boost)));
        self->slip.spread.v = get(UnitDeg(atSeconds(kp->starSlip.spreadPerDashTime, self->GetHandicapClamped(), self->boost, UnitSec((f32)self->work.dash_frame))));
        self->slip.life.v = get(UnitFrame(starSlip(kp->starSlip.life, self->GetHandicapClamped(), self->boost)));
        f32 r = atSpeed(kp->starSlip.starPerSpeed, self->GetHandicapClamped(), self->boost, UnitMPerFrame(PSVECMag(&self->work.vel)));
        UnitPerSec acc(r);
        acc.v += get(UnitPerSec(atTurn(kp->starSlip.starPerTurn, self->GetHandicapClamped(), self->boost, FL_Abs<MPerFrame>(self->work.turn_speed))));
        acc.v += get(UnitPerSec(atSeconds(kp->starSlip.starPerDashTime, self->GetHandicapClamped(), self->boost, UnitSec((f32)self->work.dash_frame))));
        self->slip.starRate = get(acc);
        KirbyStarSlip_Emit(&self->slip, &self->work.pos, &self->work.dir, &self->work.vel, self->rank);
        self->stardust.activeTime = get(UnitFrame(starSlip(kp->starSlip.activeTime, self->GetHandicapClamped(), self->boost)));
        self->stardust.suction = get(UnitCubicMPerSecSq(starSlip(kp->starSlip.suction, self->GetHandicapClamped(), self->boost)));
        self->stardust.pos = self->work.pos;
        countdown(self->stardust.timer);
        if (active(self->stardust.timer)) {
            f32 r = atFrames(Kirby_GetParam()->starSlip.accel, self->GetHandicapClamped(), self->boost, F32ValueOut(self->stardust.starAge));
            speed = UnitMPerSecSq(r);
        }
    }
    if (!self->state->IsCollisionOff() && !self->state->IsRunEffectOff()) {
        EffectRun_Enable(&self->effectRun);
    } else {
        EffectRun_Disable(&self->effectRun);
    }
    bool visible = !self->state->IsBlurOff();
    self->blur.visible = visible;
    if (!visible) {
        self->blur.count = 0;
    }
    if (mode != 0) {
        self->state->Update(ctl, speed, mode == 2, x);
    }
    self->work.x48 = 1.0f;
    self->work.x44 = 1.0f;
    if (self->work.pos.y < -10.0f) {
        self->work.pos = self->startPos;
        self->work.dir = self->startDir;
        self->work.vel = Vec(0.0f, 0.0f, 0.0f);
    }
    self->state->UpdateModel(ctl, x);
    self->state->UpdateJointAnim();
    self->shadow.visible = !self->state->IsShadowOff();
    f32 scale = 6.0f * (self->work.scale * inM(self->GetCollRadius()));
    self->shadow.pos = self->work.pos;
    self->shadow.scale = scale;
    setSlipMode(self);
    Kirby_TakeItem(self, ItemMgr_Absorber_Update(&self->absorber, &self->work.pos, &self->work.vel, self->boost));
    if (self->state->IsFinished()) {
        self->state->~KirbyOperate();
        new (self->state) KirbyNormal(&self->work);
    }
    setSlipMode(self);
}
inline Vec3& operator*=(Vec3& a, f32 s) { PSVECScale(&a, &a, s); return a; }

inline Vec YVec(f32 y) { return Vec(0.0f, y, 0.0f); }
inline Vec operator*(const f32& s, Vec a) { PSVECScale(&a, &a, s); return a; }
inline f32 Mag(const Vec3& a) { return PSVECMag(&a); }

inline f32 sample(KirbyHermitCurve* tbl, f32 spd, f32 x, const F32Value& a) { return KirbyHermitCurve_Eval<Degrees>(tbl, a, spd, x); }
inline f32 angDeg(f64 v) { f32 a = (f32)v * unitScalar(); return a / unitDeg(); }

inline f32 toSpeed(f32 v) { f32 a = v * unitMPerFrame(); return a / unitKmPerHour(); }
inline f32 fromSpeed(f32 v) { f32 a = v * unitKmPerHour(); return a / unitMPerFrame(); }

inline void playFx(EffectHandle* fx, EffectPos pos)
{
    EffectHandle_Kill(fx, 0);
    EffectSetAt(fx, 0x14, 3, pos);
}
inline f32 scaled(const KirbyScalar& r) { f32 unit = 1.0f; return r.v / (unit * (UnitPow<0>(1.0f) * (UnitPow<1>(1.0f) * UnitPow<0>(1.0f)))); }
static inline f64 fabs_inl(f64 x) { return __fabs(x); }
extern "C" void Kirby_CollideWalls(Kirby* self, const Vec3* start)
{
    f32 t;
    if (self->state->IsCollisionOff() || self->work.var_wall_coll_off_time != 0) return;
    self->state->ApplyGravity();
    Vec q = *start + YVec(scaled(self->work.owner->GetCollRadius()));
    Vec p = self->work.pos + YVec(scaled(self->work.owner->GetCollRadius()));
    const char* name = 0;
    u32 i = 0;
    Vec n;
    f32 bounce;
    f32 friction;
    for (; i < 3; i++) {
        WallQuery r(self->work.owner, q, p, 0.75f * scaled(self->work.owner->GetCollRadius()));
        if (r.found()) {
        n = r.nrm;
        p += dot(r.pos - p, n) * n;
        f32 lift = 0.1f;
        q = r.pos + n * lift;
        p += n * lift;
        q += n * lift;
        bounce = r.bounce;
        friction = r.friction;
        name = r.getName();
        } else {
            break;
        }
    }
    if (i == 0) return;
    if (i == 3) {
        self->work.pos = *start;
        self->work.vel = Vec(0.0f, 0.0f, 0.0f);
        return;
    }
    self->work.pos = p - YVec(0.75f * scaled(self->work.owner->GetCollRadius()));
    t = dot(self->work.vel, n);
    if (!(t < 0.0f)) return;
    KirbyPerformBasic* tbl = &Kirby_GetParam()->basic[self->work.pushing];
    f32 a = angleOf(dot(-self->work.dir, n));
    f32 w = sample(tbl->wallReflect, self->GetHandicapClamped(), self->boost, F32ValueOut(a * unitScalar()));
    Vec v = dot(self->work.vel, n) * n;
    Vec d = self->work.vel - v;
    if (strncmp(name, "WALL_HASHIRA", 12) != 0) {
        u8 flip = 0;
        f32 a2;
        t = Mag(d);
        if (t > 0.0f) {
            Vec dn = d * (1.0f / t);
            ResultRoute g(self->work.pos);
            if (dot(g.dir, dn) < 0.0f) {
                dn = -dn;
            }
            if (cross(g.dir, n).y >= 0.0f) flip = 1;
            a2 = angleOf(dot(self->work.dir, dn));
        } else {
            a2 = 0.0f;
        }
        if (toSpeed(Mag(v)) >= Kirby_GetParam()->hitStopMinWallSpeed) {
            if (angDeg(fabs_inl(a2 - 1.5707964f)) < Kirby_GetParam()->hitStopMinWallAngle) {
                self->work.hit_stop = Kirby_GetParam()->wallHitStop;
                f32 ahead = 2.0f;
                Vec e = q + self->work.dir * ahead;
                Vec f = -self->work.dir;
                Vec up(0.0f, 1.0f, 0.0f);
                Vec s = cross(Vec(0.0f, 1.0f, 0.0f), f);
                e.y += 1.6f;
                playFx(&self->effect, *(EffectPos*)&e);
                EffectHandle_SetOrientation(&self->effect, &f, &s, &up);
            }
        }
        v *= bounce * w;
        if (toSpeed(Mag(v)) >= Kirby_GetParam()->wallReflectSpeedLimit) {
            PSVECNormalize(&v, &v);
            v *= fromSpeed(Kirby_GetParam()->wallReflectSpeedLimit);
        }
        if (self->state->GetKind() == 7) {
            v = Vec(0.0f, 0.0f, 0.0f);
        }
        self->work.vel = d * (1.0f - friction) - v;
        if (t > 0.0f) {
            f32 r = sample(tbl->wallAccelFix, self->GetHandicapClamped(), self->boost, F32ValueOut(a2 * unitScalar()));
            if (r < self->work.wall_accel_fix) self->work.wall_accel_fix = r;
        } else {
            self->work.wall_accel_fix = 1.0f;
        }
        if (!self->state->IsWallAngleFixOff() && dot(self->work.dir, n) < 0.0f && t > 0.0f) {
            f32 r = sample(tbl->wallAngleFix, self->GetHandicapClamped(), self->boost, F32ValueOut(a2 * unitScalar()));
            r *= unitDeg();
            self->work.wall_angle_fix = r / unitScalar();
            if (flip) self->work.wall_angle_fix = -self->work.wall_angle_fix;
        } else {
            self->work.wall_angle_fix = 0.0f;
        }
        self->work.wall_frame = 0;
    }
    f32 m = Mag(v);
    t = m;
    KirbySound_PlayWallHit(&self->work.sound, F32ValueOut(m * unitMPerFrame()));
    t = toSpeed(t) / 50.0f;
    t = max_(t, 0.0f);
    t = min_(t, 1.0f);
    self->work.var_event_rumble.setScale(t);
}

inline bool isNear(f32 d) { return d < Kirby_GetParam()->groundHeight; }

extern "C" void Kirby_CollideGround(Kirby* self)
{
    if (!self->state->IsCollisionOff()) {
        Vec n;
        self->work.ground_hit = 0;
        self->work.carry_vel = Vec(0.0f, 0.0f, 0.0f);
        self->work.ground_drag[1] = 1.0f;
        self->work.ground_drag[0] = 1.0f;
        GroundQuery r(self->work.owner, self->work.pos, 1, inM(self->work.owner->GetCollRadius()));
        if (r.height < 0.0f) {
            self->work.pos = r.pos;
            self->work.ground_kind = r.ground;
            n = r.bumpNormal[self->work.pushing];
            if (dot(self->work.vel, n) < 0.0f) {
                f32 y = self->work.vel.y; Vec up(0.0f, y, 0.0f);
                Vec h = self->work.vel - up;
                if (self->work.airborne) {
                    f32 a = 2.0f * (3.1415927f * HSD_Randf());
                    self->work.wobble_vel_x = 10.0f * (self->work.vel.y * Kirby_cos(a));
                    self->work.wobble_vel_z = 10.0f * (self->work.vel.y * Kirby_sin(a));
                }
                self->work.vel = h * self->state->GetGroundFriction() - up * self->state->GetGroundBounce();
            }
            self->work.ground_hit = 1;
            self->work.ground_drag[0] = r.friction[0];
            self->work.ground_drag[1] = r.friction[1];
            if (r.part->ref->src != 0 && isNear(r.height)) {
                char* nm = r.part->ref->src[-1];
                self->work.ground_name = nm ? nm : "";
                if (self->work.ground_dist > Kirby_GetParam()->groundHeight) {
                    KirbySound_PlayLanding(&self->work.sound, self->work.ground_name);
                }
            } else {
                self->work.ground_name = 0;
            }
        }
        f32 follow = 0.1f;
        self->work.ground_normal += (n - self->work.ground_normal) * follow;
        PSVECNormalize(&self->work.ground_normal, &self->work.ground_normal);
        self->work.ground_dist = r.height;
        self->work.airborne = self->work.ground_dist > Kirby_GetParam()->groundHeight;
        if (!self->work.airborne) {
            self->work.air_frame = 0;
            self->work.jumping = 0;
        }
        if (self->work.ground_dist > 0.5f) {
            self->work.land_frame = 0;
        }
    }
}

#include "msl/trig_inline.h"

f32 Kirby_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

f32 Kirby_cos(f32 x)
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

extern "C" void Kirby_OnBump(Kirby* self)
{
}

extern "C" void Kirby_DropItem(Kirby* self, u8 noPickup) {
    s32 id = -1;

    switch (self->GetStateKind()) {
    case 0x11: id = 2; break;
    case 0x12: id = 3; break;
    case 0x13: id = 5; break;
    case 0x14: id = 4; break;
    case 0x15: id = 0xe; break;
    case 0x16: id = 0xa; break;
    case 0x17: id = 0xb; break;
    case 0x18: id = 0x13; break;
    case 0x19: id = 0xd; break;
    case 0x1a: id = 0x10; break;
    case 0x1b: id = 0; break;
    case 0x1c: id = 6; break;
    case 0x1d: id = 1; break;
    case 0x1e: id = 8; break;
    case 0x1f: id = 7; break;
    case 0x20: id = 9; break;
    }
    if (id == -1) {
        return;
    }
    ItemMgr_Spawn(GetItemMgr(), id, self->GetPos() + Vec(0.0f, 1.0f, 0.0f), Vec(0.1f * -self->work.dir.x, 0.4f, 0.1f * -self->work.dir.z), noPickup, 0);
}

inline KirbyKusdama::KirbyKusdama(KirbyWork* w) : KirbyNormal(w)
{
    ItemBall_Start(GetItemBall());
    CommicSign_Show(&work->sign, 0, -1);
}
inline KirbyLantern::KirbyLantern(KirbyWork* w) : KirbyNormal(w)
{
    s32 time = TopRideItem_GetDataBase()->lantern.time;
    EffectLantern* lantern = &work->lantern;

    lantern->var_active = time;
    lantern->time = time;
    lantern->state = 1;
    lantern->timer = 60;
    HSD_JObjReqAnimAll(lantern->jobj, 0.0f);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_lantern_get, 0);
    CommicSign_Show(&work->sign, 0, -1);
}
inline KirbyUshiroyurerun::KirbyUshiroyurerun(KirbyWork* w) : KirbyNormal(w)
{
    EffectRearHide_SetTime(&work->rearHide, TopRideItem_GetDataBase()->ushiroyurerun.time);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_usiroyure_get, 0);
    CommicSign_Show(&work->sign, 0, -1);
}

extern "C" void Kirby_TakeItem(Kirby* self, s32 state) {
    if (state >= 0 && state < 0x16) {
        switch (state) {
        case 0:
            self->state->~KirbyOperate();
            new (self->state) KirbyHammer(&self->work);
            break;
        case 1:
            self->state->~KirbyOperate();
            new (self->state) KirbyDebron(&self->work);
            break;
        case 2:
            self->state->~KirbyOperate();
            new (self->state) KirbySpeedUp(&self->work);
            break;
        case 3:
            self->state->~KirbyOperate();
            new (self->state) KirbySpeedDown(&self->work, 0, 0);
            break;
        case 4:
            self->state->~KirbyOperate();
            new (self->state) KirbyFootbas(&self->work);
            break;
        case 5:
            self->state->~KirbyOperate();
            new (self->state) KirbyChargeUp(&self->work);
            break;
        case 6:
            self->state->~KirbyOperate();
            new (self->state) KirbyCandy(&self->work);
            break;
        case 7:
            self->state->~KirbyOperate();
            new (self->state) KirbyGikonoko(&self->work);
            break;
        case 8:
            self->state->~KirbyOperate();
            new (self->state) KirbyDrill(&self->work);
            break;
        case 9:
            self->state->~KirbyOperate();
            new (self->state) KirbyCoolen(&self->work);
            break;
        case 10:
            self->state->~KirbyOperate();
            new (self->state) KirbyMissile(&self->work);
            break;
        case 11:
            self->state->~KirbyOperate();
            new (self->state) KirbyFire(&self->work);
            break;
        case 12:
            self->state->~KirbyOperate();
            new (self->state) KirbyKusdama(&self->work);
            break;
        case 13:
            self->state->~KirbyOperate();
            new (self->state) KirbyBomb(&self->work);
            break;
        case 14:
            self->state->~KirbyOperate();
            new (self->state) KirbyFumdon(&self->work);
            break;
        case 15:
            self->state->~KirbyOperate();
            new (self->state) KirbyLantern(&self->work);
            break;
        case 16:
            self->state->~KirbyOperate();
            new (self->state) KirbyMike(&self->work);
            break;
        case 17:
            self->StartClacco();
            break;
        case 18:
            self->state->~KirbyOperate();
            new (self->state) KirbyDareyanen(&self->work);
            break;
        case 19:
            self->state->~KirbyOperate();
            new (self->state) KirbySmoke(&self->work);
            break;
        case 20:
            self->state->~KirbyOperate();
            new (self->state) KirbyPiyorin(&self->work);
            break;
        case 21:
            self->state->~KirbyOperate();
            new (self->state) KirbyUshiroyurerun(&self->work);
            break;
        }
        self->pickedItem = state;
        SoundHandle_Play(&self->sound, SFX_a2d_item_get, 0);
        self->work.var_event_rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\203A\203C\203e\203\200\203Q\203b\203g"), 0);
    }
}

class KirbyClacco;  /* a declaration of a type here, so that play stands ahead of StartClacco */

void Kirby::StartClacco()
{
    state->~KirbyOperate();
    new (state) KirbyClacco(&work);
}

KirbyClacco::KirbyClacco(KirbyWork* w) : KirbyNormal(w)
{
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_thunder_get, 0);
    KurakkoMgr_Add(GetKurakkoMgr(), work->owner);
    CommicSign_Show(&work->sign, 0, -1);
}

/* one more kurakko of the Kirby's, while there are fewer than four */
extern "C" void KurakkoMgr_Add(KurakkoMgr* self, KirbyHandle* kirby)
{
    if (4 - self->list.size() != 0) {
        KurakkoMgr::Kurakko kurakko(kirby);
        self->list.push_back(kurakko);
    }
}

inline KirbyGrind::KirbyGrind(KirbyWork* w) : KirbyDamage(w, 0) {
    work->rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "最大チャージ"), 1);
    work->blink_time = 0;
}

/* KirbyHandle::StartGrind (vtable 804D2304): KirbySound_PlayLightRailIn on work.sound, then the state switch to KirbyGrind */
inline void Kirby::StartGrind()
{
    KirbySound_PlayLightRailIn(&work.sound);
    state->~KirbyOperate();
    new (state) KirbyGrind(&work);
}

/* KirbyHandle::EndGrind: -> KirbyNormal */
inline void Kirby::EndGrind()
{
    KirbySound_PlayLightRailOut(&work.sound);
    state->~KirbyOperate();
    new (state) KirbyNormal(&work);
}

inline void Kirby::StartDoodlebug()
{
    state->~KirbyOperate();
    new (state) KirbyDoodlebug(&work);
}

/* KirbyHandle::StartDoodlebugOut (vtable 804D2304) */
inline void Kirby::StartDoodlebugOut(const Vec& mid, const Vec& end, u16 leg1, u16 leg2)
{
    state->~KirbyOperate();
    new (state) KirbyDoodlebugOut(&work, mid, end, leg1, leg2);
}

/* KirbyHandle::StartWhirlpool (vtable 804D2304) */
inline void Kirby::StartWhirlpool(const Vec& mid, const Vec& end, u16 leg1, u16 leg2)
{
    state->~KirbyOperate();
    new (state) KirbyWhirlpool(&work, mid, end, leg1, leg2);
}

inline KirbyNormal::~KirbyNormal() { KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_RUN_LOOP", 0); }
inline KirbyClacco::~KirbyClacco() {}

/* behind everything: its class record stands with the kurakko's table */
inline KurakkoMgr::Kurakko* KurakkoMgr::Kurakko::GetNext() const { return dynamic_cast<KurakkoMgr::Kurakko*>(next); }
