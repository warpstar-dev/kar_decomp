/* The Kirby effectors: KirbyEffector's walks, KirbyEffector::Effector's update (the Kirby collection pass), and each
 * effector's apply (game/a2d_effector.h). Their outlines, hit tests and dtors are inline in the classes. */
#include "types.h"
#include "game/kar_vec.h"
#include "dolphin/mtx.h"
#include "game/a2d_kirby.h"
#include "game/a2d_effector.h"
#include "msl/trig_inline.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/objcollect.h"

extern "C" {
void KirbyEffector_Update(KirbyEffector* self)
{
    KirbyEffector::Effector* o;
    for (o = dynamic_cast<KirbyEffector::Effector*>(ObjCollect<KirbyEffector::Effector>::head); o != NULL; o = o->nextT()) {
        o->update();
    }
}

void KirbyEffector_Draw(KirbyEffector* self)
{
    KirbyEffector::Effector* o;
    for (o = dynamic_cast<KirbyEffector::Effector*>(ObjCollect<KirbyEffector::Effector>::head); o != NULL; o = o->nextT()) {
        if (o->armed) {
            o->draw();
        }
    }
}

KirbyHandle* KirbyEffector_Effector_PopHit(KirbyEffector::Effector* self, s32 i)
{
    KirbyHandle* hit = self->hits[i];
    self->hits[i] = 0;
    return hit;
}

f32 KirbyEffector_sin(f32);
f32 KirbyEffector_cos(f32);
}

/* the sphere the slot-8 pass builds around each Kirby */
inline Sphere::Sphere(const Vec& c, f32 r) : center(c), radius(r) {}

static inline Vec operator-(Vec a, const Vec& b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
}

static inline Vec operator-(Vec a, const Vec3& b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
}

static inline Vec operator*(Vec a, f32 s)
{
    PSVECScale(&a, &a, s);
    return a;
}

static inline Vec scaleR(const Vec& v, f32 s) { Vec a = v; PSVECScale(&a, &a, s); return a; }

static inline f32 dot(const Vec& a, const Vec& b) { return PSVECDotProduct(&a, &b); }

static inline F32ValueOut operator-(F32Value a, F32Value b) { return F32ValueOut(a.v - b.v); }
static inline F32ValueOut operator*(f32 b, F32ValueOut a) { return F32ValueOut(a.v * b); }
static inline F32ValueOut operator/(F32ValueOut a, f32 b) { return F32ValueOut(a.v / b); }
static inline F32ValueOut operator+(F32ValueOut a, F32Value b) { f32 r = b.v; r = a.v + r; return F32ValueOut(r); } /* two-def r: not forwarded past the k calls */

static inline f32 sqmag(Vec v) { return PSVECSquareMag(&v); }

/* the two spheres touch: the distance of the centres against the radii */
static inline bool overlap(Sphere& a, Sphere& b)
{
    f32 dist = sqmag(b.GetCenter() - a.GetCenter());
    return dist < b.GetRadius() * b.GetRadius() + a.GetRadius() * a.GetRadius();
}

static inline f32 dot(Vec a, const Vec3& b) { return PSVECDotProduct(&a, &b); }

inline bool EffectorTire::hitTest(Sphere* kirby) { return overlap(*this, *kirby); }
inline bool EffectorShortcut::hitTest(Sphere* kirby) { return overlap(*this, *kirby); }
inline bool EffectorSpin::hitTest(Sphere* kirby) { return overlap(*this, *kirby); }
inline bool EffectorExplode::hitTest(Sphere* kirby) { return overlap(*this, *kirby); }
inline bool EffectorPress::hitTest(Sphere* kirby) { return overlap(*this, *kirby) && dot(kirby->GetCenter() - GetCenter(), dir) > 0.0f; }

/* KirbyEffector::Effector slot 8 (most effectors keep it): while armed, collect the Kirbys whose sphere slot 10 hits and
 * slot 11 takes */
