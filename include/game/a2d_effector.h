#ifndef _GAME_A2D_EFFECTOR_H_
#define _GAME_A2D_EFFECTOR_H_

/*
 * The Kirby effectors and the sphere shape they carry (names from the RTTI):
 *   KirbyEffector                    : Singleton<KirbyEffector>               (vtable 804BE0A0) the owner
 *   KirbyEffector::Effector          : ObjCollect<KirbyEffector::Effector>    (__vt__Q213KirbyEffector8Effector 804D7700, base 804BF4DC)
 *   SphereBase                                                                (__vt__10SphereBase: the vtable Sphere's ctor
 *                                                                             stores first, before __vt__6Sphere)
 *   Sphere                           : SphereBase                             (__vt__6Sphere 804BDB74)
 *   EffectorSpin                     : KirbyEffector::Effector, Sphere (+0x24) (__vt__12EffectorSpin 804D743C; the
 *                                                                             Sphere part's vtable is +0x38 in it)
 *   EffectorSandSpin                 : EffectorSpin                           (804D73DC)
 *   EffectorTire / Shortcut / Explode / Press : KirbyEffector::Effector, Sphere (+0x24)
 *                                     (804D7104 / 804D719C / 804D74D0 / 804D76A0)
 *   CylinderBase                                                              (__vt__12CylinderBase)
 *   Cylinder                         : CylinderBase                           (__vt__8Cylinder 804BF3C0)
 *   EffectorElec / Burn / BlowCylinder / Whirlpool / Gikonoko / Drill / Freeze : KirbyEffector::Effector, Cylinder
 *                                     (+0x24) (804BF1B0 / 804BF424 / 804D7260 / 804D7300 / 804D7568 / 804D7604 /
 *                                     804DC868)
 * Every derived effector's second-base vtable is +0x38 in its own (the dtors store it).
 * Layouts from the inline ctors KirbyFootbas::KirbyFootbas and KirbyCandy::KirbyCandy
 * expand, and from the Sphere slots: slot 0 Sphere::GetCenter returns &center, slot 1 Sphere::GetRadius radius, slot 6
 * Sphere::SetCenter copies a Vec3 into center, slot 7 Sphere::SetRadius sets radius; SphereBase::Hit tests two spheres by
 * center distance and radius; SphereBase::Print prints center x/y/z and radius.
 * Cylinder from the ctor the KirbyDrill / KirbyGikonoko / KirbyCoolen effectors expand and from its slots: 0
 * GetStart__8CylinderFv returns &start, 1 GetEnd__8CylinderFv &end, 2 GetStartRadius__8CylinderFv startRadius, 3
 * GetEndRadius__8CylinderFv endRadius, 8 SetEnds__8CylinderFRC3VecRC3Vec sets start and end, 6 CylinderBase::Print
 * prints "(start) startRadius - (end) endRadius". The effectors' own members from their ctors
 * (__ct__11KirbyDebronFP9KirbyWork: EffectorPress; __ct__10KirbyDrillFP9KirbyWork / __ct__16EffectorGikonokoFv /
 * KirbyCoolen::KirbyCoolen: Drill / Gikonoko / Freeze) and the owner tests of their slot 11 (EffectorPress::apply
 * Press, EffectorDrill::apply Drill, EffectorGikonoko::apply Gikonoko, apply__14EffectorFreezeFP11KirbyHandle Freeze:
 * `owner != kirby->GetPlayer()`); EffectorTire's from __ct__14KirbySpeedDownFP9KirbyWorkPC3VecPC3Vec;
 * EffectorBlowCylinder's and EffectorWhirlpool's from their own inline ctors.
 * CollSphere : Sphere, ObjCollect<CollSphere> (+0x14) (__vt__10CollSphere 804BDBE8, the ObjCollect part's vtable +0x28
 * in it): the collision sphere an item / enemy / ember / smoke / missile is built on (the RTTI of ItemMgr::Item,
 * SmokeMgr::Smoke, EmberMgr::Ember, MineMgr::Mine, MissileMgr::Missile lists it as their first base). Layout from its
 * ctor CollSphere(u32) (CollSphere::CollSphere: Sphere level with the TU's 0.0f, ObjCollect level, own vtable, then
 * type = the argument, active = 1, hitMask (argument 1: |= 0x11, else argument != 2: |= 2), velocity..push the TU's
 * 0.0f / 0.5f, var_dead / hitSphere 0) and the copy ctor CollSphere::CollSphere; slot 12 CollSphere::fn_IsDead returns
 * var_dead, slot 13 CollSphere::fn_SetDead sets it to 1; ItemMgr::Item's ObjCollect-part slot ItemMgr::Item::OnSphereHit
 * takes PSVECMag of velocity. Its dtor is __dt__10CollSphereFv; A2D_DT_COLLSPHERE expands it inside an owner's dtor.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/objcollect.h"
#include "game/a2d_base.h"     /* KirbyEffector, ItemMgr, EmberMgr */
#include "game/a2d_effect.h"   /* EffectHandle */
#include "game/a2d_shadow.h"   /* SimpleShadowMgr::Shadow */
#include "game/a2d_kirby.h"    /* FL_JObj */
#include "game/a2d_audience.h" /* AudienceHandle (MineMgr::Mine) */
#include "game/a2d_modeleffect.h" /* ModelEffect (MissileMgr::Missile) */
#include "game/a2d_cpuobstaclehandle.h" /* CpuObstacleHandle (BG0000::Bomb) */
#include "game/a2d_postdraw.h"   /* EffectHeat (Lbl8033C7D8) */

struct ArcHdr;          /* game/fl_dvd.h */


