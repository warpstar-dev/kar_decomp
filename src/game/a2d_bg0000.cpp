/* a2d_bg0000.cpp: course 0's policy BG0000 (the bomb trees with their bombs, the dash panels). */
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
#include "game/a2d_shadow.h"
#include "game/a2d_base.h"
#include "game/a2d_kirby.h"
#include "game/a2d_unit.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_refract.h"
#include "game/a2d_jointpairs.h"
#include "game/a2d_sector.h"
#include "game/fl_jobj.h"
#include "game/lbaudio.h"
#include "game/vecinline.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/random.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_bg0000.h"
#include "game/a2d_maplists.h"
/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
extern "C" {
BG0000Info BG0000_InfoNormal = {2.0f, 520.0f, 120.0f, 0.0f, 60.0f, 38.0f, 45.0f, 30.0f, 2.0f, 14.0f, 5.0f, 500.0f, 50.0f, 55.0f, 30.0f, 3.0f, 4.0f, 1.0f, 1.0f, 130.0f, 130.0f};
BG0000Info BG0000_InfoIntense = {5.0f, 320.0f, 80.0f, 60.0f, 60.0f, 38.0f, 45.0f, 30.0f, 2.0f, 14.0f, 6.0f, 500.0f, 60.0f, 55.0f, 30.0f, 5.0f, 4.0f, 1.0f, 3.0f, 130.0f, 130.0f};
BG0000* BG0000_instance;         /* set by the ctor, cleared by the dtor */
}

inline Course* course() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
inline FL_JObj* courseModel() { return course()->model.ptr; }
inline CourseFactory* courseFactory() { return dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance); }

extern "C" BG0000Info* BG0000_GetInfo(void)
{
    CourseFactory* o = courseFactory();
    return (o->yakumono == 1) ? &BG0000_InfoNormal : &BG0000_InfoIntense;
}

extern "C" BG0000Info* BG0000_GetInfoByIndex(u32 i)
{
    return i == 0 ? &BG0000_InfoNormal : &BG0000_InfoIntense;
}

/* prints an info table as the initializer it was typed from */
static inline void PRINTF(char* name, f32 v)
{
    OSReport("    ");
    OSReport("/// %s\n", name);
    OSReport("    ");
    OSReport("%ff,\n", v);
}

extern "C" void BG0000_PrintInfo(BG0000Info* info)
{
    OSReport("/// BG0000情報\n");
    OSReport("static BG0000Info   infoDesc = {\n");
    PRINTF("ボム最大発生数", info->bombMaxCount);
    PRINTF("ボムが成長しきるまでの時間[f]", info->bombGrowTime);
    PRINTF("ボムが爆発するまでの時間[f]", info->bombFuseTime);
    PRINTF("ボムが爆発するまでの時間のばらつき[f]", info->bombFuseJitter);
    PRINTF("ボムが点滅する時間[f]", info->bombBlinkTime);
    PRINTF("ボムが弾ける最低スピード[km/h]", info->bombPopMinSpeed);
    PRINTF("ボムが弾ける最大スピード[km/h]", info->bombPopMaxSpeed);
    PRINTF("ボムの爆発時間[f]", info->bombExplodeTime);
    PRINTF("ボム爆発半径スケール", info->bombBlastScale);
    PRINTF("ボムブロー時間[f]", info->bombBlowTime);
    PRINTF("ボムブロー半径[m]", info->bombBlowRadius);
    PRINTF("ボム吹き飛ばし速度[km/h]", info->bombKnockSpeed);
    PRINTF("ボム吹き飛ばし硬直[f]", info->bombKnockStun);
    PRINTF("ボム吹き飛ばし角度[deg]", info->bombKnockAngle);
    PRINTF("ボムのホップ速度[km/h]", info->bombHopSpeed);
    PRINTF("ボムのヒットストップ[f]", info->bombHitStop);
    PRINTF("やられ横回転数", info->hitSpinH);
    PRINTF("やられ縦回転数", info->hitSpinV);
    PRINTF("ダッシュパネル数", info->dashPanelCount);
    PRINTF("ダッシュパネルＡ速度", info->dashPanelASpeed);
    PRINTF("ダッシュパネルＢ速度", info->dashPanelBSpeed);
    OSReport("};\n");
}

