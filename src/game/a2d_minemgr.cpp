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
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_kirby.h"
#include "game/a2d_kurakko.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/lbarchive.h"
#include "game/a2d_effector_copy.h"
#include "game/kar_cpp.h"
#include "game/kar_list.h"
#include "game/a2d_audience.h"
#include "game/a2d_effect.h"
#include "game/a2d_sound.h"
#include "game/a2d_base.h"
#include "sysdolphin/baselib/object.h"
#include "game/a2d_courseperform.h"
#include "msl/string.h"
typedef MineMgr::List::iterator MineIt;

/* MineMgr's per-frame update (KirbyMgr's update KirbyMgr_Update calls it on its MineMgr): every MineMgr::Mine runs its update MineMgr_Mine_Update, then
 * list.remove_if(mem_fun_ref(pred)) erases the ones MineMgr::Mine::IsFinished holds for */

extern "C" {
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
/* instantiated here, ahead of its first use: a function that is the first to use an instance is written out after the next one */
template class kar::mem_fun_ref_t<bool, MineMgr::Mine>;
#include "game/a2d_itemlists.h"
inline MineMgr::Mine* FirstMine() { return dynamic_cast<MineMgr::Mine*>(ObjCollect<MineMgr::Mine>::head); }

void MineMgr_Update(MineMgr* self)
{
    MineIt end = self->list.end();
    for (MineIt n = self->list.begin(); n != end; ++n) {
        MineMgr_Mine_Update(&*n);
    }
    self->list.remove_if(kar::mem_fun_ref_t<bool, MineMgr::Mine>(&MineMgr::Mine::IsFinished));
}
}

/* MineMgr_Draw: MineMgr's draw step (KirbyMgr's KirbyMgr_Draw calls it on its MineMgr at 0x3F58): every mine
 * (std::list<MineMgr::Mine>, its sentinel node at list.head) draws its model (FL_JObj slot disp). */

extern "C" void MineMgr_Draw(MineMgr* self)
{
    MineIt end = self->list.end();
    for (MineIt n = self->list.begin(); n != end; ++n) {
        n->model.disp();
    }
}

/* MineMgr::Mine::Mine(const Vec3&), a real C++ ctor (on a2d_effector.h's classes). Sibling: MineMgr::Mine::Mine (copy
 * ctor). */

inline EffectorExplode::EffectorExplode(int)
    : knockSpeed(100.0f * unitKmPerHour()),
      knockAngle(45.0f * unitScalar()),
      owner(0xFFFF), knockStun(0x1E), hitSpinYaw(0), hitSpinPitch(0) {}

inline Vec addv(Vec a, Vec b) { PSVECAdd(&a, &b, &a); return a; }

inline MineMgr* cfg() { return dynamic_cast<MineMgr*>(Singleton<MineMgr>::instance); }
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
inline void setScale(HSD_JObj* jobj, Vec3* v) {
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
inline f32 sc1(f32 v) { F32Value r; r.v = v * unitKmPerHour(); F32Value c = r; return c.v; }
inline f32 sc2(f32 v) { F32Value r; r.v = v * unitDeg(); F32Value c = r; return c.v; }

MineMgr::Mine::Mine(const Vec& pos)
    : CollSphere(2),
      explode(0),
      model(cfg()->data), finished(0), blastFrame(0), age(0)
{
    elasticity = 0.0f;
    friction = 1.0f;
    radius = 0.4f;
    hitMask = 0;
    {
        SetCenter(addv(pos, Vec(0.0f, 4.0f, 0.0f)));
    }
    explode.SetCenter(GetCenter());
    explode.SetRadius(1.0f);
    explode.knockStun = (u32)TopRideItem_GetDataBase()->fumdon.knockStun;
    explode.knockSpeed = sc1(TopRideItem_GetDataBase()->fumdon.knockSpeed);
    explode.knockAngle = sc2(TopRideItem_GetDataBase()->fumdon.knockAngle);
    {
        setScale((HSD_JObj*)FL_JObj_FindJoint(&model, 0), &Vec(0.1f, 0.1f, 0.1f));
    }
    FL_JObj_AddAnimByIndex(&model, 0, 1);
    HSD_ForeachAnim(model.jobj, 6, 0xFFFF, (void*)HSD_AObjSetRate, 1, 1.0);
    model.anim();
}

/* MineMgr::Mine::Mine(const MineMgr::Mine&), a real C++ copy ctor. */

/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93). */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc) {
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        HSD_ASSERTSTR("object.h", 93, j->object.ref_count != HSD_OBJ_NOREF, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
    }
}

MineMgr::Mine::Mine(const MineMgr::Mine& o)
    : CollSphere(o),
      explode(o.explode),
      model(o.model), finished(o.finished), blastFrame(o.blastFrame), age(o.age)
{
}

