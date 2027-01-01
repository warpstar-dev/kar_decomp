/* Course: ctor, dtor, update / draw, the ground / wall / segment queries over its CollJObj, the Course::CollKey* filters,
 * CheckLine / FL_LObj dtors, the sine pair and the file's vector instances (the model's joint pair list, the node vectors
 * of CollJObj). The class tables, the RTTI records and the strings are the compiler's. */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/utility.h"
#include "msl/string.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/kar_list.h"
#include "game/heap.h"
#include "game/a2d_jointpairs.h"
#include "game/colldobjdesc.h"
#include "sysdolphin/baselib/lobj.h"
#include "game/kar_vector.h"
#include "game/kar_cpp.h"
#include "game/singleton.h"
#include "game/fl_jobj.h"
#include "game/a2d_kirby.h"
#include "game/a2d_sector.h"
#include "game/a2d_base.h"
#include "game/a2d_coursepolicy.h"
#include "game/a2d_courseperform.h"
#include "game/a2d_refract.h"
#include "game/a2d_grindrail.h"
#include "game/mnglobal.h"
#include "msl/trig_inline.h"
#include "sysdolphin/baselib/jobj.h"

/* the element of the model's (joint desc, JObj) pair list Lbl80313A84 (game/a2d_jointpairs.h) */
typedef std::pair<HSD_Joint*, HSD_JObj*> P;

extern "C" {
f32 Course_cos(f32);
f32 Course_sin(f32);
}

static inline Course* get(void) { return dynamic_cast<Course*>(Singleton<Course>::instance); }

static inline DynamicModelDesc* jointAt(SceneDesc* a, u32 i)
{
    DynamicModelDesc* d;
    if (a->models == 0 || (d = a->models[i]) == 0) d = 0;
    return d;
}

static inline LightList* lightAt(SceneDesc* a, u32 i)
{
    if (a->lights == 0 && a->lights[i] == 0) return 0;
    LightList* d = a->lights[i];
    if (d) return d;
    return d;
}