/* BG0000_GetInfo, inline */
inline BG0000Info* tbl()
{
    if (courseFactory()->yakumono == 1) {
        return &BG0000_InfoNormal;
    }
    return &BG0000_InfoIntense;
}

BG0000::BG0000()
    : bombsMade(0),
      dashbord(IsYakumonoOn(), courseModel(), 8, 8, &tbl()->dashPanelASpeed, &tbl()->dashPanelBSpeed, 0, 0)
{
    trees.reserve(2);
    trees.push_back(new BG0000_Btree(Course_ControlPolicy_FindPart(this, "BTREE_A*"), "WALL_BTREE_A*"));
    trees.push_back(new BG0000_Btree(Course_ControlPolicy_FindPart(this, "BTREE_B*"), "WALL_BTREE_B*"));
    bombDesc = Course_ControlPolicy_FindPart(this, "IGNITBOMB*")->desc;
    Reset();
    BG0000_instance = this;
}

void BG0000::Reset()
{
    dashbord.Reset();
    kar::for_each(trees.data, trees.data + trees.size, kar::mem_fun(&BG0000_Btree::Reset));
    bombs.clear();
}

inline HSD_JObj* joint(BG0000::BombList::node* n, const char* name) { return FL_JObj_FindJoint(&n->data_.model, name); }
inline f32 reach(const KirbyScalar& r) { return r.v / unitM(); }
inline void add(Vec3* a, const Vec& b) { PSVECAdd(a, &b, a); }
inline Vec operator-(Vec a, const Vec3& b) { PSVECSubtract(&a, &b, &a); return a; }
inline Vec operator*(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }
inline f32 mag(const Vec& v) { return PSVECMag(&v); }
inline f32 value(F32Value v) { return v.v; }
inline f32 gravity() { return (course(), CoursePerform_GetDesc())->gravity; }
/* the first live T; as a template its cast's records follow the constants of the function that uses it (getInstance, game/singleton.h) */
template <class T>
inline T* firstLive() { return dynamic_cast<T*>(ObjCollect<T>::head); }

/* jobj.h's inlines as this file has them */
static inline bool JObjMtxIsDirty(HSD_JObj* jobj)
{
    bool result;
    if (jobj == NULL) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    result = false;
    if (!(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY)) {
        result = true;
    }
    return result;
}

static inline void JObjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline void JObjSetTranslate(HSD_JObj* jobj, const Vec3* translate)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (translate == NULL) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate.x = translate->x;
    jobj->translate.y = translate->y;
    jobj->translate.z = translate->z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        JObjSetMtxDirty(jobj);
    }
}

/* kar::for_each with the end by reference (the by-value one swaps the registers of the two iterators here) */
inline kar::mem_fun_t<void, BG0000_Btree> for_eachR(BG0000_Btree** b, BG0000_Btree** const& e, kar::mem_fun_t<void, BG0000_Btree> m)
{
    for (; b != e; b++) {
        m(*b);
    }
    return m;
}

