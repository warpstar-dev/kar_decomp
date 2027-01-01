#include "types.h"
#include "game/a2d_vec3.h"
#include "sysdolphin/baselib/random.h"
#include "game/kar_vec.h"
#include "msl/vector_t.h"
#include "msl/float.h"
#include "msl/tree_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "game/colldobjdesc.h"
#include "game/a2d_rumble.h"
#include "game/a2d_topride.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/fl_jobj.h"
#include "game/fl_texture.h"
#include "game/mnglobal.h"
#include "game/a2d_effector.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "msl/math.h"
#include "game/a2d_kirby.h"
#include "game/a2d_kurakko.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/lbarchive.h"
#include "game/a2d_effector_copy.h"
#include "game/sfxid.h"
#include "msl/trig_inline.h"
#include "msl/math_inline.h"
#include "game/a2d_sector.h"
#include "game/a2d_routeem.h"
#include "game/kar_cpp.h"
#include "game/kar_list.h"
#include "game/a2d_sound.h"
#include "msl/MWRTTI.h"
#include "game/a2d_base.h"
#include "game/a2d_effect.h"
#include "sysdolphin/baselib/object.h"
#include "game/a2d_route.h"
typedef MissileMgr::List::iterator MissileIt;

inline MissileMgr::Missile* FirstMissile() { return dynamic_cast<MissileMgr::Missile*>(ObjCollect<MissileMgr::Missile>::head); }
/* instantiated here, ahead of its first use: a function that is the first to use an instance is written out after the next one */
template class kar::mem_fun_ref_t<bool, MissileMgr::Missile>;
inline SectorEM* sector(Route* r, u32 i) { return dynamic_cast<SectorEM*>(r->sectors.data[i % r->sectors.size]); }

inline RouteEM* GetRouteEM() { return dynamic_cast<RouteEM*>(Singleton<Route>::instance); }
inline Route* GetRoute() { return dynamic_cast<Route*>(Singleton<Route>::instance); }

extern "C" {
void MissileMgr_Update(MissileMgr* self)
{
    MissileIt end = self->list.end();
    for (MissileIt n = self->list.begin(); n != end; ++n) {
        MissileMgr_Missile_Update(&*n);
    }
    self->list.remove_if(kar::mem_fun_ref_t<bool, MissileMgr::Missile>(&MissileMgr::Missile::IsFinished));
}
}

/* MissileMgr_Draw: MissileMgr's draw step (KirbyMgr's KirbyMgr_Draw calls it on its MissileMgr at 0x3FA8): every missile
 * (std::list<MissileMgr::Missile>, its sentinel node at list.head) whose blastFrame is 0 draws its model (FL_JObj slot disp). */

extern "C" void MissileMgr_Draw(MissileMgr* self)
{
    MissileIt end = self->list.end();
    for (MissileIt n = self->list.begin(); n != end; ++n) {
        if (n->blastFrame == 0) {
            n->model.disp();
        }
    }
}

/* MissileMgr::Missile::Missile(KirbyHandle*), a real C++ ctor (on a2d_effector.h's classes). Sibling:
 * MissileMgr::Missile::Missile (copy ctor). */

inline f32 sc(f32 v) { f32 p = unitKmPerHour(); return v * p / unitMPerFrame(); }
inline f32 sa(f32 v) { f32 p = unitDeg(); return v * p / unitScalar(); }
inline EffectorExplode::EffectorExplode()
    : knockSpeed(100.0f * unitKmPerHour()),
      knockAngle(45.0f * unitScalar()),
      owner(0xFFFF), knockStun(0x1E), hitSpinYaw(0), hitSpinPitch(0) {}

