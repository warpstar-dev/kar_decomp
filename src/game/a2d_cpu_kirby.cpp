#include "types.h"
#include "game/a2d_vec3.h"
#include "game/fl_jobj.h"
#include "sysdolphin/baselib/debug.h"
#include "game/objcollect.h"
#include "sysdolphin/baselib/objalloc.h"
#include "dolphin/os/OSError.h"
#include "game/kar_vec.h"
#include "msl/MWRTTI.h"
#include "msl/float.h"
#include "game/a2d_math.h"
#include "msl/trig_inline.h"
#include "dolphin/mtx.h"
#include "game/a2d_route.h"
#include "game/a2d_sector.h"
#include "game/a2d_routeem.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_kirby.h"
#include "game/a2d_base.h"
#include "game/a2d_effector.h"
#include "game/a2d_kirbyfull.h"
#include "game/a2d_controlpolicy.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/colldobjdesc.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_sheettexmgr.h"
#include "game/a2d_color.h"
extern "C" {
/* the RTTI records (and short class-name strings) this file uses, written out ahead of its strings */
#include "game/a2d_cpuinfo.h"
}

/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
#include "game/a2d_stardustloops.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_maplists.h"
#include "game/a2d_rumbleinfo.h"
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }
#include "game/a2d_windowlists.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"
extern "C" {

static CpuControlInfo infoDesc = {
    20.0f,
    60.0f,
    {1.0f, 20.0f},
    {20.0f, 20.0f, 30.0f},
    {0.0f, 5.0f},
    20.0f,
    {0.0f, 5.0f},
    90.0f,
    {5.0f, 15.0f},
    10.0f,
    12.0f,
    180.0f,
    {4.0f, 1.0f, 2.0f, 3.0f, 5.0f, 6.0f, 7.0f, 8.0f},
    {30.0f, 27.0f, 30.0f, 35.0f, 25.0f, 40.0f, 20.0f, 15.0f, 45.0f},
    {1.0f, 0.5f, 1.0f, 1.0f, 0.1f, 3.0f, 0.1f, 0.1f, 3.0f},
    {1.0f, 0.5f, 0.1f, 1.0f, 1.0f, 0.1f, 3.0f, 0.1f, 3.0f},
    {1.0f, 0.5f, 1.0f, 0.1f, 1.0f, 0.1f, 0.1f, 3.0f, 3.0f},
    {0.0f, 4.0f, 4.0f, 4.0f},
    {30.0f, 60.0f},
    {60.0f, 45.0f, 30.0f, 10.0f, 0.0f},
    {0.0f, 10.0f, 20.0f, 40.0f, 100.0f},
    {0.0f, 10.0f, 20.0f, 40.0f, 100.0f},
    {0.0f, 8.0f, 15.0f, 40.0f, 100.0f},
    {0.0f, 20.0f, 40.0f, 70.0f, 100.0f},
    {0.0f, 20.0f, 50.0f, 70.0f, 100.0f},
    {80.0f, 65.0f, 50.0f, 0.0f, -70.0f},
    {100.0f, 70.0f, 30.0f, 0.0f},
    4.0f,
};

}

/* the pool words of this file that its functions read by name (defined at the end) */

extern "C" {
CpuControlInfo* CpuControl_GetParam(void)
{
    return &infoDesc;
}
} /* extern "C" */

extern "C" {

static inline void PRINTF(char* name, f32 v)
{
    OSReport("    ");
    OSReport("/// %s\n", name);
    OSReport("    ");
    OSReport("%ff,\n", v);
}

#define ARRAY(name, a, n) \
    { \
        u32 i; \
        OSReport("    "); \
        OSReport(name); \
        OSReport("    "); \
        OSReport("{ "); \
        for (i = 0; i < n; i++) { \
            OSReport("%ff,", (a)[i]); \
        } \
        OSReport("},\n"); \
    }

void CpuControl_PrintInfo(CpuControlInfo* p)
{
    OSReport("/// CpuControl情報\n");
    OSReport("static CpuControlInfo   infoDesc = {\n");
    PRINTF("壁判定用の一定距離を得るための定数", p->wallDistConst);
    PRINTF("仮想プッシュスピード[km/h]", p->virtualPushSpeed);
    ARRAY("/// アイテム反応距離（最近、最遠）[m]\n", p->itemReactDist, 2);
    ARRAY("/// アイテム反応角度（その他、好き、大好き）[deg]\n", p->itemReactAngle, 3);
    ARRAY("/// 攻撃距離（最近、最遠）[m]\n", p->attackDist, 2);
    PRINTF("攻撃角度[deg]", p->attackAngle);
    ARRAY("/// ミサイル攻撃距離（最近、最遠）[m]\n", p->missileAttackDist, 2);
    PRINTF("ミサイル攻撃角度[deg]", p->missileAttackAngle);
    ARRAY("/// ボム攻撃距離（最近、最遠）[m]\n", p->bombAttackDist, 2);
    PRINTF("ボム攻撃角度[deg]", p->bombAttackAngle);
    PRINTF("攻撃カービィから逃げる反応距離[m]", p->fleeDist);
    PRINTF("行動確率タイマー[f]", p->actionTimer);
    ARRAY("/// ＣＰＵタイプ\n", p->cpuType, 8);
    ARRAY("/// ＣＰＵタイプ別 プッシュスピード\n", p->typePushSpeed, 9);
    ARRAY("/// ＣＰＵタイプ別 攻撃度\n", p->typeAttack, 9);
    ARRAY("/// ＣＰＵタイプ別 アイテム度\n", p->typeItem, 9);
    ARRAY("/// ＣＰＵタイプ別 スピン度\n", p->typeSpin, 9);
    ARRAY("/// ＣＰＵレベル\n", p->cpuLevel, 4);
    ARRAY("/// バカ最低時間[f]（最低、最高）\n", p->dumbTime, 2);
    ARRAY("/// バカになる確率[%]\n", p->dumbRate, 5);
    ARRAY("/// クイックスピンする確率[%]\n", p->quickSpinRate, 5);
    ARRAY("/// 攻撃する確率[%]\n", p->attackRate, 5);
    ARRAY("/// 逃げる確率[%]\n", p->fleeRate, 5);
    ARRAY("/// アイテム注目率[%]\n", p->itemFocusRate, 5);
    ARRAY("/// ヤクモノ注目率[%]\n", p->yakumonoFocusRate, 5);
    ARRAY("/// ハンデ率[%]\n", p->handicapRate, 5);
    ARRAY("/// 順位によるバカになる確立[%]\n", p->rankDumbRate, 4);
    PRINTF("デバッグ表示用ＣＰＵプレイヤー番号", p->debugCpuPlayer);
    OSReport("};\n");
}
} /* extern "C" */
#undef ARRAY

