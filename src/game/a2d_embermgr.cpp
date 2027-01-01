#include "types.h"
#include "game/a2d_vec3.h"
#include "game/kar_vec.h"
#include "msl/vector_t.h"
#include "msl/tree_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "game/colldobjdesc.h"
#include "game/a2d_rumble.h"
#include "game/a2d_topride.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_unit.h"
#include "game/fl_jobj.h"
#include "game/fl_texture.h"
#include "game/mnglobal.h"
#include "game/a2d_effector.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_kirby.h"
#include "game/a2d_kurakko.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/a2d_effector_copy.h"
#include "game/a2d_base.h"
#include "game/a2d_effect.h"
#include "game/a2d_courseperform.h"
#include "msl/string.h"
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }

/* its records stand here, behind the course's */
inline EmberMgr::Ember* FirstEmber() { return dynamic_cast<EmberMgr::Ember*>(ObjCollect<EmberMgr::Ember>::head); }

typedef EmberMgr::List::iterator EmberIt;
typedef EmberMgr::List::node EmberNode;
/* instantiated here, ahead of its first use: a function that is the first to use an instance is written out after the next one */
template class kar::mem_fun_ref_t<bool, EmberMgr::Ember>;

/* over the nodes: with iterators the compiler leaves the constant in the loop */
static inline void merge(EmberNode* n, EmberNode* end)
{
    EmberNode* m;
    for (m = n; m != end; m = (EmberNode*)m->next_) {
        if (m->data_.owner == n->data_.owner && m->data_.fire_count == n->data_.fire_count) {
            int k;
            for (k = 0; k < 4; k++) {
                if (m->data_.hit[k]) {
                    n->data_.hit[k] = true;
                }
            }
        }
    }
}
static inline const u32& max(const u32& a, const u32& b) { return (a < b) ? b : a; }
static inline void upd(EmberMgr* self, EmberIt n)
{
    u32 cnt = 0;
    u32 i;
    for (i = 0; i < 4; i++) {
        if (i != n->owner && n->hit[i]) {
            cnt++;
        }
    }
    self->hitMax = max(self->hitMax, cnt);
}
static inline kar::mem_fun_ref_t<bool, EmberMgr::Ember> isDead() { return kar::mem_fun_ref_t<bool, EmberMgr::Ember>(&EmberMgr::Ember::IsDead); }
#pragma push
extern "C" void EmberMgr_Update(EmberMgr* self)
{
    const EmberIt end = self->list.end();
    KirbyHandle* o;
    EmberIt n = self->list.begin();

    for (; n != end; ++n) {
        EmberMgr_Ember_Update(&*n);
    }
    for (n = self->list.begin(); n != end; ++n) {
        merge(n.get(), end.get());
        o = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head);
        while (o != 0) {
            u32 id = o->GetPlayer();
            if (id == n->owner) {
                break;
            }
            o = o->nextT();
        }
        if (o->IsHumanControlled()) {
            upd(self, n);
        }
    }
    self->list.remove_if(isDead());
}
#pragma pop

/* how many embers the list still takes */
inline u32 GetFreeCount(EmberMgr* self) { return 0x40 - self->list.size(); }

/* EmberMgr_Update's remove_if predicate */
bool EmberMgr::Ember::IsDead()
{
    return timer == 0;
}

/* EmberMgr_AddEmber: push a stack-built EmberMgr::Ember into the EmberMgr's 64-slot list (inline push_back), then its inline dtor chain. Inline dtors emit weak copies (dead-stripped). */
#include "game/a2d_effector_inl.h"

extern "C" {
void EmberMgr_AddEmber(EmberMgr* mgr, const Vec& pos, u32 owner, u32 fire_count)
{
    if (GetFreeCount(mgr) != 0) {
        EmberMgr::Ember o(pos, owner, fire_count);
        mgr->list.push_back(o);
    }
}
}

#pragma push