void KirbyEffector::Effector::update()
{
    KirbyHandle* o;
    s32 n;
    if (armed == 0) {
        return;
    }
    n = 0;
    for (o = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); o != NULL; o = o->nextT()) {
        const KirbyScalar& rr = o->GetCollRadius();
        f32 r = rr.v / unitM();
        const Vec& p = o->GetPos();
        Sphere s(p, r);
        if (hitTest(&s) && apply(o)) {
            hits[n++] = o;
            hitCount++;
        }
    }
}

/* EffectorPress slot 11: a Kirby that is not the user is pressed (StartPress) unless it is in a state that resists it */
bool EffectorPress::apply(KirbyHandle* o)
{
    if (!o->IsInvincible() && owner != o->GetPlayer() && o->GetStateKind() != 0x1d && o->GetStateKind() != 2 && o->GetStateKind() != 8 && o->GetStateKind() != 0xa) {
        return o->StartPress();
    }
    return 0;
}

/* EffectorDrill slot 11 (vtables.json): another Kirby is crushed (StartCrush) along the axis end - start */
bool EffectorDrill::apply(KirbyHandle* o)
{
    if (!o->IsInvincible() && owner != o->GetPlayer() && o->GetStateKind() != 8) {
        Vec d = GetEnd() - GetStart();
        PSVECNormalize(&d, &d);
        o->StartCrush(0, &d);
        return 1;
    }
    return 0;
}

/* EffectorGikonoko slot 11 (vtables.json): another Kirby is crushed (StartCrush) along the axis end - start */
bool EffectorGikonoko::apply(KirbyHandle* o)
{
    if (!o->IsInvincible() && owner != o->GetPlayer() && o->GetStateKind() != 8) {
        Vec d = GetEnd() - GetStart();
        PSVECNormalize(&d, &d);
        o->StartCrush(1, &d);
        return 1;
    }
    return 0;
}

/* EffectorExplode slot 11 (__vt__15EffectorExplode): the owner test, then KirbyHandle slot 57 with the knock-back. */
bool EffectorExplode::apply(KirbyHandle* o)
{
    if (!o->IsInvincible() && owner != o->GetPlayer() && o->GetStateKind() != 8) {
        Vec d = o->GetPos() - GetCenter();
        f32 t;
        Vec n(d);
        n.y = 0.0f;
        PSVECNormalize(&n, &n);
        n.y = KirbyEffector_sin(knockAngle / unitScalar());
        f32 c = unitScalar();
        n.x *= KirbyEffector_cos(knockAngle / c);
        n.z = n.z * (KirbyEffector_cos(knockAngle / unitScalar()));
        t = knockSpeed;
        f32 k = unitMPerFrame();
        return o->StartExplode(knockStun, scaleR(n, t / k), hitSpinYaw, hitSpinPitch);
    }
    return 0;
}

/* the sine pair (C, as in empass.c) */

extern "C" f32 KirbyEffector_cos(f32 x)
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

extern "C" f32 KirbyEffector_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

/* EffectorSpin slot 11 (__vt__12EffectorSpin): knock the touched Kirby away from the sphere's center */
bool EffectorSpin::apply(KirbyHandle* t)
{
    if (!t->IsInvincible() && owner != t->GetPlayer() && t->GetStateKind() != 2 && t->GetStateKind() != 8) {
        Vec n = t->GetPos() - GetCenter();
        PSVECNormalize(&n, &n);
        f32 r = knockSpeed.v;
        f32 one = 1.0f;
        f32 s = UnitPow<1>(1.0f) * UnitPow<0>(1.0f) * UnitPow<-1>(0.016666668f) * one;
        f32 q = r / s;
        return t->StartSpin(knockStun, n * q, hitSpin);
    }
    return 0;
}

/* EffectorSandSpin slot 11 (__vt__16EffectorSandSpin): knock the touched Kirby away from the sphere's center */
bool EffectorSandSpin::apply(KirbyHandle* t)
{
    if (t->IsInvincible() == 0 && owner != t->GetPlayer() && t->GetStateKind() != 2 && t->GetStateKind() != 8) {
        Vec a = t->GetPos() - GetCenter();
        Vec n = a;
        PSVECNormalize(&n, &n);
        f32 x = knockSpeed.v;
        f32 f = unitMPerFrame();
        t->StartSandSpin(knockStun, scaleR(n, x / f), hitSpin);
        return 1;
    }
    return 0;
}

