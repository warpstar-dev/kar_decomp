/* a2d_bg4000.cpp: the volcano course's policy BG4000 (three craters with their vents, the volcanic bombs, the magma plates, the lava bombs). */
#include "types.h"
#include "msl/math_ppc.h"
#include "game/kar_vec.h"
#include "game/kar_cpp.h"
#include "game/heap.h"
#include "game/kar_vector.h"
#include "game/sfxid.h"
#include "game/objcollect.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_courseperform.h"
#include "game/a2d_effect.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_sound.h"
#include "game/a2d_audience.h"
#include "game/a2d_shadow.h"
#include "game/a2d_base.h"
#include "game/a2d_kirby.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_refract.h"
#include "game/a2d_jointpairs.h"
#include "game/a2d_sector.h"
#include "game/a2d_colorfade.h"
#include "game/a2d_postdraw.h"
#include "game/a2d_lavabomb.h"
#include "game/fl_jobj.h"
#include "game/vecinline.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSFastCast.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/random.h"
#include "msl/runtime.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_bg4000.h"
#include "game/a2d_maplists.h"
#include "game/a2d_stardustloops.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_rumbleinfo.h"
#include "game/a2d_sheettexmgr.h"
/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }
#include "game/a2d_windowlists.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"
extern "C" {
BG4000Info BG4000_InfoNormal = {200.0f, 4.0f, 2.0f, 4.0f, 40.0f, 40.0f, 35.0f, 200.0f, 22.0f, 43.0f, 173.0f, 216.0f, 20.0f, 80.0f, 540.0f, 320.0f, 285.0f, 120.0f, 1.4f, 7.0f, 3.0f, 35.0f, 350.0f, 100.0f, 1.8f, 5.0f, 3.0f, 400.0f, 28.0f, 30.0f, 4.0f, 1.0f, 15.0f};
BG4000Info BG4000_InfoIntense = {150.0f, 3.0f, 2.0f, 5.0f, 50.0f, 40.0f, 45.0f, 200.0f, 22.0f, 43.0f, 173.0f, 216.0f, 50.0f, 50.0f, 540.0f, 320.0f, 385.0f, 120.0f, 2.4f, 9.0f, 3.0f, 35.0f, 350.0f, 100.0f, 1.8f, 5.0f, 3.0f, 420.0f, 35.0f, 20.0f, 4.0f, 2.0f, 25.0f};
BG4000* BG4000_instance;         /* set by the ctor, cleared by the dtor */
}

inline Course* course() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
inline FL_JObj* courseModel() { return course()->model.ptr; }
inline CourseFactory* courseFactory() { return dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance); }

extern "C" BG4000Info* BG4000_GetInfo(void)
{
    CourseFactory* o = courseFactory();
    return (o->yakumono == 1) ? &BG4000_InfoNormal : &BG4000_InfoIntense;
}

extern "C" BG4000Info* BG4000_GetInfoByIndex(u32 i)
{
    return i == 0 ? &BG4000_InfoNormal : &BG4000_InfoIntense;
}

/* prints an info table as the initializer it was typed from */
static inline void PRINTF(char* name, f32 v)
{
    OSReport("    ");
    OSReport("/// %s\n", name);
    OSReport("    ");
    OSReport("%ff,\n", v);
}