static bool isZero(const Vec& v) { return PSVECMag(&v) <= 0.0f; }

extern "C" {
/* the CPU helpers, defined below */
s32 CpuControl_GetItemPreference(ItemMgr::Item* item);
bool CpuControl_IsOnCollisionCourse(Vec* pos, Vec* vel, Vec* target, f32 dist, f32 range);
}

/* UpdateState: route-point lookahead for the kart AI; binary search over the next 2..14 route points. */

static inline Route* pack()
{
    return dynamic_cast<Route*>(Singleton<Route>::instance);
}

static inline EnemyMgr* ents()
{
    return getInstance<EnemyMgr>();
}

static inline Vec operator-(Vec a, const Vec& b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
}

static inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd(&a, &b, &a);
    return a;
}

static inline Vec vpos(SectorEM* p)
{
    return p->pos;
}

static inline f32 len(Vec v)
{
    return PSVECMag(&v);
}

static inline SectorEM* at(RouteEM* p, u32 n)
{
    return dynamic_cast<SectorEM*>(p->sectors.data[n % p->sectors.size]);
}

inline const f32& kmin(const f32& a, const f32& b)
{
    return (b < a) ? b : a;
}

inline const f32& kmax(const f32& a, const f32& b)
{
    return (a < b) ? b : a;
}

static inline f32 angleOf(EnemyMgr* e, Vec a, Vec b)
{
    return VecAngle(&a, &b);
}

static inline u32 __ir1(u32 v) { return v; }
u8 CpuControl::UpdateState(U* u)
{
    f32 d1;
    f32 d2;
    RouteEM* p;
    f32 mag;
    u32 lo;

    s8 c;
    u32 mid;
    u32 hi;
    u32 v;
    EnemyMgr* ea;
    EnemyMgr* eb;
    EnemyMgr* ec;

    p = dynamic_cast<RouteEM*>(pack());
    u->state = kirby->GetStateKind();
    u->pos = kirby->GetPos();
    u->vel = kirby->GetVel();
    u->dir = kirby->GetDir();
    mag = PSVECMag(&u->vel);
    { UnitMPerFrame v(mag); u->speed = v.v / unitKmPerHour(); }
    const KirbyScalar& r = kirby->GetCharge();
    u->charge = r.v / unitPercent();
    { f32 q = u->charge / 100.0f; u->pushSpeed = q * infoDesc.virtualPushSpeed; }
    u->charged = (u->charge > 0.0f) ? 1 : 0;
    u->push = 0;
    u->typePushSpeed = infoDesc.typePushSpeed[cpuType];
    u->typeAttack = infoDesc.typeAttack[cpuType];
    u->typeItem = infoDesc.typeItem[cpuType];
    u->typeSpin = infoDesc.typeSpin[cpuType];
    {
        Vec pt;
        Vec dir;
        if (isZero(u->vel)) {
            u->vel.x = 0.001f;
        }
        if (isZero(u->dir)) {
            u->dir.x = 0.001f;
        }
        if (0.0f == u->speed) {
            u->speed = 0.001f;
        }
        if (u->pushSpeed < u->speed) {
            u->pushSpeed = u->speed;
        }
        if (EnemyMgr_FindSector(ents(), &u->pos, &u->point, &u->routePos, &u->routeSide, &u->routeWidth)) {
            u->onRoute = 1;
            u->var_middleWalls = SectorEM_HasMiddleWalls(at(p, u->point));
            u->target = vpos(at(p, u->point + 1));
            u->targetPoint = u->point + 1;
            u->targetDir = u->target - u->pos;
            u->targetDist = PSVECMag(&u->targetDir);
            PSVECNormalize(&u->targetDir, &u->targetDir);
            c = EnemyMgr_IsInsideWalls(ents(), &u->pos, u->point);
            ents()->useWalls = c;
            pt = vpos(at(p, u->point));
            d1 = len(u->pos - u->target);
            d2 = len(u->pos - pt);
            u->routeDist = kmin(d1, d2);
            pt = vpos(at(p, u->point + 2));
            u->routeDir = pt - u->target;
            PSVECNormalize(&u->routeDir, &u->routeDir);
            lo = 2;
            hi = 14;
            do {
                mid = (hi + lo) >> 1;
                pt = vpos(at(p, u->point + mid));
                if (!EnemyMgr_CrossesWalls(ents(), &pt, &u->pos, u->point, u->point + mid, 1.0f)) {
                    u->target = pt;
                    u->targetPoint = u->point + mid;
                    u->targetDir = pt - u->pos;
                    u->targetDist = PSVECMag(&u->targetDir);
                    PSVECNormalize(&u->targetDir, &u->targetDir);
                    u->nextDir = Vec(vpos(at(p, u->point + mid + 1))) - pt;
                    PSVECNormalize(&u->nextDir, &u->nextDir);
                    lo = mid + 1;
                } else {
                    hi = mid - 1;
                }
            } while (lo <= hi);
            if (debug) {
                v = __ir1(u->targetPoint);
                ea = ents();
                ea->debugPoint = v;
                ea->debugColor.r = 0;
                ea->debugColor.g = 0;
                ea->debugColor.b = 0xff;
                ea->debugColor.a = 0xff;
            }
            dir = u->vel;
            PSVECNormalize(&dir, &dir);
            d1 = u->speed / infoDesc.wallDistConst;
            d1 = kmax(d1, 1.0f);
            PSVECScale(&dir, &dir, d1);
            u->probe = u->pos + dir;
            u->probeHit = EnemyMgr_CrossesWalls(ents(), &u->probe, &u->pos, u->point, u->point + 5, 1.0f);
            if (debug) {
                const RGBA& c = u->probeHit ? RGBA(0x30, 0x30, 0x30, 0xff) : RGBA(0xff, 0, 0, 0xff);
                eb = ents();
                eb->seg[2].v[0] = u->pos;
                eb->seg[2].v[1] = u->probe;
                eb->seg[2].col.r = c.r;
                eb->seg[2].col.g = c.g;
                eb->seg[2].col.b = c.b;
                eb->seg[2].col.a = c.a;
            }
            u->targetHit = EnemyMgr_CrossesWalls(ents(), &u->target, &u->probe, u->point, u->point + 10, 1.0f);
            if (debug) {
                const RGBA& c = u->targetHit ? RGBA(0x30, 0x30, 0x30, 0xff) : RGBA(0x80, 0, 0, 0xff);
                ec = ents();
                ec->seg[3].v[0] = u->probe;
                ec->seg[3].v[1] = u->target;
                ec->seg[3].col.r = c.r;
                ec->seg[3].col.g = c.g;
                ec->seg[3].col.b = c.b;
                ec->seg[3].col.a = c.a;
            }
            u->targetAngle = angleOf(ents(), u->targetDir, u->vel);
            return 1;
        }
    }
    u->onRoute = 0;
    return 0;
}

