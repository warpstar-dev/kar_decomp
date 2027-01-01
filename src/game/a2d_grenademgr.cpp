#include "types.h"
#include "game/a2d_vec3.h"
#include "game/kar_vec.h"
#include "msl/vector_t.h"
#include "msl/tree_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "game/pobjdesc.h"
#include "game/colldobjdesc.h"
#include "game/a2d_rumble.h"
#include "game/a2d_topride.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/fl_jobj.h"
#include "game/fl_texture.h"
#include "game/fl_scene.h"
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
#include "game/sfxid.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_sector.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_nodefunc.h"
#include "sysdolphin/baselib/object.h"
#include "game/a2d_sound.h"
#include "game/a2d_effect.h"
#include "game/heap.h"
typedef GrenadeMgr::List::iterator GrenadeIt;

/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
inline GrenadeMgr::Grenade* FirstGrenade() { return dynamic_cast<GrenadeMgr::Grenade*>(ObjCollect<GrenadeMgr::Grenade>::head); }
inline KirbyHandle* FirstKirbyHandle() { return dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); }
inline GrenadeMgr* GetGrenadeMgr() { return dynamic_cast<GrenadeMgr*>(Singleton<GrenadeMgr>::instance); }

template class kar::mem_fun_ref_t<bool, GrenadeMgr::Grenade>;

GrenadeMgr::GrenadeMgr(ArcHdr* arc) : hitTotal(0)
{
    data = FL_GetSceneModel(FL_LoadScene(FL_ArchiveFindData(arc, "OB0800.tm")), 0);
}

/* GrenadeMgr's per-frame update (KirbyMgr's update KirbyMgr_Update calls it on its GrenadeMgr): every GrenadeMgr::Grenade runs its update GrenadeMgr_Grenade_Update, then
 * list.remove_if(mem_fun_ref(pred)) erases the finished ones */
extern "C" void GrenadeMgr_Update(GrenadeMgr* self)
{
    GrenadeIt end = self->list.end();
    for (GrenadeIt n = self->list.begin(); n != end; ++n) {
        GrenadeMgr_Grenade_Update(&*n);
    }
    self->list.remove_if(kar::mem_fun_ref_t<bool, GrenadeMgr::Grenade>(&GrenadeMgr::Grenade::IsFinished));
}

inline SimpleShadowMgr::Shadow::~Shadow() {}

/* GrenadeMgr's draw pass (KirbyMgr calls it on its GrenadeMgr): every GrenadeMgr::Grenade draws its model (GrenadeMgr_Grenade_Draw) */

extern "C" void GrenadeMgr_Draw(GrenadeMgr* self)
{
    GrenadeIt end = self->list.end();
    for (GrenadeIt n = self->list.begin(); n != end; ++n) {
        GrenadeMgr_Grenade_Draw(&*n);
    }
}

/* throw a bomb: build one and insert a copy at the end of the list (at most 0x40) */
extern "C" void GrenadeMgr_AddGrenade(GrenadeMgr* self, const Vec& pos, const Vec& center, F32Value radius, const Vec& dir, s32 owner)
{
    if (0x40 - self->list.size() != 0) {
        GrenadeMgr::Grenade o(pos, center, radius, dir, owner);
        self->list.push_back(o);
    }
}

inline GrenadeMgr::~GrenadeMgr() {}

/* the thrower's hits count for the manager's total */
inline GrenadeMgr::Grenade::~Grenade()
{
    for (KirbyHandle* p = FirstKirbyHandle(); p != NULL; p = p->nextT()) {
        if (p->GetPlayer() == explode.owner && p->IsHumanControlled()) {
            GetGrenadeMgr()->hitTotal += explode.hitCount;
            break;
        }
    }
}

inline f32 rt(f32 v) { F32Value r; r.v = v; F32Value c = r; return c.v; }
inline f32 u2b() { return UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f)); }