extern "C" void BG4000_PrintInfo(BG4000Info* info)
{
    OSReport("/// BG4000情報\n");
    OSReport("static BG4000Info   infoDesc = {\n");
    PRINTF("次の小噴火までの待ち時間[f]", info->smallEruptWait);
    PRINTF("大噴火までの小噴火回数", info->smallEruptsPerBig);
    PRINTF("大噴火時の火山弾発生最小数", info->bigEruptBombMin);
    PRINTF("大噴火時の火山弾発生最大数", info->bigEruptBombMax);
    PRINTF("大噴火の連動噴火確率[%]", info->bigEruptChainRate);
    PRINTF("小噴火揺れの確率[%]", info->smallEruptShakeRate);
    PRINTF("小噴火で火山弾が出現する確率[%]", info->smallEruptBombRate);
    PRINTF("火山弾が消滅するまでのヒット数", info->bombHitsToVanish);
    PRINTF("火山弾の初速(x,z)最低スピード[km/h]", info->bombMinSpeedXZ);
    PRINTF("火山弾の初速(x,z)最高スピード[km/h]", info->bombMaxSpeedXZ);
    PRINTF("火山弾の初速ｙ最低スピード[km/h]", info->bombMinSpeedY);
    PRINTF("火山弾の初速ｙ最高スピード[km/h]", info->bombMaxSpeedY);
    PRINTF("炎／水蒸気の発生確率係数[%]", info->ventRateCoef);
    PRINTF("炎に対する水蒸気の発生確率[%]", info->steamVsFlameRate);
    PRINTF("水蒸気の発生最大時間[f]", info->steamMaxTime);
    PRINTF("水蒸気の発生最小時間[f]", info->steamMinTime);
    PRINTF("水蒸気の強さ（横）", info->steamPowerH);
    PRINTF("水蒸気の強さ（縦）", info->steamPowerV);
    PRINTF("水蒸気の当り半径[m]", info->steamHitRadius);
    PRINTF("水蒸気の当り高さ（横）[m]", info->steamHitHeightH);
    PRINTF("水蒸気の当り高さ（縦）[m]", info->steamHitHeightV);
    PRINTF("ショートカットの速度[f]", info->shortcutSpeed);
    PRINTF("炎の発生最大時間[f]", info->flameMaxTime);
    PRINTF("炎の発生最小時間[f]", info->flameMinTime);
    PRINTF("炎の当り半径[m]", info->flameHitRadius);
    PRINTF("炎の当り高さ（横）[m]", info->flameHitHeightH);
    PRINTF("炎の当り高さ（縦）[m]", info->flameHitHeightV);
    PRINTF("炎によるやられ上昇速度[km/h]", info->flameHitRiseSpeed);
    PRINTF("炎によるやられ硬直時間[f]", info->flameHitStun);
    PRINTF("炎によるやられ無敵時間[f]", info->flameHitInvincible);
    PRINTF("大噴火時の溶岩弾発生最大数", info->bigEruptLavaMax);
    PRINTF("大噴火時の溶岩弾発生最小数", info->bigEruptLavaMin);
    PRINTF("通常時の溶岩弾発生確率[%]", info->lavaRate);
    OSReport("};\n");
}

/* BG4000_GetInfo, inline */
inline BG4000Info* tbl()
{
    if (courseFactory()->yakumono == 1) {
        return &BG4000_InfoNormal;
    }
    return &BG4000_InfoIntense;
}

template <class T> inline T* first(Vector<T>& v) { return v.data; }
template <class T> inline T* last(Vector<T>& v) { return v.data + v.size; }

BG4000::BG4000()
    : magmaPlates(IsYakumonoOn(), courseModel(), 6), lavaBombs(IsYakumonoOn(), courseModel()), bigEruptions(0), bombsMade(0)
{
    BG4000_instance = this;
    craters.reserve(3);
    craters.push_back(new Lbl8033C7D8(courseModel(), "WALL_SW_MAGMA_A*", (JObj*)FL_JObj_FindJoint(courseModel(), "PTCL_MAGMA_A*"), FL_JObj_FindJoint(courseModel(), "FLASH_A*"), 0));
    craters.push_back(new Lbl8033C7D8(courseModel(), "WALL_SW_MAGMA_B*", (JObj*)FL_JObj_FindJoint(courseModel(), "PTCL_MAGMA_B*"), FL_JObj_FindJoint(courseModel(), "FLASH_B*"), 1));
    craters.push_back(new Lbl8033C7D8(courseModel(), "WALL_SW_MAGMA_C*", (JObj*)FL_JObj_FindJoint(courseModel(), "PTCL_MAGMA_C*"), FL_JObj_FindJoint(courseModel(), "FLASH_C*"), 2));
    bombDesc = Course_ControlPolicy_FindPart(this, "KAZANDAN*")->desc;
    mapEffectJObj_ = FL_JObj_FindJoint(courseModel(), "*PTCL_HINOKO*");
    if (!mapEffectJObj_) __assert("a2d_bg4000.cpp", 0x108, "mapEffectJObj_");
    Reset();
}

void BG4000::Reset()
{
    magmaPlates.Reset();
    lavaBombs.Reset();
    kar::for_each(craters.data, craters.data + craters.size, kar::mem_fun(&Lbl8033C7D8::Reset));
    bombs.clear();
}