static inline void copy(Vec& d, const Vec& s)
{
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
}
static bool settle(CpuControl::U* o)
{
    if (o->var_middleWalls) {
        copy(o->targetDir, o->routeDir);
        return true;
    }
    if (o->speed < 1.0f) {
        copy(o->targetDir, o->routeDir);
        return true;
    }
    if (o->targetPoint <= o->point) {
        if (!o->probeHit) {
            copy(o->targetDir, o->routeDir);
            if (o->routeDist > 4.0f) {
                copy(o->targetDir, o->nextDir);
            }
        }
        return true;
    }
    return false;
}

static inline SectorEM* point(u32 n)
{
    RouteEM* p = dynamic_cast<RouteEM*>(pack());
    return dynamic_cast<SectorEM*>(p->sectors.data[n % p->sectors.size]);
}

u8 CpuControl::FollowDrivingLine(U* u)
{
    if (u->onRoute != 0) {
        f32 cur;
        f32 a;
        f32 w;
        f32 t;
        u32 i1;
        u32 i0;
        EnemyMgr* e;

        ResultRoute o(u->pos);
        cur = o.route_dist;
        w = o.offset;
        t = 2.0f + cur;
        if (t >= pack()->length) {
            t -= pack()->length;
        }
        e = ents();
        i1 = (u32)t;
        a = e->cells[4][i1].offset;
        e = ents();
        i0 = (u32)cur;
        if (e->cells[4][i0].flag == 0 || ents()->cells[4][i1].flag == 0) {
            f32 m = PSVECMag((Vec3*)&kirby->GetVel());
            ResultRoute o2(w, cur + 60.0f * (3600.0f * m) / 1000.0f / 10.0f);
            this->dir = o2.dir;
        } else {
            f32 c;
            ResultRoute o3(a, t);
            cur = ents()->cells[4][i1].angle;
            c = CpuControl_cos(cur);
            Vec dir(CpuControl_sin(cur), 0.0f, c);
            Vec d = o3.pos - o.pos;
            Vec r;
            if (0.5f * o.width - (f32)__fabs(w) < 1.0f) {
                r = Vec3_Lerp(dir, d, 0.9f);
            } else {
                r = Vec3_Lerp(dir, d, 0.1f);
            }
            PSVECNormalize((Vec3*)&r, (Vec3*)&r);
            this->dir = r;
            if (u->speed > 12.0f) {
                u->push = ents()->cells[4][i0].push;
            }
        }
    } else {
        SectorEM* pt = point(u->point + 1);
        u->target = vpos(pt);
        u->targetDir = u->target - u->pos;
        this->dir = u->targetDir;
    }
    return u->push;
}

extern "C" {
f32 CpuControl_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

f32 CpuControl_cos(f32 x)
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
}

static inline Vec operator*(Vec a, f32 s)
{
    PSVECScale((Vec3*)&a, (Vec3*)&a, s);
    return a;
}

/* the vector assignment by value */
static inline void assign(Vec& d, Vec s)
{
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
}