extern "C++" {  /* the ObjCollectVtable overload and the classes, also when included inside an extern "C" block */
#include "game/a2d_magmaplate.h" /* MagmaPlateContainer (BG4000::magmaPlates) */
#include "game/a2d_dashbord.h"   /* DashBordContainer (BG0000::dashbord) */
struct Vec;                 /* game/kar_vec.h (EmberMgr::Ember's ctor takes one) */

/* KirbyEffector::Effector: the ctor clears every member. */
/* slot roles (bodies named <Class>_<Role>): 8 Update (KirbyEffector_Update runs it on every effector each frame; the
 * default KirbyEffector::Effector::update builds each Kirby's sphere and records the Kirby when HitTest and Apply are
 * both true), 9 Draw (KirbyEffector_Draw, while armed: the debug outline), 10 HitTest (the Kirby's sphere against the
 * effector's Sphere / Cylinder), 11 Apply (the effect on the Kirby: Kirby::StartSpin, Kirby::StartPress, ...; false
 * when it does not take). */
struct Sphere;
struct KirbyEffector::Effector : ObjCollect<KirbyEffector::Effector> {
    u8 armed;               /* 0x0C ctor 0; the owner sets it while the effector is to act (MagmaPlate, the BGA000
                             * propeller, EmberMgr::Ember...); the slot 8s return at once while it is 0 */
    KirbyHandle* hits[4];   /* 0x10 ctor NULL: the Kirbys caught this frame (slots 10 and 11 both true); PopHit takes one out */
    s32 hitCount;                       /* 0x20: the Kirbys it has hit (slot 11 answered true in KirbyEffector::Effector::update); a Grenade's goes to GrenadeMgr::hitTotal */
    Effector() { armed = 0; hitCount = 0; hits[0] = 0; hits[1] = 0; hits[2] = 0; hits[3] = 0; }
    Effector(const Effector& o);
    virtual void update();                      /* +0x28 slot 8 */
    virtual void draw() = 0;                    /* +0x2C slot 9 */
    virtual bool hitTest(Sphere* kirby) = 0;      /* +0x30 slot 10 */
    virtual bool apply(KirbyHandle* kirby) = 0; /* +0x34 slot 11 */
    ~Effector() {}
};                          /* 0x24 */
/* the slots an effector class overrides */
#define EFFECTOR_SLOTS virtual void draw(); virtual bool hitTest(Sphere* kirby); virtual bool apply(KirbyHandle* kirby);
#define EFFECTOR_UPDATE virtual void update();
#define EFFECTOR_APPLY virtual bool apply(KirbyHandle* kirby);

struct Sphere;
#include "dolphin/os/OSError.h"
#include "dolphin/mtx.h"
static inline Vec vecSub(const Vec3& a, const Vec3& b)
{
    Vec d = a;
    PSVECSubtract(&d, &b, &d);
    return d;
}
static inline f32 lenSq(const Vec3& v) { return PSVECSquareMag(&v); }
static inline f32 distSq(const Vec3& a, const Vec3& b)
{
    return lenSq(vecSub(a, b));
}
struct SphereBase {
    virtual const Vec3& GetCenter() = 0;
    virtual f32 GetRadius() = 0;
    virtual BOOL Hit(SphereBase* o)
    {
        f32 dist = distSq(o->GetCenter(), GetCenter());
        return dist < o->GetRadius() * o->GetRadius() + GetRadius() * GetRadius();
    }
    virtual void Draw(GXColor* color);      /* the one out of line: the class's own table stands in its file */
    virtual void Print() { OSReport("Center = (%f %f %f) Radius = %f\n", GetCenter().x, GetCenter().y, GetCenter().z, GetRadius()); }
};

/* Sphere : SphereBase: centre and radius (the ctor: the unit sphere at the origin) */
struct Sphere : SphereBase {
    Vec center;             /* 0x04 ctor 0.0f; slot 0 returns &center, slot 6 sets it */
    f32 radius;             /* 0x10 ctor 1.0f; slots 1 / 7 */
    Sphere() : center(0.0f, 0.0f, 0.0f), radius(1.0f) {}
    explicit Sphere(f32 r) : center(0.0f, 0.0f, 0.0f), radius(r) {}
    Sphere(const Vec& center, f32 radius);
    Sphere(const Sphere& o);
    virtual ~Sphere() {}
    virtual const Vec& GetCenter() { return center; }
    virtual void SetCenter(const Vec& c)
    {
        center.x = c.x;
        center.y = c.y;
        center.z = c.z;
    }
    virtual f32 GetRadius() { return radius; }
    virtual void SetRadius(f32 r) { radius = r; }
};                          /* 0x14 */

/* EffectorSpin : KirbyEffector::Effector, Sphere: the knock-back sphere of a spinning state (KirbyFootbas.spin,
 * KirbyCandy.spin, KirbyQuickSpin.spin). The users fill it from their TopRide item data after the ctor. */
struct EffectorSpin : KirbyEffector::Effector, Sphere {
    u16 knockStun;          /* 0x38 the item's knockStun */
    s16 hitSpin;            /* 0x3A the item's hitSpin (KirbyCandy) */
    u16 owner;              /* 0x3C ctor 0xFF; the user's Kirby's GetPlayer() (its player index) */
    F32Value knockSpeed;    /* 0x40 the item's knockSpeed, scaled (stored by value) */
    EffectorSpin() { owner = 0xFF; }
    /* the same; the int is CW's member-init trick (an owner's vtable stores go in the argument: SmokeMgr::Smoke) */
    EffectorSpin(int) { owner = 0xFF; }
    EffectorSpin(const EffectorSpin& o);
    inline virtual bool hitTest(Sphere* kirby);   /* inline there */
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorSpin() {}
};                          /* 0x44 */
struct EffectorSandSpin : EffectorSpin {
    EffectorSandSpin() { }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorSandSpin() {}
};

/* EffectorTire: KirbySpeedDown.tire (the tire a slowed Kirby passes on). __ct__14KirbySpeedDownFP9KirbyWorkPC3VecPC3Vec (KirbySpeedDown::KirbySpeedDown) expands
 * its ctor, then sets owner, the center (Sphere slot 6, work->pos) and the radius (slot 7, speedDown.passRadius);
 * Effector::armed arms it (KirbySpeedDown's Update, once passTimer has run out). */
struct EffectorTire : KirbyEffector::Effector, Sphere {
    u16 owner;              /* 0x38 the user's Kirby's GetPlayer() */
    EffectorTire() { }
    inline virtual bool hitTest(Sphere* kirby);   /* inline there */
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorTire() {}
};                          /* 0x3C */

/* EffectorShortcut: MagmaPlate.shortcut. Members from the inline ctor MagmaPlate's ctor expands (game/a2d_magmaplate.cpp:
 * own vtables, target 0.0f, speed 0x3C, wait 0); MagmaPlate's update (MagmaPlate::UpdateSteam) sets target / speed. Its
 * slot 11 (EffectorShortcut::apply) sends a Kirby that hits it on KirbyHandle::StartShortcut(position, target, speed)
 * (KirbyShortcut) when wait is 0, then sets wait to 3; slot 8 (EffectorShortcut::update) counts wait down. */
struct EffectorShortcut : KirbyEffector::Effector, Sphere {
    Vec target;            /* 0x38 ctor 0.0f; the plate's center joint's world position */
    u16 speed;              /* 0x44 ctor 0x3C; BG4000Info::shortcutSpeed */
    u16 wait;               /* 0x46 ctor 0 */
    EffectorShortcut() : target(0.0f, 0.0f, 0.0f), speed(0x3C), wait(0) {}
    virtual void update();
    inline virtual bool hitTest(Sphere* kirby);   /* inline there */
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorShortcut() {}
};                          /* 0x48 */
/* EffectorExplode (vtable __vt__15EffectorExplode): the explode member of MineMgr::Mine, MissileMgr::Missile and
 * GrenadeMgr::Grenade (the next owner member is always +0x48). Members from the inline ctor the Mine / Missile ctors
 * expand (MineMgr::Mine::Mine / MissileMgr::Missile::Missile: own vtables, knockSpeed / knockAngle the TU constants
 * scaled, owner 0xFFFF, knockStun 0x1E, hitSpinYaw / hitSpinPitch 0) and what the Mine's ctor then stores
 * (fumdon.knockStun / knockSpeed / knockAngle); the Grenade's dtor compares owner with each Kirby's GetPlayer(). */
struct EffectorExplode : KirbyEffector::Effector, Sphere {
    f32 knockSpeed;         /* 0x38 ctor: a TU constant scaled; the Mine: fumdon.knockSpeed, scaled */
    f32 knockAngle;         /* 0x3C ctor: a TU constant scaled; the Mine: fumdon.knockAngle, scaled */
    u16 owner;              /* 0x40 ctor 0xFFFF; a Kirby's GetPlayer() */
    u16 knockStun;          /* 0x42 ctor 0x1E; the Mine: fumdon.knockStun */
    u16 hitSpinYaw;         /* 0x44 ctor 0: the spin a hit gives, horizontal; every owner stores its table's value here:
                             * bomb / fumdon / missile.hitSpinYaw (GrenadeMgr_Grenade_Explode, a2d_minemgr.cpp,
                             * a2d_missilemgr.cpp), BG0000Info hitSpinH (BG0000::Update) */
    u16 hitSpinPitch;       /* 0x46 ctor 0: the same, vertical (hitSpinPitch / hitSpinV) */
    EffectorExplode();      /* stores the expanding TU's pool words: defined `inline` there */
    EffectorExplode(int);   /* the same; the int is CW's member-init trick (MineMgr::Mine's vtable stores go in the argument) */
    EffectorExplode(const EffectorExplode& o);
    inline virtual bool hitTest(Sphere* kirby);   /* inline there */
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorExplode() {}
};                          /* 0x48 */

/* EffectorPress: KirbyDebron.press. Its ctor stores the TU's 0.0f pool word (dir), so the TU defines it `inline`. */
struct EffectorPress : KirbyEffector::Effector, Sphere {
    Vec dir;               /* 0x38 ctor 0.0f; slot 10 EffectorPress::hitTest hits only spheres in front of it */
    u32 owner;              /* 0x44 ctor 0; the user's Kirby's GetPlayer() */
    EffectorPress() : dir(0.0f, 0.0f, 0.0f), owner(0) {}
    inline virtual bool hitTest(Sphere* kirby);   /* inline there */
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorPress() {}
};                          /* 0x48 */

struct CylinderBase {
    virtual const struct Vec& GetStart() = 0;
    virtual const struct Vec& GetEnd() = 0;
    virtual f32 GetStartRadius() = 0;
    virtual f32 GetEndRadius() = 0;
    virtual bool Hit(SphereBase* s);        /* the sphere's centre within the capsule's axis span and radius */
    virtual void Draw(GXColor* color);      /* the capsule outline in color */
    virtual void Print()                    /* "(start) startRadius - (end) endRadius" */
    {
        OSReport("(%f %f %f) %f - (%f %f %f) %f\n", GetStart().x, GetStart().y, GetStart().z, GetStartRadius(), GetEnd().x, GetEnd().y, GetEnd().z, GetEndRadius());
    }
};

/* Cylinder : CylinderBase: two end points with a radius each. The ctor: (0, 0, 0) to (1, 0, 0), both radii 1. */
struct Cylinder : CylinderBase {
    Vec start;
    Vec end;
    f32 startRadius;        /* 0x1C slot 2 */
    f32 endRadius;          /* 0x20 slot 3 */
    Cylinder() : start(0.0f, 0.0f, 0.0f), end(1.0f, 0.0f, 0.0f), startRadius(1.0f), endRadius(1.0f) {}
    Cylinder(const Cylinder& o);
    virtual const struct Vec& GetStart() { return start; }
    virtual const struct Vec& GetEnd() { return end; }
    virtual f32 GetStartRadius() { return startRadius; }
    virtual f32 GetEndRadius() { return endRadius; }
    virtual ~Cylinder() {}
    virtual void SetEnds(const struct Vec& a, const struct Vec& b)
    {
        start.x = a.x;
        start.y = a.y;
        start.z = a.z;
        end.x = b.x;
        end.y = b.y;
        end.z = b.z;
    }
    virtual void SetRadii(f32 a, f32 b)
    {
        startRadius = a;
        endRadius = b;
    }
};                          /* 0x24 */


/* EffectorElec: KurakkoMgr::Kurakko.elec (member from the inline ctor the Kurakko's ctor KurakkoMgr::Kurakko::Kurakko expands). */
struct EffectorElec : KirbyEffector::Effector, Cylinder {
    s32 endFrame;                       /* 0x48: KirbyElec.endFrame: how long the shocked state lasts (ctor 0x3C; the Kurakko sets 0xA while its thunder runs) */
    EffectorElec() : endFrame(0x3C) {}
    virtual bool hitTest(Sphere* kirby) { return Cylinder::Hit(kirby); }
    virtual bool apply(KirbyHandle* kirby)
    {
        if (!kirby->IsInvincible()) {
            if (kirby->GetStateKind() != 8) {
                kirby->StartElec(endFrame);
                return 1;
            }
        }
        return 0;
    }
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
};                          /* 0x4C */
/* The other cylinder effectors. */
/* EffectorBurn: EmberMgr::Ember.burn (the flame an ember burns with). Members from the inline ctor EmberMgr::Ember's
 * ctor (EmberMgr::Ember::Ember) expands (own vtables, then knockSpeed..hit) and the fire item data it then stores. */
struct EffectorBurn : KirbyEffector::Effector, Cylinder {
    F32Value knockSpeed;    /* 0x48 */
    u16 knockStun;          /* 0x4C ctor 0x5A; the Ember: fire.knockStun */
    u16 recoverInvincibleTime; /* 0x4E ctor 0x3C; the Ember: fire.recoverInvincibleTime */
    u32 owner;                /* 0x50 ctor 0xFFFF; the Ember: its ctor's u16 argument */
    struct { u8 b[4]; } hit; /* 0x54 ctor 0 (byte by byte); the copy ctor copies the four as one word */
    EffectorBurn();         /* stores the expanding TU's pool words: defined `inline` there */
    EffectorBurn(const EffectorBurn& o);
    virtual bool hitTest(Sphere* kirby) { return Cylinder::Hit(kirby); }
    virtual bool apply(KirbyHandle* kirby)
    {
        bool r = kirby->StartBurn(knockStun, knockSpeed, recoverInvincibleTime);
        if (r) {
            hit.b[kirby->GetPlayer()] = 1;
        }
        return r;
    }
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    ~EffectorBurn();
};                          /* 0x58 */
/* EffectorBlowCylinder: the wind of a BGA000 propeller (BGA000_Pera.blow, game/a2d_bga000.h; MagmaPlate.blow). 0x50: in
 * the propeller the next member is 0x50 past it (BGA000::~BGA000). Its slot 11 (EffectorBlowCylinder::apply) pushes a
 * Kirby along the axis (KirbyHandle::SetCarryVel), at a speed interpolated from startSpeed (at start) to endSpeed (at
 * end); the propeller's update (Update__11BGA000_PeraFv) and MagmaPlate's (MagmaPlate::UpdateSteam) set both. */
struct EffectorBlowCylinder : KirbyEffector::Effector, Cylinder {
    F32Value startSpeed;    /* 0x48 */
    F32Value endSpeed;      /* 0x4C */
    EffectorBlowCylinder() {}
    virtual bool hitTest(Sphere* kirby) { return Cylinder::Hit(kirby); }
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorBlowCylinder() {}
};                          /* 0x50 */
/* EffectorWhirlpool: BG5000_Takitubo.whirlpool (the BG5000 whirlpool). Members from BG5000_Takitubo's ctor (BG5000_Takitubo::BG5000_Takitubo: own vtables,
 * mid / endPos 0.0f, catchWait 0; then the two joints' world positions and the course info's plungePoolHoldTime / plungePoolThrowTime). */
struct EffectorWhirlpool : KirbyEffector::Effector, Cylinder {
    Vec mid;                            /* 0x48: the owner's first joint's world position: KirbyWhirlpool.mid, where the caught Kirby is drawn first */
    Vec endPos;                         /* 0x54: the owner's second joint's world position: KirbyWhirlpool.end, where it is thrown out */
    u16 holdTime;           /* 0x60 the course info's plungePoolHoldTime (BG5000_Takitubo_Update, while the owner is set up) */
    u16 throwTime;          /* 0x62 the course info's plungePoolThrowTime (BG5000_Takitubo_Update) */
    u16 catchWait;          /* 0x64 ctor 0; slot 8 counts it down, slot 11 (EffectorWhirlpool::apply) catches a Kirby
                             * only at 0 and sets it to 3 */
    EffectorWhirlpool() : catchWait(0) {}
    virtual void update();
    virtual bool hitTest(Sphere* kirby) { return Cylinder::Hit(kirby); }
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorWhirlpool() {}
};                          /* 0x68 */

/* EffectorGikonoko: KirbyGikonoko.effector[2] (ctor __ct__16EffectorGikonokoFv, by __construct_array). */
struct EffectorGikonoko : KirbyEffector::Effector, Cylinder {
    u16 owner;              /* 0x48 the user's Kirby's GetPlayer() (stored by KirbyGikonoko's ctor) */
    EffectorGikonoko() { }
    virtual bool hitTest(Sphere* kirby) { return Cylinder::Hit(kirby); }
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorGikonoko() {}
};                          /* 0x4C */

/* EffectorDrill: KirbyDrill.drill. */
struct EffectorDrill : KirbyEffector::Effector, Cylinder {
    u16 owner;              /* 0x48 the user's Kirby's GetPlayer() (stored by KirbyDrill's ctor) */
    EffectorDrill() { }
    virtual bool hitTest(Sphere* kirby) { return Cylinder::Hit(kirby); }
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
    virtual bool apply(KirbyHandle* kirby);
    virtual ~EffectorDrill() {}
};                          /* 0x4C */

/* EffectorFreeze: KirbyCoolen.var_nearFreeze / var_farFreeze. */
struct EffectorFreeze : KirbyEffector::Effector, Cylinder {
    u32 owner;              /* 0x48 the user's Kirby's GetPlayer() (stored by KirbyCoolen's ctor) */
    EffectorFreeze() { }
    virtual bool hitTest(Sphere* kirby) { return Cylinder::Hit(kirby); }
    virtual bool apply(KirbyHandle* kirby)
    {
        if (!kirby->IsInvincible() && owner != kirby->GetPlayer() && kirby->GetStateKind() != 8) {
            return kirby->StartFreeze();
        }
        return 0;
    }
    virtual void draw()
    {
        GXColor c;
        c.r = 0xFF;
        c.g = 0;
        c.b = 0xFF;
        c.a = 0xFF;
        Draw(&c);
    }
};                          /* 0x4C */

/* MagmaPlate (__vt__10MagmaPlate, its vptr after the members; ctor MagmaPlate::MagmaPlate in game/a2d_magmaplate.cpp, dtor __dt__10MagmaPlateFv
 * MagmaPlate::~MagmaPlate, `new`ed 0x1B0 by MagmaPlateContainer's ctor MagmaPlateContainer::MagmaPlateContainer): one vent of the BG4000 course. It idles, flares
 * a few times, then erupts steam (the blow cylinder) or flame (the burn cylinder) and cools down (MagmaPlate::Update). */
struct MagmaPlate {
    struct HSD_JObj* jobj;       /* 0x000 ctor arg 1: the plate's joint */
    s32 x4;                      /* 0x004 ctor arg 3 */
    u16* total;                  /* 0x008 ctor arg 5: &MagmaPlateContainer::total; ++ when the plate goes back to
                                  * phase 0 (MagmaPlate::StartWait), -- when it leaves phase 0 */
    u16* count;                  /* 0x00C ctor arg 4: &MagmaPlateContainer::count (the plate count) */
    s32 kind;                    /* 0x010 0 steam (blow), 1 flame (burn), 2 not chosen yet (picked from
                                  * BG4000Info::steamVsFlameRate when the plate flares or erupts) */
    s32 lastKind;                /* 0x014 the previous eruption's kind */
    s32 phase;                   /* 0x018 0 idle, 1 flare, 2 erupt, 3 cool down */
    f32 rate;                    /* 0x01C MagmaPlate::SetRate (MagmaPlateContainer::SetRate); times ventRateCoef / 100 */
    u8 active;                   /* 0x020 the eruption's hit volumes are on (MagmaPlate::UpdateSteam); also gates the repeat sound */
    u8 x21;
    u16 timer;                   /* 0x022 frames left in the phase */
    u16 flares;                  /* 0x024 flares left before the eruption */
    u16 soundTimer;              /* 0x026 frames to the next repeat sound while erupting */
    EffectorBlowCylinder blow;   /* 0x028 the steam */
    EffectorBurn burn;           /* 0x078 the flame */
    EffectorShortcut shortcut;   /* 0x0D0 sends a Kirby on to center's position */
    struct HSD_JObj* center;     /* 0x118 ctor arg 2 */
    EffectHandle effect;         /* 0x11C */
    SoundHandle sound;           /* 0x168 */
    CpuObstacleHandle cpuObstacle[2]; /* 0x1A4 */
    void UpdateSteam();          /* the hit volumes of the running eruption (Update's last step) */
    void Reset();
    void SetRate(f32 rate);
    void StartWait();
    void Erupt();
    void Update();
    void Draw();
    void eruptBody();
    void flare();
    MagmaPlate(struct HSD_JObj* jobj, struct HSD_JObj* center, s32 arg, u16* count, u16* total);
    virtual ~MagmaPlate() {}     /* 0x1AC the vptr, behind the members */
};                               /* 0x1B0 */
inline MagmaPlateContainer::~MagmaPlateContainer()
{
    for (u32 i = 0; i < plates.size; i++) {
        delete plates.data[i];
    }
}

/* CollSphere : Sphere, ObjCollect<CollSphere>. Its ctor (CollSphere::CollSphere, out of line) stores its own TU's pool words. */
struct CollSphere;
struct CollSphere : Sphere, ObjCollect<CollSphere> {
    u32 type;               /* 0x20 ctor: the argument (1 / 2 / other select the hitMask flags); CollSphereMgr::Update
                             * tests it against the other sphere's hitMask bitset<5> before colliding the two */
    u8 active;              /* 0x24 ctor 1; CollSphereMgr::Update moves the sphere but runs its sphere / course hits only
                             * while set */
    u32 hitMask;            /* 0x28 ctor: flags (0x11 for 1, 2 unless 2); the bitset<5> of the types it hits: two
                             * spheres collide when each one's hitMask holds the other's type (CollSphereMgr::Update) */
    Vec velocity;           /* 0x2C ctor 0.0f; CollSphereMgr::Update adds it to center every frame, CollSphere_CollideSphere / CollSphere_CollideCourse
                             * bounce it (PSVECMag'd by ItemMgr::Item::OnSphereHit) */
    f32 elasticity;         /* 0x38 ctor 0.5f; the elasticity of a course hit: CollSphere_CollideCourse bounces the
                             * velocity's normal part back times elasticity (ItemMgr::Item's ctor sets ItemInfoCommon
                             * groundElasticity) */
    f32 friction;           /* 0x3C ctor 0.5f; the friction of a course hit: the tangent part keeps 1 - friction
                             * (ItemInfoCommon groundFriction) */
    Vec push;               /* 0x40 ctor 0.0f; CollSphere_CollideCourse sets it from the ray hit's push (SegmentQuery::push) and adds it to
                             * the bounced velocity */
    u8 var_dead;                 /* 0x4C ctor 0; fn_IsDead returns it, fn_SetDead sets it to 1 */
    CollSphere* hitSphere;  /* 0x50 ctor 0; the sphere hit this frame: CollSphere_CollideSphere stores each into the
                             * other, CollSphereMgr::Update clears it first */
    CollSphere(u32 type);   /* CollSphere::CollSphere (type compared unsigned) */
    CollSphere(const CollSphere& o);  /* CollSphere::CollSphere */
    virtual void fn_PreUpdate() {}
    virtual void OnCourseHit(struct SegmentQuery* q) {}
    virtual void OnSphereHit(CollSphere* o) {}
    virtual u8 HitsWater() { return true; }
    virtual u8 fn_IsDead() { return var_dead; }
    virtual void fn_SetDead() { var_dead = 1; }
    ~CollSphere() {}
};                          /* 0x54 */


/* ItemMgr::Item : CollSphere, ObjCollect<ItemMgr::Item> (+0x54) (RTTI 804BF52C; the CollSphere ObjCollect part's vtable
 * is +0x28 in __vt__Q27ItemMgr4Item, the ObjCollect<ItemMgr::Item> part's +0x68): an item lying on the course. Layout
 * from its ctor (CollSphere(0), the ObjCollect level, own vtables, then kind..visible, the
 * model FL_JObj(desc)'d from the ItemMgr archive, the EffectHandle and Shadow inline ctors) and the copy ctor
 * __ct__Q27ItemMgr4ItemFRCQ27ItemMgr4Item. Its dtor is __dt__Q27ItemMgr4ItemFv. */
struct ItemMgr::Item : CollSphere, ObjCollect<ItemMgr::Item> {
    u8 kind;                /* 0x60 ctor: the item index (TopRideItem order, 0 hammer .. 21 ushiroyurerun) */
    u16 life;               /* 0x62 the kind's item data life (0x3C when the ctor skips the kind switch) */
    u16 delay;              /* 0x64 ctor argument (cleared with the switch skipped): frames before the item appears;
                             * while nonzero the update (ItemMgr_Update) only counts it down (frozen, no shadow, not
                             * taken) and the draw (ItemMgr::Item::Draw) skips it; the spawn roll passes 0x28; the copy
                             * ctor re-sets the effect when nonzero */
    u8 landed;                          /* 0x66: ctor 0; ItemMgr::Item::OnCourseHit plays the SFX_a2d_it_tyak sound at the first course hit and sets it */
    u8 var_noPickup;                 /* 0x67 ctor argument: nonzero skips the kind switch */
    u8 visible;                         /* 0x68: ItemMgr::Item::Draw draws the item only while set */
    FL_JObj model;          /* 0x6C the kind's model (the ItemMgr archive) */
    EffectHandle effect;    /* 0x78 */
    SimpleShadowMgr::Shadow shadow; /* 0xC4 */
    /* noPickup: the kind switch is skipped; ray: the item is dropped onto the ground below `center` */
    Item(s32 kind, const Vec& center, const Vec& velocity, s32 delay, u8 noPickup, u8 ray);
    Item(const Item& o);
    bool IsDead();
    void Draw();
    inline virtual Item* GetPrev() const;
    inline virtual Item* GetNext() const;
    inline virtual void OnCourseHit(struct SegmentQuery* q);
    inline virtual void OnSphereHit(CollSphere* o);
    ~Item();
};                          /* 0xF4 */

/* ItemMgr::Absorber : ObjCollect<ItemMgr::Absorber> (RTTI 804BDC70; 8 slots, the dtor __dt__Q27ItemMgr8AbsorberFv
 * ItemMgr::Absorber::~Absorber first). Layout from the ctor (the ObjCollect level and link through slot +0x10, own
 * vtable, mode 0, takenKind 0xFFFF, x10 0, boost 0.0f, then CollSphere(1) as sphere with its active / hitMask /
 * velocity re-set) and KirbyWork.absorber (0x6C bytes). */
struct ItemMgr::Absorber : ObjCollect<ItemMgr::Absorber> {
    u16 mode;               /* 0x0C ctor 0; ItemMgr_Absorber_SetMode sets it from the Kirby's state (a2d_kirby.cpp
                             * setSlipMode: 1 / 2 / 0): 0 takes items (only mode 0: ItemMgr_Update, reported by
                             * ItemMgr_Absorber_Update); 1 takes none and its sphere collides with the type-0 item /
                             * missile spheres, which bounce off (state slot 7 RepelsItems); 2 takes none and items pass
                             * through (state slot 6 IsItemPickupOff) */
    u16 takenKind;          /* 0x0E ctor 0xFFFF (none); the kind of the item the update (ItemMgr_Update) gave it this
                             * frame; ItemMgr_Absorber_Update returns it (in mode 0) to Kirby_TakeItem and resets it
                             * */
    u16 x10;                /* 0x10 ctor 0; the update sets 3 when it took an item, then 4 on any hit (or sphere.hitSphere), else 0 */
    f32 boost;              /* 0x14 ctor 0.0f; ItemMgr_Absorber_Update stores the Kirby's boost: the reach is 1 + the
                             * common.boostRadiusCurve at it (ItemMgr_Update) */
    CollSphere sphere;      /* 0x18 */
    Absorber(F32Value radius);
    ~Absorber();
};                          /* 0x6C */
extern "C" {
void ItemMgr_Absorber_SetMode(ItemMgr::Absorber* self, u32 mode);  /* sets mode, sphere byte 0x3C = 1, flag bit 0 = (mode == 1) */
s32 ItemMgr_Absorber_Update(ItemMgr::Absorber* self, const Vec* center, const Vec* v, f32 radius);
void ItemMgr_Spawn(ItemMgr* self, u32 kind, const Vec& pos, const Vec& vel, u8 noPickup, u8 ray);
void TopRideItem_SpawnTimed(ItemMgr* self, s32 rank, const Vec* pos);
}

#include "game/kar_cpp.h"
#include "game/singleton.h"

/* ItemBall : Singleton<ItemBall> (RTTI 804BDFB0): the item ball. Layout from its ctor ItemBall::ItemBall(void*, s32, u8)
 * (ItemBall::ItemBall: model from the archive, timer 0, course / cameraKind the arguments, then the EffectHandle and
 * SoundHandle inline ctors) and its dtor __dt__8ItemBallFv. */
struct ItemBall : Singleton<ItemBall> {
    kar::auto_ptr<FL_JObj> model;   /* 0x04 */
    u32 timer;                      /* 0x08 ctor 0; the frame counter of the ball's run: ItemBall_Start starts it (0 -> 1),
                                     * TopRideItem_PartyBallUpdate steps it while non-zero and clears it at the end (always read
                                     * unsigned) */
    s32 course;                         /* 0x0C: ctor argument 2: the index of info->kusdama.course[7] whose height, scatterSpeed and scatterAngle the ball uses (TopRideItem_PartyBallUpdate) */
    s8 cameraKind;                  /* 0x10 ctor argument 3: RaceInfo::cameraKind */
    EffectHandle effect;            /* 0x14 */
    SoundHandle sound;              /* 0x60 */
    ItemBall(ArcHdr* arc, s32 a2, s32 a3);
    ~ItemBall();
};                                  /* 0x9C */

/* ChickMgr::Chick : ObjCollect<ChickMgr::Chick> (RTTI 804BF0BC; 8 slots, the dtor __dt__Q28ChickMgr5ChickFv
 * first): one chick of the piyorin item. Layout from its ctor __ct__Q28ChickMgr5ChickFP11KirbyHandleP11KirbyHandleUc (ChickMgr::Chick::Chick: the ObjCollect level, own vtable,
 * the model FL_JObj(desc)'d from the ChickMgr archive, timer the item data's chickMoveTime, pos the owner
 * argument's GetPos(), target / var_playSound the other two arguments). */
struct ChickMgr::Chick : ObjCollect<ChickMgr::Chick> {
    FL_JObj model;          /* 0x0C */
    u32 timer;              /* 0x18 ctor: piyorin.chickMoveTime; ChickMgr_Chick_Update counts it down to 0 */
    Vec pos;                /* 0x1C ctor: the owner Kirby's position (GetPos), where the flight starts */
    KirbyHandle* target;    /* 0x28 ctor argument: the Kirby the chick flies to (KirbyPiyorin's ctor passes every other
                             * KirbyHandle); ChickMgr_Chick_Update calls its StartConfuse on arrival */
    u8 var_playSound;                 /* 0x2C ctor argument: ChickMgr_Chick_Update passes it to target->StartConfuse */
    Chick(KirbyHandle* owner, KirbyHandle* target, u8 c); /* ChickMgr::Chick::Chick */
    Chick(const Chick& o);  /* inline in std::list<ChickMgr::Chick>::insert */
    ~Chick();
    bool IsDead() { return timer == 0; }    /* the predicate of the manager's remove_if */
};                          /* 0x30 */

/* CpuObstacleMgr::CpuObstacle : ObjCollect<CpuObstacleMgr::CpuObstacle> (dtor __dt__Q214CpuObstacleMgr11CpuObstacleFv
 * CpuObstacleMgr::CpuObstacle::~CpuObstacle): one entry of CpuObstacleMgr's list. Layout from CpuObstacleHandle_SetPos (id, position and radius arguments) and the
 * copy in std::list<CpuObstacleMgr::CpuObstacle>::insert. */
struct CpuObstacleMgr::CpuObstacle : ObjCollect<CpuObstacleMgr::CpuObstacle> {
    Vec3 pos;               /* 0x0C */
    HSD_JObj* jobj;         /* 0x18 CpuObstacleHandle_SetPos: 0; CpuObstacleHandle_SetJObj: the jobj whose translation updatePos() copies to pos */
    f32 radius;             /* 0x1C */
    s32 id;                 /* 0x20 */
    u8 active;              /* 0x24 the ctors and CpuObstacleHandle_Enable set it, CpuObstacleHandle_Disable clears it (the CpuObstacleHandle dtor, the grind
                             * rail's close); updatePos() follows jobj, and the CPU riders' obstacle scan (a2d_cpu_kirby) and
                             * the obstacle debug draw (a2d_enemymgr.cpp) count the obstacle, only while it is set */
    bool released;               /* 0x25 CpuObstacleHandle_SetPos: 0; the CpuObstacleHandle dtor sets it when it lets go of the obstacle */
    CpuObstacle(s32 id, HSD_JObj* jobj, f32 radius);   /* inline in CpuObstacleHandle_SetJObj */
    CpuObstacle(s32 id, const Vec3& pos, f32 radius);  /* inline in CpuObstacleHandle_SetPos (a fixed position, jobj 0) */
    CpuObstacle(const CpuObstacle& o); /* inline in std::list<CpuObstacleMgr::CpuObstacle>::insert */
    f32 GetRadius() const { return radius; }
    bool IsReleased() { return released; } /* the predicate of the manager's remove_if */
    void updatePos();       /* pos = jobj's world translation (when jobj and active) */
    ~CpuObstacle();
};                          /* 0x28 */

/* EmberMgr::Ember : CollSphere, ObjCollect<EmberMgr::Ember> (+0x54) (RTTI 804EFA10; the same vtable split as
 * ItemMgr::Item): one flame of a fire item. Layout from its ctors __ct__Q28EmberMgr5EmberFRC3VecUlUl (EmberMgr::Ember::Ember:
 * CollSphere(2), the ObjCollect level, own vtables, life..hit[], the EffectorBurn and EffectHandle inline ctors) and
 * __ct__Q28EmberMgr5EmberFRCQ28EmberMgr5Ember; its dtor is __dt__Q28EmberMgr5EmberFv. */
struct EmberMgr::Ember : CollSphere, ObjCollect<EmberMgr::Ember> {
    u16 life;               /* 0x60 ctor: fire.flameLife */
    u16 timer;                          /* 0x62: frames left: starts at life, counted down each frame (EmberMgr_Ember_Update); the ember is dead at 0 (IsDead) */
    u16 owner;              /* 0x64 ctor arg: the player index of the Kirby that dropped it (Update__9KirbyFireFUc8F32Valuebf passes owner->GetPlayer(); also
                             * burn.owner); EmberMgr_Update finds that KirbyHandle by it and does not count it in hit[] */
    u8 fire_count;          /* 0x66 ctor arg: the owner's KirbyWork.fire_count when it was dropped (Update__9KirbyFireFUc8F32Valuebf); EmberMgr_Update merges the
                             * hit[] of the embers with the same owner and fire_count (one KirbyFire run) */
    u8 hit[4];              /* 0x67 ctor 0; per player index: set while burn.hit.b[i] says the burn touched that player (EmberMgr_Ember_Update);
                             * EmberMgr_Update counts the players other than the owner into EmberMgr::hitMax (its maximum) */
    EffectorBurn burn;      /* 0x6C */
    EffectHandle effect;    /* 0xC4 */
    Ember(const Vec& pos, u32 owner, u32 fire_count);   /* __ct__Q28EmberMgr5EmberFRC3VecUlUl */
    Ember(const Ember& o)
        : CollSphere(o), life(o.life), timer(o.timer), owner(o.owner), fire_count(o.fire_count), burn(o.burn)
    {
        hit[0] = o.hit[0];
        hit[1] = o.hit[1];
        hit[2] = o.hit[2];
        hit[3] = o.hit[3];
    }
    virtual void OnCourseHit(struct SegmentQuery* q);   /* ahead of the dtor: the table stands with it */
    virtual Ember* GetNext() const;
    ~Ember();
    bool IsDead();              /* the predicate of the manager's remove_if: timer has run out */
};                          /* 0x110 */

/* MineMgr::Mine : CollSphere, ObjCollect<MineMgr::Mine> (+0x54) (RTTI 804F0350; the same vtable split as
 * ItemMgr::Item): a fumdon mine. Layout from its ctor __ct__Q27MineMgr4MineFRC3Vec (MineMgr::Mine::Mine: CollSphere(2),
 * the ObjCollect level, own vtables, the EffectorExplode inline ctor, the model FL_JObj(desc)'d from the MineMgr
 * archive, finished 0, the SoundHandle and AudienceHandle inline ctors, blastFrame / age 0, the EffectHandle inline
 * ctor) and its dtor __dt__Q27MineMgr4MineFv. */
struct MineMgr::Mine : CollSphere, ObjCollect<MineMgr::Mine> {
    EffectorExplode explode;    /* 0x060 */
    FL_JObj model;              /* 0x0A8 */
    bool finished;                /* 0x0B4 ctor 0; MineMgr_Mine_Update sets it once blastFrame is past 0xB4 and the blast sound
                                   has stopped (the hit handler OnCourseHit on a "WALL" joint); MineMgr::Mine::IsFinished, MineMgr's
                                   remove_if predicate, returns it (as MissileMgr::Missile::finished) */
    SoundHandle sound;          /* 0x0B8 */
    AudienceHandle audience;    /* 0x0F4 */
    u16 blastFrame;             /* 0x108 ctor 0; 0 until the explosion (MineMgr_Mine_Update's inline explode) sets 1, then
                                   counted up each frame: the explosion is disarmed at fumdon.blastTime (as
                                   MissileMgr::Missile::blastFrame) */
    u16 age;                    /* 0x10A ctor 0; frames since it was laid (MineMgr_Mine_Update: the 0x7001E sound at 0, the rider scan
                                   only past fumdon.noHitTime) */
    EffectHandle effect;        /* 0x10C */
    Mine(const Vec& pos);       /* __ct__Q27MineMgr4MineFRC3Vec */
    Mine(const Mine& o);
    virtual void OnCourseHit(struct SegmentQuery* q);   /* ahead of the dtor: the table stands with it */
    virtual u8 HitsWater();
    virtual Mine* GetNext() const;
    bool IsFinished() { return finished; } /* the predicate of the manager's remove_if */
};                              /* 0x158 */
extern "C" void MineMgr_Mine_Update(MineMgr::Mine* self);  /* the mine's per-frame step (MineMgr's update MineMgr_Update) */
extern "C" void MissileMgr_Missile_Update(MissileMgr::Missile* p);
extern "C" void MissileMgr_Missile_Explode(MissileMgr::Missile* p, u32 arg1);

/* MissileMgr::Missile : CollSphere, ObjCollect<MissileMgr::Missile> (+0x54) (RTTI 804F05E0): a homing missile. Layout
 * from its ctor __ct__Q210MissileMgr7MissileFP11KirbyHandle (MissileMgr::Missile::Missile: CollSphere(0), the
 * ObjCollect level, own vtables, owner the argument, the model from the MissileMgr archive, the EffectHandle,
 * ModelEffect(0), SoundHandle, EffectorExplode and Shadow inline ctors, the Vec3 members 0.0f, diveTurn 0.0f,
 * x1DC..hitStop 0; then player = the argument's GetPlayer(), the CollSphere velocity (and lastVelocity / prevCenter) =
 * the argument's direction * speed (at least half of missile.speed), soundPos = the center, homingDist = the route
 * length * missile.homingLaps) and its dtor __dt__Q210MissileMgr7MissileFv (MissileMgr::Missile::~Missile). The
 * per-frame step MissileMgr_Missile_Fly gives state / speed / homingDist / target / diveDir / diveTurn. */
struct MissileMgr::Missile : CollSphere, ObjCollect<MissileMgr::Missile> {
    KirbyHandle* owner;         /* 0x060 ctor argument (the object that fires it) */
    FL_JObj model;              /* 0x064 */
    bool finished;                /* 0x070 ctor 0; MissileMgr_Missile_Update sets it once blastFrame is past 0x78 and the blast sound
                                   has stopped; MissileMgr::Missile::IsFinished, MissileMgr's remove_if predicate, returns it */
    u32 state;                  /* 0x074 ctor 0; MissileMgr_Missile_Fly: 0 launch, 1 slow down, 2 speed up, 3 dive, 4 cruise */
    u16 x78;                    /* 0x078 ctor 0 */
    u16 blastFrame;             /* 0x07A ctor 0; 0 while flying (MissileMgr_Draw draws the model, MissileMgr_Missile_Update steps it),
                                   set to 1 by the explosion MissileMgr_Missile_Explode, then counted up each frame: the explosion
                                   is disarmed at missile.blastTime */
    EffectHandle effect;        /* 0x07C */
    ModelEffect modelEffect;    /* 0x0C8 ctor ModelEffect(0) */
    SoundHandle sound;          /* 0x0DC */
    EffectorExplode explode;    /* 0x118 */
    SimpleShadowMgr::Shadow shadow; /* 0x160 */
    Vec3 lastVelocity;          /* 0x190 ctor 0.0f, then the start velocity; MissileMgr_Missile_Fly stores the velocity here at the
                                   end of each frame and restores it at the start, MissileMgr_Missile_Update when a hold ends */
    Vec3 prevCenter;            /* 0x19C ctor 0.0f, then the start velocity; MissileMgr_Missile_Fly stores the sphere
                                   center here at the end of each frame (on a hit whose normal is vertical
                                   (|hitNormal.y| = 1) it lifts the missile while the center has not moved) */
    Vec3 diveDir;               /* 0x1A8 ctor 0.0f; the heading when homing ends (state 3), turned by diveTurn each frame */
    Vec3 hitNormal;             /* 0x1B4 ctor 0.0f; the slot-9 course hit (OnCourseHit) keeps the segment query's
                                   normal here; MissileMgr_Missile_Fly climbs along it (|y| < 1) and clears it each frame */
    Vec3 soundPos;              /* 0x1C0 ctor 0.0f, then the start position; the center each frame (MissileMgr_Missile_Update): where the
                                   launch / blast sounds play (SoundHandle_Play 0x70015 / 0x70016) */
    f32 speed;                  /* 0x1CC */
    u32 player;                 /* 0x1D0 the owner's GetPlayer() (its player index) */
    f32 homingDist;             /* 0x1D4 route length * missile.homingLaps, less the distance flown each frame */
    f32 diveTurn;               /* 0x1D8 ctor 0.0f; a random yaw rate set when homing ends */
    u8 x1DC;                    /* 0x1DC ctor 0 */
    KirbyHandle* target;        /* 0x1E0 ctor 0; the rider within reach */
    u32 hitStop;                /* 0x1E4 ctor 0; 6 when it reaches its target (with the target's SetHitStop(6)): MissileMgr_Missile_Update
                                   holds the missile still while it counts down, then explodes it (MissileMgr_Missile_Explode(p, 10)) */
    Missile(KirbyHandle* owner);      /* MissileMgr::Missile::Missile */
    Missile(const Missile& o);  /* MissileMgr::Missile::Missile */
    virtual void OnCourseHit(struct SegmentQuery* q);   /* ahead of the dtor: the table stands with it */
    virtual Missile* GetNext() const;
    bool IsFinished() { return finished; } /* the predicate of the manager's remove_if */
};                              /* 0x1E8 */

/* SmokeMgr::Smoke : CollSphere, ObjCollect<SmokeMgr::Smoke> (+0x54) (RTTI 804BF304): a smoke cloud. Layout from its
 * ctor SmokeMgr::Smoke::Smoke(const Vec&, const Vec&, s32) (SmokeMgr::Smoke::Smoke: CollSphere(3), the ObjCollect level, own vtables, the
 * EffectorSpin and EffectHandle inline ctors, life / timer smoke.smokeLife; then the spin's knockStun / knockSpeed /
 * hitSpin from the smoke item data and its owner = the s16 argument) and its dtor __dt__Q28SmokeMgr5SmokeFv. */
struct SmokeMgr::Smoke : CollSphere, ObjCollect<SmokeMgr::Smoke> {
    EffectorSpin spin;          /* 0x60 */
    EffectHandle effect;        /* 0xA4 */
    u32 life;                   /* 0xF0 ctor: smoke.smokeLife */
    u32 timer;                          /* 0xF4: frames left: starts at life, counted down each frame; at 0 the smoke ends (SmokeMgr_Smoke_Update), as Ember.timer */
    Smoke(const Vec& center, const Vec& velocity, s32 owner);   /* __ct__Q28SmokeMgr5SmokeFRC3VecRC3Vecl */
    Smoke(const Smoke& o) : CollSphere(o), spin(o.spin), life(o.life), timer(o.timer) {}
    inline virtual Smoke* GetNext() const;
    inline virtual u8 HitsWater();
    ~Smoke();
    /* the predicate of the manager's remove_if: its time is up and its effect has no generator */
    bool IsDead()
    {
        bool r = timer == 0;
        if (r) r = !effect.gen;
        return r;
    }
};                              /* 0xF8 */

#include "msl/vector_t.h"

/* GrenadeMgr::Grenade : CollSphere, ObjCollect<GrenadeMgr::Grenade> (+0x54) (RTTI 804EFD7C; the same vtable split as
 * ItemMgr::Item): a bomb. Layout from its ctor __ct__Q210GrenadeMgr7GrenadeFRC3VecRC3Vec8F32ValueRC3Vecl
 * (GrenadeMgr::Grenade::Grenade: CollSphere(4), the ObjCollect level, own vtables, var_startPos the first Vec, the
 * model from the GrenadeMgr archive, center its "bomb_center*" joint, finished / blastFrame 0, x84 0.0f, the
 * EffectorExplode, EffectHandle, SoundHandle and Shadow inline ctors; then the center (Sphere slot 6) from the second
 * argument, the radius from the third, explode's knockStun / knockAngle / knockSpeed from the bomb item data and its
 * owner = the last argument, the velocity = the dir argument, the model's scale, translate and rotation Y =
 * atan2(dir.x, dir.z)) and its dtor __dt__Q210GrenadeMgr7GrenadeFv (GrenadeMgr::Grenade::~Grenade: it credits
 * explode.hitCount to GrenadeMgr::hitTotal when the owner Kirby's IsHumanControlled() is set). GrenadeMgr_AddGrenade
 * builds one (0x194) on the stack. */
struct GrenadeMgr::Grenade : CollSphere, ObjCollect<GrenadeMgr::Grenade> {
    Vec var_startPos;                  /* 0x060 ctor: the first Vec argument */
    FL_JObj model;              /* 0x06C the GrenadeMgr archive's model */
    struct HSD_JObj* center;    /* 0x078 ctor: the model's "bomb_center*" joint (rotated to the direction) */
    bool finished;              /* 0x07C ctor 0; GrenadeMgr_Grenade_Update sets it once blastFrame is past bomb.blastTime and the
                                   blast sound and effect have ended, or when it falls below y -50 (as MineMgr::Mine::finished /
                                   MissileMgr::Missile::finished) */
    u16 blastFrame;             /* 0x07E ctor 0; 0 until GrenadeMgr_Grenade_Explode sets 1 (the model is drawn and the slot-9 hit
                                   explodes it only while 0), then counted up each frame: the explosion is disarmed at
                                   bomb.blastTime (as MineMgr::Mine::blastFrame / MissileMgr::Missile::blastFrame) */
    u16 var_spinFrame;          /* 0x080 ctor 0, nothing counts it up: the center joint turns about x by -0.25 * it */
    Vec x84;                  /* 0x084 ctor 0.0f */
    EffectorExplode explode;    /* 0x090 */
    EffectHandle effect;        /* 0x0D8 */
    SoundHandle sound;          /* 0x124 */
    SimpleShadowMgr::Shadow shadow; /* 0x160 */
    Grenade(const Vec& pos, const Vec& center, F32Value radius, const Vec& dir, s32 owner);  /* GrenadeMgr::Grenade::Grenade */
    Grenade(const Grenade& o);  /* GrenadeMgr::Grenade::Grenade */
    virtual void OnCourseHit(struct SegmentQuery* q);   /* ahead of the dtor: the table stands with it */
    virtual Grenade* GetNext() const;
    ~Grenade();
    bool IsFinished() { return finished; } /* the predicate of the manager's remove_if */
};                              /* 0x190 */

/* BG4000::Bomb : CollSphere (RTTI __RTTI__Q26BG40004Bomb; vtable __vt__Q26BG40004Bomb, the CollSphere ObjCollect part's
 * vtable +0x28 in it; no ObjCollect<Bomb> base of its own): a bomb the BG4000 stage drops. Layout from its ctor
 * __ct__Q26BG40004BombFPvRC3Vec (BG4000::Bomb::Bomb: CollSphere(4), own vtables, the model from the desc argument, hits
 * the BG4000Info bombHitsToVanish, the Shadow, two EffectHandle, SoundHandle and landPos zeroing inline ctors; then the
 * model's first anim set at rate / frame 0, the center (Sphere slot 6) from the position argument, the velocity
 * from the bombMin/MaxSpeedXZ / bombMinSpeedY pair with a random sign) and its dtor __dt__Q26BG40004BombFv. */
/* JObj: the joint class the Lbl8033C7D8 ctor's mangled name carries (P4JObj; EffectHeat's ctor takes it too). An
 * HSD_JObj by layout; the ctors read only its translation (the inline getter in Lbl8033C7D8::Lbl8033C7D8, a2d_bg4000.cpp). */
struct JObj {
    u8 pad[0x38];
    Vec3 translate;         /* 0x38 */
};
/* Lbl8033C7D8 (no RTTI; the name its ctor symbol __ct__11Lbl8033C7D8FP7FL_JObjPcP4JObjP8HSD_JObjl carries, Lbl8033C7D8::Lbl8033C7D8): one of
 * the volcano's three craters, 0x148 bytes (__ct__6BG4000Fv's operator new; BG4000 keeps them in craters). Layout from that ctor,
 * Lbl8033C7D8::Reset (its reset, the ctor's last call) and its deleting dtor __dt__11Lbl8033C7D8Fv (BG4000's dtor). */
struct Lbl8033C7D8 {
    struct Item;
    struct Pair { char* name; char* pattern; };     /* the ctor's table: a vent joint's name pattern, its Item's wall pattern */
    s32 index;                  /* 0x000 ctor argument: 0..2 (__ct__6BG4000Fv); the lava launcher's crater argument */
    JObj* joint;                        /* 0x004: ctor argument: soundPos is its translation; the EffectHeat's and the big
                                 * eruption's effect joint */
    struct HSD_JObj* jobj;      /* 0x008 ctor argument: the crater joint whose anims Lbl8033C7D8::Reset resets */
    Vector<Item*> items;        /* 0x00C the Items (vents) the ctor builds on the joints its name selects */
    Vec soundPos;             /* 0x018 joint's translation: the big eruption's sound position */
    char* name;                 /* 0x024 ctor argument: the "WALL_SW_MAGMA_*" name the ctor matches */
    u32 eruptions;              /* 0x028 small eruptions that shook the course (the smallEruptShakeRate roll) since the
                                 * last big one (Lbl8033C7D8::Update compares it with BG4000Info smallEruptsPerBig) */
    u8 chain;                   /* 0x02C set by another crater's chain roll (bigEruptChainRate) */
    u32 wait;                   /* 0x030 big-eruption wait (180 after one) */
    EffectHandle effect;        /* 0x034 the big eruption's effect (0x28BA on joint) */
    SoundHandle sound;          /* 0x080 */
    AudienceHandle audience;    /* 0x0BC the crowd reaction to a big eruption (AudienceHandle_Play(.., 2, 2)) */
    EffectHeat heat;            /* 0x0D0 its enabled / var_indOffset: the glow Lbl8033C7D8::Update turns on and fades */
    u32 glowTime;               /* 0x13C Lbl8033C7D8::Reset 0; 0x294 after a big eruption, the fade's last 180 frames */
    f32 animStart;              /* 0x140 the crater anim's current loop start */
    u32 animWait;               /* 0x144 frames until the next loop (7) */
    Lbl8033C7D8(struct FL_JObj* g, char* name, JObj* jobj, struct HSD_JObj* craterJoint, s32 flag);
    ~Lbl8033C7D8();
    void StepAnim();
    void Reset();                   /* the ctor's last call */
    void Update();
    void OnWallHit(WallQuery* hit);
};                              /* 0x148 */
/* An Item of a Lbl8033C7D8: a vent (the ctor's `new`, 0xAC; freed one by one in __dt__11Lbl8033C7D8Fv; hit and update in
 * a2d_bg4000.cpp). */
struct Lbl8033C7D8::Item {
    struct HSD_JObj* jobj;      /* 0x00 the joint */
    char* pattern;              /* 0x04 the ctor table entry's second word: matched against a hit's other joint name */
    Vec pos;                  /* 0x08 jobj's translation (the vent's sound position) */
    u32 timer;                  /* 0x14 ctor 0; the cooldown after a hit (BG4000Info smallEruptWait) */
    EffectHandle effect;        /* 0x18 */
    SoundHandle sound;          /* 0x64 */
    Vec hitPos;               /* 0xA0 the last hit's point */
    Item(struct HSD_JObj* j, char* pattern);
    ~Item() {}
    void Reset();               /* clears the hit cooldown */
    void Update();              /* counts it down */
    bool OnWallHit(WallQuery* hit);
};                              /* 0xAC */
#include "game/a2d_lavabomb.h"   /* LavaBombContainer (BG4000::lavaBombs) */
/* BG1000::Bomb (and BG1000 itself): game/a2d_bg1000.h. */


typedef struct SphereBase SphereBase;  /* (also visible after a merged TU's `cplusplus reset`) */
typedef struct Sphere Sphere;
typedef struct EffectorSpin EffectorSpin;
typedef struct EffectorSandSpin EffectorSandSpin;
typedef struct EffectorTire EffectorTire;
typedef struct EffectorShortcut EffectorShortcut;
typedef struct EffectorExplode EffectorExplode;
typedef struct EffectorPress EffectorPress;
typedef struct CylinderBase CylinderBase;
typedef struct Cylinder Cylinder;
typedef struct EffectorElec EffectorElec;
typedef struct EffectorBurn EffectorBurn;
typedef struct EffectorBlowCylinder EffectorBlowCylinder;
typedef struct EffectorWhirlpool EffectorWhirlpool;
typedef struct EffectorGikonoko EffectorGikonoko;
typedef struct EffectorDrill EffectorDrill;
typedef struct EffectorFreeze EffectorFreeze;
typedef struct CollSphere CollSphere;
}