static inline void effSet(EffectHandle* e, s32 id, s32 mode, void* j) { EffectHandle_Set(e, id, mode, j, 0, 0); }
static inline void effSetAt(EffectHandle* e, s32 id, s32 mode, void* j, Vec3 p) { EffectHandle_Set(e, id, mode, j, &p, 0); }
static inline void effRestart(EffectHandle* h, s32 id, s32 mode, void* j) { EffectHandle* e = h; EffectHandle_Kill(e, 0); effSet(e, id, mode, j); }
static inline void effRestartAt(EffectHandle* h, s32 id, s32 mode, void* j, Vec3 p) { EffectHandle* e = h; EffectHandle_Kill(e, 0); effSetAt(e, id, mode, j, p); }
static inline void effReset(EffectHandle* e, s32 id, s32 mode, void* j) { EffectHandle_Kill(e, 0); effSet(e, id, mode, j); }

static inline void setTranslate(HSD_JObj* jobj, const Vec3* t)
{
    if (!jobj) __assert("jobj.h", 0x3a9, "jobj");
    if (!t) __assert("jobj.h", 0x3aa, "translate");
    jobj->translate = *t;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        if (jobj != 0) {
            u8 dirty;
            if (jobj == 0) __assert("jobj.h", 0x25d, "jobj");
            dirty = 0;
            if (!(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY)) dirty = 1;
            if (!dirty) HSD_JObjSetMtxDirtySub(jobj);
        }
    }
}

inline f32 gravity() { return (course(), CoursePerform_GetDesc())->gravity; }

void BG4000::Update()
{
    magmaPlates.Update();
    lavaBombs.Update();
    kar::for_each(first(craters), last(craters), kar::mem_fun(&Lbl8033C7D8::Update));
    BombList::iterator it = bombs.begin();
    BombList::iterator end = bombs.end();
    for (; it != end; ++it) {
        BombList::node* n = it.get();
        if (n->data_.state == 0) {
            effRestart(&n->data_.effect1, 0x28ac, 1, FL_JObj_FindJoint(&n->data_.model, 0));
            n->data_.state = 1;
        } else if (n->data_.state == 1) {
            if (n->data_.velocity.y < 0.0f) {
                n->data_.active = 1;
                if (n->data_.GetCenter().y > 5.0f) {
                    SoundHandle_Play(&n->data_.sound, SFX_a2d_map_volcano_hirai, (Vec3*)&n->data_.GetCenter());
                }
                n->data_.state = 2;
            }
        } else if (n->data_.state == 2) {
            Vec3 up;
            Vec3 v;
            f32 m;
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            v = n->data_.velocity;
            m = sqrtf(n->data_.velocity.x * n->data_.velocity.x + n->data_.velocity.z * n->data_.velocity.z);
            if (n->data_.landed != 0 && m < 0.01f) {
                n->data_.velocity.z = 0.0f;
                n->data_.velocity.x = 0.0f;
            }
            if (!(PSVECMag(&v) <= 0.0f)) {
                PSVECNormalize(&v, &v);
                FL_JObj_Roll(FL_JObj_FindJoint(&n->data_.model, 0), &up, &v, m);
            }
            if (n->data_.hits == 1) {
                n->data_.active = 0;
                HSD_JObjSetFlags(FL_JObj_FindJoint(&n->data_.model, 0), 0x10);
                n->data_.shadow.visible = 0;
                effRestartAt(&n->data_.effect0, 0x28af, 3, 0, n->data_.GetCenter());
                n->data_.hits = 0x78;
                n->data_.velocity.x = 0.0f;
                n->data_.velocity.y = 0.0f;
                n->data_.velocity.z = 0.0f;
                n->data_.state = 3;
            }
        } else {
            if (n->data_.hits > 0) {
                n->data_.hits--;
            }
        }
        if (PSVECMag(&n->data_.velocity) < 0.05f) {
            EffectHandle_Stop(&n->data_.effect1, 0);
        }
        n->data_.velocity.y -= 2.0f * (gravity() / 3600.0f);
        if (n->data_.GetCenter().y < -10.0f) {
            n->data_.hits = 0;
        }
        setTranslate(FL_JObj_FindJoint(&n->data_.model, 0), &n->data_.GetCenter());
        n->data_.model.anim();
        const Vec3& c = n->data_.GetCenter();
        n->data_.shadow.pos.x = c.x;
        n->data_.shadow.pos.y = c.y;
        n->data_.shadow.pos.z = c.z;
        n->data_.shadow.scale = 2.0f;
    }
    bombs.remove_if(kar::mem_fun_ref(&BG4000::Bomb::IsDead));
    if (effect.gen == 0) {
        effReset(&effect, 0x28ce, 1, mapEffectJObj_);
    }
}