inline MissileMgr* cfg() { return dynamic_cast<MissileMgr*>(Singleton<MissileMgr>::instance); }
inline Route* cfg2() { return GetRoute(); }
inline Vec addv(Vec a, Vec b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec sclv(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }
inline void dirty(HSD_JObj* jobj) {
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != NULL) {
            if (jobj == NULL) __assert("jobj.h", 0x25D, "jobj");
            u8 r = 0;
            if (!(jobj->flags & 0x800000) && (jobj->flags & 0x40)) r = 1;
            if (!r) HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}
inline void setScale(HSD_JObj* jobj, Vec* v) {
    if (jobj == NULL) __assert("jobj.h", 0x316, "jobj");
    if (v == NULL) __assert("jobj.h", 0x317, "scale");
    jobj->scale.x = v->x; jobj->scale.y = v->y; jobj->scale.z = v->z;
    dirty(jobj);
}
inline void setTranslate(HSD_JObj* jobj, const Vec3* v) {
    if (jobj == NULL) __assert("jobj.h", 0x3A9, "jobj");
    if (v == NULL) __assert("jobj.h", 0x3AA, "translate");
    jobj->translate.x = v->x; jobj->translate.y = v->y; jobj->translate.z = v->z;
    dirty(jobj);
}

MissileMgr::Missile::Missile(KirbyHandle* own)
    : CollSphere(0),
      owner(own),
      model(cfg()->data), finished(0), state(0), x78(0), blastFrame(0), modelEffect((DynamicModelDesc*)NULL)
{
    lastVelocity.x = lastVelocity.y = lastVelocity.z = 0.0f;
    prevCenter.x = prevCenter.y = prevCenter.z = 0.0f;
    diveDir.x = 0.0f; diveDir.y = 0.0f; diveDir.z = 0.0f; hitNormal.x = 0.0f; hitNormal.y = 0.0f; hitNormal.z = 0.0f;
    soundPos.x = soundPos.y = soundPos.z = 0.0f;
    diveTurn = 0.0f; x1DC = 0; target = 0; hitStop = 0;
    player = own->GetPlayer();
    SetCenter(addv(own->GetPos(), Vec(0.0f, 2.0f, 0.0f)));
    SetRadius(0.5f);
    {
        f32 lim = 0.5f * sc(TopRideItem_GetDataBase()->missile.speed);
        speed = PSVECMag(&own->GetVel());
        if (speed < lim) speed = lim;
    }
    velocity = sclv(own->GetDir(), speed);
    lastVelocity = velocity;
    prevCenter = velocity;
    {
        f32 s = Kirby_GetParam()->scale;
        setScale((HSD_JObj*)FL_JObj_FindJoint(&model, 0), &Vec(s, s, s));
    }
    setTranslate((HSD_JObj*)FL_JObj_FindJoint(&model, 0), &GetCenter());
    soundPos = GetCenter();
    homingDist = cfg2()->length;
    homingDist *= TopRideItem_GetDataBase()->missile.homingLaps;
}

/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93). */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc) {
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        HSD_ASSERTSTR("object.h", 93, j->object.ref_count != HSD_OBJ_NOREF, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
    }
}