inline Vec Add(Vec a, const Vec& b) { PSVECAdd((Vec3*)&a, (Vec3*)&b, (Vec3*)&a); return a; }
inline Vec Sub(Vec a, const Vec& b) { PSVECSubtract((Vec3*)&a, (Vec3*)&b, (Vec3*)&a); return a; }
inline F32Value mk(f32 x) { F32Value f; f.v = x; return f; }

inline EffectorBurn::EffectorBurn()
{
    knockSpeed.v = 80.0f * unitKmPerHour();
    knockStun = 0x5a; recoverInvincibleTime = 0x3c; owner = 0xffff;
    hit.b[0] = 0; hit.b[1] = 0; hit.b[2] = 0; hit.b[3] = 0;
}
EmberMgr::Ember::Ember(const Vec& pos, u32 a, u32 b)
    : CollSphere(2),
      life((s32)TopRideItem_GetDataBase()->fire.flameLife),
      timer(life), owner(a), fire_count(b)
{
    hit[0] = 0;
    hit[1] = 0;
    hit[2] = 0;
    hit[3] = 0;
    burn.SetEnds(Sub(pos, Vec(0.0f, 1.0f, 0.0f)),
                                 Add(pos, Vec(0.0f, 2.0f, 0.0f)));
    burn.SetRadii(TopRideItem_GetDataBase()->fire.flameRadius, TopRideItem_GetDataBase()->fire.flameRadius);
    burn.knockStun = (u32)TopRideItem_GetDataBase()->fire.knockStun;
    {
        f32 t = TopRideItem_GetDataBase()->fire.knockSpeed;
        burn.knockSpeed.v = mk(t * unitKmPerHour()).v;
    }
    burn.recoverInvincibleTime = (u32)TopRideItem_GetDataBase()->fire.recoverInvincibleTime;
    burn.owner = (u16)a;
    elasticity = 0.0f;
    friction = 1.0f;
    radius = 0.2f;
    hitMask = 0;
    SetCenter(Add(pos, Vec(0.0f, 2.0f, 0.0f)));
}
#pragma pop

#pragma push

static inline void snd(EffectHandle* e, const Vec* r) { EffectHandle_Kill(e, 0); EffectHandle_Set(e, 0x32, 2, (void*)0, (Vec3*)r, (Quaternion*)0); }

/* EmberMgr::Ember's per-frame update: the burn's sound 10 frames in, the riders it touched, gravity, and the cylinder
 * moved along with the ember */
extern "C" {
void EmberMgr_Ember_Update(EmberMgr::Ember* self) {
    s32 i;

    if ((s32)(self->life - self->timer) == 10) {
        snd(&self->effect, &self->burn.GetStart());
        self->burn.armed = 1;
    }
    for (i = 0; i < 4; i++) {
        if (self->burn.hit.b[i] != 0) {
            self->hit[i] = 1;
        }
    }
    if (self->timer != 0) {
        self->timer--;
    }
    self->velocity.y -= (GetCourse(), CoursePerform_GetDesc())->gravity / 3600.0f;
    self->burn.SetEnds(Sub(self->GetCenter(), Vec(0.0f, 1.0f, 0.0f)),
                 Add(self->GetCenter(), Vec(0.0f, 2.0f, 0.0f)));
}
}
#pragma pop

static inline char* getname(char* n)
{
    if (n != NULL) {
        return n;
    }
    return "";
}
/* an ember goes out on a "WALL", "GROUND_NAGARE" or "GROUND_SEA" joint */
void EmberMgr::Ember::OnCourseHit(SegmentQuery* q)
{
    char* name = getname(q->part->ref->src[-1]);
    if (strncmp("WALL", name, 1) == 0 || strncmp("GROUND_NAGARE", name, 0xd) == 0 ||
        strncmp("GROUND_SEA", name, 0xa) == 0) {
        timer = 0;
    }
}