/* the bomb list's remove_if predicate (Update): no hits are left */
bool BG4000::Bomb::IsDead() { return hits <= 0; }

void BG4000::Draw()
{
    magmaPlates.Draw();
    lavaBombs.Draw();
    kar::for_each(bombs.begin(), bombs.end(), kar::mem_fun_ref(&BG4000::Bomb::Draw));
}

void BG4000::Bomb::Draw() { model.disp(); }

void BG4000::OnWallHit(WallQuery* q)
{
    for (u32 i = 0; i < craters.size; i++) {
        craters.data[i]->OnWallHit(q);
    }
}

/* the magma plates' (empty) and the lava bombs' handlers */
void BG4000::OnGroundHit(GroundQuery* q)
{
    if (q->height < 1.0f) {
        magmaPlates.OnGroundHit();
        lavaBombs.OnGroundHit(q);
    }
}

inline f32 mPerFrame(f32 kmPerHour) { f32 p = unitKmPerHour(); return kmPerHour * p / unitMPerFrame(); }
inline f32 randSign() { return HSD_Randf() > 0.5f ? 1.0f : -1.0f; }

inline SimpleShadowMgr::Shadow::~Shadow() {}

BG4000::Bomb::Bomb(void* desc, const Vec& pos)
    : CollSphere(4), model(desc), hits((s32)tbl()->bombHitsToVanish), state(0), landed(0)
{
    f32 lo, hi, r0, d, lo2;
    FL_JObj_AddAnimByIndex(&model, 0, 1);
    HSD_ForeachAnim(model.jobj, 6, 0xFFFF, (void*)HSD_AObjSetRate, 1, 0.0);
    HSD_ForeachAnim(model.jobj, 6, 0xFFFF, (void*)HSD_AObjSetCurrentFrame, 1, 0.0);
    SetCenter(pos);
    SetRadius(0.5f);
    active = 0;
    lo = mPerFrame(tbl()->bombMinSpeedXZ);
    hi = mPerFrame(tbl()->bombMaxSpeedXZ);
    r0 = (HSD_Randf() * (hi - lo) + lo) * randSign();
    d = (HSD_Randf() * (hi - lo) + lo) * randSign();
    lo2 = mPerFrame(tbl()->bombMinSpeedY);
    {
        f32 y = (mPerFrame(tbl()->bombMinSpeedY) - lo2) * HSD_Randf() + lo2;
        velocity.x = r0;
        velocity.y = y;
        velocity.z = d;
    }
    if (BG4000_instance->bombsMade < 0xff) BG4000_instance->bombsMade++;
}

/* set(id, 3 = at a fixed position): the position is passed by value and set() gets its copy's address */
static inline void setAt(EffectHandle* e, s32 id, Vec3 pos)
{
    EffectHandle_Set(e, id, 3, 0, &pos, 0);
}

/* the first hit plays the landing sound at the hit point; a falling bomb (state > 1) that hits moving down explodes (effect 0x28af)
 * and loses 50 hits (at least 1 is left) */
void BG4000::Bomb::OnCourseHit(SegmentQuery* q)
{
    if (hits > 1) {
        if (!landed) {
            landed = 1;
            landPos.x = q->pos.x;
            landPos.y = q->pos.y;
            landPos.z = q->pos.z;
            SoundHandle_Play(&sound, SFX_a2d_map_volcano_hit, (Vec3*)&landPos);
        }
        if (state > 1 && q->dir.y < (-0.05f)) {
            Vec3 v = GetCenter();
            EffectHandle_Kill(&effect0, 0);
            setAt(&effect0, 0x28af, v);
            hits -= 0x32;
            if (hits < 1) {
                hits = 1;
            }
        }
    }
}

/* one hit less, at least 1 left */
void BG4000::Bomb::OnSphereHit(CollSphere* o)
{
    if (hits > 1) {
        hits--;
        if (hits < 1) {
            hits = 1;
        }
    }
}

/* the texts of object.h's ref_INC assert: the list's insert, which copies the model, is compiled at the end */
char String__object_h__15[] = "object.h";
char String__HSD_OBJ_o__ref_count____HSD_OBJ_NOREF[] = "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF";

/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93) */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc)
{
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        HSD_ASSERTSTR(String__object_h__15, 93, j->object.ref_count != HSD_OBJ_NOREF, String__HSD_OBJ_o__ref_count____HSD_OBJ_NOREF);
    }
}