void BG0000::Update()
{
    dashbord.Update((s32)tbl()->dashPanelCount);
    BG0000_Btree** last;
    for_eachR(*(BG0000_Btree***)&trees.data, last = trees.data + trees.size, kar::mem_fun(&BG0000_Btree::Update));
    BombList::iterator it = bombs.begin();
    BombList::iterator end = bombs.end();
    for (; it != end; ++it) {
        BombList::node* n = it.get();
        if (n->data_.exploding == 0) {
            if (n->data_.hitCooldown == 0) {
                Vec3* velocity;
                KirbyHandle* o = firstLive<KirbyHandle>();
                velocity = &n->data_.velocity;
                for (; o != NULL; o = o->nextT()) {
                    f32 lim = reach(o->GetCollRadius());
                    f32 dist = mag(o->GetPos() - n->data_.GetCenter());
                    if (dist <= 1.0f + (lim + n->data_.GetRadius())) {
                        add(velocity, o->GetVel() * (1.0f / 3.0f));
                        n->data_.velocity.y += PSVECMag(&o->GetVel());
                        o->SetHitStop((u32)tbl()->bombHitStop);
                        n->data_.hitCooldown = 0x1E;
                    }
                }
            } else {
                n->data_.hitCooldown--;
            }
            n->data_.velocity.y -= 2.0f * (gravity() / 3600.0f);
            if ((f32)n->data_.fuse == tbl()->bombBlinkTime) {
                HSD_JObjRemoveAnimAllByFlags(joint(n, 0), 1);
                BG0000Info* p = tbl();
                CpuObstacleHandle_SetJObj(&n->data_.cpuObstacle.item, 1, joint(n, 0), p->bombBlowRadius);
            } else if ((f32)it->fuse < tbl()->bombBlinkTime) {
                if (n->data_.fuse & 4) {
                    HSD_JObjSetFlagsAll(joint(n, "IBOMBA"), 0x10);
                    HSD_JObjClearFlagsAll(joint(n, "IBOMBB"), 0x10);
                } else {
                    HSD_JObjClearFlagsAll(joint(n, "IBOMBA"), 0x10);
                    HSD_JObjSetFlagsAll(joint(n, "IBOMBB"), 0x10);
                }
                HSD_JObjRemoveAnimAllByFlags(joint(n, 0), 1);
            }
            {
                Vec3 up;
                Vec3 dir;
                up.x = 0.0f; up.y = 1.0f; up.z = 0.0f;
                dir.x = n->data_.velocity.x; dir.y = n->data_.velocity.y; dir.z = n->data_.velocity.z;
                if (!(PSVECMag(&dir) <= 0.0f)) {
                    f32 speed;
                    PSVECNormalize(&dir, &dir);
                    speed = sqrtf(n->data_.velocity.x * n->data_.velocity.x + n->data_.velocity.z * n->data_.velocity.z);
                    FL_JObj_Roll(joint(n, 0), &up, &dir, speed);
                }
            }
            n->data_.fuse--;
            if (n->data_.fuse == 0) {
                n->data_.active = 0;
                n->data_.exploding = 1;
                n->data_.fuse = (u32)tbl()->bombExplodeTime;
                const Vec3& c = n->data_.GetCenter();
                HSD_JObjClearFlagsAll(n->data_.modelEffect.jobj_, 0x10);
                HSD_JObjReqAnimAll(n->data_.modelEffect.jobj_, 0.0f);
                n->data_.modelEffect.active = 1;
                { HSD_JObj* j = n->data_.modelEffect.jobj_; j->translate.x = c.x; j->translate.y = c.y; j->translate.z = c.z; }
                SoundHandle_Play(&n->data_.sound, SFX_a2d_map_btree_bomb, (Vec3*)&n->data_.GetCenter());
                n->data_.explode.SetCenter(n->data_.GetCenter());
                n->data_.explode.SetRadius(tbl()->bombBlowRadius);
                n->data_.explode.knockStun = (u32)tbl()->bombKnockStun;
                n->data_.explode.knockSpeed = value(UnitKmPerHour(tbl()->bombKnockSpeed));
                n->data_.explode.knockAngle = value(UnitDeg(tbl()->bombKnockAngle));
                u32 spin = (u32)tbl()->hitSpinV;
                n->data_.explode.hitSpinYaw = (u32)tbl()->hitSpinH;
                n->data_.explode.hitSpinPitch = spin;
                n->data_.explode.armed = 1;
                n->data_.shadow.visible = false;
                HSD_JObjSetFlagsAll(joint(n, "IBOMBA"), 0x10);
                HSD_JObjSetFlagsAll(joint(n, "IBOMBB"), 0x10);
                HSD_JObjRemoveAnimAllByFlags(joint(n, 0), 1);
                n->data_.velocity.x = 0.0f;
                n->data_.velocity.y = 0.0f;
                n->data_.velocity.z = 0.0f;
                Quake_StartMid(getInstance<Quake>());
            }
        } else {
            n->data_.fuse--;
            if (n->data_.fuse == (u32)tbl()->bombExplodeTime - (u32)tbl()->bombBlowTime) {
                n->data_.explode.armed = 0;
                CpuObstacleHandle_Disable(&n->data_.cpuObstacle.item);
            }
            if (n->data_.fuse == 0) {
                bool playing = lbaudio_IsTrackHandlePlaying(n->data_.sound.track) != 0;
                if (playing) {
                    n->data_.fuse = 1;
                }
            }
        }
        if (n->data_.GetCenter().y < -10.0f) {
            n->data_.fuse = 0;
        }
        JObjSetTranslate(joint(n, 0), &n->data_.GetCenter());
        n->data_.model.anim();
        const Vec3& c = n->data_.GetCenter();
        n->data_.shadow.pos.x = c.x;
        n->data_.shadow.pos.y = c.y;
        n->data_.shadow.pos.z = c.z;
        n->data_.shadow.scale = 2.0f;
    }
    bombs.remove_if(kar::mem_fun_ref(&BG0000::Bomb::IsDead));
}