u8 CpuControl::FollowRoute(U* u)
{
    if (u->onRoute) {
        if (!settle(u)) {
            if (u->targetHit) {
                Vec n = -u->vel;
                PSVECNormalize((Vec3*)&n, (Vec3*)&n);
                assign(u->targetDir, (n + u->targetDir) * 0.5f);
                PSVECNormalize((Vec3*)&u->targetDir, (Vec3*)&u->targetDir);
            }
            if (u->probeHit && u->speed > u->typePushSpeed) {
                u->push = 1;
            }
            if (u->targetAngle > 1.0471976f && u->speed > u->typePushSpeed) {
                u->push = 1;
            }
        }
    } else {
        u32 idx = u->point + 1;
        RouteEM* r = dynamic_cast<RouteEM*>(dynamic_cast<Route*>(Singleton<Route>::instance));
        SectorEM* p = dynamic_cast<SectorEM*>(r->sectors.data[idx % r->sectors.size]);
        assign(u->target, p->pos);
        assign(u->targetDir, u->target - u->pos);
    }
    copy(dir, u->targetDir);
    return u->push;
}

extern "C" {

s32 CpuControl_GetItemPreference(ItemMgr::Item* p)
{
    s32 r = 0;
    switch (p->kind) {
    case 0:
        r = 1;
        break;
    case 1:
        r = 2;
        break;
    case 2:
        r = 1;
        break;
    case 3:
        r = -1;
        break;
    case 4:
        r = 1;
        break;
    case 5:
        r = 1;
        break;
    case 6:
        r = 2;
        break;
    case 7:
        r = 1;
        break;
    case 8:
        r = 1;
        break;
    case 9:
        r = 1;
        break;
    case 10:
        r = 1;
        break;
    case 11:
        r = 1;
        break;
    case 12:
        r = 0;
        break;
    case 13:
        r = 1;
        break;
    case 14:
        r = 1;
        break;
    case 15:
        r = 0;
        break;
    case 16:
        r = 2;
        break;
    case 17:
        r = 1;
        break;
    case 18:
        r = 0;
        break;
    case 19:
        r = 1;
        break;
    case 20:
        r = 2;
        break;
    case 21:
        r = 0;
        break;
    }
    return r;
}

}

static inline f32 mag(const Vec& v) { return PSVECMag(&v); }

static inline f32 angleTo(Vec d2, Vec fw) {
    dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance);
    return VecAngle(&d2, &fw);
}

static inline u32 __ir11(u32 v) { return v; }
bool CpuControl::SeekItem(U* p) {
    f32 best;
    ItemMgr::Item* found;
    ItemMgr::Item* o;
    CpuControlInfo* tbl;
    s32 k;

    if (!p->onRoute) {
        return false;
    }
    if (p->state >= 0x11) {
        return false;
    }
    if (!CheckRate(p->typeItem * infoDesc.itemFocusRate[cpuLevel_])) {
        return false;
    }
    Vec pos;
    Vec dir;
    best = FLT_MAX;
    found = 0;
    o = dynamic_cast<ItemMgr::Item*>(ObjCollect<ItemMgr::Item>::head);
    tbl = &infoDesc;
    for (; o != 0; o = o->GetNext()) {
        k = CpuControl_GetItemPreference(o);
        if (k == 0) {
            continue;
        }
        {
            f32 t;
            f32 d;
            pos = (const Vec&)o->GetCenter();
            ResultRoute info(pos);
            if (info.width > 0.0f) {
                t = info.route_dist;
                if (p->routePos > t) {
                    t += (dynamic_cast<Route*>(Singleton<Route>::instance))->length;
                }
                d = t - p->routePos;
                if (k > 0) {
                    if (d < tbl->itemReactDist[1] && d > tbl->itemReactDist[0]) {
                        f32 lim;
                        f32 ang;
                        dir = pos - p->pos;
                        if (!(mag(dir) <= 0.0f)) {
                            PSVECNormalize(&dir, &dir);
                        }
                        ang = angleTo(dir, p->vel);
                        lim = 0.017453292f * infoDesc.itemReactAngle[k];
                        if (k == 2) {
                            lim *= p->typeItem;
                        }
                        if (ang < lim) {
                            u32 q = __ir11(*(u32 volatile*)&info.idx);
                            if (!EnemyMgr_CrossesWalls(dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance), &p->pos, &pos, p->point, q, 1.0f)) {
                                f32 m = mag(pos - p->pos);
                                if (best > m) {
                                    best = m;
                                    found = o;
                                }
                            }
                        }
                    }
                } else if (k < 0) {
                    if ((p->typeSpin > 1.0f || cpuLevel_ == 4) && d < tbl->itemReactDist[1] && kirby->CanQuickSpin()) {
                        f32 m = mag(pos - p->pos);
                        if (m < 4.5f && quickSpin == 0) {
                            dir = p->vel;
                            if (!(mag(dir) <= 0.0f)) {
                                PSVECNormalize(&dir, &dir);
                            }
                            if (mag(pos - (p->pos + dir)) < m) {
                                TryQuickSpin(p);
                            }
                        }
                    }
                }
            }
        }
    }
    if (found != 0) {
        pos = (const Vec&)found->GetCenter();
        this->dir = pos - p->pos;
        if (!(mag(this->dir) <= 0.0f)) {
            PSVECNormalize(&this->dir, &this->dir);
        }
        return true;
    }
    return false;
}

extern "C" bool CpuControl_IsOnCollisionCourse(Vec* a, Vec* b, Vec* c, f32 d, f32 e)
{
    f32 dist;

    if (isZero(*b)) {
        return 0;
    }
    dist = mag(*c - *a);
    if (dist < e) {
        Vec n = *b;
        PSVECNormalize(&n, &n);
        if (mag(*c - (*a + n)) <= dist) {
            Vec t = *a + n * e;
            dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance);
            if (EnemyMgr_DistToLine(a, &t, c) < d) {
                return 1;
            }
        }
    }
    return 0;
}