/* the copy starts with fresh effect and sound handles, a fresh shadow and no landing position */
inline BG4000::Bomb::Bomb(const Bomb& o) : CollSphere(o), model(o.model), hits(o.hits), state(o.state), landed(o.landed) {}

void Lbl8033C7D8::Item::Reset() { timer = 0; }

void Lbl8033C7D8::Item::Update()
{
    if (timer != 0) {
        timer--;
    }
}

/* the info table by name (the hit handler) */
static inline BG4000Info* info(void)
{
    return courseFactory()->yakumono == 1 ? &BG4000_InfoNormal : &BG4000_InfoIntense;
}

/* a hit whose other joint name matches a ready vent's pattern: the vent starts its cooldown (smallEruptWait), stores the hit point and
 * plays the steam (0x28C0: the hit is steep and fast) or flame (0x28C6) burst. Expanded in the crater's OnWallHit; the linker drops
 * this copy */
bool Lbl8033C7D8::Item::OnWallHit(WallQuery* h)
{
    if (timer == 0) {
        char* other = h->part->ref->src[-1] ? h->part->ref->src[-1] : "";
        if (FL_GlobMatch(pattern, other)) {
            timer = info()->smallEruptWait;
            {
                Vec vel = h->dir;
                Vec nrm = h->nrm;
                f32 a = unitKmPerHour();
                f32 b = unitMPerFrame();
                f32 lim = (50.0f * a) / b;
                f32 spd = PSVECMag(&vel);
                f32 dot;
                PSVECNormalize(&vel, &vel);
                dot = PSVECDotProduct(&nrm, &vel);
                static_cast<Vec3&>(hitPos) = h->pos;
                if ((f32)__fabs(dot) > 0.8f && spd > lim) {
                    HSD_JObj* j = jobj;
                    EffectHandle_Kill(&effect, 0);
                    EffectHandle_Set(&effect, 0x28C0, 1, j, (Vec3*)NULL, (Quaternion*)NULL);
                    SoundHandle_Play(&sound, SFX_a2d_map_volcano_m, &pos);
                } else {
                    HSD_JObj* j = jobj;
                    EffectHandle_Kill(&effect, 0);
                    EffectHandle_Set(&effect, 0x28C6, 1, j, (Vec3*)NULL, (Quaternion*)NULL);
                    SoundHandle_Play(&sound, SFX_a2d_map_volcano_s, &pos);
                }
            }
            return true;
        }
    }
    return false;
}

inline void getTrans(JObj* j, Vec3* p)
{
    if (!j) __assert("jobj.h", 0x3e4, "jobj");
    if (!p) __assert("jobj.h", 0x3e5, "translate");
    *p = j->translate;
}

/* the name in front of a joint desc */
inline char* jointName(HSD_Joint* p)
{
    char* s = ((char**)p)[-1];
    return s ? s : "";
}

/* a pair's joint name by the pair's index */
inline char* jointName(Lbl80313A84* l, u32 i) { return jointName(l->data[i].first); }

inline Lbl8033C7D8::Item::Item(HSD_JObj* j, char* pattern) : jobj(j), pattern(pattern) { getTrans((JObj*)jobj, &pos); timer = 0; }

inline PostDrawEffect::~PostDrawEffect() {}
inline EffectHeat::EffectHeat(JObj* j) : PostDrawEffect(5.4f, 5.4f)
{
    type = 3;
    joint = (HSD_JObj*)j;
    var_scroll = 0.0f;
    var_scrollStep = 0.01f;
    var_indOffset = -0.4f;
}

static inline void addItems(Lbl8033C7D8* self, Lbl8033C7D8::Pair* e, kar::auto_ptr<Lbl80313A84>& m, u32 i)
{
    for (; e->name; e += 1) {
        if (FL_GlobMatch(e->name, jointName(((Lbl80313A84::Pair*)((u8*)m->data + i * 8))->first))) {
            self->items.push_back(new Lbl8033C7D8::Item(*(HSD_JObj**)((u8*)m->data + i * 8 + 4), e->pattern));
        }
    }
}