/* The out-of-line slot functions of Sphere, CollSphere and ObjCollect<CollSphere>, defined in the game-mode file
 * (game/a2d_gamemodeoperate.cpp; SphereBase::Draw in game/a2d_spherebase.cpp) and listed by every vtable of a Sphere / CollSphere class
 * (__vt__6Sphere, __vt__10CollSphere, EmberMgr::Ember, GrenadeMgr::Grenade, MineMgr::Mine, MissileMgr::Missile,
 * SmokeMgr::Smoke, ItemMgr::Item, BG4000::Bomb). */
struct SegmentQuery;
extern "C" {
void CpuObstacleMgr_Update(CpuObstacleMgr* s);
void EnemyMgr_Update(EnemyMgr* self);
void KirbyEffector_Update(KirbyEffector* self);
void* ObjCollect_CollSphere_GetPrev(ObjCollectNode self);       /* +0x20; by value: a pointer parameter schedules the
                                                             * prev / next load ahead of the argument zeroing */
void CollSphere_CollideSphere(CollSphere* a, CollSphere* b);
void CollSphere_CollideCourse(CollSphere* self, const Vec3* start);
}

/* The same ObjCollect<T> slots (+0x0C .. +0x24, as above) for the other collected classes of this header, also defined
 * in the game-mode file: KirbyEffector::Effector, EmberMgr::Ember, GrenadeMgr::Grenade, MineMgr::Mine,
 * MissileMgr::Missile. */