MissileMgr::Missile::Missile(const MissileMgr::Missile& o)
    : CollSphere(o),
      owner(o.owner),
      model(o.model), finished(o.finished), state(o.state), x78(o.x78), blastFrame(o.blastFrame), modelEffect(3), sound(o.sound), shadow(o.shadow)
{
    lastVelocity.x = o.lastVelocity.x; lastVelocity.y = o.lastVelocity.y; lastVelocity.z = o.lastVelocity.z;
    prevCenter.x = o.prevCenter.x; prevCenter.y = o.prevCenter.y; prevCenter.z = o.prevCenter.z;
    diveDir.x = o.diveDir.x; diveDir.y = o.diveDir.y; diveDir.z = o.diveDir.z;
    hitNormal.x = hitNormal.y = hitNormal.z = 0.0f;
    soundPos.x = o.soundPos.x; soundPos.y = o.soundPos.y; soundPos.z = o.soundPos.z; speed = o.speed;
    player = o.player;
    homingDist = o.homingDist;
    diveTurn = o.diveTurn;
    x1DC = o.x1DC;
    target = o.target;
    hitStop = o.hitStop;
    FL_JObj_AddAnimByIndex(&model, 1, 1);
    HSD_ForeachAnim(model.jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
}

/* MissileMgr_Missile_Fly = the homing missile's per-frame step (MissileMgr::Missile; sibling of its ctor
 * MissileMgr::Missile::Missile): project onto the route, pick the nearest Kirby ahead within reach, else aim at the
 * next route point, steer by at most the item's turn rate, run the launch / brake / accelerate / cruise / dive state in
 * state. */

inline Route* route() { return GetRoute(); }
inline Route* routeEM() { return dynamic_cast<RouteEM*>(route()); }
inline BOOL below(const Vec3& c, f32 y) { return c.y < y; }
inline f32 rad() { return TopRideItem_GetDataBase()->missile.radius; }
inline f32 per(const KirbyScalar& s, f32 u) { return s.v / u; }
inline f32 hy(const ResultRoute& r) { return r.height; }
inline BOOL sunk(Sphere* sp, ResultRoute& r) { return below(sp->GetCenter(), r.height); }
inline void launch(EffectHandle* e, HSD_JObj* j) { EffectHandle_Kill(e, 0); EffectHandle_Set(e, 0x35, 1, j, 0, 0); }
inline Vec cross(Vec a, const Vec3& b) { PSVECCrossProduct(&a, &b, &a); return a; }
inline Vec sub(Vec a, const Vec& b) { PSVECSubtract(&a, &b, &a); return a; }
inline f32 mag(Vec a) { return PSVECMag(&a); }
inline void setMtxDirty(HSD_JObj* jobj) {
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != NULL) {
            if (jobj == NULL) __assert("jobj.h", 0x25D, "jobj");
            u32 fl = jobj->flags;
            u8 r = 0;
            if (!(fl & 0x800000) && (fl & 0x40)) r = 1;
            if (!r) HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}
inline void setRotY(HSD_JObj* jobj, f32 y) {
    if (jobj == NULL) __assert("jobj.h", 0x2B8, "jobj");
    if (jobj->flags & 0x20000) __assert("jobj.h", 0x2B9, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    jobj->rotate.y = y;
    setMtxDirty(jobj);
}

extern "C" void MissileMgr_Missile_Fly(MissileMgr::Missile* self)
{
    Sphere* sp = self;
    ResultRoute r(sp->GetCenter());
    if (sunk(sp, r)) {
        sp->SetCenter(Vec(sp->GetCenter().x, hy(r), sp->GetCenter().z));
    }
    f32 dist = r.route_dist;
    f32 best = FLT_MAX;
    KirbyHandle* target = 0;
    u8 found = 0;
    KirbyHandle* k;
    for (k = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); k != 0; k = k->nextT()) {
        if ((u8)k->IsTargetable()) {
            ResultRoute kr(k->GetPos());
            f32 d = kr.route_dist;
            if (d < dist) d += route()->length;
            u32 me = self->player;
            if (me != k->GetPlayer()) {
                if (k->prevT() == 0 || d < best) {
                    best = d;
                    target = k;
                }
                const KirbyScalar& s = k->GetCollRadius();
                f32 u = unitM();
                f32 lim = rad() + per(s, u);
                if (mag(sub(k->GetPos(), sp->GetCenter())) < lim) {
                    self->target = k;
                    found = 1;
                    break;
                }
            }
        }
    }
    Vec aim;
    if (target != 0 && best - dist < 8.0f) {
        aim = target->GetPos();
    } else {
        u32 n = (r.idx + 1) % routeEM()->sectors.size;
        if (sector(routeEM(), n)->aimAtCenter) {
            aim = Vec(sector(routeEM(), n)->pos);
        } else {
            f32 d2 = 4.0f + dist;
            ResultRoute a(0.0f, d2);
            f32 w = 0.35f * a.width;
            f32 lat = w;
            if (!SectorEM_HasMiddleWalls(sector(routeEM(), r.idx))) lat = 10.0f * a.bank;
            if (lat > w) lat = w;
            if (lat < -w) lat = -w;
            ResultRoute b(lat, d2);
            aim = b.pos;
        }
    }
    PSVECSubtract(&aim, &sp->GetCenter(), &aim);
    self->velocity = self->lastVelocity;
    f32 speed = sc(TopRideItem_GetDataBase()->missile.speed);
    f32 ratio = self->speed / speed;
    Vec dir(self->velocity.x, 0.0f, self->velocity.z);
    if (!(PSVECMag(&dir) <= 0.0f)) PSVECNormalize(&dir, &dir);
    Vec flat = aim;
    flat.y = 0.0f;
    f32 turn = sa(TopRideItem_GetDataBase()->missile.turnRate) / 60.0f;
    if (ratio > 1.0f) turn *= ratio;
    f32 t = turn;
    if (!(PSVECMag(&flat) <= 0.0f)) {
        PSVECNormalize(&flat, &flat);
        f32 a1 = atan2(flat.x, flat.z);
        f32 a2 = atan2(dir.x, dir.z);
        if (a1 < 0.0f) a1 = 6.2831855f + a1;
        if (a2 < 0.0f) a2 = 6.2831855f + a2;
        f32 da = a1 - a2;
        if (da > 3.1415927f) da = 3.1415927f - da;
        if (da < -3.1415927f) da = -3.1415927f - da;
        if (da < 0.0f) {
            t = -turn;
            if (t < da) t = da;
        } else if (turn > da) {
            t = da;
        }
        Mtx m;
        f32 z0 = 0.0f;
        PSMTXRotAxisRad(m, &Vec(z0, 1.0f, z0), t);
        PSMTXMultVec(m, &dir, &dir);
    }
    if ((s32)self->state == 0) {
        launch(&self->effect, FL_JObj_FindJoint(&self->model, 0));
        SoundHandle_Play(&self->sound, SFX_a2d_it_missile_run, &self->soundPos);
        self->state = 1;
    } else if ((s32)self->state == 1) {
        self->speed -= speed / 300.0f;
        f32 lo = speed / 30.0f;
        if (self->speed < lo) self->speed = lo;
        if ((f32)fabs(t) < turn) self->state = 2;
    } else if ((s32)self->state == 2) {
        f32 hi = 1.5f * speed;
        self->speed += (hi - speed) / 90.0f;
        if (self->speed > hi) self->state = 4;
    } else if ((s32)self->state == 3) {
        self->speed -= self->speed / 35.0f;
        if (self->speed < sc(15.0f)) MissileMgr_Missile_Explode(self, 1);
    } else {
        if (target != 0 && best - dist > 20.0f && self->speed < 1.2f * speed) {
            self->speed += self->speed / 100.0f;
        } else if (self->speed > speed) {
            self->speed -= self->speed / 200.0f;
        } else if (self->speed < speed) {
            self->speed += self->speed / 100.0f;
        }
        if (self->homingDist <= 0.0f) {
            self->diveDir.x = dir.x;
            self->diveDir.y = dir.y;
            self->diveDir.z = dir.z;
            self->diveTurn = 0.05f * HSD_Randf() * (HSD_Randf() - 0.5f);
            self->state = 3;
        }
    }
    if (!(PSVECMag(&flat) <= 0.0f)) {
        if ((s32)self->state == 3) {
            Vec h(self->lastVelocity.x, 0.0f, self->lastVelocity.z);
            if ((f32)fabs(self->diveTurn) < 24.0f) self->diveTurn *= 1.2f;
            Mtx m2;
            f32 ang = 0.008726646f * self->diveTurn;
            PSMTXRotAxisRad(m2, &Vec(0.0f, 1.0f, 0.0f), ang);
            PSMTXMultVec(m2, &self->diveDir, &self->diveDir);
            PSVECNormalize(&h, &h);
            self->velocity = sclv(h, self->speed);
        } else {
            self->velocity = sclv(dir, self->speed);
        }
        self->velocity.y -= 0.1f;
    }
    if (!(PSVECMag(&self->hitNormal) <= 0.0f)) {
        if ((f32)fabs(self->hitNormal.y) < 1.0f) {
            Vec side;
            Vec up;
            side = cross(Vec(0.0f, 1.0f, 0.0f), *&self->hitNormal);
            PSVECNormalize(&side, &side);
            up = cross(*&self->hitNormal, side);
            PSVECNormalize(&up, &up);
            PSVECScale(&up, &up, self->speed);
            if (up.y > 0.0f) self->velocity.y = 0.7f * up.y + self->velocity.y;
        } else {
            if (mag(sub(self->prevCenter, sp->GetCenter())) < 0.1f) self->velocity.y += 0.2f;
        }
    }
    if (((s32)self->state == 4 || (s32)self->state == 2) && found) {
        if (self->target->IsInvincible()) {
            MissileMgr_Missile_Explode(self, 3);
        } else {
            self->target->SetHitStop(6);
            self->hitStop = 6;
        }
    }
    if (sp->GetCenter().y < -10.0f) MissileMgr_Missile_Explode(self, 4);
    if (r.pt == 0) MissileMgr_Missile_Explode(self, 5);
    if ((s32)self->state == 3) {
        f32 a = atan2(self->diveDir.x, self->diveDir.z);
        setRotY(FL_JObj_FindJoint(&self->model, 0), a);
    } else {
        f32 a = atan2(self->velocity.x, self->velocity.z);
        setRotY(FL_JObj_FindJoint(&self->model, 0), a);
    }
    self->lastVelocity = self->velocity;
    self->prevCenter = sp->GetCenter();
    if (self->homingDist > 0.0f) {
        self->homingDist -= PSVECMag(&Vec(self->velocity.x, 0.0f, self->velocity.z));
    }
    self->hitNormal.x = 0.0f;
    self->hitNormal.y = 0.0f;
    self->hitNormal.z = 0.0f;
}

#include "game/lbaudio.h"

static inline void JObjSetTranslate(HSD_JObj* jobj, Vec3* t)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (t == NULL) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate = *t;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline bool isPlaying(s32 h) { return lbaudio_IsTrackHandlePlaying(h); }

extern "C" void MissileMgr_Missile_Update(MissileMgr::Missile* p)
{
    u16 t;
    p->soundPos = p->GetCenter();
    if (p->blastFrame == 0) {
        if (p->hitStop == 0) {
            MissileMgr_Missile_Fly(p);
        } else if ((p->hitStop = p->hitStop - 1) == 0) {
            p->velocity = p->lastVelocity;
            MissileMgr_Missile_Explode(p, 10);
        } else {
            p->velocity.x = 0.0f;
            p->velocity.y = 0.0f;
            p->velocity.z = 0.0f;
        }
        {
            Vec3* pos = (Vec3*)&p->GetCenter();
            JObjSetTranslate((HSD_JObj*)FL_JObj_FindJoint(&p->model, 0), pos);
        }
        p->model.anim();
        {
            const Vec3& c = p->GetCenter();
            p->shadow.pos.x = c.x;
            p->shadow.pos.y = c.y;
            p->shadow.pos.z = c.z;
        }
        p->shadow.scale = 2.0f;
        return;
    }
    if (++p->blastFrame > 0x78) {
        if (isPlaying(p->sound.track) == false) {
            p->finished = 1;
        }
    }
    if (p->blastFrame == (u32)TopRideItem_GetDataBase()->missile.blastTime) {
        p->explode.armed = 0;
    }
    {
        f32 s = TopRideItem_GetDataBase()->missile.blastSlowRate / 100.0f;
        Vec v = p->velocity;
        PSVECScale(&v, &v, s);
        p->velocity = Vec(v);
    }
    if (p->modelEffect.active != 0) {
        Vec3* pos = (Vec3*)&p->GetCenter();
        JObjSetTranslate(p->modelEffect.jobj_, pos);
    }
}

extern "C" {
f32 MissileMgr_sin(f32);
}

inline Vec operator+(Vec a, const Vec3& b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec operator*(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }
/* the hit spin the explosion gives (EffectorExplode.hitSpinYaw / hitSpinPitch from missile.hitSpinYaw / hitSpinPitch) */
static inline void setRange(EffectorExplode* e, u32 a, u32 b) { e->hitSpinYaw = a; e->hitSpinPitch = b; }
static inline void setF(f32* dst, f32 x) { F32Value v; v.v = x; F32Value c = v; *dst = c.v; }

extern "C" void MissileMgr_Missile_Explode(MissileMgr::Missile* p, u32 arg1)
{
    f32 r;
    Vec3* pos;
    ItemInfo* d;
    f32 s;
    f32 a;
    f32 b;
    if (p->blastFrame == 0) {
        d = TopRideItem_GetDataBase();
        EffectHandle_Stop(&p->effect, 0);
        pos = (Vec3*)&p->GetCenter();
        HSD_JObjClearFlagsAll(p->modelEffect.jobj_, 0x10);
        HSD_JObjReqAnimAll(p->modelEffect.jobj_, 0.0f);
        p->modelEffect.active = 1;
        p->modelEffect.jobj_->translate = *pos;
        p->blastFrame = 1;
        Vec3 c;
        Vec up(0.0f, 1.0f, 0.0f);
        PSVECCrossProduct(&up, &p->velocity, &up);
        c = up;
        if (!(PSVECMag(&c) <= 0.0f)) {
            PSVECNormalize(&c, &c);
        }
        r = d->missile.knockAngleJitter * (HSD_Randf() - 0.5f);
        a = 0.017453292f * (UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f)));
        a = MissileMgr_sin((r * a) / unitScalar());
        p->explode.SetCenter(p->GetCenter() + (c * d->missile.blastRadius) * a);
        p->explode.SetRadius(d->missile.blastRadius);
        p->explode.knockStun = (u32)d->missile.knockStun;
        { a = d->missile.knockSpeed; setF(&p->explode.knockSpeed, (a * unitKmPerHour())); }
        { a = d->missile.knockAngle; setF(&p->explode.knockAngle, (a * unitDeg())); }
        setRange(&p->explode, (u32)d->missile.hitSpinYaw, (u32)d->missile.hitSpinPitch);
        p->explode.armed = 1;
        if (p->player < 4) {
            p->explode.owner = p->player;
        }
        SoundHandle_Play(&p->sound, SFX_a2d_it_missile_hit, &p->soundPos);
        Quake_StartMid(dynamic_cast<Quake*>(Singleton<Quake>::instance));
        HSD_JObjSetFlagsAll((HSD_JObj*)FL_JObj_FindJoint(&p->model, 0), 0x10);
        p->shadow.visible = 0;
        p->active = 0;
    }
}

extern "C" {

#define TWO_PI 6.283185307179586
#define PI 3.141592653589793
#define HALF_PI 1.5707963267948966
#define QUARTER_PI 0.7853981633974483

f32 MissileMgr_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}
}

/* the course hit: keeps the hit normal of the segment query CollSphere_CollideCourse passes, which MissileMgr_Missile_Fly reads and
 * clears each frame */
void MissileMgr::Missile::OnCourseHit(SegmentQuery* q)
{
    hitNormal.x = q->nrm.x;
    hitNormal.y = q->nrm.y;
    hitNormal.z = q->nrm.z;
}