Lbl8033C7D8::Lbl8033C7D8(FL_JObj* g, char* name, JObj* jobj, HSD_JObj* craterJoint, s32 flag)
    : index(flag), joint(jobj), jobj(craterJoint), name(name), heat(jobj)
{
    char* sel;
    u32 i;

    Pair tbl[21] = {
        { "*PTCL_MAGS_A0*", "WALL_SW_MAGMA_A0_*" },
        { "*PTCL_MAGS_A1*", "WALL_SW_MAGMA_A1_*" },
        { "*PTCL_MAGS_A2*", "WALL_SW_MAGMA_A2_*" },
        { "*PTCL_MAGS_A3*", "WALL_SW_MAGMA_A3_*" },
        { "*PTCL_MAGS_A4*", "WALL_SW_MAGMA_A4_*" },
        { "*PTCL_MAGS_A5*", "WALL_SW_MAGMA_A5_*" },
        { "*PTCL_MAGS_A6*", "WALL_SW_MAGMA_A6_*" },
        { "*PTCL_MAGS_B0*", "WALL_SW_MAGMA_B0_*" },
        { "*PTCL_MAGS_B1*", "WALL_SW_MAGMA_B1_*" },
        { "*PTCL_MAGS_B2*", "WALL_SW_MAGMA_B2_*" },
        { "*PTCL_MAGS_B3*", "WALL_SW_MAGMA_B3_*" },
        { "*PTCL_MAGS_B4*", "WALL_SW_MAGMA_B4_*" },
        { "*PTCL_MAGS_B5*", "WALL_SW_MAGMA_B5_*" },
        { "*PTCL_MAGS_C0*", "WALL_SW_MAGMA_C0_*" },
        { "*PTCL_MAGS_C1*", "WALL_SW_MAGMA_C1_*" },
        { "*PTCL_MAGS_C2*", "WALL_SW_MAGMA_C2_*" },
        { "*PTCL_MAGS_C3*", "WALL_SW_MAGMA_C3_*" },
        { "*PTCL_MAGS_C4*", "WALL_SW_MAGMA_C4_*" },
        { "*PTCL_MAGS_C5*", "WALL_SW_MAGMA_C5_*" },
        { "*PTCL_MAGS_C6*", "WALL_SW_MAGMA_C6_*" },
        { 0x0, 0x0 }
    };
    getTrans(joint, &soundPos);
    kar::auto_ptr<Lbl80313A84> m;
    {
        HeapGuard guard;
        m = kar::auto_ptr<Lbl80313A84>(new Lbl80313A84(jointDesc(g), FL_JObj_FindJoint(g, 0)));
    }
    if (FL_GlobMatch(this->name, "WALL_SW_MAGMA_A")) {
        sel = "*PTCL_MAGS_A*";
    } else if (FL_GlobMatch(this->name, "WALL_SW_MAGMA_B")) {
        sel = "*PTCL_MAGS_B*";
    } else if (FL_GlobMatch(this->name, "WALL_SW_MAGMA_C")) {
        sel = "*PTCL_MAGS_C*";
    }
    u32 cnt = 0;
    for (i = 0; i < m->size; i++) {
        if (FL_GlobMatch(sel, jointName(m.get(), i))) cnt++;
    }
    items.reserve(cnt);
    for (i = 0; i < m->size; i++) {
        if (FL_GlobMatch(sel, jointName(m.get(), i))) {
            addItems(this, tbl, m, i);
        }
    }
    Reset();
}

static inline void setAnim(Lbl8033C7D8* self, f32 animStart, f32 b)
{
    FL_JObj_SetAllAObjRateByFlags(self->jobj, 0xFFFF, 1.0f);
    FL_JObj_SetAllAObjLoopRangeByFlags(self->jobj, 0xFFFF, animStart, b);
    FL_JObj_SetAllAObjFrameByFlags(self->jobj, 0xFFFF, animStart);
    self->animStart = animStart;
    self->animWait = 7;
}

/* the crater anim's three loops (frames 9-16, 17-24, 25-32, back to 1-8): the next loop once animWait runs out. Expanded in
 * Update; the linker drops this copy */
void Lbl8033C7D8::StepAnim()
{
    if (animWait != 0 && --animWait == 0) {
        if (9.0f == animStart) {
            setAnim(this, 17.0f, 24.0f);
        } else if (17.0f == animStart) {
            setAnim(this, 25.0f, 32.0f);
        } else if (25.0f == animStart) {
            setAnim(this, 1.0f, 8.0f);
        }
    }
}

