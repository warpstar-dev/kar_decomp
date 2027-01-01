/* RTTI records, class names, base lists and virtual tables of the classes this file is the first to use. */

/* Course 5's policy BG5000 (river / sea / waterfall), from BG5000_GetInfo to its dtor */
#include "types.h"
#include "game/a2d_bginfo.h"
#include "dolphin/os/OSError.h"
#include "game/kar_cpp.h"
#include "game/a2d_effect.h"
#include "game/fl_jobj.h"
#include "game/a2d_base.h"
#include "game/a2d_effector_inl.h"
#include "game/heap.h"
#include "game/a2d_effector.h"
#include "game/kar_vec.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/debug.h"
#include "game/a2d_refract.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "dolphin/mtxtypes.h"
#include "msl/runtime.h"
#include "dolphin/os/OSFastCast.h"
#include "sysdolphin/baselib/random.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_unit.h"
#include "game/a2d_kirby.h"
#include "game/a2d_cpuobstaclehandle.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_bg5000.h"
#include "msl/trig_inline.h"

/* The ObjCollect<> / Singleton<Course> RTTI type names, the two BG5000Info tuning blocks (BG5000_InfoNormal /
 * BG5000_InfoIntense), the CourseFactory RTTI names, BG5000_PrintInfo's dump strings, the joint / ground-part names and
 * the assert file name. */
/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
extern "C" {
BG5000Info BG5000_InfoNormal = {20.0f, 13.0f, 4.0f, 20.0f, 20.0f, 20.0f, 100.0f, 100.0f, 120.0f, 0.5f, 1.0f, 10.0f, 120.0f, 10.0f, 10.0f, 10.0f, 3.0f, 35.0f, 12.0f};
BG5000Info BG5000_InfoIntense = {48.0f, 28.0f, 10.0f, 50.0f, 50.0f, 50.0f, 150.0f, 160.0f, 200.0f, 0.5f, 1.0f, 10.0f, 30.0f, 10.0f, 20.0f, 40.0f, 4.2f, 45.0f, 15.0f};
}

/* the RTTI records (defined with BG5000_PrintInfo below) */
extern "C" {
void* BG5000_instance;    /* the BG5000 (set by its ctor, cleared by its dtor) */
f32 BG5000_sin(f32 x);
Vec BG5000_River_GetFlowVel(void* self, s32 kind, u8 flag);
}

inline CourseFactory* GetCourseFactory() { return dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance); }

/* the course info: BG5000_InfoNormal in course mode 1, else BG5000_InfoIntense */
static inline BG5000Info* getParam(void)
{
    CourseFactory* d = GetCourseFactory();
    BG5000Info* p = &BG5000_InfoIntense;
    if (d->yakumono == 1) {
        p = &BG5000_InfoNormal;
    }
    return p;
}

inline BG5000_Takitubo::~BG5000_Takitubo() {}

extern "C" {
BG5000Info* BG5000_GetInfo(void)
{
    CourseFactory* o = GetCourseFactory();
    return (o->yakumono == 1) ? &BG5000_InfoNormal : &BG5000_InfoIntense;
}
}

extern "C" {
BG5000Info* BG5000_GetInfoByIndex(u32 i)
{
    return i == 0 ? &BG5000_InfoNormal : &BG5000_InfoIntense;
}
}

/* The Singleton<Course> / Course RTTI records that BG5000::BG5000's dynamic cast reads, then the two that the other
 * BG5000 functions cast with. */
