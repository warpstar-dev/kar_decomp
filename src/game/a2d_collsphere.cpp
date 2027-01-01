
#include "types.h"
#include "game/a2d_vec3.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "msl/ansi_files.h"
#include "game/a2d_effector.h"
#include "game/heap.h"
#include "game/kar_cpp.h"

/* std::bitset<5>::test on CollSphere.hitMask */
static inline BOOL testBit(const u32* w, u32 n)
{
    if (n >= 5) {
        fprintf((struct _FILE*)&__files[2], (char*)"index out of range of bitset::test");
        abort();
    }
    return (*w & (1 << n)) != 0;
}

static inline CollSphere* first(void)
{
    return dynamic_cast<CollSphere*>(ObjCollect<CollSphere>::head);
}

static inline CollSphere* next(CollSphere* s)
{
    return s->nextT();
}

void CollSphereMgr::Update()
{
    CollSphere* r;
    CollSphere* o;
    Vec3 prev;

    for (r = first(); r != NULL; r = next(r)) {
        r->fn_PreUpdate();
        r->hitSphere = 0;
    }
    for (r = first(); r != NULL; r = next(r)) {
        prev = r->center;
        PSVECAdd(&r->center, &r->velocity, &r->center);
        if (r->active) {
            for (o = next(r); o != NULL; o = next(o)) {
                if (o->active && testBit(&r->hitMask, o->type) && testBit(&o->hitMask, r->type)) {
                    CollSphere_CollideSphere(r, o);
                }
            }
            CollSphere_CollideCourse(r, &prev);
        }
    }
}

CollSphere::CollSphere(u32 type)
    : Sphere(0.0f), type(type), active(1), hitMask(0), velocity(0.0f, 0.0f, 0.0f), elasticity(0.5f), friction(0.5f), push(0.0f, 0.0f, 0.0f),
      var_dead(0), hitSphere(0)
{
    if (type == 1) {
        hitMask |= 1;
        hitMask |= 0x10;
    } else if (type != 2) {
        hitMask |= 2;
    }
}

inline Sphere::Sphere(const Vec& center, f32 radius) : center(center), radius(radius) {}

CollSphere::CollSphere(const CollSphere& o)
    : Sphere(o.center, o.radius), type(o.type), active(o.active), hitMask(o.hitMask), velocity(o.velocity), elasticity(o.elasticity),
      friction(o.friction), push(o.push), var_dead(o.var_dead), hitSphere(o.hitSphere) {}

namespace m_80324678 {

inline Vec operator*(Vec a, const f32& s) { PSVECScale(&a, &a, s); return a; }
inline Vec operator-(Vec a, const Vec3& b) { PSVECSubtract(&a, &b, &a); return a; }

inline f32 Dot(const Vec3& a, const Vec3& b) { return PSVECDotProduct(&a, &b); }

/* CollSphereMgr::Update's pair hit: two overlapping spheres are pushed apart along the line between their centres and
 * exchange their velocity along it (if they approach), then each records (hitSphere) and is told (onSphereHit) of the other */
#pragma push
inline f32 Mag(const Vec& a) { return PSVECMag(&a); }
extern "C" void CollSphere_CollideSphere(CollSphere* a, CollSphere* b)
{
    f32 dist = Mag(a->center - b->center);
    if (dist < a->radius + b->radius) {
        Vec dir = b->center - a->center;
        if (!(PSVECMag(&dir) <= 0.0f)) {
            f32 dp;
            PSVECNormalize(&dir, &dir);
            f32 half = 0.5f;
            a->center -= (dir * (a->radius + b->radius - dist)) * half;
            b->center += (dir * (a->radius + b->radius - dist)) * half;
            dp = Dot(b->velocity - a->velocity, dir);
            if (dp < 0.0f) {
                Vec n = dir * (1.0f / PSVECMag(&dir));
                f32 two = 2.0f;
                a->velocity += n * two * dp;
                b->velocity -= n * two * dp;
            }
        }
        a->hitSphere = b;
        b->hitSphere = a;
        a->OnSphereHit(b);
        b->OnSphereHit(a);
    }
}
#pragma pop
} /* namespace m_80324678 */

#include "game/pobjdesc.h"

inline Vec operator*(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }
inline Vec operator*(const f32& s, Vec a) { PSVECScale(&a, &a, s); return a; }
inline Vec operator-(Vec a, const Vec3& b) { PSVECSubtract(&a, &b, &a); return a; }
inline Vec operator+(Vec a, const Vec3& b) { PSVECAdd(&a, &b, &a); return a; }
inline f32 Dot(const Vec3& a, const Vec3& b) { return PSVECDotProduct(&a, &b); }

/* the ray hit: the Course's SegmentQuery (game/a2d_base.h), owned here: its delete frees the hit and the
 * triangle */

static inline SegmentQuery* newHit(CollSphere* self, const Vec& pos, const Vec& cur)
{
    return new SegmentQuery(pos, cur, self->type == 2, self->HitsWater(), self->type != 1 && self->type != 3, self->radius);
}

/* CollSphereMgr::Update's course hit of a sphere it has moved: up to three segment queries from its old position to its centre,
 * each sliding the centre along the hit; then the bounce (elasticity / friction) on the last hit's normal and its push */
extern "C" void CollSphere_CollideCourse(CollSphere* self, const Vec3* start)
{
    u32 i;
    Vec n;
    Vec cur;
    Vec pos;

    self->push.x = 0.0f;
    self->push.y = 0.0f;
    self->push.z = 0.0f;
    pos = *start;
    kar::auto_ptr<SegmentQuery> hit;
    cur = self->center;
    kar::auto_ptr<SegmentQuery> prev;
    for (i = 0; i < 3; i++) {
        hit = kar::auto_ptr<SegmentQuery>(newHit(self, pos, cur));
        if (hit->hit == NULL) {
            break;
        }
        n = hit->nrm;
        cur += Dot(hit->pos - cur, n) * n;
        pos = hit->pos;
        f32 lift = 0.1f;
        cur += lift * n;
        pos += lift * n;
        { SegmentQuery* t = hit.release(); prev.reset(t); }
    }
    if (i != 0) {
        if (i == 3) {
            self->center = *start;
            self->velocity.x = 0.0f;
            self->velocity.y = 0.0f;
            self->velocity.z = 0.0f;
        } else {
            self->center = cur;
            if (Dot(self->velocity, n) < 0.0f) {
                self->push = prev->push;
                Vec v = self->velocity - self->push;
                Vec t = Dot(v, n) * n;
                Vec w = v - t;
                v = w * (1.0f - self->friction) - t * self->elasticity;
                self->velocity = self->push + v;
            }
        }
        self->OnCourseHit(prev.get());
    }
}