/* counters and the glow cleared, the crater joint's anims rewound, then every vent's reset */
void Lbl8033C7D8::Reset()
{
    eruptions = 0;
    chain = 0;
    wait = 0;
    glowTime = 0;
    heat.enabled = 0;
    FL_JObj_SetAllAObjRateByFlags(jobj, 0xffff, 1.0f);
    FL_JObj_SetAllAObjLoopRangeByFlags(jobj, 0xffff, 1.0f, 8.0f);
    FL_JObj_SetAllAObjFrameByFlags(jobj, 0xffff, 1.0f);
    animStart = 1.0f;
    animWait = 7;
    HSD_JObjClearFlagsAll(jobj, 0x10);
    kar::for_each(first(items), last(items), kar::mem_fun(&Lbl8033C7D8::Item::Reset));
}

/* the crater vector's size() (the chain roll's loop bound; read inline, it keeps the BG4000 pointer for the body) */
static inline u32 craterCount(BG4000* b) { return b->craters.size; }

/* the info table as Update takes it */
static inline BG4000Info* poolInfo()
{
    CourseFactory* f = courseFactory();
    BG4000Info* p = &BG4000_InfoIntense;
    if (f->yakumono == 1) {
        p = &BG4000_InfoNormal;
    }
    return p;
}
#define POOL_INFO(p) \
    BG4000Info* p; \
    { \
        CourseFactory* f_ = courseFactory(); \
        p = &BG4000_InfoIntense; \
        if (f_->yakumono == 1) { \
            p = &BG4000_InfoNormal; \
        } \
    }
static inline bool gaugeFull(Lbl8033C7D8* c)
{
    CourseFactory* f = courseFactory();
    f32 n = c->eruptions;
    BG4000Info* p = &BG4000_InfoIntense;
    if (f->yakumono == 1) {
        p = &BG4000_InfoNormal;
    }
    return n >= p->smallEruptsPerBig;
}

static inline Vec jointPos(HSD_JObj* j)
{
    const Vec& v = Vec(j->mtx[0][3], j->mtx[1][3], j->mtx[2][3]);
    return v;
}

/* the big-eruption wait and the glow fade (glowTime; the EffectHeat's enabled / var_indOffset) count down; once the wait is over, a
 * pending chain flag (set by another crater) or a full gauge (eruptions >= smallEruptsPerBig) starts a big eruption: rumble, a chain
 * roll that flags every crater (bigEruptChainRate), the eruption sound, the smoke effect, a quake, bigEruptBombMin..Max volcanic bombs
 * from random vents, a lava burst (bigEruptLavaMin..Max) and the flash; then the crater anim steps through its three loops, and every
 * vent runs its update */