extern "C" {

void BG5000_PrintInfo(BG5000Info* info)
{
    f32 fv;

    OSReport("/// BG5000情報\n");
    OSReport("static BG5000Info   infoDesc = {\n");
    fv = info->riverDragFast;
    OSReport("    ");
    OSReport("/// %s\n", "通常時の川の流れ抵抗(速)[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->riverDragMid;
    OSReport("    ");
    OSReport("/// %s\n", "通常時の川の流れ抵抗(中)[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->riverDragSlow;
    OSReport("    ");
    OSReport("/// %s\n", "通常時の川の流れ抵抗(遅)[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->riverPushDragFast;
    OSReport("    ");
    OSReport("/// %s\n", "プッシュ時の川の流れ抵抗(速)[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->riverPushDragMid;
    OSReport("    ");
    OSReport("/// %s\n", "プッシュ時の川の流れ抵抗(中)[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->riverPushDragSlow;
    OSReport("    ");
    OSReport("/// %s\n", "プッシュ時の川の流れ抵抗(遅)[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->seaDragSmall;
    OSReport("    ");
    OSReport("/// %s\n", "海の流れ抵抗（小）[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->seaDragMid;
    OSReport("    ");
    OSReport("/// %s\n", "海の流れ抵抗（中）[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->seaDragLarge;
    OSReport("    ");
    OSReport("/// %s\n", "海の流れ抵抗（大）[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->seaAccelCoef;
    OSReport("    ");
    OSReport("/// %s\n", "海での加速係数");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->seaAnimRate;
    OSReport("    ");
    OSReport("/// %s\n", "海のアニメーション再生レート");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->seaCalmMinFrames;
    OSReport("    ");
    OSReport("/// %s\n", "海の凪状態最小フレーム数[f]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->seaCalmMaxFrames;
    OSReport("    ");
    OSReport("/// %s\n", "海の凪状態最大フレーム数[f]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->waveSmallFreq;
    OSReport("    ");
    OSReport("/// %s\n", "波（小）の発生頻度");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->waveMidFreq;
    OSReport("    ");
    OSReport("/// %s\n", "波（中）の発生頻度");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->waveLargeFreq;
    OSReport("    ");
    OSReport("/// %s\n", "波（大）の発生頻度");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->plungePoolRadius;
    OSReport("    ");
    OSReport("/// %s\n", "滝壷有効半径[m]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->plungePoolHoldTime;
    OSReport("    ");
    OSReport("/// %s\n", "滝壷巻き込まれ時間[f]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->plungePoolThrowTime;
    OSReport("    ");
    OSReport("/// %s\n", "滝壷飛ばされ時間[f]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    OSReport("};\n");
}
}

static inline FL_JObj* courseModel() { return dynamic_cast<Course*>(Singleton<Course>::instance)->model.ptr; }

BG5000::BG5000()
{
    BG5000_instance = this;
    whirlpoolL = kar::auto_ptr<BG5000_Takitubo>(new BG5000_Takitubo(IsYakumonoOn(), FL_JObj_FindJoint(courseModel(), "TAKITUBO_L"), FL_JObj_FindJoint(courseModel(), "TAKITUBOEXIT_L"),
        FL_JObj_FindJoint(courseModel(), "PTCL_TAKITUBO_L"), 0x2916, FL_JObj_FindJoint(courseModel(), "PTCL_TAKITUBO_LC"), 0x291c));
    whirlpoolR = kar::auto_ptr<BG5000_Takitubo>(new BG5000_Takitubo(IsYakumonoOn(), FL_JObj_FindJoint(courseModel(), "TAKITUBO_R"), FL_JObj_FindJoint(courseModel(), "TAKITUBOEXIT_R"),
        FL_JObj_FindJoint(courseModel(), "PTCL_TAKITUBO_R"), 0x2919, FL_JObj_FindJoint(courseModel(), "PTCL_TAKITUBO_RC"), 0x291f));
    sea = kar::auto_ptr<Sea>(new Sea(IsYakumonoOn(), FL_JObj_FindJoint(courseModel(), "SEA_ANIMACTION"), FL_JObj_FindJoint(courseModel(), "SEA_ANIMLOOP")));
    river = kar::auto_ptr<River>(new River(IsYakumonoOn()));
    Reset();
}

/* BG5000 slot 9 (__vt__6BG5000): resets its sea to wave state 0 at the course info's seaAnimRate */
void BG5000::Reset()
{
    BG5000_Sea* w = sea.ptr;
    w->state = 0;
    w->calmFrames = 0;
    w->drag = 0.0f;
    w->rate = getParam()->seaAnimRate;
    FL_JObj_SetAllAObjLoopRangeByFlags(w->texjobj_, 0xffff, 0.0f, 1023.0f);
    FL_JObj_SetAllAObjFrameByFlags(w->texjobj_, 0xffff, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(w->texjobj_, 0xffff, 1.0f);
    FL_JObj_SetAllAObjRateByFlags(w->jobj_, 0xffff, w->rate);
    FL_JObj_SetAllAObjRateByFlags(w->texjobj_, 0x20, w->rate);
}

void BG5000::Update()
{
    BG5000_Takitubo_Update(whirlpoolL.ptr);
    BG5000_Takitubo_Update(whirlpoolR.ptr);
    BG5000_Sea_Update(sea.ptr);
}

void BG5000::Draw()
{
}

void BG5000::OnWallHit(WallQuery* q)
{
}

/* BG5000 slot 7: the Sea's and the River's rider push on the ground-query result */
void BG5000::OnGroundHit(GroundQuery* a)
{
    BG5000_Sea_OnGroundHit(sea.ptr, a);
    BG5000_River_OnGroundHit(river.ptr, a);
}

/* BG5000 slot 8: likewise on a segment query (its push) */
void BG5000::OnSegmentHit(SegmentQuery* a)
{
    BG5000_Sea_OnSegmentHit(sea.ptr, a);
    BG5000_River_OnSegmentHit(river.ptr, a);
}

/* the BG5000_Takitubo ctor; its assert strings are plain literals pooled with the .data above */

inline Vec& operator+=(Vec& a, const Vec& b) { PSVECAdd(&a, &b, &a); return a; }

inline Vec operator+(Vec a, const Vec& b)
{
    a += b;
    return a;
}

BG5000_Takitubo::BG5000_Takitubo(u8 arg1, HSD_JObj* arg2, HSD_JObj* arg3, HSD_JObj* arg4, s32 arg5, HSD_JObj* arg6, s32 arg7)
    : jobj_(arg2), exitjobj_(arg3), ptcljobjU_(arg4), ptcljobjD_(arg6)
{
    f32 f28;

    f28 = getParam()->plungePoolRadius;

    if (jobj_ == NULL) {
        __assert("a2d_bg5000.cpp", 0xEF, "jobj_");
    }
    if (exitjobj_ == NULL) {
        __assert("a2d_bg5000.cpp", 0xF0, "exitjobj_");
    }
    if (ptcljobjU_ == NULL) {
        __assert("a2d_bg5000.cpp", 0xF1, "ptcljobjU_");
    }
    if (ptcljobjD_ == NULL) {
        __assert("a2d_bg5000.cpp", 0xF2, "ptcljobjD_");
    }

    setUp = arg1;
    effect0Id = arg5;
    effect1Id = arg7;

    if (setUp != 0) {
        HSD_JObjSetupMatrix(arg2);
        HSD_JObjSetupMatrix(arg3);
        {
            Vec v(arg2->mtx[0][3], arg2->mtx[1][3], arg2->mtx[2][3]);
            Vec p2(exitjobj_->mtx[0][3], exitjobj_->mtx[1][3], exitjobj_->mtx[2][3]);

            whirlpool.armed = 1;
            whirlpool.SetEnds(v, v + Vec(0.0f, 3.0f, 0.0f));
            whirlpool.mid = v;
            whirlpool.endPos = p2;
            whirlpool.SetRadii(f28, f28);
            whirlpool.holdTime = (u32)getParam()->plungePoolHoldTime;
            whirlpool.throwTime = (u32)getParam()->plungePoolThrowTime;
            CpuObstacleHandle_SetPos(&cpuObstacle.item, 1, &v, 6.0f);
        }
    }
}

/* BG5000_Takitubo_Update: a BG5000 whirlpool's (BG5000_Takitubo) per-frame step: re-sets its two effects at their joints' world
 * positions, and while it is set up copies the course info's plunge-pool times into its effector. */

/* set(id, 3 = at a fixed position): the position is passed by value and set() gets its copy's address */
static inline void setAt(EffectHandle* e, s32 id, Vec3 pos)
{
    EffectHandle_Set(e, id, 3, 0, &pos, 0);
}

extern "C" void BG5000_Takitubo_Update(BG5000_Takitubo* self)
{
    if (self->effect0.id != 0x7531) {
        Vec3 v;
        s32 a;
        HSD_JObjSetupMatrix(self->ptcljobjU_);
        v.x = self->ptcljobjU_->mtx[0][3];
        v.y = self->ptcljobjU_->mtx[1][3];
        v.z = self->ptcljobjU_->mtx[2][3];
        a = self->effect0Id;
        EffectHandle_Kill(&self->effect0, 0);
        setAt(&self->effect0, a, v);
    }
    if (self->effect1.id != 0x7531) {
        Vec3 v;
        s32 a;
        HSD_JObjSetupMatrix(self->ptcljobjD_);
        v.x = self->ptcljobjD_->mtx[0][3];
        v.y = self->ptcljobjD_->mtx[1][3];
        v.z = self->ptcljobjD_->mtx[2][3];
        a = self->effect1Id;
        EffectHandle_Kill(&self->effect1, 0);
        setAt(&self->effect1, a, v);
    }
    if (self->setUp != 0) {
        self->whirlpool.holdTime = __cvt_fp2unsigned(getParam()->plungePoolHoldTime);
        self->whirlpool.throwTime = __cvt_fp2unsigned(getParam()->plungePoolThrowTime);
    }
}

BG5000::Sea::Sea(u8 yakumonoOn, HSD_JObj* model, HSD_JObj* texture) : jobj_(model), texjobj_(texture)
{
    if (jobj_ == NULL) {
        __assert("a2d_bg5000.cpp", 0x15d, "jobj_");
    }
    if (texjobj_ == NULL) {
        __assert("a2d_bg5000.cpp", 0x15e, "texjobj_");
    }
    this->yakumonoOn = yakumonoOn;
    state = 0;
    calmFrames = 0;
    drag = 0.0f;
    rate = getParam()->seaAnimRate;
    FL_JObj_SetAllAObjLoopRangeByFlags(texjobj_, 0xffff, 0.0f, 1023.0f);
    FL_JObj_SetAllAObjFrameByFlags(texjobj_, 0xffff, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(texjobj_, 0xffff, 1.0f);
    FL_JObj_SetAllAObjRateByFlags(jobj_, 0xffff, rate);
    FL_JObj_SetAllAObjRateByFlags(texjobj_, 0x20, rate);
}

extern "C" {

/* the calm phase: a random calmFrames between seaCalmMin/MaxFrames, then the calm animation range */
void BG5000_Sea_StartCalm(BG5000_Sea* w)
{
    s32 a = __OSf32tou16(getParam()->seaCalmMaxFrames);
    s32 b = __OSf32tou16(getParam()->seaCalmMinFrames);
    u16 frames = FL_RandSpread((a + b) >> 1, a - b, 2);
    w->calmFrames = frames;
    if (w->calmFrames != 0 || !w->yakumonoOn) {
        w->state = 1;
        w->drag = 0.0f;
        w->loopStart = 0.0f;
        w->loopEnd = 255.0f;
        FL_JObj_SetAllAObjLoopRangeByFlags(w->jobj_, 0xffff, w->loopStart, w->loopEnd);
        FL_JObj_SetAllAObjFrameByFlags(w->jobj_, 0xffff, w->loopStart);
        FL_JObj_SetAllAObjLoopRangeByFlags(w->texjobj_, 0x20, w->loopStart, w->loopEnd);
        FL_JObj_SetAllAObjFrameByFlags(w->texjobj_, 0x20, w->loopStart);
    } else {
        BG5000_Sea_StartWave(w);
    }
}
}

/* The sea state of BG5000 (river / sea / waterfall course): BG5000_Sea_StartWave, BG5000_Sea_UpdateDrag, BG5000_sin,
 * BG5000_Sea_Update. */

static inline BG5000Info* bgInfo(void)
{
    CourseFactory* q = GetCourseFactory();
    return q->yakumono == 1 ? &BG5000_InfoNormal : &BG5000_InfoIntense;
}

/* picks the next wave size by the three frequencies and starts its animation range */
extern "C" void BG5000_Sea_StartWave(BG5000_Sea* w)
{
    BG5000Info* t1;
    BG5000Info* t2;
    f32 v;
    s32 st;

    t1 = bgInfo();
    t2 = bgInfo();
    v = t1->waveLargeFreq + (t2->waveSmallFreq + bgInfo()->waveMidFreq);
    v *= HSD_Randf();
    if (v < bgInfo()->waveSmallFreq) {
        st = 2;
    } else {
        t2 = bgInfo();
        if (v < t2->waveSmallFreq + bgInfo()->waveMidFreq) {
            st = 3;
        } else {
            st = 4;
        }
    }
    w->state = st;
    switch (w->state) {
    case 2:
        w->loopStart = 256.0f;
        w->loopEnd = 511.0f;
        break;
    case 3:
        w->loopStart = 512.0f;
        w->loopEnd = 767.0f;
        break;
    case 4:
        w->loopStart = 768.0f;
        w->loopEnd = 1023.0f;
        break;
    default:
        __assert("a2d_bg5000.cpp", 0x18F, "0");
        break;
    }
    FL_JObj_SetAllAObjLoopRangeByFlags(w->jobj_, 0xFFFF, w->loopStart, w->loopEnd);
    FL_JObj_SetAllAObjFrameByFlags(w->jobj_, 0xFFFF, w->loopStart);
    FL_JObj_SetAllAObjLoopRangeByFlags(w->texjobj_, 0x20, w->loopStart, w->loopEnd);
    FL_JObj_SetAllAObjFrameByFlags(w->texjobj_, 0x20, w->loopStart);
}

extern "C" void BG5000_Sea_UpdateDrag(BG5000_Sea* self, f32 scale)
{
    f32 r;
    f32 t = FL_JObj_GetMaxAObjFrame(self->jobj_);
    r = BG5000_sin(3.1415927f *
        ((t - 0.5f * (self->loopStart + self->loopEnd)) / (self->loopEnd - self->loopStart)));
    self->drag = r * scale;
    if (t >= self->loopEnd - 1.0f) {
        BG5000_Sea_StartCalm(self);
    }
}

extern "C" {

f32 BG5000_sin(f32 x)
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

static inline bool seaAnimEnded(BG5000_Sea* w)
{
    f32 end = w->loopEnd;
    if (FL_JObj_GetMaxAObjFrame(w->jobj_) >= end - 1.0f) {
        return true;
    }
    return false;
}

extern "C" void BG5000_Sea_Update(BG5000_Sea* w)
{
    if (w->rate != bgInfo()->seaAnimRate) {
        w->rate = bgInfo()->seaAnimRate;
        FL_JObj_SetAllAObjRateByFlags(w->jobj_, 0xFFFF, w->rate);
        FL_JObj_SetAllAObjRateByFlags(w->texjobj_, 0x20, w->rate);
    }
    switch (w->state) {
    case 0:
        BG5000_Sea_StartCalm(w);
        break;
    case 1:
        if (w->calmFrames != 0) {
            w->calmFrames--;
        } else if (seaAnimEnded(w)) {
            if (w->yakumonoOn) {
                BG5000_Sea_StartWave(w);
            } else {
                BG5000_Sea_StartCalm(w);
            }
        }
        break;
    case 2:
        BG5000_Sea_UpdateDrag(w, bgInfo()->seaDragSmall);
        break;
    case 3:
        BG5000_Sea_UpdateDrag(w, bgInfo()->seaDragMid);
        break;
    case 4:
        BG5000_Sea_UpdateDrag(w, bgInfo()->seaDragLarge);
        break;
    }
}

/* the slot 7 / 8 arguments: the Course's GroundQuery (GroundQuery_ApplyCourse) / SegmentQuery (its ctor), game/a2d_base.h */

/* km/h -> metres per frame */
inline f32 mPerFrame(f32 kmPerHour) { f32 p = unitKmPerHour(); return kmPerHour * p / unitMPerFrame(); }
/* the name in front of a joint's data, "" when it has none */
static inline char* nameOf(char** p)
{
    char* n = p[-1];
    if (n != NULL) {
        return n;
    }
    return "";
}

/* the Sea's current wave drag (the push of BG5000_Sea_OnGroundHit / BG5000_Sea_OnSegmentHit) */
static inline Vec getDrag(BG5000_Sea* sea)
{
    f32 mag = mPerFrame(sea->drag);
    Vec v(0.0f, 0.0f, 1.0f);
    PSVECScale(&v, &v, mag);
    return v;
}

/* BG5000 slot 7 (OnGroundHit__6BG5000FP11GroundQuery) on its Sea: push a Kirby that is not pushing (IsPushing) and
 * stands on "GROUND_SEA1*" by the wave drag. q is the GroundQuery of GroundQuery_ApplyCourse (the hit part's name, the
 * Kirby). */
extern "C" void BG5000_Sea_OnGroundHit(BG5000_Sea* sea, GroundQuery* q) {
    char* name = nameOf(q->part->ref->src);
    if (FL_GlobMatch("GROUND_SEA1*", name)) {
        KirbyHandle* kif = q->kirby;
        if (kif != 0 && kif->IsPushing() == 0) {
            kif->SetCarryVel(getDrag(sea));
        }
    }
}

/* BG5000 slot 8 (OnSegmentHit__6BG5000FP12SegmentQuery) on its Sea (BG5000::sea): on a "GROUND_SEA1*" part, the segment
 * query x gets the wave drag as its push (BG5000_Sea_OnGroundHit is slot 7's) */
extern "C" void BG5000_Sea_OnSegmentHit(BG5000_Sea* sea, SegmentQuery* x)
{
    char* name = nameOf(x->part->ref->src);
    if (FL_GlobMatch("GROUND_SEA1*", name)) {
        x->push = getDrag(sea);
    }
}

void BG5000::Sea::slot1()
{
}

inline void* GetName(GroundQuery* obj)
{
    char* name = obj->part->ref->src[-1];
    if (name != NULL) {
        return name;
    }
    return "";
}

inline u8 Check(GroundQuery* obj, void* str)
{
    void* name = GetName(obj);
    return FL_GlobMatch((char*)str, (char*)name);
}

/* the River push for a part kind, copied before SetCarryVel gets it */
inline Vec calc(BG5000_River* o, s32 w, u8 f) { return Vec(BG5000_River_GetFlowVel(o, w, f)); }

/* BG5000 slot 7 on its River: drag a Kirby on one of the six "GROUND_NAGARE_*" parts downstream (BG5000_River_GetFlowVel) */
extern "C" void BG5000_River_OnGroundHit(BG5000_River* river, GroundQuery* q)
{
    KirbyHandle* kif;
    s32 which;
    if (river->yakumonoOn != 0 && q->height < 0.05f) {
        kif = q->kirby;
        if (kif != NULL) {
            which = 0;
            if (Check(q, "GROUND_NAGARE_LA*") != 0) which = 6;
            if (Check(q, "GROUND_NAGARE_LB*") != 0) which = 5;
            if (Check(q, "GROUND_NAGARE_LC*") != 0) which = 4;
            if (Check(q, "GROUND_NAGARE_RA*") != 0) which = 3;
            if (Check(q, "GROUND_NAGARE_RB*") != 0) which = 2;
            if (Check(q, "GROUND_NAGARE_RC*") != 0) which = 1;
            if (which != 0) {
                kif->SetCarryVel(calc(river, which, kif->IsPushing()));
            }
        }
    }
}

extern "C" {

static inline char* nm(SegmentQuery* x)
{
    char* n = x->part->ref->src[-1];
    if (n) {
        return n;
    }
    return "";
}

/* BG5000 slot 8 (OnSegmentHit__6BG5000FP12SegmentQuery) on its River: the slot-7 part match (BG5000_River_OnGroundHit) on the six "GROUND_NAGARE_*" parts */
void BG5000_River_OnSegmentHit(BG5000_River* bg, SegmentQuery* x)
{
    if (bg->yakumonoOn != 0) {
        s32 r = 0;
        char* n;
        n = nm(x);
        if (FL_GlobMatch("GROUND_NAGARE_LA*", (char*)n)) r = 6;
        n = nm(x);
        if (FL_GlobMatch("GROUND_NAGARE_LB*", (char*)n)) r = 5;
        n = nm(x);
        if (FL_GlobMatch("GROUND_NAGARE_LC*", (char*)n)) r = 4;
        n = nm(x);
        if (FL_GlobMatch("GROUND_NAGARE_RA*", (char*)n)) r = 3;
        n = nm(x);
        if (FL_GlobMatch("GROUND_NAGARE_RB*", (char*)n)) r = 2;
        n = nm(x);
        if (FL_GlobMatch("GROUND_NAGARE_RC*", (char*)n)) r = 1;
        if (r != 0) {
            Vec v = BG5000_River_GetFlowVel(bg, r, 0);
            { f32 y = v.y; f32 z = v.z; x->push.x = v.x; x->push.y = y; x->push.z = z; }
        }
    }
}
}

void BG5000::River::slot1()
{
}

inline Vec operator*(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }

extern "C" Vec BG5000_River_GetFlowVel(void* self, s32 kind, u8 flag) {
    f32 mag;
    f32 v = 0.0f;
    switch (kind) {
    case 3:
        if (flag) v = getParam()->riverPushDragFast; else v = getParam()->riverDragFast;
        break;
    case 2:
        if (flag) v = getParam()->riverPushDragMid; else v = getParam()->riverDragMid;
        break;
    case 1:
        if (flag) v = getParam()->riverPushDragSlow; else v = getParam()->riverDragSlow;
        break;
    case 4:
        if (flag) v = getParam()->riverPushDragFast; else v = getParam()->riverDragFast;
        break;
    case 5:
        if (flag) v = getParam()->riverPushDragMid; else v = getParam()->riverDragMid;
        break;
    case 6:
        if (flag) v = getParam()->riverPushDragSlow; else v = getParam()->riverDragSlow;
        break;
    }
    mag = unitKmPerHour();
    f32 den = unitMPerFrame();
    return Vec(0.0f, 0.0f, 1.0f) * ((v * mag) / den);
}

/* BG5000::~BG5000: BG5000's dtor (__vt__6BG5000 slot 0): its four auto_ptr members in reverse order (the two
 * whirlpools expand BG5000_Takitubo's inline dtor), then the Course::ControlPolicy level. */
BG5000::~BG5000() { BG5000_instance = 0; }