/* the bomb list's remove_if predicate (Update): the fuse has run out */
bool BG0000::Bomb::IsDead() { return fuse == 0; }

void BG0000::Draw()
{
    kar::for_each(trees.data, trees.data + trees.size, kar::mem_fun(&BG0000_Btree::Draw));
    kar::for_each(bombs.begin(), bombs.end(), kar::mem_fun_ref(&BG0000::Bomb::Draw));
}

void BG0000::Bomb::Draw() { model.disp(); }

void BG0000_Btree::Draw() { model->disp(); }

/* each bomb tree gets the query */
void BG0000::OnWallHit(WallQuery* q)
{
    for (u32 i = 0; i < trees.size; i++) {
        trees.data[i]->OnWallHit(q);
    }
}

static inline void JObjSetScale(HSD_JObj* jobj, const Vec3* scale)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x316, "jobj");
    }
    if (scale == NULL) {
        __assert("jobj.h", 0x317, "scale");
    }
    jobj->scale.x = scale->x;
    jobj->scale.y = scale->y;
    jobj->scale.z = scale->z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        JObjSetMtxDirty(jobj);
    }
}

static inline void JObjCopyScale(HSD_JObj* jobj, const Vec3* scale)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x316, "jobj");
    }
    if (scale == NULL) {
        __assert("jobj.h", 0x317, "scale");
    }
    jobj->scale = *scale;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        JObjSetMtxDirty(jobj);
    }
}

void Rail::ResetGrow()
{
    Vec3 v;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    Vec3* scale = &v;
    JObjCopyScale(jobj, scale);
    growFrame = 0;
}

void Rail::GrowStep()
{
    Vec3 scale;
    f32 s = 0.2f * (5.0f * ((f32)growFrame / tbl()->bombGrowTime));
    scale.x = s;
    scale.y = s;
    scale.z = s;
    Vec3* p = &scale;
    JObjSetScale(jobj, p);
    if (growFrame != 0) {
        if ((f32)growFrame < tbl()->bombGrowTime) {
            growFrame++;
        }
    }
}

inline f32 mPerFrame(f32 kmPerHour) { f32 p = unitKmPerHour(); return kmPerHour * p / unitMPerFrame(); }
inline f32 randSign() { return HSD_Randf() > 0.5f ? 1.0f : -1.0f; }

inline EffectorExplode::EffectorExplode()
    : knockSpeed(100.0f * unitKmPerHour()), knockAngle(45.0f * unitScalar()), owner(0xFFFF), knockStun(0x1E), hitSpinYaw(0), hitSpinPitch(0) {}
inline SimpleShadowMgr::Shadow::~Shadow() {}
inline ModelEffect::~ModelEffect()
{
    HSD_JObjUnref(jobj_);
    jobj_ = 0;
}

BG0000::Bomb::Bomb(void* desc, const Vec& pos)
    : CollSphere(4), model(desc), fuse((u32)tbl()->bombFuseTime + HSD_Randi((s32)tbl()->bombFuseJitter)), exploding(0), landed(0),
      modelEffect((DynamicModelDesc*)NULL), x18c(0), hitCooldown(0), x194(0.0f), x198(0.0f), x19c(0.0f)
{
    JObjSetTranslate(FL_JObj_FindJoint(&model, 0), &pos);
    HSD_JObjRemoveAnimAllByFlags(FL_JObj_FindJoint(&model, 0), 1);
    HSD_JObjClearFlagsAll(FL_JObj_FindJoint(&model, "IBOMBA"), 0x10);
    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(&model, "IBOMBB"), 0x10);
    SetCenter(pos);
    SetRadius(0.7f);
    f32 lo = mPerFrame(tbl()->bombPopMinSpeed);
    f32 hi = mPerFrame(tbl()->bombPopMaxSpeed);
    f32 vx = (HSD_Randf() * (hi - lo) + lo) * randSign();
    f32 vz = (HSD_Randf() * (hi - lo) + lo) * randSign();
    velocity.x = vx;
    velocity.y = 0.0f;
    velocity.z = vz;
}