void Lbl8033C7D8::Update()
{
    static ColorFadeCmd fade[9] = {
        { 2, { 0xFF, 0xFF, 0xFF, 0x64 }, 1 },
        { 1, { 0x01, 0x00, 0x00, 0x00 }, 0 },
        { 2, { 0x00, 0x00, 0x00, 0x00 }, 16 },
        { 1, { 0x10, 0x00, 0x00, 0x00 }, 0 },
        { 2, { 0xFF, 0xFF, 0xFF, 0x64 }, 1 },
        { 1, { 0x01, 0x00, 0x00, 0x00 }, 0 },
        { 2, { 0x00, 0x00, 0x00, 0x00 }, 8 },
        { 1, { 0x10, 0x00, 0x00, 0x00 }, 0 },
        { 4, { 0x00, 0x00, 0x00, 0x00 }, 0 },
    };    /* the eruption flash (ColorFadeObj::StartScript script) */
    if (wait != 0) {
        wait--;
    }
    if (glowTime != 0) {
        if (--glowTime == 0) {
            heat.enabled = 0;
        } else if (glowTime < 180) {
            f32 t = 0.0011111111f * (f32)glowTime;
            heat.var_indOffset = -0.5f + t;
        }
    }
    if (wait == 0) {
        if (chain != 0 || gaugeFull(this)) {
            wait = 180;
            if (chain == 0) {
                AudienceHandle_Play(&audience, 2, 2);
                if (poolInfo()->bigEruptChainRate > 100.0f * HSD_Randf()) {
                    u32 i;
                    for (i = 0; i < craterCount(BG4000_instance); i++) {
                        BG4000_instance->craters.data[i]->chain = 1;
                    }
                    SoundHandle_Play(&sound, SFX_a2d_map_volcano_ll, 0);
                } else {
                    SoundHandle_Play(&sound, SFX_a2d_map_volcano_l, &soundPos);
                }
                if (BG4000_instance->bigEruptions < 0xFF) {
                    BG4000_instance->bigEruptions++;
                }
            }
            chain = 0;
            eruptions = 0;
            {
                JObj* j = joint;
                EffectHandle_Kill(&effect, 0);
                EffectHandle_Set(&effect, 0x28BA, 1, j, (Vec3*)NULL, (Quaternion*)NULL);
            }
            heat.enabled = 1;
            glowTime = 0x294;
            heat.var_indOffset = -0.3f;
            {
                u32 dur = wait;
                Quake* q = getInstance<Quake>();
                Quake_Start(q, dur, 1.4f, -0.7f / (f32)wait);
            }
            {
                POOL_INFO(ia)
                CourseFactory* f = courseFactory();
                f32 mx = ia->bigEruptBombMax;
                BG4000Info* ib = &BG4000_InfoIntense;
                if (f->yakumono == 1) {
                    ib = &BG4000_InfoNormal;
                }
                s32 d = mx - ib->bigEruptBombMin;
                u32 n;
                u32 i;
                if (d < 0) {
                    n = 0;
                } else {
                    n = HSD_Randi(d + 1);
                }
                {
                    POOL_INFO(ic)
                    n += (s32)ic->bigEruptBombMin;
                }
                for (i = 0; i < n; i++) {
                    BG4000* m = BG4000_instance;
                    if (32 - m->bombs.size() != 0) {
                        Lbl8033C7D8::Item* v = items.data[HSD_Randi(items.size)];
                        Vec pos = jointPos(v->jobj);
                        BG4000_instance->bombs.push_back(BG4000::Bomb(BG4000_instance->bombDesc, pos));
                    }
                }
            }
            {
                POOL_INFO(il)
                s32 hi = __OSf32tou16(il->bigEruptLavaMax);
                POOL_INFO(im)
                s32 lo = __OSf32tou16(im->bigEruptLavaMin);
                BG4000_instance->lavaBombs.LaunchBig(lo + HSD_Randi(hi - lo + 1), index);
            }
            var_currentColorFade->StartScript(fade, 0);
        }
    }
    StepAnim();
    kar::for_each(first(items), last(items), kar::mem_fun(&Lbl8033C7D8::Item::Update));
}

/* a small eruption (a vent's OnWallHit answers true) rolls a quake (smallEruptShakeRate; counted in eruptions) and a bomb
 * (smallEruptBombRate), updates the eruption gauge, fires a lava shot and restarts the crater anim */
void Lbl8033C7D8::OnWallHit(WallQuery* hit)
{
    u32 i;
    for (i = 0; i < items.size; i++) {
        if (items.data[i]->OnWallHit(hit)) {
            if (BG4000_instance->GetYakumono() != 0) {
                if (info()->smallEruptShakeRate > 100.0f * HSD_Randf()) {
                    Quake_StartMid(getInstance<Quake>());
                    eruptions++;
                }
                if (info()->smallEruptBombRate > 100.0f * HSD_Randf()) {
                    BG4000* m = BG4000_instance;
                    if (32 - m->bombs.size() != 0) {
                        Vec pos = jointPos(items.data[i]->jobj);
                        BG4000_instance->bombs.push_back(BG4000::Bomb(m->bombDesc, pos));
                    }
                }
            }
            {
                f32 r = (f32)eruptions / info()->smallEruptsPerBig;
                if (r < 0.07f) {
                    r = 0.07f;
                }
                BG4000_instance->magmaPlates.SetRate(r);
            }
            {
                BG4000* m = BG4000_instance;
                m->lavaBombs.LaunchRandom(info()->lavaRate / 100.0f, index);
            }
            FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, 1.0f);
            FL_JObj_SetAllAObjLoopRangeByFlags(jobj, 0xFFFF, 9.0f, 16.0f);
            FL_JObj_SetAllAObjFrameByFlags(jobj, 0xFFFF, 9.0f);
            animStart = 9.0f;
            animWait = 7;
        }
    }
}

template struct kar::mem_fun_ref_t<bool, BG4000::Bomb>;

inline BG4000::~BG4000()
{
    for (u32 i = 0; i < craters.size; i++) {
        delete craters.data[i];
    }
    BG4000_instance = 0;
}

inline Lbl8033C7D8::~Lbl8033C7D8()
{
    for (u32 i = 0; i < items.size; i++) {
        delete items.data[i];
    }
}