static inline Vec operator+(Vec a, const Vec3& b)
{
    PSVECAdd(&a, &b, &a);
    return a;
}

static inline Vec neg(const Vec& v)
{
    return Vec(-v.x, -v.y, -v.z);
}

u8 CpuControl::SpinAtHazards(U* u)
{
    if (u->state == 0x1c) {
        return 0;
    }
    if (kirby->IsInvincible()) {
        return 0;
    }
    if (quickSpin > 0) {
        return 0;
    }
    if (kirby->CanQuickSpin()) {
        Vec a;
        Vec b;
        Vec c;
        {
            GrenadeMgr::Grenade* o;
            for (o = dynamic_cast<GrenadeMgr::Grenade*>(ObjCollect<GrenadeMgr::Grenade>::head); o != NULL; o = o->GetNext()) {
                if (o->explode.armed != 0) {
                    a = (const Vec&)o->GetCenter();
                    b = (const Vec&)o->velocity;
                    if (CpuControl_IsOnCollisionCourse(&a, &b, &u->pos, 2.0f, 4.0f)) {
                        TryQuickSpin(u);
                    }
                }
            }
        }
        {
            u32 t;
            MissileMgr::Missile* o;
            for (o = dynamic_cast<MissileMgr::Missile*>(ObjCollect<MissileMgr::Missile>::head); o != NULL; o = o->GetNext()) {
                a = (const Vec&)o->GetCenter();
                b = (const Vec&)o->velocity;
                t = o->player;
                if (t != kirby->GetPlayer() && CpuControl_IsOnCollisionCourse(&a, &b, &u->pos, 3.0f, 6.0f)) {
                    TryQuickSpin(u);
                }
            }
        }
        {
            MineMgr::Mine* o;
            for (o = dynamic_cast<MineMgr::Mine*>(ObjCollect<MineMgr::Mine>::head); o != NULL; o = o->GetNext()) {
                if (o->explode.armed != 0 || o->blastFrame == 0) {
                    a = (const Vec&)o->explode.GetCenter();
                    b = neg(u->vel);
                    if (CpuControl_IsOnCollisionCourse(&a, &b, &u->pos, 2.0f, 5.0f)) {
                        TryQuickSpin(u);
                    }
                }
            }
        }
        {
            EmberMgr::Ember* o;
            for (o = dynamic_cast<EmberMgr::Ember*>(ObjCollect<EmberMgr::Ember>::head); o != NULL; o = o->GetNext()) {
                const Vec* q;
                f32 pz;
                f32 py;
                f32 px;
                q = &o->burn.GetStart();
                px = q->x;
                py = q->y;
                pz = q->z;
                c = o->burn.GetEnd();
                a = (Vec(px, py, pz) + c) * 0.5f;
                b = neg(u->vel);
                if (CpuControl_IsOnCollisionCourse(&a, &b, &u->pos, 2.0f, 4.0f)) {
                    TryQuickSpin(u);
                }
            }
        }
        {
            SmokeMgr::Smoke* o;
            for (o = dynamic_cast<SmokeMgr::Smoke*>(ObjCollect<SmokeMgr::Smoke>::head); o != NULL; o = o->GetNext()) {
                a = (const Vec&)o->spin.GetCenter();
                b = neg(u->vel);
                if (CpuControl_IsOnCollisionCourse(&a, &b, &u->pos, 1.5f * o->spin.GetRadius(), 5.0f)) {
                    TryQuickSpin(u);
                }
            }
        }
    }
    return 0;
}

EmberMgr::Ember* EmberMgr::Ember::GetNext() const { return dynamic_cast<EmberMgr::Ember*>(ObjCollect<EmberMgr::Ember>::next); }
MineMgr::Mine* MineMgr::Mine::GetNext() const { return dynamic_cast<MineMgr::Mine*>(ObjCollect<MineMgr::Mine>::next); }
MissileMgr::Missile* MissileMgr::Missile::GetNext() const { return dynamic_cast<MissileMgr::Missile*>(ObjCollect<MissileMgr::Missile>::next); }
GrenadeMgr::Grenade* GrenadeMgr::Grenade::GetNext() const { return dynamic_cast<GrenadeMgr::Grenade*>(ObjCollect<GrenadeMgr::Grenade>::next); }

static inline Vec Sub(Vec a, const Vec& b) { PSVECSubtract(&a, &b, &a); return a; }
static inline Vec Add(Vec a, const Vec& b) { PSVECAdd(&a, &b, &a); return a; }