inline EffectorExplode::EffectorExplode()
    : knockSpeed(100.0f * unitKmPerHour()),
      knockAngle(45.0f * unitScalar()), owner(0xFFFF), knockStun(0x1E), hitSpinYaw(0), hitSpinPitch(0) {}

GrenadeMgr::Grenade::Grenade(const Vec& pos, const Vec& a, F32Value s, const Vec& dir, s32 b)
    : CollSphere(4),
      var_startPos(pos),
      model(GetGrenadeMgr()->data), center((HSD_JObj*)FL_JObj_FindJoint(&model, "bomb_center*")), finished(0), blastFrame(0)
{
    SetCenter(a);
    SetRadius(0.01f * (s.v / unitM()));
    explode.knockStun = (u32)TopRideItem_GetDataBase()->bomb.knockStun;
    {
        f32 m = TopRideItem_GetDataBase()->bomb.knockAngle;
        explode.knockAngle = rt(m * (0.017453292f * u2b()));
    }
    {
        f32 m = TopRideItem_GetDataBase()->bomb.knockSpeed;
        explode.knockSpeed = rt(m * unitKmPerHour());
    }
    explode.owner = b;
    velocity = dir;
    {
        f32 f = Kirby_GetParam()->scale;
        HSD_JObjSetScale((HSD_JObj*)FL_JObj_FindJoint(&model, 0), &Vec(f, f, f));
    }
    {
        Vec3* pos = (Vec3*)&GetCenter();
        HSD_JObjSetTranslate((HSD_JObj*)FL_JObj_FindJoint(&model, 0), pos);
    }
    { f32 r = (double)atan2(dir.x, dir.z); HSD_JObjSetRotationY(center, r); }
    hitMask &= ~1;
    hitMask &= ~2;
    hitMask &= ~4;
    hitMask &= ~8;
    hitMask &= ~0x10;
}

/* __ct__Q210GrenadeMgr7GrenadeFRCQ210GrenadeMgr7Grenade = GrenadeMgr::Grenade::Grenade(const GrenadeMgr::Grenade&), a real C++ copy ctor (the MineMgr::Mine copy
 * ctor MineMgr::Mine::Mine / the Grenade ctor GrenadeMgr::Grenade::Grenade idioms): the copy keeps its own new effect
 * and sound, starts the fuse sound, settles the model's matrix and explodes at once when the ground lies between the start position and the bomb. */

/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93). */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc) {
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        HSD_ASSERTSTR("object.h", 93, j->object.ref_count != HSD_OBJ_NOREF, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
    }
}

/* the effect a flying bomb carries on its "PTCL*" joint */
inline void startEffect(EffectHandle* e, HSD_JObj* j) { EffectHandle_Kill(e, 0); EffectHandle_Set(e, 0x3D, 1, j, 0, 0); }

/* a new grenade blows up at once when the ground lies between its start position and its centre, else its flight effect starts */
static inline void fn_explodeOrStartEffect(GrenadeMgr::Grenade* self)
{
    CollKeyGround key;
    CollJObj* ground = GetCourse()->coll.get();
    CollHit hit(ground, self->var_startPos, self->GetCenter(), &key, 0.0f);
    if (hit.hit != NULL) {
        GrenadeMgr_Grenade_Explode(self);
    } else {
        startEffect(&self->effect, FL_JObj_FindJoint(&self->model, "PTCL*"));
    }
}

GrenadeMgr::Grenade::Grenade(const GrenadeMgr::Grenade& o)
    : CollSphere(o),
      var_startPos(o.var_startPos),
      model(o.model), center(o.center), finished(o.finished), blastFrame(o.blastFrame), var_spinFrame(0), explode(o.explode), shadow(o.shadow)
{
    active = 1;
    SoundHandle_Start(&sound, SFX_a2d_it_bomb_nage, 0);
    HSD_JObjSetupMatrix(FL_JObj_FindJoint(&model, "PTCL*"));
    FL_JObj_FindJoint(&model, "PTCL*");
    FL_JObj_FindJoint(&model, "PTCL*");
    FL_JObj_FindJoint(&model, "PTCL*");
    fn_explodeOrStartEffect(this);
}