/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93) */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc)
{
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        if (j->object.ref_count == HSD_OBJ_NOREF) __assert("object.h", 93, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
    }
}

/* the copy starts with fresh effect, sound and obstacle handles */
BG0000::Bomb::Bomb(const Bomb& o)
    : CollSphere(o), model(o.model), fuse(o.fuse), exploding(o.exploding), landed(o.landed), shadow(o.shadow), modelEffect(3),
      x18c(o.x18c), hitCooldown(o.hitCooldown), x194(o.x194), x198(o.x198), x19c(o.x19c) {}

/* the first hit plays the landing sound at the hit point (as BG4000::Bomb's) */
void BG0000::Bomb::OnCourseHit(SegmentQuery* q)
{
    if (landed == 0) {
        landed = 1;
        soundPos.x = q->pos.x;
        soundPos.y = q->pos.y;
        soundPos.z = q->pos.z;
        SoundHandle_Play(&sound, SFX_a2d_map_btree_tyak, &soundPos);
    }
}

void BG0000::Bomb::OnSphereHit(CollSphere* o) {}

extern "C" char BG0000_EmptyName[4] = { 0 };

/* the name in front of a joint desc */
inline char* jointName(HSD_Joint* p)
{
    char* n = ((char**)p)[-1];
    if (n != NULL) {
        return n;
    }
    return BG0000_EmptyName;
}

inline Rail::Rail(HSD_JObj* j) : jobj(j) 
{
    Vec3 v;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    JObjSetScale(jobj, &v);
    growFrame = 0;
}

BG0000_Btree::BG0000_Btree(FL_JObj* model_, char* name_) : model(model_), name(name_)
{
    u32 i;
    s32 n;
    HSD_JObjGetTranslation(FL_JObj_FindJoint(model, 0), &pos);
    kar::auto_ptr<Lbl80313A84> pairs;
    {
        HeapGuard guard;
        pairs = kar::auto_ptr<Lbl80313A84>(new Lbl80313A84(jointDesc(model_), FL_JObj_FindJoint(model_, 0)));
    }
    n = 0;
    for (i = 0; i < pairs->size; i++) {
        char* nm = jointName(pairs->data[i].first);
        if (FL_GlobMatch("BOMB_??", nm)) {
            n++;
        }
    }
    rails.reserve(n);
    for (i = 0; i < pairs->size; i++) {
        char* nm = jointName(pairs->data[i].first);
        if (FL_GlobMatch("BOMB_??", nm)) {
            rails.push_back(new Rail(pairs->data[i].second));
        }
    }
    Reset();
}

void BG0000_Btree::Reset()
{
    growing = 0;
    shaking = 0;
    frame = 0;
    animRate = 0.4f * HSD_Randf() + 0.8f;
    kar::for_each(rails.data, rails.data + rails.size, kar::mem_fun(&Rail::ResetGrow));
    SetLoopAnim();
}