bool CpuControl::AttackOrFlee(U* u)
{
    f32 o3;
    f32 o2;
    f32 o1;
    KirbyHandle* best958;
    KirbyHandle* best78C;
    KirbyHandle* o;
    CpuControlInfo* t;

    best958 = 0;
    best78C = 0;
    o1 = o2 = o3 = FLT_MAX;
    Vec a;
    Vec b;
    if (kirby->IsInvincible()) {
        return 0;
    }
    o = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head);
    t = &infoDesc;
    for (; o != 0; o = o->nextT()) {
        if (kirby == o) {
            continue;
        }
        if (o->IsInvincible()) {
            continue;
        }
        if (cpuLevel_ == 4 && !o->IsHumanControlled()) {
            continue;
        }
        switch (u->state) {
        case 25:
            if (bombWait == 0) {
                if (CheckNearerInSight(u, &o->GetPos(), &o1, t->bombAttackDist[0], t->bombAttackDist[1], t->bombAttackAngle) && var_attack_pushed == 0 && prevPush == 0) {
                    var_attack_pushed = 1;
                    bombWait = 30;
                }
            } else {
                bombWait--;
            }
            break;
        case 22:
            if (!CheckNearerInSight(u, &o->GetPos(), &o1, t->missileAttackDist[0], t->missileAttackDist[1], t->missileAttackAngle) && var_attack_pushed == 0 && prevPush == 0) {
                var_attack_pushed = 1;
            }
            break;
        }
        switch (u->state) {
        case 20:
        case 27:
        case 29:
        case 30:
        case 31:
        case 32:
            switch (o->GetStateKind()) {
            case 20:
            case 27:
            case 28:
            case 29:
            case 30:
            case 31:
            case 32:
                if (u->typeAttack <= 1.0f) {
                    continue;
                }
            }
            if (CheckRate(u->typeAttack * infoDesc.attackRate[cpuLevel_])) {
                f32 s = t->attackAngle;
                s *= u->typeAttack;
                const Vec* p = &o->GetPos();
                if (CheckNearerInSight(u, p, &o3, t->attackDist[0], t->attackDist[1], s)) {
                    best958 = o;
                }
            }
            break;
        case 18:
            switch (o->GetStateKind()) {
            case 0:
                break;
            default:
                continue;
            }
            if (CheckRate(u->typeAttack * infoDesc.attackRate[cpuLevel_]) && CheckNearerInSight(u, &o->GetPos(), &o3, t->attackDist[0], t->attackDist[1], t->attackAngle)) {
                best958 = o;
            }
            break;
        case 0:
            switch ((u32)o->GetStateKind()) {
            case 1:
            case 18:
            case 20:
            case 27:
            case 28:
            case 29:
            case 30:
            case 31:
            case 32: {
                f32 r = t->fleeDist;
                if (CheckNearerOnRoute(u, &o->GetPos(), &o2, -r, r)) {
                    if (CheckRate(infoDesc.fleeRate[cpuLevel_])) {
                        best78C = o;
                    }
                    if (u->typeSpin > 1.0f && CheckRate(u->typeSpin * infoDesc.quickSpinRate[cpuLevel_])) {
                        TryQuickSpin(u);
                    }
                }
                break;
            }
            case 17:
            case 19:
            case 21:
            case 22:
            case 23:
            case 24:
            case 25: {
                f32 r = t->fleeDist;
                if (CheckNearerOnRoute(u, &o->GetPos(), &o2, -r, r)) {
                    if (u->typeSpin > 1.0f && CheckRate(u->typeSpin * infoDesc.quickSpinRate[cpuLevel_])) {
                        TryQuickSpin(u);
                    }
                }
                break;
            }
            }
            break;
        default:
            switch (o->GetStateKind()) {
            case 20:
            case 27:
            case 28:
            case 29:
            case 30:
            case 31:
            case 32: {
                f32 r = t->fleeDist;
                if (CheckNearerOnRoute(u, &o->GetPos(), &o2, -r, r)) {
                    if (CheckRate(infoDesc.fleeRate[cpuLevel_])) {
                        best78C = o;
                    }
                    if (u->typeSpin > 1.0f && CheckRate(u->typeSpin * infoDesc.quickSpinRate[cpuLevel_])) {
                        TryQuickSpin(u);
                    }
                }
                break;
            }
            }
            break;
        }
    }
    if (best78C != 0) {
        a = best78C->GetPos();
        b = Sub(u->pos, a);
        if (!isZero(b)) {
            PSVECNormalize(&b, &b);
        }
        dir = Add(b, u->routeDir);
        if (!isZero(dir)) {
            PSVECNormalize(&dir, &dir);
        }
        return 1;
    }
    if (best958 != 0) {
        a = best958->GetPos();
        dir = Sub(a, u->pos);
        if (!isZero(dir)) {
            PSVECNormalize(&dir, &dir);
        }
        return 1;
    }
    return 0;
}

typedef CpuObstacleMgr::CpuObstacle CpuObstacle;

bool CpuControl::ReactToObstacles(U* p) {
    f32 out;
    CpuObstacle* found2;
    CpuObstacle* found;
    s32 type;
    f32 radius;
    f32 best;
    CpuObstacle* o;
    f32 d;

    best = out = FLT_MAX;
    found2 = 0;
    found = 0;
    Vec pos;
    Vec a;
    Vec dir;
    for (o = dynamic_cast<CpuObstacle*>(ObjCollect<CpuObstacleMgr::CpuObstacle>::head); o != 0; o = o->nextT()) {
        if (!o->active) {
            continue;
        }
        pos = (const Vec&)o->pos;   /* the header's SDK Vec3 as kar_vec.h's Vec */
        type = o->id;
        radius = o->radius;
        switch (type) {
        case 1:
        case 2:
            if (!CheckRate(infoDesc.yakumonoFocusRate[cpuLevel_])) {
                break;
            }
        case 4:
            a = p->probe;
            d = mag(pos - a);
            if (d - radius <= 0.0f && best > d) {
                best = d;
                found = o;
                if (type == 2 && CheckRate(p->typeSpin * infoDesc.quickSpinRate[cpuLevel_])) {
                    TryQuickSpin(p);
                }
            }
            a = (p->pos + p->probe) * 0.5f;
            d = mag(pos - a);
            if (d - radius <= 0.0f && best > d) {
                best = d;
                found = o;
                if (type == 2 && CheckRate(p->typeSpin * infoDesc.quickSpinRate[cpuLevel_])) {
                    TryQuickSpin(p);
                }
            }
            break;
        case 3:
            if (mag(p->pos - pos) <= radius) {
                p->var_inObstacle = 1;
            }
            break;
        case 5:
        case 6:
            if (CheckRate(infoDesc.yakumonoFocusRate[cpuLevel_]) && CheckNearerInSight(p, &pos, &out, 0.0f, 15.0f, 30.0f)) {
                found2 = o;
                if (type == 6 && out < radius) {
                    p->push = 1;
                }
            }
            break;
        }
    }
    if (found != 0) {
        pos = (const Vec&)found->pos;
        dir = p->pos - pos;
        if (!(mag(dir) <= 0.0f)) {
            PSVECNormalize((Vec3*)&dir, (Vec3*)&dir);
        }
        this->dir = dir + p->routeDir;
        if (!(mag(this->dir) <= 0.0f)) {
            PSVECNormalize((Vec3*)&this->dir, (Vec3*)&this->dir);
        }
        return true;
    }
    if (found2 != 0) {
        pos = (const Vec&)found2->pos;
        this->dir = pos - p->pos;
        if (!(mag(this->dir) <= 0.0f)) {
            PSVECNormalize((Vec3*)&this->dir, (Vec3*)&this->dir);
        }
        return true;
    }
    return false;
}