static inline Vec operator-(Vec a, const Vec& b)
{
    PSVECSubtract((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

static inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

bool Course::CollMakeKey::TestDObj(const HSD_DObjDesc& desc, HSD_DObj* dobj)
{
    bool r = true;
    if (!FL_GlobMatch("*WALL*", DescName(desc)) && !FL_GlobMatch("*GROUND*", DescName(desc))) {
        r = false;
    }
    return r;
}

/* Course::Course (0x80313354): the course model, its parts and lights, the collision joint tree and its
 * check line; built by CourseFactory::CourseFactory. */
inline Quake* getQuake() { return dynamic_cast<Quake*>(Singleton<Quake>::instance); }
static inline FL_JObj* newModel(Course* c) { return new FL_JObj(FL_FindModelByName(c->scene, "TopN*"), 2); }
static inline FL_JObj* newPart(Course* c, u32 i) { return new FL_JObj(jointAt(c->scene, i), 2); }

static inline HSD_Joint* jointOf(const kar::auto_ptr<FL_JObj>& m) { return m.get()->desc->joint; }
static inline CollJObj* newColl(Course* c, CollJObj::Key* key)
{
    return new CollJObj(jointOf(c->model), FL_JObj_FindJoint(c->model.get(), 0), key);
}

static inline FL_LObj* newLight(SceneDesc* a, u32 i) { return new FL_LObj(lightAt(a, i)); }
static inline FL_LObj* newLightC(Course* c, u32 i) { return new FL_LObj(lightAt(c->scene, i)); }

static inline FL_LObj* lightOf(FL_LObj* v) { return v; }
Course::Course(const char* nm, u32 sd, SceneDesc* a, SceneDesc* a2, s32 x8v, bool mode)
    : name(nm), yakumono(x8v), freeRun(mode), scene(a), policy(0)
{
    u32 i;
    seed = sd;
    model = kar::auto_ptr<FL_JObj>(newModel(this));
    for (i = 0; i < FL_GetSceneModelNum(scene); i++) {
        HSD_Joint* j = jointAt(scene, i)->joint;
        if (!FL_GlobMatch("TopN*", DescName(j))) {
            parts.push_back(newPart(this, i));
        }
    }
    lights.reserve(FL_GetSceneLightNum(scene));
    for (i = 0; i < FL_GetSceneLightNum(scene); i++) {
        lights.push_back(newLightC(this, i));
    }
    for (i = 0; i < lights.size; i++) {
        FL_LObj* l = lightOf(lights.data[i]);
        HSD_LObjAddAnim(l->lobj, *l->desc->anims);
        HSD_LObjReqAnim(l->lobj, 0.0f);
        HSD_ForeachAnim(lights.data[i]->lobj, 7, 0xFFFF, (void*)HSD_AObjSetRate, 1, 1.0);
    }
    coll = kar::auto_ptr<CollJObj>(newColl(this, &keyMake));
    {
        Lbl80313A84* p;
        {
            HeapGuard g;
            p = new Lbl80313A84(jointDesc(model.get()), FL_JObj_FindJoint(model.get(), 0));
        }
        for (i = 0; i < p->size; i++) {
            if (FL_GlobMatch("*hit*", DescName(p->data[i].first))) {
                p->data[i].second->flags |= JOBJ_HIDDEN;
            }
        }
        delete p;
    }
    checkLine = kar::auto_ptr<CheckLine>(new CheckLine(model.get()));
    FL_JObj_AddAnimByIndex(model.get(), 0, 1);
    HSD_ForeachAnim(model.get()->jobj, 6, 0xFFFF, (void*)HSD_AObjSetRate, 1, 0.5);
    model.get()->anim();
    lights2.reserve(FL_GetSceneLightNum(a2));
    for (i = 0; i < FL_GetSceneLightNum(a2); i++) {
        lights2.push_back(newLight(a2, i));
    }
    Quake_Reset(getQuake());
}

Course::~Course()
{
    u32 i;
    for (i = 0; i < lights.size; i++) {
        delete lights.data[i];
    }
    for (i = 0; i < parts.size; i++) {
        delete parts.data[i];
    }
    for (i = 0; i < lights2.size; i++) {
        delete lights2.data[i];
    }
}

inline GameCamera* getGameCamera() { return dynamic_cast<GameCamera*>(Singleton<GameCamera>::instance); }

static inline void swapCall(Course* self)
{
    u32* old = HSD_RandSeedPtr;
    HSD_RandSeedPtr = &self->seed;
    if (self->policy != NULL) {
        self->policy->Update();
    }
    HSD_RandSeedPtr = old;
}

extern "C" {
void Course_Update(Course* self)
{
    u32 i;
    Lbl80313A84* p;
    for (i = 0; i < self->lights.size; i++) {
        HSD_LObjAnimAll(self->lights.data[i]->lobj);
    }
    JObjNodeVector_Update(&self->coll.get()->nodes);
    swapCall(self);
    self->model.get()->anim();
    {
        HeapGuard g;
        p = new Lbl80313A84(jointDesc(self->model.get()), FL_JObj_FindJoint(self->model.get(), 0));
    }
    for (i = 0; i < p->size; i++) {
        HSD_JObjSetupMatrix(p->data[i].second);
    }
    delete p;
    Quake_Update(getQuake());
    if (getGameCamera()->shake == 0) {
        Vec3 t = getQuake()->off;
        HSD_JObjSetTranslate(FL_JObj_FindJoint(self->model.get(), 0), &t);
    }
    CheckLine_Update(self->checkLine.get());
}
}

/* the course lights become the current lights, then the model (FL_JObj slot 2) and the policy slot 2 run */
extern "C" {
void Course_Draw(Course* self)
{
    u32 i;
    HSD_LObjDeleteCurrentAll(0);
    for (i = 0; i < self->lights.size; i++) {
        HSD_LObjAddCurrent(self->lights.data[i]->lobj);
    }
    HSD_LObjSetupInit(HSD_CObjGetCurrent());
    self->model.get()->disp();
    if (self->policy != NULL) {
        self->policy->Draw();
    }
}
}

/* the course's second lights become the current lights (Course_Draw does the first) */
extern "C" {
void Course_SetupKirbyLights(Course* self)
{
    u32 i;
    HSD_LObjDeleteCurrentAll(0);
    for (i = 0; i < self->lights2.size; i++) {
        HSD_LObjAddCurrent(self->lights2.data[i]->lobj);
    }
    HSD_LObjSetupInit(HSD_CObjGetCurrent());
}
}

WallQuery::WallQuery(KirbyHandle* kirby, const Vec& start, const Vec& end, f32 radius)
    : CollHit(get()->coll.get(), start, end, &get()->keyWall, radius), kirby(kirby), x30(0), dir(end - start)
{
    WallQuery_ApplyCourse(this);
}

extern "C" {
void WallQuery_ApplyCourse(WallQuery* p)
{
    if (p->hit != 0) {
        p->bounce = CoursePerform_GetDesc()->wallBounce;
        p->friction = CoursePerform_GetDesc()->wallFriction;
        if (get()->policy != NULL) {
            get()->policy->OnWallHit(p);
        }
    } else {
        p->bounce = p->friction = 0.0f;
    }
}
}

GroundQuery::GroundQuery(KirbyHandle* kirby, const Vec& pos, u8 flag, f32 radius)
    : CollHit(get()->coll.get(), pos + Vec(0.0f, 4.0f * radius, 0.0f), pos + Vec(0.0f, -10000.0f, 0.0f), &get()->keyKirby, 0.0f),
      kirby(kirby), x30(0)
{
    GroundQuery_ApplyCourse(this, &pos, flag);
}

static inline const char* __ir1(const char* v) { return v; }
extern "C" {
void GroundQuery_ApplyCourse(GroundQuery* s, const Vec3* pos, u8 flag)
{
    const char* name;
    GroundPerform* e;
    GroundPerform* tbl;
    f32 len;
    u32 i;
    u32 j;
    f32 z;
    f32 inv;
    f32 b;
    f32 a;
    f32 x;
    Vec3 u;
    Vec3 w;
    Vec3 v;

    s->ground = -1;
    if ( NULL != s->hit )  {
        s->height = pos->y - s->pos.y;
        name = __ir1(s->part->ref->src[-1] ? s->part->ref->src[-1] : "");
        tbl = (get(), CoursePerform_GetDesc())->ground;
    i = 0;
        for (; i < 11; ++i) {
            if (FL_GlobMatch(tbl[i].material, name)) break;
        }
        s->ground = i;
        e = &tbl[i];
        for (j = 0; j < 2; j++) {
            s->friction[j] = e->friction[j];
            s->bumpNormal[j].x = s->nrm.x;
            s->bumpNormal[j].y = s->nrm.y;
            s->bumpNormal[j].z = s->nrm.z;
            inv = 6.2831855f / e->bumpPeriod[j];
            len = e->bumpHeight[j]
;
            b = inv * s->pos.x;
            a = inv * s->pos.z;

            z = Course_sin(b) * Course_cos(a);
            x = Course_cos(b) * Course_sin(a);
            v.x = x;
            v.y = 0.0f;
            v.z = z;
            PSVECScale(&v, &v, len);
            w = v;
            PSVECScale(&w, &w, inv);
            u = w;
            PSVECAdd(&s->bumpNormal[j], &u, &s->bumpNormal[j]);
            PSVECNormalize(&s->bumpNormal[j], &s->bumpNormal[j]);
        }
        if (flag != 0) {
            __typeof__(s) cxp_c5604 = s;
            if (get()->policy != NULL) {
                get()->policy->OnGroundHit(cxp_c5604);
            }
        }
    } else {
        s->height = 0.0f;
        s->friction[0] = 0.0f;
        s->bumpNormal[0].x = 0.0f;
        s->bumpNormal[0].y = 0.0f;
        s->bumpNormal[0].z = 0.0f;
        s->friction[1] = 0.0f;
        s->bumpNormal[1].x = 0.0f;
        s->bumpNormal[1].y = 0.0f;
        s->bumpNormal[1].z = 0.0f;
    }
}
}

extern "C" {
f32 Course_cos(f32 x)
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

f32 Course_sin(f32 x)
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

static inline CollJObj::Key* key(CollJObj::Key& k) { return &k; }

SegmentQuery::SegmentQuery(const Vec& start, const Vec& end, bool hitsWalls, u8 hitsWater, bool toPolicy, f32 radius)
    : CollHit(get()->coll.get(), start, end,
              hitsWalls ? (hitsWater ? key(get()->keyAll) : key(get()->keyNoWater)) : key(get()->keyGround), radius),
      dir(end - start), push(0.0f, 0.0f, 0.0f)
{
    if (toPolicy && get()->policy != NULL && hit != NULL) {
        get()->policy->OnSegmentHit(this);
    }
}

static inline void* fixname(void* n)
{
    return (n != NULL) ? n : (void*)"";
}

extern "C" {
FL_JObj* Course_ControlPolicy_FindPart(void* self, void* name)
{
    u32 i;
    for (i = 0; i < get()->parts.size; i++) {
        void* entry = get()->parts.data[i];
        void* p = *(void**)((char*)entry + 8);
        void* q = *(void**)p;
        void* partName = fixname(*(void**)((char*)q - 4));
        if (FL_GlobMatch((char*)name, (char*)partName)) {
            return get()->parts.data[i];
        }
    }
    return get()->parts.data[0];
}
}