/* EffectorWhirlpool slot 8: count catchWait down, then update__Q213KirbyEffector8EffectorFv's pass (the Kirbys taken go to hits as a byte walk:
 * indexing, or a pointer to hits, changes the code) */
void EffectorWhirlpool::update()
{
    KirbyHandle* o;
    s32 off;
    s32 n;
    if (catchWait != 0) {
        catchWait--;
    }
    if (armed == 0) {
        return;
    }
    n = 0;
    for (o = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); o != NULL; ) {
        {
            const KirbyScalar& rr = o->GetCollRadius();
            f32 r = rr.v / unitM();
            const Vec& p = o->GetPos();
            Sphere s(p, r);
            if (static_cast<KirbyEffector::Effector*>(this)->hitTest(&s) && static_cast<KirbyEffector::Effector*>(this)->apply(o)) {
                off = n + 0x10; n += 4; *(KirbyHandle**)((u8*)this + off) = o;
                hitCount++;
            }
        }
        { KirbyHandle* nx = o->nextT(); o = nx; }
    }
}

/* EffectorWhirlpool slot 11: a Kirby is caught (StartWhirlpool between the two joint positions) once catchWait has run out */
bool EffectorWhirlpool::apply(KirbyHandle* o)
{
    if (!o->IsInvincible()) {
        if (catchWait == 0) {
            o->StartWhirlpool((const Vec&)mid, (const Vec&)endPos, holdTime, throwTime);
            catchWait = 3;
            return 1;
        }
    }
    return 0;
}

/* EffectorBlowCylinder slot 11: push the Kirby along the axis at the speed interpolated from startSpeed to endSpeed */
bool EffectorBlowCylinder::apply(KirbyHandle* o)
{
    if (o->IsInvincible()) {
        return 0;
    }
    Vec d = GetEnd() - GetStart();
    PSVECNormalize(&d, &d);
    f32 t = (((dot(o->GetPos() - GetStart(), d) * (endSpeed - startSpeed)) / dot(GetEnd() - GetStart(), d)) + startSpeed).v;
    f32 k = unitMPerFrame();
    o->SetCarryVel(d * (t / k));
    return 1;
}

/* EffectorShortcut slot 8: count wait down, then update__Q213KirbyEffector8EffectorFv's pass (byte walk as update__17EffectorWhirlpoolFv) */
void EffectorShortcut::update()
{
    KirbyHandle* o;
    s32 off;
    s32 n;
    if (wait != 0) {
        wait--;
    }
    if (armed == 0) {
        return;
    }
    n = 0;
    for (o = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); o != NULL; ) {
        {
            const KirbyScalar& rr = o->GetCollRadius();
            f32 r = rr.v / unitM();
            const Vec& p = o->GetPos();
            Sphere s(p, r);
            if (static_cast<KirbyEffector::Effector*>(this)->hitTest(&s) && static_cast<KirbyEffector::Effector*>(this)->apply(o)) {
                off = n + 0x10; n += 4; *(KirbyHandle**)((u8*)this + off) = o;
                hitCount++;
            }
        }
        { KirbyHandle* nx = o->nextT(); o = nx; }
    }
}

/* EffectorShortcut slot 11: send the Kirby on KirbyShortcut (StartShortcut: its position, target, speed) once wait is 0 */
bool EffectorShortcut::apply(KirbyHandle* o)
{
    if (!o->IsInvincible() || o->GetStateKind() == 0x1c) {
        if (wait == 0) {
            o->StartShortcut(o->GetPos(), (const Vec&)target, speed);
            wait = 3;
            return 1;
        }
    }
    return 0;
}

/* EffectorTire slot 11 (vtables.json): another Kirby that runs into the tire slows down (StartSpeedDown, KirbySpeedDown
 * at the tire's center); the tire is spent (Effector::armed) */
bool EffectorTire::apply(KirbyHandle* o)
{
    if (!o->IsInvincible()) {
        if (owner != o->GetPlayer()) {
            if (o->StartSpeedDown(&GetCenter())) {
                armed = 0;
                return 1;
            }
        }
    }
    return 0;
}