/* MineMgr_Mine_Update = MineMgr::Mine's per-frame step (MineMgr's update MineMgr_Update runs it on every mine; sibling
 * of its ctor MineMgr::Mine::Mine): it sinks with twice the course gravity, its explode sphere follows it, until a
 * rider comes within fumdon.senseRadius (after fumdon.noHitTime frames), then blows up (explode radius
 * fumdon.blastRadius, knock-back from the fumdon item data, sounds 0x7001E / 0x7001F, a quake, effect 0x61) and is
 * removed (finished) once its sound has stopped 180 frames later. */

#include "game/a2d_sector.h"
#include "game/lbaudio.h"

inline KirbyHandle* FirstKirbyHandle() { return dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); }
inline Quake* GetQuake() { return dynamic_cast<Quake*>(Singleton<Quake>::instance); }

static inline void blast(EffectHandle* e, EffectPos p) { EffectHandle_Kill(e, 0); EffectSetAt(e, 0x61, 3, p); }

/* the knock-back spin (EffectorExplode hitSpinYaw / hitSpinPitch: fumdon.hitSpinYaw / hitSpinPitch) */
static inline void spin(EffectorExplode* e, u32 a, u32 b) { e->hitSpinYaw = a; e->hitSpinPitch = b; }

static inline CoursePerform* perform()
{
    GetCourse();
    return CoursePerform_GetDesc();
}

static inline void explode(MineMgr::Mine* self)
{
    FL_JObj_AddAnimByIndex(&self->model, 1, 1);
    self->blastFrame = 1;
    self->explode.SetRadius(TopRideItem_GetDataBase()->fumdon.blastRadius);
    self->explode.knockStun = (u32)TopRideItem_GetDataBase()->fumdon.knockStun;
    self->explode.knockSpeed = sc1(TopRideItem_GetDataBase()->fumdon.knockSpeed);
    spin(&self->explode, (u32)TopRideItem_GetDataBase()->fumdon.hitSpinYaw, (u32)TopRideItem_GetDataBase()->fumdon.hitSpinPitch);
    self->explode.armed = 1;
    SoundHandle_Play(&self->sound, SFX_a2d_it_fdon_bomb, 0);
    Quake_StartMid(GetQuake());
    blast(&self->effect, *(EffectPos*)&self->GetCenter());
}
static inline void scan(MineMgr::Mine* self)
{
    KirbyHandle* o;
    for (o = FirstKirbyHandle(); o != NULL; o = o->nextT()) {
        if ((u8)o->IsTargetable()) {
            Vec3 d;
            Vec3 e;
            const Vec3* sp;
            sp = (&self->GetCenter());
            d = o->GetPos();
            PSVECSubtract(&d, sp, &d);
            e = d;
            f32 len = PSVECMag(&e);
            if (len < TopRideItem_GetDataBase()->fumdon.senseRadius) {
                explode(self);
            }
        }
    }
}
extern "C" void MineMgr_Mine_Update(MineMgr::Mine* self)
{
    if (self->age == 0) {
        SoundHandle_Play(&self->sound, SFX_a2d_it_fdon_set, 0);
    }
    if (self->blastFrame == 0) {
        self->velocity.y -= 2.0f * (perform()->gravity / 3600.0f);
        self->explode.SetCenter(self->GetCenter());
        if ((f32)self->age > TopRideItem_GetDataBase()->fumdon.noHitTime) {
            scan(self);
        }
    } else {
        if ((u16)++self->blastFrame > 0xB4) {
            if (!(lbaudio_IsTrackHandlePlaying(self->sound.track) != 0 ? TRUE : FALSE)) {
                self->finished = 1;
            }
        }
        if ((f32)self->blastFrame == TopRideItem_GetDataBase()->fumdon.blastTime) {
            self->explode.armed = 0;
        }
    }
    self->age++;
    {
        const Vec3* pos = &self->GetCenter();
        setTranslate(FL_JObj_FindJoint(&self->model, 0), pos);
    }
    self->model.anim();
}

static inline char* getname(char* n)
{
    if (n != NULL) {
        return n;
    }
    return "";
}

/* the course hit (CollSphere_CollideCourse passes the segment query that hit): a hit part named "WALL*" sets finished;
 * on "GROUND_NAGARE" / "GROUND_SEA" velocity -= CollSphere::push (the query's push) */
void MineMgr::Mine::OnCourseHit(SegmentQuery* q)
{
    char* name = getname(q->part->ref->src[-1]);
    if (strncmp("WALL", name, 1) == 0) {
        finished = 1;
    } else if (strncmp("GROUND_NAGARE", name, 0xd) == 0 || strncmp("GROUND_SEA", name, 0xa) == 0) {
        PSVECSubtract(&velocity, &push, &velocity);
    }
}

u8 MineMgr::Mine::HitsWater() { return false; }
