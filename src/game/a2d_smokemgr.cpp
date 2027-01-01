/*
 * SmokeMgr: the smoke clouds the smoke item leaves behind. Behind the last function stand the instances of the manager's
 * list (game/a2d_objlist.h): remove_if, insert, and the node pool's alloc.
 */
#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/kar_vec.h"
#include "msl/vector_t.h"
#include "msl/tree_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "game/colldobjdesc.h"
#include "game/a2d_topride.h"
#include "dolphin/mtx.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/a2d_effect.h"
#include "game/a2d_effector.h"
#include "game/a2d_effector_copy.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_weaponlists.h"
#include "game/a2d_sector.h"
#include "game/a2d_rumbleinfo.h"
#include "game/a2d_gameobjdtors.h"

/* instantiated here, ahead of its first use: a function that is the first to use an instance is written out after the next one */
template class kar::mem_fun_ref_t<bool, SmokeMgr::Smoke>;

typedef SmokeMgr::List::iterator SmokeIt;

/* KirbyMgr's update calls it on its SmokeMgr */
extern "C" void SmokeMgr_Update(SmokeMgr* self)
{
    SmokeIt i = self->list.begin();
    SmokeIt end = self->list.end();
    for (; i != end; ++i) {
        SmokeMgr_Smoke_Update(&*i);
    }
    self->list.remove_if(kar::mem_fun_ref(&SmokeMgr::Smoke::IsDead));
}

static inline void rot(Mtx m, f32 a)
{
    Vec axis(0.0f, 1.0f, 0.0f);
    PSMTXRotAxisRad(m, &axis, a);
}

extern "C" void SmokeMgr_AddSmoke(SmokeMgr* self, const Vec& pos, const Vec& dir, s32 owner)
{
    if (0x40 - self->list.size()) {
        Mtx mtx;
        f32 k;
        f32 s;
        f32 r;
        f32 one = 1.0f;
        Vec d = dir;
        s = TopRideItem_GetDataBase()->smoke.smokeAngle;
        k = 0.017453292f * (UnitPow<0>(one) * (UnitPow<0>(one) * UnitPow<0>(one)));
        r = unitScalar();
        rot(mtx, (s * k / r) * (HSD_Randf() - 0.5f) + 3.1415927f);
        PSMTXMultVec(mtx, &d, &d);
        s = TopRideItem_GetDataBase()->smoke.smokeSpeed;
        k = one * (UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(one)));
        r = UnitPow<-1>(0.016666668f) * (UnitPow<1>(one) * UnitPow<0>(one));
        r = one * r;
        PSVECScale(&d, &d, (s * k) / r);
        self->list.push_back(SmokeMgr::Smoke(pos, d, owner));
    }
}

inline f32 sc1() { f32 zero = 0.0f; F32Value r; r.v = zero * unitKmPerHour(); F32Value c = r; return c.v; }

SmokeMgr::Smoke::Smoke(const Vec& a, const Vec& pos, s32 b)
    : CollSphere(3), life((u32)TopRideItem_GetDataBase()->smoke.smokeLife), timer(life)
{
    radius = 0.5f;
    elasticity = 0.0f;
    friction = 1.0f;
    SetCenter(a);
    velocity = pos;
    spin.SetCenter(a);
    spin.SetRadius(TopRideItem_GetDataBase()->smoke.smokeRadius);
    spin.knockStun = (u32)TopRideItem_GetDataBase()->smoke.stunTime;
    spin.knockSpeed.v = sc1();
    spin.hitSpin = TopRideItem_GetDataBase()->smoke.hitSpin;
    spin.owner = b;
}

inline void Play2(SmokeMgr::Smoke* s, const Vec3* p)
{
    EffectHandle_Kill(&s->effect, 0);
    EffectHandle_Set(&s->effect, 0x57, 2, (void*)0, (Vec3*)p, (Quaternion*)0);
}

inline void PlayAt(EffectHandle* fx, Vec3 pos)
{
    EffectHandle_Set(fx, 0x5A, 3, (void*)0, &pos, (Quaternion*)0);
}

/* SmokeMgr_Update calls it on every SmokeMgr::Smoke of its list */
extern "C" void SmokeMgr_Smoke_Update(SmokeMgr::Smoke* self)
{
    if (self->timer == 0) {
        return;
    }
    if (self->life - self->timer == 10) {
        Play2(self, &self->spin.GetCenter());
        self->spin.armed = 1;
    }
    {
        f32 k = TopRideItem_GetDataBase()->smoke.airDrag;
        PSVECScale(&self->velocity, &self->velocity, k);
    }
    self->spin.SetCenter(self->GetCenter());
    if (self->timer != 0) {
        self->timer = self->timer - 1;
    }
    if (self->timer == 0) {
        Vec3 pos = self->spin.GetCenter();
        EffectHandle_Kill(&self->effect, 0);
        PlayAt(&self->effect, pos);
        self->spin.armed = 0;
    }
}