void BG0000_Btree::SetLoopAnim()
{
    if (FL_GlobMatch(name, "WALL_BTREE_A")) {
        FL_JObj_AddAnimByName(model, "AC_BTREE_A_LOOP", 1);
    } else {
        FL_JObj_AddAnimByName(model, "AC_BTREE_B_LOOP", 1);
    }
    HSD_ForeachAnim(model->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, animRate);
    HSD_ForeachAnim(model->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
}

void BG0000_Btree::Update()
{
    u32 n;
    u32 i;
    if (frame % 240 == 0) {
        u32 cur = growing;
        u32 max = rails.size;
        if (cur < max) {
            { f32 r = HSD_Randf(); n = r * (f32)(max - cur); }
            for (i = 0; i < rails.size; i++) {
                if (rails.data[i]->growFrame == 0) {
                    if (n-- == 0) {
                        break;
                    }
                }
            }
            rails.data[i]->growFrame = 1;
            growing++;
        }
    }
    kar::for_each(rails.data, rails.data + rails.size, kar::mem_fun(&Rail::GrowStep));
    frame++;
    if (FL_JObj_IsAllAObjFinished(FL_JObj_FindJoint(model, 0)) || FL_JObj_IsAnyAObjRewinded(FL_JObj_FindJoint(model, 0))) {
        SetLoopAnim();
        shaking = 0;
    }
    model->anim();
}

inline char* partName(WallQuery* q) { char* nm = q->part->ref->src[-1]; return nm ? nm : BG0000_EmptyName; }

/* a rider that hits the tree head on (its segment within ~37 degrees of the hit normal) faster than 50 km/h shakes it hard, else
 * softly; then every grown rail drops a bomb */
void BG0000_Btree::OnWallHit(WallQuery* q)
{
    u32 i;
    if (shaking != 0) return;
    if (!FL_GlobMatch(name, partName(q))) return;
    {
        Vec3 vel, dir;
        vel.x = q->dir.x; vel.y = q->dir.y; vel.z = q->dir.z;
        dir.x = q->nrm.x; dir.y = q->nrm.y; dir.z = q->nrm.z;
        f32 lim = mPerFrame(50.0f);
        f32 speed = PSVECMag(&vel);
        PSVECNormalize(&vel, &vel);
        if ((f32)__fabs(PSVECDotProduct(&dir, &vel)) > 0.8f && speed > lim) {
            if (FL_GlobMatch(name, "WALL_BTREE_A")) FL_JObj_AddAnimByName(model, "AC_BTREE_A_HIT2", 1);
            else FL_JObj_AddAnimByName(model, "AC_BTREE_B_HIT2", 1);
        } else {
            if (FL_GlobMatch(name, "WALL_BTREE_A")) FL_JObj_AddAnimByName(model, "AC_BTREE_A_HIT1", 1);
            else FL_JObj_AddAnimByName(model, "AC_BTREE_B_HIT1", 1);
        }
    }
    HSD_ForeachAnim(model->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
    shaking = 0x1E;
    SoundHandle_Play(&sound, SFX_a2d_map_btree_hit, &pos);
    if (BG0000_instance->GetYakumono() == 0) return;
    for (i = 0; i < rails.size; i++) {
        Vec3 v;
        Vec3 s;
        Rail* r0 = rails.data[i];
        if ((f32)r0->growFrame >= tbl()->bombGrowTime) {
            if ((f32)BG0000_instance->bombs.size() >= tbl()->bombMaxCount) return;
            {
                Rail* r = rails.data[i];
                s.x = 0.0f;
                s.y = 0.0f;
                s.z = 0.0f;
                HSD_JObj* j = r->jobj;
                {
                    Vec3* scale = &s;
                    JObjSetScale(j, scale);
                }
                r->growFrame = 0;
            }
            growing--;
            if (0x20 - BG0000_instance->bombs.size() != 0) {
                HSD_JObj* j = rails.data[i]->jobj;
                {
                    Vec3 t;
                    Vec3* tp = &t;
                    vecSet(tp, j->mtx[0][3], j->mtx[1][3], j->mtx[2][3]);
                    v.x = tp->x;
                    v.y = tp->y;
                    v.z = tp->z;
                    BG0000_instance->bombs.push_back(BG0000::Bomb(BG0000_instance->bombDesc, *(Vec*)&v));
                }
                if (q->kirby->IsHumanControlled()) {
                    if (BG0000_instance->bombsMade < 0xFF) BG0000_instance->bombsMade++;
                }
            }
        }
    }
}

template struct kar::mem_fun_ref_t<bool, BG0000::Bomb>;

inline BG0000::~BG0000()
{
    for (u32 i = 0; i < trees.size; i++) {
        delete trees.data[i];
    }
    BG0000_instance = 0;
}

/* the dash panels */
inline void BG0000::OnGroundHit(GroundQuery* q) { dashbord.OnGroundHit(q); }