#include "game/lbaudio.h"

extern "C" void GrenadeMgr_Grenade_Update(GrenadeMgr::Grenade* o)
{
    const Vec3* pos;
    HSD_JObj* jobj;

    if (o->blastFrame != 0) {
        if ((u16)++o->blastFrame > (u32)TopRideItem_GetDataBase()->bomb.blastTime) {
            if (!(lbaudio_IsTrackHandlePlaying(o->sound.track) != 0 ? TRUE : FALSE) && o->effect.gen == NULL) {
                o->finished = 1;
            }
        }
        if (o->blastFrame == (u32)TopRideItem_GetDataBase()->bomb.blastTime) {
            o->explode.armed = 0;
        }
        o->velocity.x = 0.0f;
        o->velocity.y = 0.0f;
        o->velocity.z = 0.0f;
    } else {
        o->velocity.y -= TopRideItem_GetDataBase()->bomb.gravity / 3600.0f;
        { f32 sc = TopRideItem_GetDataBase()->bomb.speedDecay; PSVECScale(&o->velocity, &o->velocity, sc); }
        if (o->GetCenter().y < -50.0f) {
            o->finished = 1;
        }
        { const Vec3& c = o->GetCenter(); o->shadow.pos.x = c.x; o->shadow.pos.y = c.y; o->shadow.pos.z = c.z; }
        o->shadow.scale = 1.0f;
    }
    pos = &o->GetCenter();
    HSD_JObjSetTranslate((HSD_JObj*)FL_JObj_FindJoint(&o->model, 0), pos);
    HSD_JObjSetRotationX(o->center, 0.25f * -o->var_spinFrame);
    o->model.anim();
}

/* GrenadeMgr's draw pass (GrenadeMgr_Draw) per GrenadeMgr::Grenade: the model is drawn (FL_JObj::disp) until it explodes
 * (GrenadeMgr_Grenade_Explode sets blastFrame) */
extern "C" void GrenadeMgr_Grenade_Draw(GrenadeMgr::Grenade* self)
{
    if (self->blastFrame == 0) {
        self->model.disp();
    }
}

/* a grenade that hits the course before it has exploded explodes */
void GrenadeMgr::Grenade::OnCourseHit(SegmentQuery* q)
{
    if (blastFrame == 0) {
        GrenadeMgr_Grenade_Explode(this);
    }
}

/* set(id, 3 = at a fixed position): the position is passed by value and set() gets its copy's address */
static inline void setAt(EffectHandle* e, s32 id, EffectPos pos) { EffectSetAt(e, id, 3, pos); }

/* GrenadeMgr::Grenade explodes: the blast effect at its center, the explode sphere armed there. */
extern "C" void GrenadeMgr_Grenade_Explode(GrenadeMgr::Grenade* self)
{
    EffectPos pos = *(EffectPos*)&self->GetCenter();
    u32 a;
    EffectHandle_Kill(&self->effect, 0);
    setAt(&self->effect, 0x38, pos);
    self->blastFrame = 1;
    self->explode.SetCenter(self->GetCenter());
    self->explode.SetRadius(TopRideItem_GetDataBase()->bomb.blastRadius);
    a = (u32)TopRideItem_GetDataBase()->bomb.hitSpinPitch;
    self->explode.hitSpinYaw = (u32)TopRideItem_GetDataBase()->bomb.hitSpinYaw;
    self->explode.hitSpinPitch = a;
    self->explode.armed = 1;
    self->active = 0;
    SoundHandle_Start(&self->sound, SFX_a2d_it_bomb_bomb, 0);
    self->shadow.visible = 0;
    Quake_StartMid(dynamic_cast<Quake*>(Singleton<Quake>::instance));
}