/* vtable slots (definitions: a2d_gamemodeoperate.cpp, a2d_cylinderbase.cpp) */
extern "C" {
/* the i-th Kirby the effector has hit, taken out of its list; NULL when there is none */
KirbyHandle* KirbyEffector_Effector_PopHit(KirbyEffector::Effector* self, s32 i);
}

extern "C" {
void MineMgr_AddMine(MineMgr* p, const Vec* pos);
void MissileMgr_AddMissile(MissileMgr* p, KirbyHandle* owner);
void GrenadeMgr_Grenade_Explode(GrenadeMgr::Grenade* self);
void GrenadeMgr_Grenade_Draw(GrenadeMgr::Grenade* self);
void GrenadeMgr_Grenade_Update(GrenadeMgr::Grenade* o);
void EmberMgr_Ember_Update(EmberMgr::Ember* self);
void SmokeMgr_Smoke_Update(SmokeMgr::Smoke* self);
}

#include "game/a2d_nodepool.h"

/* the pools behind the lists of these (each publishes itself in its instance word; game/a2d_nodepool.h) */
NODE_POOL(MineMgr_Pool, MineMgr::Mine, 32)
NODE_POOL(EmberMgr_Pool, EmberMgr::Ember, 64)
NODE_POOL(SmokeMgr_Pool, SmokeMgr::Smoke, 64)
NODE_POOL(MissileMgr_Pool, MissileMgr::Missile, 64)
NODE_POOL(GrenadeMgr_Pool, GrenadeMgr::Grenade, 64)
NODE_POOL(ChickMgr_Pool, ChickMgr::Chick, 6)
NODE_POOL(ItemMgr_Pool, ItemMgr::Item, 80)
NODE_POOL(CpuObstacleMgr_Pool, CpuObstacleMgr::CpuObstacle, 32)




extern "C" {
void GrenadeMgr_Update(GrenadeMgr* self);
void GrenadeMgr_Draw(GrenadeMgr* self);
void GrenadeMgr_AddGrenade(GrenadeMgr* self, const Vec& pos, const Vec& center, F32Value radius, const Vec& dir, s32 owner);
}

extern "C" {
void MineMgr_Update(MineMgr* self);
void MineMgr_Draw(MineMgr* self);
}

extern "C" {
void EmberMgr_Update(EmberMgr* self);
void EmberMgr_AddEmber(EmberMgr* mgr, const Vec& pos, u32 owner, u32 fire_count);
void SmokeMgr_Update(SmokeMgr* self);
void SmokeMgr_AddSmoke(SmokeMgr* self, const Vec& pos, const Vec& dir, s32 owner);
void MissileMgr_Update(MissileMgr* self);
void MissileMgr_Draw(MissileMgr* self);
}

extern "C" {
void ItemMgr_Update(ItemMgr* self);
void TopRideItem_PartyBallUpdate(ItemBall* self, bool paused);
void ItemMgr_Draw(ItemMgr* self);
void ItemBall_Start(struct ItemBall* self);
}

#endif
