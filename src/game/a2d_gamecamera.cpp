/* The camera file: GameCamera (ctor, anim), GameCameraStd (ctor, control with its framing helper FrameTargets), the
 * sine / cosine pair, GameCameraCloseup, GameCameraFPV and GameCameraFix (ctor, control each), and the members of the
 * vector templates it instantiates. The classes' dtors are in game/a2d_gamemodeoperate.cpp. */
#include "types.h"
#include "msl/MWRTTI.h"
#include "msl/float.h"
#include "msl/math.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/cobj.h"
#include "msl/vector_t.h"
#include "game/a2d_math.h"
#include "game/a2d_kirby.h"          /* F32ValueOut */
#include "game/a2d_unit.h"
#include "game/heap.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "msl/ansi_files.h"
#include "game/kar_vector.h"
#include "game/kar_vec.h"
#include "msl/trig_inline.h"
#include "game/a2d_base.h"          /* GameCamera, GameCameraStd / Closeup / FPV / Fix */
#include "game/a2d_sector.h"        /* ResultRoute, Quake */
#include "game/a2d_kurakko.h"       /* GameCamera_cos, GameCamera_sin */
#include "game/a2d_courseperform.h" /* CourseFactory_GetCurrentInfo */
#include "game/a2d_route.h"
inline void operator+=(Vec& a, Vec b) { PSVECAdd(&a, &b, &a); }
inline void operator-=(Vec& a, Vec b) { PSVECSubtract(&a, &b, &a); }
inline Vec& Vec::normalize() { PSVECNormalize(this, this); return *this; }