bool CpuControl::CheckNearerOnRoute(U* u, const Vec* q, f32* out, f32 lo, f32 hi) {
    ResultRoute o(*q);
    if (o.width > 0.0f) {
        f32 t = o.route_dist;
        if (u->routePos > t) {
            t += (dynamic_cast<Route*>(Singleton<Route>::instance))->length;
        }
        f32 e = t - u->routePos;
        if (e < hi && e > lo) {
            Vec b = *q - u->pos;
            if (!isZero(b)) {
                PSVECNormalize(&b, &b);
            }
            f32 m = len(*q - u->pos);
            if (*out > m) {
                *out = m;
                return 1;
            }
        }
    }
    return 0;
}

bool CpuControl::CheckNearerInSight(U* u, const Vec* pos, f32* dist, f32 lo, f32 hi, f32 angle) {
    ResultRoute info(*pos);
    if (info.width > 0.0f) {
        f32 t = info.route_dist;
        if (u->routePos > t) {
            t += (dynamic_cast<Route*>(Singleton<Route>::instance))->length;
        }
        f32 d = t - u->routePos;
        if (d < hi && d > lo) {
            Vec dir = Sub(*pos, u->pos);
            if (!isZero(dir)) {
                PSVECNormalize(&dir, &dir);
            }
            if (angleOf(dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance), dir, u->vel) < (f32)(0.017453292519943295 * angle)) {
                u32 p = info.idx;
                if (!EnemyMgr_CrossesWalls(dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance), &u->pos, pos, u->point, p, 1.0f)) {
                    f32 m = len(Sub(*pos, u->pos));
                    if (*dist > m) {
                        *dist = m;
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

bool CpuControl::CheckRate(f32 t)
{
    if (roll < t || actionTimer == 0) {
        roll = 100.0f * HSD_Randf();
        actionTimer = infoDesc.actionTimer;
        return TRUE;
    }
    return FALSE;
}

void CpuControl::TryQuickSpin(U* o)
{
    if (CheckRate(o->typeSpin * infoDesc.quickSpinRate[cpuLevel_]) && quickSpin == 0) {
        quickSpin = 5;
    }
}

CpuControl::CpuControl(Kirby* owner, u32 level) : ControlPolicy(owner), dir(0.0f, 0.0f, 0.0f)
{
    s32 kind;

    cpuType = 0;
    roll = 0.0f;
    var_attack_pushed = 0;
    quickSpin = 0;
    bombWait = 0;
    prevPush = 0;
    dumbTimer = 0;
    prevState = 0;
    actionTimer = 0;
    jumpFrames = 0;
    debug = 0;
    kind = kirby->GetPlayer();
    color = kirby->GetColor();
    cpuType = infoDesc.cpuType[color];
    cpuLevel_ = level;
    if (cpuLevel_ > 4) {
        __assert("a2d_cpu_kirby.cpp", 0x3ed, "cpuLevel_ <= 4");
    }
    infoDesc.cpuLevel[kind] = cpuLevel_;
    steerDelta[0] = 0.0f;
    steerDelta[1] = 0.0f;
    steerDelta[2] = 0.0f;
    steerDelta[3] = 0.0f;
    steerDelta[4] = 0.0f;
    steerDelta[5] = 0.0f;
    steerDelta[6] = 0.0f;
    steerDelta[7] = 0.0f;
    steerDelta[8] = 0.0f;
    deltaIndex = 0;
    prevSteer = 0.0f;
    var_owner = owner;
    var_owner->handicap = infoDesc.handicapRate[cpuLevel_] / 100.0f;
}

#include "game/a2d_bg3000.h"

/* over the default inline budget: eight vectors and the scalars */

static inline Vec Scale(Vec a, f32 k)
{
    PSVECScale(&a, &a, k);
    return a;
}

static inline const s32& max_(const s32& a, const s32& b)
{
    return (a < b) ? b : a;
}

static inline u32 rr(const s32& n, u32 lo, s32& x)
{
    x = HSD_Randi(n);
    lo = x + lo;
    return lo;
}

static inline f32 __ir1(f32 v) { return v; }
static inline f32 __ir2(f32 v) { return v; }
static inline f32 __ir4(f32 v) { return v; }
u8 CpuControl::GetInput(f32* out, f32* y)
{
    U u;
    u32 i;
    u32 n;
    s32 x;

    cpuType = (u32)infoDesc.cpuType[color];
    cpuLevel_ = (u32)infoDesc.cpuLevel[kirby->GetPlayer()];
    n = (u32)(infoDesc.debugCpuPlayer - 1.0f);
    debug = (n - kirby->GetPlayer()) == 0;
    var_owner->handicap = infoDesc.handicapRate[cpuLevel_] / 100.0f;
    UpdateState(&u);
    if (u.state != prevState) {
        roll = 100.0f * HSD_Randf();
    }
    if (!SpinAtHazards(&u) && !SeekItem(&u) && !AttackOrFlee(&u) && !ReactToObstacles(&u)) {
        if (cpuType == 0) {
            FollowDrivingLine(&u);
        } else {
            FollowRoute(&u);
        }
    }
    if (dumbTimer != 0) {
        dumbTimer--;
        u.push = prevPush;
        *out = prevSteer;
    } else {
        switch (u.state) {
        case 14:
            *out = 0.0f;
            u.push = 1;
            quickSpin = 0;
            break;
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
        case 10:
        case 11:
            *out = 0.04f * ((f32)cpuLevel_ * (1.8f * HSD_Randf() - 0.9f));
            u.push = 0;
            quickSpin = 0;
            break;
        default:
            switch (u.state) {
            case 0x12:
            case 0x14:
            case 0x1C:
            case 0x1D:
                quickSpin = 0;
            }
            if (quickSpin != 0) {
                *out = (quickSpin & 1) ? -1.0f : 1.0f;
                quickSpin--;
            } else {
                Vec3 c;
                const Vec* v = &kirby->GetDir();
                c = dir;
                PSVECCrossProduct(&c, v, &c);
                *out = 4.0f * (5.0f * c.y);
                if (*out < -0.98f) {
                    *out = -0.98f;
                }
                if (*out > 0.98f) {
                    *out = 0.98f;
                }
                switch (u.state) {
                case 0x12:
                case 0x14:
                case 0x1C:
                case 0x1D:
                    break;
                default: {
                    f32 sum = 0.0f;
                    f32 d = __fabs(*out - prevSteer);
                    for (i = 0; i < 9; i++) {
                        sum += steerDelta[i];
                    }
                    if (sum + d >= 2.48f) {
                        *out = prevSteer;
                    }
                }
                }
            }
            break;
        }
        if (u.push != 0) {
            if (u.var_inObstacle != 0) {
                if (CheckRate(infoDesc.yakumonoFocusRate[cpuLevel_])) {
                    u.push = 0;
                }
            } else if (dynamic_cast<BG3000*>(dynamic_cast<Course*>(Singleton<Course>::instance)->policy) != NULL && u.point >= 0x3C && u.point <= 0x46) {
                u.push = 0;
            }
        } else if (kirby->GetGroundDist() < 1.0f && kirby->GetGroundName() != NULL && FL_GlobMatch("GROUND_JUMP_UK*", kirby->GetGroundName())) {
            jumpFrames++;
            if (jumpFrames > 0x3C && prevPush == 0) {
                u.push = 1;
            }
        } else {
            jumpFrames = 0;
        }
        if (dumbTimer == 0 && u.push != 0 && prevPush == 0 && (f32)__fabs(*out) > 0.9f) {
            s32 g = ObjCollect<KirbyHandle>::count;
            s32 k = kirby->GetRank() + 4 - g;
            if (CheckRate(infoDesc.dumbRate[cpuLevel_] * infoDesc.rankDumbRate[k] / 100.0f)) {
                s32 d = (s32)(infoDesc.dumbTime[1] - infoDesc.dumbTime[0]);
                const s32& m = max_(d, 1);
                dumbTimer = rr(m, (u32)infoDesc.dumbTime[0], x);
            }
        }
    }
    if (!kirby->IsRacing()) {
        *out = 0.0f;
        u.push = 0;
        dumbTimer = 0;
    }
    if (debug != 0) {
        const Vec* pp = &kirby->GetPos();
        f32 px = __ir1(pp->x);
        f32 py = __ir2(pp->y);
        f32 pz = __ir4(pp->z);
        u8* col;
        EnemyMgr* d;
        f32 tx, ty, tz;
        {
            Vec t = Vec(px, py, pz) + Scale(dir, 5.0f);
            tx = t.x;
            ty = t.y;
            tz = t.z;
        }
        if (u.push != 0) {
            u8 c1[4];
            c1[0] = 0xFF;
            c1[1] = 0xFF;
            c1[2] = 0;
            c1[3] = 0xFF;
            col = c1;
        } else {
            u8 c2[4];
            c2[0] = 0;
            c2[1] = 0xFF;
            c2[2] = 0xFF;
            c2[3] = 0xFF;
            col = c2;
        }
        d = dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance);
        d->seg[4].v[0].x = px;
        d->seg[4].v[0].y = py;
        d->seg[4].v[0].z = pz;
        d->seg[4].v[1].x = tx;
        d->seg[4].v[1].y = ty;
        d->seg[4].v[1].z = tz;
        d->seg[4].col.r = col[0];
        d->seg[4].col.g = col[1];
        d->seg[4].col.b = col[2];
        d->seg[4].col.a = col[3];
    }
    if (actionTimer != 0) {
        actionTimer--;
    }
    prevPush = u.push;
    {
        f32 v = *out;
        if (++deltaIndex >= 9) {
            deltaIndex = 0;
        }
        steerDelta[deltaIndex] = __fabs(v - prevSteer);
        prevSteer = v;
    }
    prevState = u.state;
    return u.push;
}

bool CpuControl::IsHumanControlled() { return 0; }