inline Vec operator+(Vec a, const Vec3& b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec operator-(Vec a, Vec b) { PSVECSubtract(&a, &b, &a); return a; }
inline Vec operator*(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }
inline Vec operator/(Vec a, const f32& s) { PSVECScale(&a, &a, 1.0f / s); return a; }
inline Vec sub(Vec a, const Vec3& b) { PSVECSubtract(&a, &b, &a); return a; }
inline Vec Cross(Vec a, const Vec& b) { PSVECCrossProduct(&a, &b, &a); return a; }
inline f32 Dot(const Vec& a, const Vec& b) { return PSVECDotProduct(&a, &b); }

template <class T> inline const T& Min(const T& a, const T& b) { return (a < b) ? a : b; }

inline F32ValueOut scl(F32ValueOut a, f32 k) { return F32ValueOut(a.v * k); }

static inline f32 perRate(f32 v) { return v / unitScalar(); }
static inline f32 toRad(const F32ValueOut& v) { return v.v / unitScalar(); }

inline GameCamera* getCam() { return dynamic_cast<GameCamera*>(Singleton<GameCamera>::instance); }
inline Quake* getQuake() { return dynamic_cast<Quake*>(Singleton<Quake>::instance); }

inline FL_CObj::FL_CObj(SceneCameraDesc* d) : desc(d) { cobj = HSD_CObjLoadDesc(desc->desc); }

GameCamera::GameCamera(SceneCameraDesc* desc) : FL_CObj(desc), policy(0), shake(1)
{
    pose.eye.x = 0.0f;
    pose.eye.y = 0.0f;
    pose.eye.z = 0.0f;
    pose.dir.x = 0.0f;
    pose.dir.y = 0.0f;
    pose.dir.z = 1.0f;
    pose.up.x = 0.0f;
    pose.up.y = 1.0f;
    pose.up.z = 0.0f;
    pose.fov = 30.0f * unitDeg();
    pose.aspect = 1.33f;
    targets.reserve(0x28);
}

/* the policy updates the eye, then the CObj takes eye, eye + dir and the fov */
void GameCamera::anim()
{
    policy->control(targets, pose);
    HSD_CObjSetEyePosition(cobj, &pose.eye);
    {
        Vec w = Vec(pose.eye) + pose.dir;
        HSD_CObjSetInterest(cobj, &w);
    }
    HSD_CObjSetFov(cobj, pose.fov.v / unitDeg());
    HSD_CObjAnim(cobj);
}

GameCameraStd::GameCameraStd()
{
    followBlend = 1.0f;
    frontDist = 15.0f;
    frontDist1P = 32.0f;
    extraDist = 0.5f;
    extraRouteWidth = 5.0f;
    pitch = 60.0f * unitDeg();
    fov = 30.0f * unitDeg();
    followSpeedH = 8.0f * unitPercent();
    followSpeedV = 8.0f * unitPercent();
    zoomInFollow1P = 25.0f * unitPercent();
    zoomOutFollow1P = 50.0f * unitPercent();
    shakeRate = 0.6f;
    var_look_ahead = 0;
    facingBack = 0;
}

Vec GameCameraStd::FrameTargets(const Vec* upIn, const Vec* dirIn, const Vector<GameCameraFramePoint>& pl, F32ValueOut fov, f32 aspect)
{
    Vec up = *upIn;
    Vec back(-dirIn->x, -dirIn->y, -dirIn->z);
    Vec side = Cross(back, up);
    PSVECNormalize(&side, &side);
    PSVECNormalize(&up, &up);
    back = Cross(up, side);
    f32 s = GameCamera_sin(toRad(fov));
    f32 c = GameCamera_cos(toRad(fov));
    atan(aspect * (f32)tan(toRad(fov)));
    f32 h = atan(1.1f * (f32)tan(toRad(fov)));
    f32 sh = GameCamera_sin(h);
    f32 ch = GameCamera_cos(h);
    Vec p0(0.0f, c, s);
    Vec p1(0.0f, -c, s);
    Vec p2(ch, 0.0f, sh);
    Vec p3(-ch, 0.0f, sh);
    Vec q0(0.0f, s, c);
    Vec q1(sh, 0.0f, ch);
    f32 ns = -s;
    f32 nsh = -sh;
    f32 m0, m1, m2, m3;
    m0 = m1 = m2 = m3 = FLT_MAX;
    u32 i;
    for (i = 0; i < pl.size; i++) {
        Vec v = pl[i].p;
        v = Vec(Dot(v, side), Dot(v, back), Dot(v, up));
        m0 = Min(m0, Dot(v, p0) - pl[i].w);
        m1 = Min(m1, Dot(v, p1) - pl[i].w);
        m2 = Min(m2, Dot(v, p2) - pl[i].w);
        m3 = Min(m3, Dot(v, p3) - pl[i].w);
    }
    f32 d0 = Dot(p0, q0);
    Vec r0 = (q0 * m0 + Vec(0.0f, ns, c) * m1) / d0;
    f32 d1 = Dot(p2, q1);
    Vec r1 = (q1 * m2 + Vec(nsh, 0.0f, ch) * m3) / d1;
    f32 z = Min(r0.z, r1.z);
    f32 y = r0.y;
    f32 x = r1.x;
    Vec r = side * x + back * y + up * z;
    return r;
}

extern "C" f32 GameCamera_cos(f32 x)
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

extern "C" f32 GameCamera_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

/* a framing point's extra distance: its margin on top of h */
static inline f32 addMargin(f32 h, f32 margin) { margin = h + margin; return margin; }
/* The route is taken as const: its count and array loads in the loop header and tail are hoisted
   across the calls (const loads), the accesses through this non-const view are reloaded. */
#define NR ((Vector<GameCameraTarget>*)&r)
/* GameCameraStd's ControlPolicy slot (vtable 804F0FE8 +0x8; GameCameraFPV's is GameCameraFPV::control): A frames the
   course's fixed-camera box (CourseFactoryInfo), B the GameCamera.targets entries and their route points; the camera
   moves towards their blend. followBlend is the blend weight: GameMenu::Camera's 固定カメラ (fixed camera) toggle sets it to
   0.0 when on, 1.0 when off (a2d_gamemenu.cpp). */
void GameCameraStd::control(const GameCameraTargets& r, Pose& c)
{
    Vector<GameCameraFramePoint> pts;
    f32 a0 = pitch;
    f32 a = a0 / unitScalar();
    Vec A;
    Vec B;
    CourseFactoryInfo* bb;
    f32 tz, ty, tx;
    f32 bx, by, bz;
    f32 px, py, pz;
    f32 minz;
    u32 i;
    u32 j;

    c.dir = Vec(0.0f, -GameCamera_sin(a), -GameCamera_cos(a));
    bb = CourseFactory_GetCurrentInfo();
    {
        f32 x0 = bb->fixedCameraPos[0], y0 = bb->fixedCameraPos[1], z0 = bb->fixedCameraPos[2], x1 = bb->fixedCameraPos[3], y1 = bb->fixedCameraPos[4], z1 = bb->fixedCameraPos[5];
        pts.push_back(GameCameraFramePoint(x0, z0, y0, extraDist));
        pts.push_back(GameCameraFramePoint(x1, z0, y0, extraDist));
        pts.push_back(GameCameraFramePoint(x0, z0, y1, extraDist));
        pts.push_back(GameCameraFramePoint(x1, z0, y1, extraDist));
        pts.push_back(GameCameraFramePoint(x0, z1, y0, extraDist));
        pts.push_back(GameCameraFramePoint(x1, z1, y0, extraDist));
        pts.push_back(GameCameraFramePoint(x0, z1, y1, extraDist));
        pts.push_back(GameCameraFramePoint(x1, z1, y1, extraDist));
    }
    A = FrameTargets(&c.dir, &c.up, pts, scl(c.fov, 0.5f), c.aspect);
    bx = 0.0f;
    minz = FLT_MAX;
    i = 0;
    j = 0;
    by = bx;
    bz = -minz;
    Vector<GameCameraFramePoint> pts2;
    for (; i < r.size; j++, i++) {
        GameCameraTarget* b = &r.data[j];
        if (b->type == 2) {
            pts2.push_back(GameCameraFramePoint(b->pos, extraDist));
        } else {
            f32 h, hh, mx;
            ResultRoute m(b->pos);
            mx = m.route_dist;
            ResultRoute o(0.0f, mx);
            h = extraRouteWidth;
            hh = h;
            if (0.0f == h) hh = 0.5f * o.width;
            GameCameraTarget* b2;
            if (m.width > 0.0f && (b2 = &NR->data[j])->type == 0) {
                f32 s;
                f32 d, f;
                s = (NR->size <= 1) ? 2.4f : 1.0f;
                pts2.push_back(GameCameraFramePoint(b2->pos, addMargin(hh, bb->humanExtraDist * s)));
                d = PSVECDotProduct(&m.dir, &(&NR->data[j])->dir);
                if (facingBack) {
                    f = (d < -0.3f) ? 1.4285715f * (0.3f + d) : 1.0f;
                } else {
                    f = (d < -0.6f) ? 2.5f * (0.6f + d) : 1.0f;
                }
                facingBack = (f < 0.0f) ? 1 : 0;
                ResultRoute o2(0.0f, frontDist * f + mx);
                if (0.0f == h) h = 0.5f * o2.width;
                { const Vec3& p = o2.pos; pts2.push_back(GameCameraFramePoint(p, h + extraDist)); }
                if (NR->size <= 1) {
                    ResultRoute o3(0.0f, mx + frontDist1P);
                    { const Vec3& p = o3.pos; pts2.push_back(GameCameraFramePoint(p, h + extraDist)); }
                }
            } else {
                pts2.push_back(GameCameraFramePoint(NR->data[j].pos, hh + extraDist));
                if (var_look_ahead) {
                    ResultRoute o4(0.0f, mx + frontDist);
                    if (0.0f == h) h = 0.5f * o4.width;
                    { const Vec3& p = o4.pos; pts2.push_back(GameCameraFramePoint(p, h + extraDist)); }
                }
            }
        }
        {
            GameCameraTarget* b5 = &r.data[j];
            f32 zz = r.data[j].pos.z;
            if (minz > zz) minz = zz;
            if (b5->type == 0 && bz < zz) {
                bx = b5->pos.x;
                by = b5->pos.y;
                bz = b5->pos.z;
            }
        }
    }
    if (bz > -FLT_MAX) {
        bz = 0.35f * (bz - minz) + bz; pts2.push_back(GameCameraFramePoint(bx, bz, by, extraDist));
    }
    B = FrameTargets(&c.dir, &c.up, pts2, scl(c.fov, 0.5f), c.aspect);
    {
        const Vec& t = Vec3_Lerp(A, B, followBlend);
        f32 s2;
        tx = t.x;
        ty = t.y;
        tz = t.z;
        if (getCam()->shake != 0) {
            f32 s = shakeRate;
            c.eye -= getQuake()->prev * s;
        }
        px = c.eye.x;
        py = c.eye.y;
        pz = c.eye.z;
        if (NR->size <= 1) {
            f32 dy;
            f32 g;
            dy = ty - py;
            if (dy < 0.0f) {
                f32 v = zoomInFollow1P;
                g = perRate(v);
            } else {
                f32 v = zoomOutFollow1P;
                g = perRate(v);
            }
            {
                f32 vx, vz, vy;
                vx = followSpeedH;
                px = g * ((tx - px) * (perRate(vx))) + px;
                vz = followSpeedH;
                pz = g * ((tz - pz) * (perRate(vz))) + pz;
                vy = followSpeedV;
                py = g * (dy * (perRate(vy))) + py;
            }
        } else {
            f32 vx, vz, vy;
            vx = followSpeedH;
            px = (tx - px) * (perRate(vx)) + px;
            vz = followSpeedH;
            pz = (tz - pz) * (perRate(vz)) + pz;
            vy = followSpeedV;
            py = (ty - py) * (perRate(vy)) + py;
        }
        c.eye.x = px;
        c.eye.y = py;
        c.eye.z = pz;
        c.fov.v = fov;
        if (getCam()->shake != 0) {
            s2 = shakeRate;
            c.eye += getQuake()->off * s2;
        }
    }
}

GameCameraCloseup::GameCameraCloseup() : targetKirby(0)
{
    pitch = 30.0f * unitDeg();
    azimuth = 90.0f * unitDeg();
    azimuthSpeed = 0.033f;
    kirbyDist = 35.0f;
    shakeRate = 0.6f;
}

/* GameCameraCloseup's ControlPolicy slot (vtable 804F0F8C +0x8). */
void GameCameraCloseup::control(const GameCameraTargets& r, Pose& c)
{
    f32 z;
    f32 y;
    f32 tt;
    f32 az;
    f32 el0;
    f32 az0;
    f32 el;
    f32 wob;

    az0 = pitch;
    az = az0 / unitScalar();
    el0 = azimuth;
    el = el0 / unitScalar();
    wob = azimuthSpeed;
    if (wob > 0.0f) {
        el = 0.7662421f * (wob * r.data[targetKirby].pos.x) + 1.5707964f;
        if (el > 2.3370385f) {
            el = 2.3370385f;
        }
        if (-el < (-2.3370385f)) {
            el = (-2.3370385f);
        }
    }
    y = -GameCamera_sin(el) * GameCamera_cos(az);
    z = -GameCamera_sin(az);
    c.dir.x = -GameCamera_cos(el) * GameCamera_cos(az);
    c.dir.y = z;
    c.dir.z = y;
    c.eye = r.data[targetKirby].pos - c.dir * kirbyDist;
    if (getCam()->shake != 0) {
        tt = shakeRate;
        c.eye += getQuake()->off * tt;
    }
}

GameCameraFPV::GameCameraFPV() : targetKirby(0), pitch(30.0f * unitDeg()), kirbyDist(15.0f), shakeRate(0.6f) {}

/* GameCameraFPV's ControlPolicy slot (vtable 804F0F28 +0x8). */
void GameCameraFPV::control(const GameCameraTargets& r, Pose& c)
{
    f32 y;
    f32 z;
    f32 tt;
    f32 az;
    f32 az0;

    ResultRoute m(r.data[targetKirby].pos);
    ResultRoute o(0.0f, 15.0f + m.route_dist);
    {
        Vec d = sub(o.pos, r.data[targetKirby].pos);
        d.normalize();
        az0 = pitch;
        az = az0 / unitScalar();
        z = d.z * GameCamera_cos(az);
        y = -GameCamera_sin(az);
        c.dir.x = d.x * GameCamera_cos(az);
        c.dir.y = y;
        c.dir.z = z;
    }
    c.eye = r.data[targetKirby].pos - c.dir * kirbyDist;
    if (getCam()->shake != 0) {
        tt = shakeRate;
        c.eye += getQuake()->off * tt;
    }
}

GameCameraFix::GameCameraFix() : shakeRate(0.6f) {}

static inline Vec eye(GameCamera* cam)
{
    Vec v;
    HSD_CObjGetEyePosition(cam->cobj, &v);
    return v;
}

static inline Vec interest(GameCamera* cam)
{
    Vec v;
    HSD_CObjGetInterest(cam->cobj, &v);
    return v;
}

static inline Vec sub(Vec a, const Vec* b)
{
    PSVECSubtract(&a, b, &a);
    return a;
}

static inline Vec scale(Vec a, f32 t)
{
    PSVECScale(&a, &a, t);
    return a;
}

static inline void add(Vec* d, Vec a)
{
    PSVECAdd(d, &a, d);
}

/* GameCameraFix's ControlPolicy slot (vtable 804F0ECC): eye and direction from the current CObj, up (0, 1, 0); with
 * camera shake on, the Quake delta scaled by shakeRate moves the eye. */
void GameCameraFix::control(const GameCameraTargets& targets, Pose& pose)
{
    pose.eye = eye(getCam());
    pose.dir = sub(interest(getCam()), &pose.eye);
    pose.up.x = 0.0f;
    pose.up.y = 1.0f;
    pose.up.z = 0.0f;
    if (getCam()->shake != 0) {
        f32 t = shakeRate;
        add(&pose.eye, scale(Vec(Quake_GetDelta(getQuake())), t));
    }
}

/* the vector members the file instantiates: reserve for GameCamera::targets, the rest for the framing points */
