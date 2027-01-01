/* a2d_bg1000.cpp: the desert course's policy BG1000 (the crumbling bridges, floor and rock, the sand worm with its sand shots, the antlion pit, the cacti). */
#define FL_JOBJ_SELF void /* game/fl_jobj.h: the Kuzyuka ctor reuses its model argument */
#include "types.h"
#include "msl/math_ppc.h"
#include "msl/float.h"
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
#include "game/a2d_cpuobstaclehandle.h"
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
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/random.h"
#include "msl/runtime.h"
#include "msl/math.h"
#include "msl/trig_inline.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_bg1000.h"
#include "game/a2d_maplists.h"
#include "game/a2d_routelists.h"
#include "game/a2d_itemlists.h"
#include "msl/new.h"
/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
extern "C" {
BG1000Info BG1000_InfoNormal = {30.0f, 5.0f, 3.0f, 20.0f, 20.0f, 600.0f, 30.0f, 10.0f, 5.0f, 600.0f, 180.0f, 0.3f, 0.04f, 120.0f, 40.0f, -3.0f, 0.4f, 2.4f, 320.0f, 12.0f, 20.0f, 33.0f, 1.0f, 17.0f, -8.0f, 68.0f, 80.0f, -3.8f, 6.5f, 55.0f, 55.0f, 110.0f, 110.0f, 3.0f, 4.0f, 30.0f, 80.0f, 4.0f, 13.0f, 19.0f, 15.0f, 60.0f, 1.0f, 30.0f, 5.0f, 4.5f, 2.0f};
BG1000Info BG1000_InfoIntense = {30.0f, 3.0f, 2.0f, 20.0f, 20.0f, 600.0f, 30.0f, 5.0f, 3.0f, 600.0f, 180.0f, 0.3f, 0.04f, 280.0f, 80.0f, -3.0f, 0.4f, 3.5f, 370.0f, 8.0f, 30.0f, 20.0f, 1.0f, 17.0f, -8.0f, 68.0f, 80.0f, -3.8f, 10.0f, 55.0f, 55.0f, 110.0f, 110.0f, 3.0f, 4.0f, 30.0f, 120.0f, 4.0f, 18.0f, 30.0f, 1.0f, 1.0f, 1.0f, 10.0f, 15.0f, 5.5f, 1.5f};
BG1000* BG1000_instance;         /* set by the ctor, cleared by the dtor */
}

inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
inline CourseFactory* GetCourseFactory() { return dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance); }

extern "C" f32 BG1000_sin(f32 x);
extern "C" f32 BG1000_cos(f32 x);

extern "C" BG1000Info* BG1000_GetInfo(void)
{
    CourseFactory* o = GetCourseFactory();
    return (o->yakumono == 1) ? &BG1000_InfoNormal : &BG1000_InfoIntense;
}

extern "C" BG1000Info* BG1000_GetInfoByIndex(u32 i)
{
    return i == 0 ? &BG1000_InfoNormal : &BG1000_InfoIntense;
}

/* BG1000_GetInfo, inline */
static inline BG1000Info* info()
{
    return (GetCourseFactory()->yakumono == 1) ? &BG1000_InfoNormal : &BG1000_InfoIntense;
}
/* the same with the default first */
static inline BG1000Info* infoOrIntense()
{
    CourseFactory* g = GetCourseFactory();
    BG1000Info* p = &BG1000_InfoIntense;
    if (g->yakumono == 1) {
        p = &BG1000_InfoNormal;
    }
    return p;
}

static inline void dumpFloat(char* name, f32 v) {
    OSReport("    ");
    OSReport("/// %s\n", name);
    OSReport("    ");
    OSReport("%ff,\n", v);
}

extern "C" void BG1000_PrintInfo(BG1000Info* info) {
    OSReport("/// BG1000情報\n");
    OSReport("static BG1000Info   infoDesc = {\n");
    dumpFloat("崩れる床の反応インターバル時間[f]", info->floorReactInterval);
    dumpFloat("崩れる床の作動開始までの反応回数", info->floorStartCount);
    dumpFloat("崩れる床の崩壊予兆までの反応回数", info->floorWarnCount);
    dumpFloat("崩れる床の上昇スピード[km/h]", info->floorRiseSpeed);
    dumpFloat("崩れる床の下降スピード[km/h]", info->floorFallSpeed);
    dumpFloat("崩れる床が元に戻るまでの待ち時間[s]", info->floorRestoreWait);
    dumpFloat("崩れる岩の反応インターバル時間[f]", info->rockReactInterval);
    dumpFloat("崩れる岩の崩壊までの反応回数", info->rockBreakCount);
    dumpFloat("崩れる岩の崩壊予兆までの反応回数", info->rockWarnCount);
    dumpFloat("崩れる岩が元に戻るまでの待ち時間[s]", info->rockRestoreWait);
    dumpFloat("崩れる岩あたりのスピード[km/h]", info->rockHitSpeed);
    dumpFloat("崩れる橋の振動の大きさ[m]", info->bridgeShake);
    dumpFloat("崩れる橋の落下加速度[km/h]", info->bridgeFallAccel);
    dumpFloat("崩れる橋の耐久カウント", info->bridgeDurability);
    dumpFloat("崩れる橋の沈むまえぶれカウント", info->bridgeSinkWarnCount);
    dumpFloat("崩れる橋の沈む深さ[m]", info->bridgeSinkDepth);
    dumpFloat("崩れる橋の沈む速度[m/f]", info->bridgeSinkSpeed);
    dumpFloat("ありじごくに捕まるエリアの半径[m]", info->antlionRadius);
    dumpFloat("ありじごく中心部の吸引力[km/h]", info->antlionPull);
    dumpFloat("ありじごく中心から１ｍ離れた時の吸引力の減衰率[%]", info->antlionPullDecay);
    dumpFloat("ありじごくに落ちたカービィの拘束時間[f]", info->antlionHoldTime);
    dumpFloat("ありじごくショートカットする確立[%]", info->antlionShortcutRate);
    dumpFloat("ありじごくに吹き戻される範囲の経路座標Ｙその１（乱数）", info->antlionBlowbackY1);
    dumpFloat("ありじごくに吹き戻される範囲の経路座標Ｙその２（乱数）", info->antlionBlowbackY2);
    dumpFloat("ありじごくに吹き戻される範囲の経路座標Ｘ", info->antlionBlowbackX);
    dumpFloat("ありじごくショートカットする範囲の経路座標Ｙその１（乱数）", info->antlionShortcutY1);
    dumpFloat("ありじごくショートカットする範囲の経路座標Ｙその２（乱数）", info->antlionShortcutY2);
    dumpFloat("ありじごくショートカットする範囲の経路座標Ｘ", info->antlionShortcutX);
    dumpFloat("ありじごくCPU用危険半径[m]", info->antlionCpuDangerRadius);
    dumpFloat("サンド弾の初速(x,z)最低スピード[km/h]", info->sandShotMinSpeedXZ);
    dumpFloat("サンド弾の初速(x,z)最高スピード[km/h]", info->sandShotMaxSpeedXZ);
    dumpFloat("サンド弾の初速ｙ最低スピード[km/h]", info->sandShotMinSpeedY);
    dumpFloat("サンド弾の初速ｙ最高スピード[km/h]", info->sandShotMaxSpeedY);
    dumpFloat("サンド弾の影半径[m]", info->sandShotShadowRadius);
    dumpFloat("サンド弾のクラッシュ半径[m]", info->sandShotCrashRadius);
    dumpFloat("サンド弾のクラッシュ硬直時間[f]", info->sandShotCrashStun);
    dumpFloat("サンド弾のクラッシュ速度[km/h]", info->sandShotCrashSpeed);
    dumpFloat("サンド弾のやられ回転数", info->sandShotSpinCount);
    dumpFloat("サンドワームが噛み付く距離[m]", info->wormBiteDist);
    dumpFloat("サンドワームが弾を撃つ距離[m]", info->wormShootDist);
    dumpFloat("サンドワームぼけっとしてる最短時間[f]", info->wormIdleMin);
    dumpFloat("サンドワームぼけっとしてる最長時間[f]", info->wormIdleMax);
    dumpFloat("サンドワーム地面潜っている最短時間[f]", info->wormBurrowMin);
    dumpFloat("サンドワーム地面潜っている最長時間[f]", info->wormBurrowMax);
    dumpFloat("サンドワーム吸引力", info->wormSuction);
    dumpFloat("サンドワーム吸引半径", info->wormSuctionRadius);
    dumpFloat("暴走からヤクモノが復帰する時間[s]", info->yakuRecoverTime);
    OSReport("};\n");
}

static inline FL_JObj* GX() { return GetCourse()->model.ptr; }

extern "C" BG1000::Kuzhashi* __ct__Q26BG10008KuzhashiFP8HSD_JObjPcP8HSD_JObjP8HSD_JObj(BG1000::Kuzhashi* self, HSD_JObj* j, char* ground, HSD_JObj* ho, HSD_JObj* yo);
/* the first bridge: `new BG1000::Kuzhashi(..)` written out (as the expression itself, the ctor's registers come out in another order) */
static inline BG1000::Kuzhashi* newBridge(char* joint, char* ground, char* ho, char* yo)
{
    BG1000::Kuzhashi* p = (BG1000::Kuzhashi*)operator new(sizeof(BG1000::Kuzhashi));
    if (p) {
        FL_JObj* g0 = GetCourse()->model.ptr;
        FL_JObj* g1 = GetCourse()->model.ptr;
        FL_JObj* g2 = GX();
        p = __ct__Q26BG10008KuzhashiFP8HSD_JObjPcP8HSD_JObjP8HSD_JObj(p, FL_JObj_FindJoint(g2, joint), ground, FL_JObj_FindJoint(g1, ho), FL_JObj_FindJoint(g0, yo));
    }
    return p;
}

template class kar::auto_ptr<Lbl80313A84>;

static inline char* GetName(void* e)
{
    char* n = ((char**)e)[-1];
    if (n != NULL) {
        return n;
    }
    return "";
}

static inline char* GetName2(void* e) { return GetName(e); }
static inline s32 kindA(void* e)
{
    s32 k = -1;
    char* n = GetName2(e);
    if (FL_GlobMatch("SABONULL_A*", n)) k = 0;
    else if (FL_GlobMatch("SABONULL_B*", n)) k = 1;
    else if (FL_GlobMatch("SABONULL_C*", n)) k = 2;
    return k;
}
inline PostDrawEffect::~PostDrawEffect() {}
inline FL_JObjAnimSubTreeFind::~FL_JObjAnimSubTreeFind() {}
inline EffectDesert::EffectDesert() : PostDrawEffect(660.0f, 480.0f)
{
    type = 1;
    {
        const Vec& v = Vec(330.0f, 240.0f, 0.0f);
        pos.x = v.x; pos.y = v.y; pos.z = v.z;
    }
    scroll = 0.0f;
    scrollSpeed = 0.005f;
    var_indOffset = -0.43f;
}

inline SimpleShadowMgr::Shadow::~Shadow() {}

BG1000::BG1000() : rockBreakCount(0)
{
    u32 i;
    s32 cnt;
    BG1000_instance = this;
    HSD_JObjClearFlagsAll(FL_JObj_FindJoint(GX(), "iwa_white1"), 0x10);
    HSD_ForeachAnim(GX()->jobj, 6, 0xFFFF, (void*)HSD_AObjSetRate, 1, 0.0);
    kuzhashi.reserve(5);
    kuzhashi.push_back(newBridge("KUZHASHI_A", "GROUND_KUZHASHI_A1", "PTCL_KUZHASHI_HO_A", "PTCL_KUZHASHI_YO_A"));
    kuzhashi.push_back(new Kuzhashi(FL_JObj_FindJoint(GX(), "KUZHASHI_B"), "GROUND_KUZHASHI_B1", FL_JObj_FindJoint(GX(), "PTCL_KUZHASHI_HO_B"), FL_JObj_FindJoint(GX(), "PTCL_KUZHASHI_YO_B")));
    kuzhashi.push_back(new Kuzhashi(FL_JObj_FindJoint(GX(), "KUZHASHI_C"), "GROUND_KUZHASHI_C1", FL_JObj_FindJoint(GX(), "PTCL_KUZHASHI_HO_C"), FL_JObj_FindJoint(GX(), "PTCL_KUZHASHI_YO_C")));
    kuzhashi.push_back(new Kuzhashi(FL_JObj_FindJoint(GX(), "KUZHASHI_D"), "GROUND_KUZHASHI_D1", FL_JObj_FindJoint(GX(), "PTCL_KUZHASHI_HO_D"), FL_JObj_FindJoint(GX(), "PTCL_KUZHASHI_YO_D")));
    kuzhashi.push_back(new Kuzhashi(FL_JObj_FindJoint(GX(), "KUZHASHI_E"), "GROUND_KUZHASHI_E1", FL_JObj_FindJoint(GX(), "PTCL_KUZHASHI_HO_E"), FL_JObj_FindJoint(GX(), "PTCL_KUZHASHI_YO_E")));
    kuzhashiHit = new KuzhashiHit(GX(), "KUZHASHIHIT_MOVE*", "KUZHASHIHIT_STAY*", "KUZHASHIHIT_FALL*");
    saboDesc[0] = Course_ControlPolicy_FindPart(this, "SABO_A*")->desc;
    saboDesc[1] = Course_ControlPolicy_FindPart(this, "SABO_B*")->desc;
    saboDesc[2] = Course_ControlPolicy_FindPart(this, "SABO_C*")->desc;
    kar::auto_ptr<Lbl80313A84> m;
    cnt = 0;
    {
        FL_JObj* c = GX();
        HeapGuard g;
        m = kar::auto_ptr<Lbl80313A84>(new Lbl80313A84(jointDesc(c), FL_JObj_FindJoint(c, 0)));
    }
    for (i = 0; i < m->size; i++) {
        char* n = GetName(m->data[i].first);
        if (FL_GlobMatch("SABONULL_*", n)) cnt++;
    }
    sabo.reserve(cnt);
    for (i = 0; i < m->size; i++) {
        s32 k = kindA(m->data[i].first);
        if (k >= 0) {
            sabo.push_back(new Sabo(saboDesc[k], m->data[i].second));
        }
    }
    kuzyuka = new Kuzyuka(GX(), "KUZYUKA*", "KUZYUKAHIT*", "KUZYUKAHIT_FALL*", "GROUND_KUZYUKA*");
    kuziwa = new Kuziwa(GX(), "KUZIWA*", "KUZIWAHIT*", "GROUND_KUZIWA*");
    sworm = new Sworm(Course_ControlPolicy_FindPart(this, "SWORM*"));
    arijigoku = new Arijigoku(FL_JObj_FindJoint(GX(), "ANA"), FL_JObj_FindJoint(GX(), "ANACENTER"));
    bombDesc = Course_ControlPolicy_FindPart(this, "SANDDAN*")->desc;
    wormCatchCount[0] = 0; wormCatchCount[1] = 0; wormCatchCount[2] = 0; wormCatchCount[3] = 0;
    Reset();
}

void BG1000::Reset()
{
    kar::for_each(kuzhashi.data, kuzhashi.data + kuzhashi.size, kar::mem_fun(&BG1000::Kuzhashi::Reset));
    BG1000::KuzhashiHit* x = kuzhashiHit;
    x->state = 0;
    x->hitCount = 0;
    x->fallIndex = 0;
    kar::for_each(sabo.data, sabo.data + sabo.size, kar::mem_fun(&BG1000::Sabo::Reset));
    kuzyuka->Reset();
    kuziwa->Reset();
    sworm->Reset();
    arijigoku->Reset();
    bombs.clear();
}

/* Kuzhashi's reset (the kuzhashi vector's for_each PMF BG1000_Kuzhashi_Reset_pmf in Reset__6BG1000Fv's fragment) */
void BG1000::Kuzhashi::Reset()
{
    state = 0;
    timer = 0;
    fallSpeed = 0.0f;
    touched = 0;
    dropRequest = 0;
    touchSoundPlayed = 0;
}

void BG1000::Update()
{
    kar::for_each(kuzhashi.data, kuzhashi.data + kuzhashi.size, kar::mem_fun(&BG1000::Kuzhashi::Update));
    kar::for_each(sabo.data, sabo.data + sabo.size, kar::mem_fun(&BG1000::Sabo::Update));
    if (BG1000_instance->GetYakumono()) {
        if (BG1000_instance->IsFreeRun() == 0) {
            kuzhashiHit->Update();
        }
        kuzyuka->Update();
        kuziwa->Update();
        sworm->Update();
    }
    arijigoku->Update();
    BG1000::BombList::iterator it = bombs.begin();
    BG1000::BombList::iterator end = bombs.end();
    for (; it != end; ++it) (*it).Update();
    bombs.remove_if(kar::mem_fun_ref(&BG1000::Bomb::IsDead));
}
/* the bomb list's remove_if predicate (PMF BG1000_Bomb_IsDead_pmf, from Update__6BG1000Fv): BG1000::Bomb::life ran out */
bool BG1000::Bomb::IsDead()
{
    return life == 0;
}

void BG1000::Draw()
{
    sworm->model->disp();
    kar::for_each(sabo.data, sabo.data + sabo.size, kar::mem_fun(&BG1000::Sabo::Draw));
    kar::for_each(bombs.begin(), bombs.end(), kar::mem_fun_ref(&BG1000::Bomb::Draw));
}

/* BG1000::Bomb's draw (the bomb list's mem_fun_ref PMF BG1000_Bomb_Draw_pmf in Update__6BG1000Fv's draw loop): its model's disp() */
void BG1000::Bomb::Draw()
{
    model.disp();
}

/* Sabo's draw */
void BG1000::Sabo::Draw()
{
    model.disp();
}

/* The Course's collision query results the BG1000 slots 7 / 8 receive (game/a2d_base.h: the ground query's GroundQuery,
 * the segment query's SegmentQuery; a CollSphere's slot 9 gets a CollHit, OnCourseHit__Q26BG10004BombFP12SegmentQuery): the hit part's name, which the
 * gimmicks glob-match against their "GROUND_*" names */
static inline char* partName(CollHitPart* part)
{
    char* n = part->ref->src[-1];
    return n != NULL ? n : "";
}

/* BG1000 slot 7: a ground touch reaches the bridges (unless IsFreeRun), the floor and the rock (while GetYakumono), and the
 * antlion pit */
void BG1000::OnGroundHit(GroundQuery* c)
{
    u32 i;
    if (c->height < 1.0f) {
        if (!BG1000_instance->IsFreeRun()) {
            for (i = 0; i < kuzhashi.size; i++) {
                kuzhashi.data[i]->Touch(c);
            }
        }
        if (BG1000_instance->GetYakumono() != 0) {
            kuzyuka->Touch(c);
            kuziwa->Touch(c);
        }
        arijigoku->Touch(c);
    }
}

/* BG1000 slot 8 (Course::ControlPolicy::OnSegmentHit, the segment query's hit): BG1000::Arijigoku's pull (OnSegmentHit__Q26BG10009ArijigokuFP12SegmentQuery) */
void BG1000::OnSegmentHit(SegmentQuery* hit)
{
    arijigoku->OnSegmentHit(hit);
}

typedef void (*VFn)(void*);

static inline void getTranslation(HSD_JObj* jobj, Vec3* translate)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3E4, "jobj");
    }
    if (translate == NULL) {
        __assert("jobj.h", 0x3E5, "translate");
    }
    translate->x = jobj->translate.x;
    translate->y = jobj->translate.y;
    translate->z = jobj->translate.z;
}

BG1000::Kuzhashi::Kuzhashi(HSD_JObj* j, char* ground, HSD_JObj* ho, HSD_JObj* yo) : jobj(j), ptclHo(ho), ptclYo(yo), groundName(ground), shaking(0)
{
    getTranslation(jobj, &pos);
    state = 0;
    timer = 0;
    fallSpeed = 0.0f;
    touched = 0;
    dropRequest = 0;
    touchSoundPlayed = 0;
}

#define K0 0.0f
#define K1 1.0f

static inline bool HSD_JObjMtxIsDirty(HSD_JObj* jobj)
{
    u32 f;
    bool result;
    if (jobj == NULL) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    result = false;
    f = jobj->flags;
    if (!(f & 0x800000) && (f & 0x40)) {
        result = true;
    }
    return result;
}

static inline void HSD_JObjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline f32 getTY(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3FD, "jobj");
    }
    return jobj->translate.y;
}

static inline void setTY(HSD_JObj* jobj, f32 y)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3C6, "jobj");
    }
    jobj->translate.y = y;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void setf(Route* l, u32 i, f32 k)
{
    SectorEM_SetFirstWall(dynamic_cast<SectorEM*>(l->sectors.data[i % l->sectors.size]), k);
}

static inline u8 isE(BG1000::Sworm* p)
{
    return p->state == 0xE;
}

static inline f32 getTX(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3F1, "jobj");
    }
    return jobj->translate.x;
}

static inline void setTX(HSD_JObj* jobj, f32 x)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3B8, "jobj");
    }
    jobj->translate.x = x;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline f32 getTZ(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x409, "jobj");
    }
    return jobj->translate.z;
}

static inline void setTZ(HSD_JObj* jobj, f32 z)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3D4, "jobj");
    }
    jobj->translate.z = z;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

#define GETR(name, off, a1) \
static inline f32 name(HSD_JObj* jobj) \
{ \
    if (jobj == NULL) { \
        __assert("jobj.h", a1, "jobj"); \
    } \
    return jobj->off; \
}
#define SETR(name, off, a1) \
static inline void name(HSD_JObj* jobj, f32 v) \
{ \
    if (jobj == NULL) { \
        __assert("jobj.h", a1, "jobj"); \
    } \
    if (jobj->flags & 0x20000) { \
        __assert("jobj.h", a1 + 1, "!(jobj->flags & JOBJ_USE_QUATERNION)"); \
    } \
    jobj->off = v; \
    if (!(jobj->flags & 0x02000000)) { \
        HSD_JObjSetMtxDirty(jobj); \
    } \
}
GETR(getRX, rotate.x, 0x2EC)
#define GETRP(name, off, a1) \
static inline f32* name(HSD_JObj* jobj) \
{ \
    if (jobj == NULL) { \
        __assert("jobj.h", a1, "jobj"); \
    } \
    return &jobj->off; \
}
GETRP(pRX, rotate.x, 0x2EC)
GETRP(pRY, rotate.y, 0x2FA)
GETRP(pRZ, rotate.z, 0x308)
GETR(getRY, rotate.y, 0x2FA)
GETR(getRZ, rotate.z, 0x308)
SETR(setRX, rotate.x, 0x2A4)
SETR(setRY, rotate.y, 0x2B8)
SETR(setRZ, rotate.z, 0x2CC)

static inline void play(EffectHandle* s, s32 id, void* p)
{
    EffectHandle_Kill(s, 0);
    EffectHandle_Set(s, id, 1, p, 0, 0);
}

#define GA BG1000_instance
#define SHAKE(get, set, LO) { \
    f32 r = 0.01f * HSD_Randf() - 0.005f; \
    if (r > 0.3f) r = 0.3f; \
    LO; if (r < lo) r = lo; \
    set(jobj, r + get(jobj)); }
#define ROT(get, set, LO) { \
    f32 r = 0.034906585f * HSD_Randf() + *get(jobj) - 0.017453292f; \
    if (r > 0.08726646f) r = 0.08726646f; \
    if (r < LO) r = lo2; \
    set(jobj, r); }
#define SGN() ((HSD_Randf() > 0.5f) ? K1 : -1.0f)

static inline u32 __ir3(u32 v) { return v; }
void BG1000::Kuzhashi::Update()
{
    if ( 0 != timer )  {
        timer--;
    }
    switch (state) {
    case 0:
        f32 y = getTY(jobj);
        f32 lo; f32 ny; {
    ny = y;
        if (touched != 0) {
            touched = 0; GA->sworm->wake = 1;
            if (touchSoundPlayed == 0) {
                SoundHandle_Play(&GA->kuzhashiHit->sound, SFX_a2d_map_otiyuka_run, &GA->kuzhashiHit->movePos);
                touchSoundPlayed = 1;
            }
            GA->kuzhashiHit->hitCount++;
            __typeof__(this) cxp_c3013 = this;
            if (y - cxp_c3013->pos.y > info()->bridgeSinkDepth) {
                ny -= info()->bridgeSinkSpeed;
            }
            play(&cxp_c3013->effect, 0x279E, cxp_c3013->ptclYo);
            cxp_c3013->timer = 30;
        } else {
            if (y - pos.y < K0) {
                ny += ((info()->bridgeSinkSpeed));
            }
            touchSoundPlayed = 0;
            if (shaking == 0 && timer == 0) {
                EffectHandle_Stop(&effect, 0);
            }
        }
        setTY(jobj, ny);
        if (GA->GetYakumono() != 0 && GA->IsFreeRun() == 0) {
            u32 n;
            BG1000Info* pa;
    n = __ir3(GA->kuzhashiHit->hitCount);
            pa = info();
            if (n > (u32)pa->bridgeDurability - (u32)info()->bridgeSinkWarnCount) {
                f32 lo2;
                if (shaking == 0) {
                    { __typeof__(ptclYo) cxp_t1462 = ptclYo; play ( &effect , 0x279E , cxp_t1462 ) ; }
                }
                shaking = 1;
                { f32 lim = 0.3f; SHAKE ( getTX , setTX , lo = - lim ) } SHAKE ( getTY , setTY , ) SHAKE ( getTZ , setTZ , ) { f32 lim = 0.08726646f; ROT ( pRX , setRX , ( lo2 = - lim ) ) } ROT ( pRY , setRY , lo2 ) ROT ( pRZ , setRZ , lo2 ) } if ( 0 != dropRequest ) { f32 s ;
                touchSoundPlayed = 0;
                { __typeof__(HSD_Randf ( )) cxp_t9790 = HSD_Randf ( ); landY = 0.1f * cxp_t9790 + -4.0f ; }
                s = SGN();
                { f32 t = 0.05f * HSD_Randf(); spin.x = t * s; }
                __typeof__(s) cxp_s2911 = SGN();
                { f32 t = 0.05f * HSD_Randf(); spin.y = t * cxp_s2911; }
                cxp_s2911 = SGN();
                { f32 t = 0.05f * HSD_Randf(); spin.z = t * cxp_s2911; }
                state = 10;
            }
        }
        break;
    }
    case 10:
        { fallSpeed = info() -> bridgeFallAccel + fallSpeed ;
        setTY ( jobj , getTY ( jobj ) - fallSpeed ) ; }
        setRX(jobj, spin.x + getRX(jobj));
        setRY(jobj, spin.y + getRY(jobj));
        { setRZ(jobj, spin.z + getRZ(jobj)); }
        if (getTY(jobj) <= landY) { __typeof__(ptclHo) cxp_t1263 = ptclHo; play ( &effect , 0x27A1 , cxp_t1263 ) ;
            timer = 120;
            Quake_StartMid(dynamic_cast<Quake*>(Singleton<Quake>::instance));
            state = 11;
        }
        break;
    case 11:
        if (timer == 0) { EffectHandle_Stop(&effect, 0);
            state = 99;
        } else {
            timer--;
        }
        break;
    }
    HSD_JObjAnimAll(jobj);
}

#undef K0
#undef K1

/* Kuzhashi's ground touch (BG1000 slot 7 through OnGroundHit__6BG1000FP11GroundQuery) */
void BG1000::Kuzhashi::Touch(GroundQuery* q)
{
    const char* n = partName(q->part);
    if (FL_GlobMatch(groundName, n)) {
        touched = 1;
    }
}

BG1000::KuzhashiHit::KuzhashiHit(FL_JObj* root, char* move, char* stay, char* fall)
    : move(FL_JObj_FindJoint(root, move)), stay(FL_JObj_FindJoint(root, stay)), fall(FL_JObj_FindJoint(root, fall))
{
    getTranslation(this->move, &movePos);
    getTranslation(this->stay, &stayPos);
    HSD_JObjSetFlagsAll(this->move, 0x10);
    HSD_JObjSetFlagsAll(this->stay, 0x10);
    state = 0;
    hitCount = 0;
    fallIndex = 0;
}

/* 3600 / 1000 / 1/60 are literals; Update__Q26BG100011KuzhashiHitFv's case 10 takes CONVB into its own local first (pools 1/60
 * ahead of the 500.0f) */

#define K0 0.0f
#define K1 1.0f

void BG1000::KuzhashiHit::Update()
{
    if (var_countdown != 0) {
        var_countdown--;
    }
    switch (state) {
    case 0:
        if ((f32)hitCount > info()->bridgeDurability) {
            Route* l;
            state = 10;
            l = dynamic_cast<RouteEM*>(dynamic_cast<Route*>(Singleton<Route>::instance));
            { EnemyMgr* c = dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance); c->straightenIdx = 0x13; }
            setf(l, 0x13, 0.0f);
            setf(l, 0x14, 0.3f);
            setf(l, 0x15, 0.5f);
            setf(l, 0x16, 0.5f);
            setf(l, 0x17, 0.5f);
            setf(l, 0x18, 0.5f);
            setf(l, 0x19, 0.5f);
            setf(l, 0x1A, 0.5f);
            setf(l, 0x1B, 0.5f);
            setf(l, 0x1C, 0.5f);
            setf(l, 0x1D, 0.5f);
        }
        break;
    case 10: {
        f32 a = unitKmPerHour();
        f32 b = unitMPerFrame();
        f32 v = (500.0f * a) / b;
        setTY(move, v + getTY(move));
        setTY(stay, v + getTY(stay));
        if (getTY(move) >= K0) {
            setTY(move, K0);
            setTY(stay, K0);
            state = 11;
        }
        break;
    }
    case 11: {
        f32 a = unitKmPerHour();
        f32 v = (80.0f * a) / unitMPerFrame();
        setTX(move, v + getTX(move));
        if (getTX(move) >= K0) {
            setTX(move, K0);
            state = 12;
        }
        {
            f32 x = getTX(move);
            f64 d = __fabs(movePos.x);
            u32 cur = x;
            if ((u32)((f32)(fallIndex + 1) * ((f32)d / 5.0f) + movePos.x) <= cur) {
                BG1000_instance->kuzhashi.data[fallIndex]->dropRequest = 1;
                if (fallIndex == 0) {
                    SoundHandle_Play(&sound, SFX_a2d_map_otiyuka_oti, &movePos);
                }
                fallIndex++;
            }
        }
        break;
    }
    case 12: {
        f32 a = unitKmPerHour();
        f32 v = (80.0f * a) / unitMPerFrame();
        setTY(fall, getTY(fall) - v);
        if (getTY(fall) <= K0) {
            setTY(fall, K0);
            state = 99;
        }
        break;
    }
    }
}
#undef K0
#undef K1

BG1000::Kuzyuka::Kuzyuka(FL_JObj* root, char* body, char* hit, char* hitFall, char* ground)
    : jobj(FL_JObj_FindJoint(root, body)), hit(FL_JObj_FindJoint(root, hit)), hitFall(FL_JObj_FindJoint(root, hitFall)), groundName(ground)
{
    getTranslation(jobj, &pos);
    HSD_JObjRemoveAnim(jobj);
    HSD_JObjSetFlagsAll(this->hit, 0x10);
    Reset();
}

static inline void HSD_JObjSetTranslateY(HSD_JObj* jobj, f32 y)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3c6, "jobj");
    }
    jobj->translate.y = y;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline f32 HSD_JObjGetTranslationY(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3fd, "jobj");
    }
    return jobj->translate.y;
}

void BG1000::Kuzyuka::Reset()
{
    state = 0;
    timer = 0;
    reactCount = 0;
    touched = 0;
    HSD_JObjSetTranslateY(jobj, 0.0f);
    HSD_JObjSetTranslateY(hit, -15.0f);
    hitFallY = HSD_JObjGetTranslationY(hitFall);
    FL_JObj_SetAllAObjRateByFlags(jobj, 0xffff, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(hit, 0xffff, 0.0f);
}

#define K0 0.0f
#define K1 1.0f

#define CONVA (unit * (UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(unit))))

static inline f32 toMeterPerFrame(f32 v, f32* pa)
{
    f32 unit = 1.0f;
    *pa = CONVA;
    return (v * *pa) / unitMPerFrame();
}
void BG1000::Kuzyuka::Update()
{
    if (timer != 0) {
        timer--;
    }
    switch (state) {
    case 0:
        if (touched == 0) {
            state = 10;
        } else {
            touched = 0;
        }
        break;
    case 10:
        if (touched != 0) {
            touched = 0;
            if (BG1000_instance->IsFreeRun() && BG1000_instance->kuziwa->IsDown()) {
                timer = 0;
                reactCount = info()->floorStartCount;
            }
            BG1000_instance->sworm->wake = 1;
            if (timer == 0) {
                timer = info()->floorReactInterval;
                reactCount++;
                if ((f32)reactCount > info()->floorStartCount) {
                    Route* l;
                    SetPtclYo(0);
                    SoundHandle_Play(&sound, SFX_a2d_map_desert_kuzure, &pos);
                    l = dynamic_cast<RouteEM*>(dynamic_cast<Route*>(Singleton<Route>::instance));
                    { EnemyMgr* c = dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance); c->straightenIdx = 0x20; }
                    setf(l, 0x20, 0.0f);
                    setf(l, 0x21, 0.1f);
                    setf(l, 0x22, 0.2f);
                    setf(l, 0x23, 0.4f);
                    setf(l, 0x24, 0.5f);
                    setf(l, 0x25, 0.5f);
                    setf(l, 0x26, 0.55f);
                    setf(l, 0x27, 0.6f);
                    setf(l, 0x28, 0.6f);
                    setf(l, 0x29, 0.6f);
                    setf(l, 0x2A, 0.6f);
                    setf(l, 0x2B, 0.55f);
                    Quake_StartMid(dynamic_cast<Quake*>(Singleton<Quake>::instance));
                    state = 20;
                } else {
                    SetPtclYo(1);
                }
            }
        } else if (timer == 0) {
            if ((f32)reactCount < info()->floorWarnCount) {
                SetPtclYo(0);
            }
        }
        break;
    case 20:
    case 21: {
        f32 y;
        f32 a;
        f32 v = toMeterPerFrame(info()->floorFallSpeed, &a);
        y = getTY(jobj) - v;
        setTY(jobj, y);
        setTY(hit, 10.0f * v + getTY(hit));
        if (getTY(hit) >= K0) {
            setTY(hit, K0);
        }
        if (state == 20) {
            if (getTY(jobj) <= -4.5f) {
                SetPtclHo(1);
                state = 21;
            }
        }
        if (getTY(jobj) <= -15.0f) {
            setTY(jobj, -15.0f);
            SetPtclHo(0);
            state = 22;
        }
        break;
    }
    case 22: {
        f32 unit = 1.0f;
        f32 a = CONVA;
        f32 v = (80.0f * a) / unitMPerFrame();
        setTY(hitFall, getTY(hitFall) - v);
        if (getTY(hitFall) <= K0) {
            setTY(hitFall, K0);
            state = 30;
        }
        break;
    }
    case 30:
        if (isE(BG1000_instance->sworm) == 1) {
            timer = 60.0f * info()->yakuRecoverTime;
            state = 31;
        }
        break;
    case 31:
        if (BG1000_instance->sworm->state != 0xE || timer == 0) {
            SoundHandle_Play(&sound, SFX_a2d_map_desert_modori, &pos);
            state = 40;
        }
        break;
    case 40: {
        f32 a;
        f32 v = info()->floorRiseSpeed;
        f32 unit = 1.0f;
        a = CONVA;
        v = (v * a) / unitMPerFrame();
        setTY(jobj, v + getTY(jobj));
        if (getTY(jobj) >= K0) {
            Route* l;
            setTY(jobj, K0);
            setTY(hit, -15.0f);
            v = hitFallY;
            setTY(hitFall, v);
            l = dynamic_cast<RouteEM*>(dynamic_cast<Route*>(Singleton<Route>::instance));
            { EnemyMgr* c = dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance); c->straightenIdx = 0x20; }
            setf(l, 0x20, 0.0f);
            setf(l, 0x21, 0.0f);
            setf(l, 0x22, 0.0f);
            setf(l, 0x23, 0.0f);
            setf(l, 0x24, 0.0f);
            setf(l, 0x25, 0.0f);
            setf(l, 0x26, 0.0f);
            setf(l, 0x27, 0.0f);
            setf(l, 0x28, 0.0f);
            setf(l, 0x29, 0.0f);
            setf(l, 0x2A, 0.0f);
            setf(l, 0x2B, 0.0f);
            timer = 0;
            reactCount = 0;
            state = 10;
        }
        break;
    }
    }
}
#undef K0
#undef K1
#undef CONVA

/* Kuzyuka's ground touch (BG1000 slot 7 through OnGroundHit__6BG1000FP11GroundQuery) */
void BG1000::Kuzyuka::Touch(GroundQuery* q)
{
    const char* n = partName(q->part);
    if (FL_GlobMatch(groundName, n)) {
        touched = 1;
    }
}

static inline void* getRes(char* name)
{
    Course* d = GetCourse();
    return FL_JObj_FindJoint(d->model.ptr, name);
}

void BG1000::Kuzyuka::SetPtclYo(u8 on)
{
    u32 i;
    if (on) {
        play(&ptclYo[0], 0x2795, getRes("PTCL_KUZYUKA_YO_A"));
        play(&ptclYo[1], 0x2795, getRes("PTCL_KUZYUKA_YO_B"));
        play(&ptclYo[2], 0x2795, getRes("PTCL_KUZYUKA_YO_C"));
        play(&ptclYo[3], 0x2795, getRes("PTCL_KUZYUKA_YO_D"));
        play(&ptclYo[4], 0x2795, getRes("PTCL_KUZYUKA_YO_E"));
    } else {
        for (i = 0; i < 5; i++) {
            EffectHandle_Stop(&ptclYo[i], 0);
        }
    }
}

void BG1000::Kuzyuka::SetPtclHo(u8 on)
{
    if (on) {
        play(&ptclHo, 0x2799, getRes("PTCL_KUZYUKA_HO"));
    } else {
        EffectHandle_Stop(&ptclHo, 0);
    }
}

BG1000::Kuziwa::Kuziwa(FL_JObj* root, char* a, char* b, char* c)
    : jobj(FL_JObj_FindJoint(root, a)), hit(FL_JObj_FindJoint(root, b)), groundName(c)
{
    getTranslation(jobj, &pos);
    getTranslation(hit, &hitPos);
    HSD_JObjSetFlagsAll(hit, 0x10);
    Reset();
}

void BG1000::Kuziwa::Reset()
{
    state = 0;
    touched = 0;
    timer = 0.0f;
    reactCount = 0;
    FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, 0.0f);
}

#define K0 0.0f
#define K1 1.0f

#define CONVA (unit * (UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(unit))))

static inline void setSecondWall(Route* l, u32 i, f32 k)
{
    SectorEM_SetSecondWall(dynamic_cast<SectorEM*>(l->sectors.data[i % l->sectors.size]), k);
}

void BG1000::Kuziwa::Update()
{
    if (timer > K0) {
        timer = timer - K1;
    }
    hitVel.x = hitPos.x;
    hitVel.y = hitPos.y;
    hitVel.z = hitPos.z;
    PSVECNormalize(&hitVel, &hitVel);
    {
        f32 v = info()->rockHitSpeed;
        f32 unit = 1.0f;
        f32 a = CONVA;
        PSVECScale(&hitVel, &hitVel, (v * a) / unitMPerFrame());
    }
    switch (state) {
    case 0:
        state = 0;
        touched = 0;
        timer = K0;
        reactCount = 0;
        FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, K0);
        FL_JObj_SetAllAObjLoopRangeByFlags(jobj, 0xFFFF, K0, 80.0f);
        FL_JObj_SetAllAObjFrameByFlags(jobj, 0xFFFF, K0);
        FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, K0);
        SetPtclYo(0);
        state = 10;
        break;
    case 10:
        if (touched != 0) {
            touched = 0;
            if (BG1000_instance->IsFreeRun() && BG1000_instance->kuzyuka->state == 0x1E) {
                timer = K0;
                reactCount = info()->rockBreakCount;
            }
            BG1000_instance->sworm->wake = 1;
            if (timer <= K0) {
                timer = (u32)info()->rockReactInterval;
                reactCount++;
                if ((f32)reactCount > info()->rockBreakCount) {
                    Route* l;
                    FL_JObj_SetAllAObjLoopRangeByFlags(jobj, 0xFFFF, 100.0f, 170.0f);
                    FL_JObj_SetAllAObjFrameByFlags(jobj, 0xFFFF, 100.0f);
                    FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, K1);
                    animLength = 70.0f;
                    timer = 70.0f;
                    SetPtclYo(0);
                    SoundHandle_Play(&sound, SFX_a2d_map_doll_oti, &pos);
                    Quake_StartMid(dynamic_cast<Quake*>(Singleton<Quake>::instance));
                    {
                        if (BG1000_instance->rockBreakCount < 0xFF) {
                            BG1000_instance->rockBreakCount++;
                        }
                    }
                    l = dynamic_cast<RouteEM*>(dynamic_cast<Route*>(Singleton<Route>::instance));
                    { EnemyMgr* c = dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance); c->straightenIdx = 0xF; }
                    setSecondWall(l, 0xF, 0.0f);
                    setSecondWall(l, 0x10, 0.2f);
                    setSecondWall(l, 0x11, 0.4f);
                    setSecondWall(l, 0x12, 0.4f);
                    setSecondWall(l, 0x13, 0.35f);
                    setSecondWall(l, 0x14, 0.2f);
                    setSecondWall(l, 0x15, 0.0f);
                    state = 20;
                } else {
                    SetPtclYo(1);
                    FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, K1);
                }
            }
        } else {
            if (timer <= K0) {
                if ((f32)reactCount < info()->rockWarnCount) {
                    SetPtclYo(0);
                    FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, K0);
                }
            }
        }
        break;
    case 20:
        if (timer == animLength - 15.0f) {
            SetPtclHo(1);
        }
        if (timer <= K1) {
            FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, K0);
            SetPtclHo(0);
            state = 30;
        }
        if (getTX(hit) < K0) {
            setTX(hit, getTX(hit) - hitVel.x);
            setTZ(hit, getTZ(hit) - hitVel.z);
        }
        break;
    case 30:
        if (isE(BG1000_instance->sworm) == 1) {
            timer = 60.0f * info()->yakuRecoverTime;
            state = 31;
        }
        break;
    case 31:
        if (BG1000_instance->sworm->state != 0xE || timer <= K0) {
            FL_JObj_SetAllAObjLoopRangeByFlags(jobj, 0xFFFF, 200.0f, 310.0f);
            FL_JObj_SetAllAObjFrameByFlags(jobj, 0xFFFF, 200.0f);
            FL_JObj_SetAllAObjRateByFlags(jobj, 0xFFFF, K1);
            animLength = 110.0f;
            timer = 110.0f;
            state = 40;
        }
        break;
    case 40:
        if (timer <= K1) {
            Route* l = dynamic_cast<RouteEM*>(dynamic_cast<Route*>(Singleton<Route>::instance));
            { EnemyMgr* c = dynamic_cast<EnemyMgr*>(Singleton<EnemyMgr>::instance); c->straightenIdx = 0xF; }
            setSecondWall(l, 0xF, 0.0f);
            setSecondWall(l, 0x10, 0.0f);
            setSecondWall(l, 0x11, 0.0f);
            setSecondWall(l, 0x12, 0.0f);
            setSecondWall(l, 0x13, 0.0f);
            setSecondWall(l, 0x14, 0.0f);
            setSecondWall(l, 0x15, 0.0f);
            state = 0;
        }
        if (getTX(hit) > hitPos.x) {
            setTX(hit, hitVel.x + getTX(hit));
            setTZ(hit, hitVel.z + getTZ(hit));
        }
        break;
    }
}
#undef K0
#undef K1
#undef CONVA

/* Kuziwa's ground touch (BG1000 slot 7 through OnGroundHit__6BG1000FP11GroundQuery) */
void BG1000::Kuziwa::Touch(GroundQuery* q)
{
    const char* n = partName(q->part);
    if (FL_GlobMatch(groundName, n)) {
        touched = 1;
    }
}

/* Kuziwa: the rock is down (state 30); the floor's update (Update__Q26BG10007KuzyukaFv) tests it */
bool BG1000::Kuziwa::IsDown()
{
    return state == 0x1e;
}

void BG1000::Kuziwa::SetPtclYo(u8 on)
{
    u32 i;
    if (on) {
        play(&ptclYo[0], 0x27a4, getRes("PTCL_KUZIWA_YO_A"));
        play(&ptclYo[1], 0x27a4, getRes("PTCL_KUZIWA_YO_B"));
        play(&ptclYo[2], 0x27a4, getRes("PTCL_KUZIWA_YO_C"));
    } else {
        for (i = 0; i < 3; i++) {
            EffectHandle_Stop(&ptclYo[i], 0);
        }
    }
}

void BG1000::Kuziwa::SetPtclHo(u8 on)
{
    u32 i;
    if (on) {
        play(&ptclHo[0], 0x27a7, getRes("PTCL_KUZIWA_HO_A"));
        play(&ptclHo[1], 0x27a7, getRes("PTCL_KUZIWA_HO_B"));
        play(&ptclHo[2], 0x27a7, getRes("PTCL_KUZIWA_HO_C"));
    } else {
        for (i = 0; i < 3; i++) {
            EffectHandle_Stop(&ptclHo[i], 0);
        }
    }
}

#define ASSERTLINE(line, cond, msg) ((cond) || (__assert("jobj.h", line, msg), 0))

static inline void GetTranslation(HSD_JObj* jobj, Vec3* t) {
    ASSERTLINE(0x3E4, jobj, "jobj");
    ASSERTLINE(0x3E5, t, "translate");
    t->x = jobj->translate.x;
    t->y = jobj->translate.y;
    t->z = jobj->translate.z;
}

BG1000::Sworm::Sworm(FL_JObj* model) : model(model), wake(0)
{
    GetTranslation(FL_JObj_FindJoint(this->model, 0), &pos);
    shotJobj = FL_JObj_FindJoint(this->model, "SANDDAN_N");
    attackJobj = FL_JObj_FindJoint(this->model, "ATTACK_N");
    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(this->model, 0), 0x10);
    Reset();
}

void BG1000::Sworm::Reset()
{
    FL_JObj_AddAnimByName(model, "AC_SWORM_WAIT", 1);
    HSD_ForeachAnim(model->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
    HSD_ForeachAnim(model->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    animFrame = 0.0f;
    timer = 0.0f;
    state = 0;
    yaw = 0.0f;
    turnDir = -1.0f;
}

static inline void HSD_JObjSetupMatrix(HSD_JObj* jobj)
{
    if (jobj != NULL && HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetupMatrixSub(jobj);
    }
}

static inline void vset(Vec3* v, f32 x, f32 y, f32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* the sand worm throws a sand shot: a BG1000::Bomb at SANDDAN_N's world position, copied into BG1000::bombs */
void BG1000::Sworm::ThrowBomb(f32 t)
{
    Vec3 p;
    HSD_JObj* j;
    HSD_JObjSetupMatrix(shotJobj);
    j = shotJobj;
    vset(&p, j->mtx[0][3], j->mtx[1][3], j->mtx[2][3]);
    {
        BG1000_instance->bombs.push_back(BG1000::Bomb(BG1000_instance->bombDesc, p, yaw, t));
    }
    j = shotJobj;
    EffectHandle_Kill(&shotEffect, 0);
    EffectHandle_Set(&shotEffect, 0x2788, 1, j, 0, 0);
    SoundHandle_Play(&sound1, SFX_a2d_map_larva_shot, &pos);
}

static inline Vec operator-(Vec a, const Vec3& b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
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

static inline Vec operator*(Vec a, f32 s)
{
    PSVECScale(&a, &a, s);
    return a;
}

static inline f32 mag(const Vec& v)
{
    return PSVECMag(&v);
}

static inline void normalize(Vec& v)
{
    if (!(PSVECMag(&v) <= 0.0f)) {
        PSVECNormalize(&v, &v);
    }
}

static inline void HSD_JObjSetRotationY(u8* base, HSD_JObj* jobj, f32 y)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x2B8, "jobj");
    }
    if (jobj->flags & 0x20000) {
        __assert("jobj.h", 0x2B9, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    }
    jobj->rotate.y = y;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline f32 dAC(BG1000Info* l, BG1000Info* h) { return h->wormBurrowMax - l->wormBurrowMin; }
static inline f32 dA4(BG1000Info* l, BG1000Info* h) { return h->wormIdleMax - l->wormIdleMin; }

static inline f32 half(f32 v)
{
    f32 k = 0.5f;
    return v * k;
}

static inline const f32* pmax(const f32* a, const f32* b)
{
    return (*a < *b) ? b : a;
}

/* the riders the antlion pit holds */
static inline u32 nCaught(BG1000::Arijigoku* g)
{
    u32 n = 0;
    if (g->caught[0].kirby != NULL) {
        n = 1;
    }
    if (g->caught[1].kirby != NULL) {
        n++;
    }
    if (g->caught[2].kirby != NULL) {
        n++;
    }
    if (g->caught[3].kirby != NULL) {
        n++;
    }
    return n;
}

static inline u32 rest(BG1000* g)
{
    return 0x20 - g->bombs.size();
}

static inline f32 endFrame(BG1000::Sworm* s)
{
    return FL_JObj_GetMaxAObjEndFrame(FL_JObj_FindJoint(s->model, 0)) - 1.0f;
}

/* angleTo / turn are plain statics: their 2pi, pi, -pi and 2.0f are pooled where they are defined, ahead of
 * Update__Q26BG10005SwormFv's case-7 150.0f; inlined there, the out-of-line copies are stripped by the linker */
static f32 angleTo(BG1000::Sworm* s, const Vec& d)
{
    f32 a = (f32)atan2(d.x, d.z) - s->yaw;
    if (a > 3.141592653589793) {
        a -= 6.283185307179586;
    }
    if (a < -3.141592653589793) {
        a += 6.283185307179586;
    }
    return a;
}

static u8 turn(BG1000::Sworm* s, const Vec& d)
{
    f32 a = angleTo(s, d);
    if ((f32)__fabs(a) > 2.0f * s->turnSpeed) {
        if (a > 0.0f) {
            s->yaw += s->turnSpeed;
            s->turnDir = 1.0f;
        } else {
            s->yaw -= s->turnSpeed;
            s->turnDir = -1.0f;
        }
        return 0;
    }
    return 1;
}

static inline u8 track(BG1000::Sworm* s)
{
    Vec d = s->target->GetPos() - s->pos;
    s->targetDist = mag(d);
    normalize(d);
    return turn(s, d);
}

static inline void search(BG1000::Sworm* self, u8* base)
{
    KirbyHandle* o;
    f32 best;
    self->target = 0;
    best = FLT_MAX;
    for (o = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); o != 0; o = o->nextT()) {
        Vec d = o->GetPos() - self->pos;
        f32 dist = mag(d);
        if (!(dist < 1.0f) && !(dist > *pmax(&info()->wormBiteDist, &info()->wormShootDist))) {
            f32 a = angleTo(self, d);
            if (best > a) {
                self->target = o;
                best = a;
                self->targetDist = dist;
            }
        }
    }
}

void BG1000::Sworm::Update()
{
    u8* base = 0;

    model->anim();
    if (timer > 0.0f) {
        timer -= 1.0f;
    }
    animFrame += 1.0f;
    switch (state) {
    case 0:
        if (wake == 0) {
            break;
        }
        HSD_JObjClearFlagsAll(FL_JObj_FindJoint(model, 0), 0x10);
        timer = HSD_Randf() * info()->wormBurrowMax;
        timer += info()->wormBurrowMax;
    case 1:
        FL_JObj_AddAnimByName(model, "AC_SWORM_WAIT", 1);
        SetPtcl(0);
        state = 2;
        break;
    case 2:
        if (nCaught(BG1000_instance->arijigoku) == 0) {
            if (timer <= 0.0f) {
                state = 3;
            }
        } else {
            timer = HSD_Randf() * dAC(info(), info());
            timer += info()->wormBurrowMin;
        }
        break;
    case 3:
        FL_JObj_AddAnimByName(model, "AC_SWORM_START", 1);
        timer = endFrame(this);
        animFrame = 0.0f;
        SetPtcl(1);
        SoundHandle_Play(&sound0, SFX_a2d_map_larva_deru, &pos);
        state = 4;
        break;
    case 4:
        if (timer <= 0.0f) {
            state = 5;
        }
        if (60.0f == animFrame) {
            SoundHandle_Play(&sound0, SFX_a2d_map_larva_shout2, &pos);
        }
        break;
    case 5:
        FL_JObj_AddAnimByName(model, "AC_SWORM_LOOP", 1);
        SetPtcl(5);
    case 6:
        timer = HSD_Randf() * dA4(info(), info());
        timer += info()->wormIdleMin;
        state = 7;
        break;
    case 7: {
        if (150.0f == FL_JObj_GetMaxAObjFrame(FL_JObj_FindJoint(model, 0))) {
            SoundHandle_Play(&sound0, SFX_a2d_map_larva_shout2, &pos);
        }
        if (timer <= 0.0f) {
            BG1000* g = BG1000_instance;
            if (nCaught(g->arijigoku) != 0) {
                state = 0xF;
            } else if (g->kuzyuka->state == 0x1E && (u32)g->kuziwa->state == 0x1E && ((u32)g->kuzhashiHit->state == 0x63 || g->IsFreeRun())) {
                state = 0xD;
            } else {
                search(this, base);
                timer = HSD_Randi(0x1E) + 0x1E;
                if (target != 0 && targetDist < *pmax(&info()->wormBiteDist, &info()->wormShootDist)) {
                    turnSpeed = 0.010471975f;
                    timer = HSD_Randi(0xA) + 0x19;
                    state = 8;
                } else if (HSD_Randf() > 0.9f) {
                    state = 0xF;
                }
            }
        }
        yaw += 0.010471975f * turnDir;
        HSD_JObjSetRotationY(base, FL_JObj_FindJoint(model, 0), yaw);
        break;
    }
    case 8:
        if (timer <= 0.0f) {
            state = 6;
        } else {
            if (turnSpeed < 0.0837758f) {
                turnSpeed += 0.0052359877f;
            }
            if (track(this)) {
                switch (target->GetStateKind()) {
                case 0x1C:
                case 0x1D:
                    if (targetDist > info()->wormBiteDist) {
                        state = 9;
                    }
                    break;
                default:
                    if (targetDist < info()->wormBiteDist) {
                        state = 0xB;
                    } else if (targetDist < info()->wormShootDist) {
                        state = 9;
                    }
                    break;
                }
            }
        }
        HSD_JObjSetRotationY(base, FL_JObj_FindJoint(model, 0), yaw);
        break;
    case 9:
        turnSpeed = 0.0418879f;
        FL_JObj_AddAnimByName(model, "AC_SWORM_SANDDAN", 1);
        timer = endFrame(this);
        animFrame = 0.0f;
        state = 0xA;
        break;
    case 10: {
        track(this);
        if (14.0f == animFrame && rest(BG1000_instance)) {
            f32 r = (targetDist < info()->wormShootDist) ? targetDist : info()->wormShootDist;
            r = (r > half(info()->wormBiteDist)) ? r : half(info()->wormBiteDist);
            ThrowBomb(0.28f * (r - info()->wormBiteDist) + 1.0f);
        }
        if (timer <= 0.0f) {
            state = 5;
        }
        HSD_JObjSetRotationY(base, FL_JObj_FindJoint(model, 0), yaw);
        break;
    }
    case 11:
        turnSpeed = 0.0418879f;
        FL_JObj_AddAnimByName(model, "AC_SWORM_ATTACK", 1);
        timer = endFrame(this);
        SetPtcl(3);
        SoundHandle_Play(&sound0, SFX_a2d_map_larva_shout1, &pos);
        state = 0xC;
        break;
    case 12: {
        u8 hit;
        f32 r;
        KirbyHandle* o;
        track(this);
        HSD_JObjSetupMatrix(attackJobj);
        {
            f32 jz = attackJobj->mtx[2][3];
            f32 jx = attackJobj->mtx[0][3];
            f32 jy = attackJobj->mtx[1][3];
            BG1000::Arijigoku* gg = BG1000_instance->arijigoku;
            f32 gy = gg->pos.y;
            f32 gz = gg->pos.z;
            Vec gp(gg->pos.x, gy, gz);
            Vec dir = target->GetPos() - gp;
            normalize(dir);
            Vec p = Vec(jx, jy, jz) + dir * 1.0f;
            hit = 0;
            r = info()->wormSuctionRadius;
            for (o = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); o != 0; o = o->nextT()) {
                switch (o->GetStateKind()) {
                case 8:
                case 0xD:
                case 0x1C:
                case 0x1D:
                    break;
                default: {
                    if (mag(o->GetPos() - p) <= r) {
                        BG1000_instance->arijigoku->Catch(o, 0);
                        if (o->IsHumanControlled()) {
                            s32 i = o->GetPlayer();
                            BG1000* g = BG1000_instance;
                            if (g->wormCatchCount[i] < 0xFF) {
                                g->wormCatchCount[i]++;
                            }
                        }
                        hit = 1;
                    }
                    break;
                }
                }
            }
        }
        if (hit) {
            SoundHandle_Play(&sound0, SFX_a2d_map_larva_catch1, &pos);
        }
        if (timer <= 0.0f) {
            timer = HSD_Randf() * dAC(info(), info());
            timer += info()->wormBurrowMin;
            state = 1;
        }
        HSD_JObjSetRotationY(base, FL_JObj_FindJoint(model, 0), yaw);
        break;
    }
    case 13:
        FL_JObj_AddAnimByName(model, "AC_SWORM_BOSO", 1);
        timer = endFrame(this);
        animFrame = 0.0f;
        AudienceHandle_Play(&audience, 2, 2);
        SoundHandle_Play(&sound2, SFX_a2d_map_etc_jisin2, &pos);
        SetPtcl(4);
        {
            Quake* m = dynamic_cast<Quake*>(Singleton<Quake>::instance);
            Quake_Start(m, (u32)timer, 1.4f, 0.0f);
        }
        state = 0xE;
        break;
    case 14:
        switch ((s32)(u32)animFrame) {
        case 0x41:
        case 0x54:
        case 0x6E:
        case 0x86:
        case 0x9E:
        case 0xB8:
        case 0xD1:
        case 0xEA:
        case 0x102:
            if (rest(BG1000_instance)) {
                ThrowBomb(0.4f * HSD_Randf() + 1.3f);
            }
            if (HSD_Randf() > 0.5f) {
                SoundHandle_Play(&sound0, SFX_a2d_map_larva_move1, &pos);
            } else {
                SoundHandle_Play(&sound0, SFX_a2d_map_larva_move2, &pos);
            }
            break;
        }
        if (timer <= 0.0f) {
            state = 0xF;
        }
        if (animFrame > endFrame(this)) {
            animFrame -= endFrame(this);
        }
        yaw += 0.010471975511965976;
        HSD_JObjSetRotationY(base, FL_JObj_FindJoint(model, 0), 3.1415927f * BG1000_sin(yaw));
        break;
    case 15:
        FL_JObj_AddAnimByName(model, "AC_SWORM_END", 1);
        timer = endFrame(this);
        SetPtcl(2);
        SoundHandle_Play(&sound0, SFX_a2d_map_larva_moguru, &pos);
        state = 0x10;
        break;
    case 16:
        if (timer <= 0.0f) {
            timer = 2.0f * (HSD_Randf() * info()->wormBurrowMax);
            timer += info()->wormBurrowMax;
            state = 1;
        }
        break;
    }
}

#define TWO_PI 6.283185307179586
#define PI 3.141592653589793
#define HALF_PI 1.5707963267948966
#define QUARTER_PI 0.7853981633974483

extern "C" f32 BG1000_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

void BG1000::Sworm::SetPtcl(s32 k)
{
    void* r = getRes("PTCL_SWORM");
    switch (k) {
    case 1:
        EffectHandle_Kill(&ptclEffect, 0);
        EffectHandle_Set(&ptclEffect, 0x277f, 1, r, 0, 0);
        break;
    case 2:
        EffectHandle_Kill(&ptclEffect, 0);
        EffectHandle_Set(&ptclEffect, 0x2783, 1, r, 0, 0);
        break;
    case 3:
        EffectHandle_Kill(&ptclEffect, 0);
        EffectHandle_Set(&ptclEffect, 0x278b, 1, r, 0, 0);
        break;
    case 4:
        EffectHandle_Kill(&ptclEffect, 0);
        EffectHandle_Set(&ptclEffect, 0x2790, 1, r, 0, 0);
        break;
    case 5:
        EffectHandle_Kill(&ptclEffect, 0);
        EffectHandle_Set(&ptclEffect, 0x277b, 1, r, 0, 0);
        break;
    default:
        EffectHandle_Stop(&ptclEffect, 0);
        break;
    }
}

BG1000::Arijigoku::Arijigoku(HSD_JObj* jobj, HSD_JObj* center) : jobj(jobj), groundName("GROUND_ANA*")
{
    u8* const base = 0;
    Vec3 v;

    getTranslation(center, &pos);
    FL_JObj_SetAllAObjRateByFlags(this->jobj, 0xFFFF, 1.0f);
    FL_JObj_SetAllAObjLoopRangeByFlags(this->jobj, 0xFFFF, 0.0f, 240.0f);
    FL_JObj_SetAllAObjFrameByFlags(this->jobj, 0xFFFF, 0.0f);
    v = pos;
    v.y += 4.0f;
    CpuObstacleHandle_SetPos(&cpuObstacle.item, 1, &v, info()->antlionCpuDangerRadius);
    Reset();
}
/* BG1000::Arijigoku's reset (BG1000::Arijigoku::Arijigoku, Reset__6BG1000Fv) */
void BG1000::Arijigoku::Reset()
{ touched = 0; }
/* a vector of three equal components: Update__Q26BG10009ArijigokuFv's zero velocity is built through it (Vec(0, 0, 0) colours its
 * registers differently) */
static inline Vec splat(f32 s)
{
    Vec3 v;
    v.z = v.y = v.x = s;
    return v;
}

static inline Vec sub(Vec a, const Vec& b)
{
    PSVECSubtract(&a, &b, &a);
    return a;
}
static inline const f32& mx(const f32& a, const f32& b)
{
    return (a < b) ? b : a;
}
/* the sand worm's mouth: its ATTACK_N joint's world position */
static inline Vec mouthPos(BG1000::Sworm* w)
{
    HSD_JObjSetupMatrix(w->attackJobj);
    return Vec(w->attackJobj->mtx[0][3], w->attackJobj->mtx[1][3], w->attackJobj->mtx[2][3]);
}
/* BG1000::Arijigoku's update: each caught rider is dragged to the worm's mouth (state 0), pulled to the pit center
 * (1), sinks (2), is held for antlionHoldTime (3) and is thrown out to GetThrowPos__Q26BG10009ArijigokuFv's route point (KirbyDoodlebugOut);
 * items inside antlionRadius lose their life */
void BG1000::Arijigoku::Update()
{
    KirbyHandle* o;
    BG1000::Arijigoku* w;       /* w->caught[0] is caught[i]: the walk as it compiles (a pointer at the object moved by
                                 * one Ent per player; indexing caught[i] colours the loop registers differently) */
    ItemMgr::Item* p;
    u32 i;
    for (i = 0, w = this; i < 4; i++, w = (BG1000::Arijigoku*)((BG1000::Arijigoku::Ent*)w + 1)) {
        o = w->caught[0].kirby;
        if (o == 0) continue;
        Vec v;
        Vec t;
        Vec dir;
        switch (w->caught[0].state) {
        case 0:
            v = o->GetPos();
            t = mouthPos(BG1000_instance->sworm);
            dir = sub(t, v);
            if (!(PSVECMag(&dir) <= 0.0f)) {
                PSVECNormalize(&dir, &dir);
            }
            PSVECScale(&dir, &dir, 1.0f);
            if (PSVECMag(&dir) < 1.0f) {
                v = t;
            } else {
                PSVECAdd(&v, &dir, &v);
            }
            w->caught[0].pos = v;
            o->SetPos(v);
            if (!IsInside(v) && !(v.y < pos.y)) {
                break;
            }
            w->caught[0].state = 1;
        case 1: {
            v = w->caught[0].pos;
            dir = GetPull(v);
            f32 dist = mag(sub(pos, v));
            f32 len = mag(dir);
            if (len < 0.1f) {
                dir = sub(pos, v);
                PSVECNormalize(&dir, &dir);
                PSVECScale(&dir, &dir, 0.1f);
                len = PSVECMag(&dir);
            }
            if (dist < mx(len, 1.0f)) {
                v = pos;
                w->caught[0].state = 2;
                SoundHandle_Play(&sound, SFX_a2d_map_larva_catch2, &pos);
            } else {
                PSVECAdd(&v, &dir, &v);
            }
            w->caught[0].pos = v;
            o->SetPos(v);
            break;
        }
        case 2:
            v = w->caught[0].pos;
            v.y = v.y - 1.0f;
            v.x = pos.x;
            v.z = pos.z;
            w->caught[0].pos = v;
            o->SetPos(v);
            if (v.y < -3.0f + pos.y) {
                holdTimer = infoOrIntense()->antlionHoldTime;
                w->caught[0].state = 3;
            }
            break;
        case 3:
            if (--holdTimer > 0) break;
            {
                v = w->caught[0].pos;
                t = GetThrowPos();
                o->SetCarryVel(splat(0.0f));
                o->StartDoodlebugOut(v, t, 0x1E, 0x3C);
                w->caught[0].kirby = 0;
            }
            break;
        }
    }
    for (p = FirstItem(); p != 0;
         p = p->GetNext()) {
        const Vec* q = &p->GetCenter();
        f32 d = mag(sub(pos, *q));
        if (d < infoOrIntense()->antlionRadius) {
            p->life = 0;
        }
    }
}

static inline void pullKirby(KirbyHandle* o, BG1000::Arijigoku* s, const Vec* p)
{
    Vec r = s->GetPull(*p);
    o->SetCarryVel(Vec(r));
}

/* BG1000::Arijigoku's ground touch (BG1000 slot 7 through OnGroundHit__6BG1000FP11GroundQuery): a rider on "GROUND_ANA*" (not in state kind
 * 8 / 13) gets the pull as velocity (SetCarryVel) and, inside antlionRadius, is caught (state 1) and wakes the sand worm */
void BG1000::Arijigoku::Touch(GroundQuery* c)
{
    if (FL_GlobMatch(groundName, partName(c->part))) {
        touched = 1;
        KirbyHandle* o = c->kirby;
        switch (o->GetStateKind()) {
        case 8:
        case 0xd:
            break;
        default: {
            Vec p(c->pos);
            pullKirby(o, this, &p);
            if (IsInside(p)) {
                BG1000_instance->sworm->wake = 1;
                Catch(o, 1);
            }
            break;
        }
        }
    }
}

/* BG1000::Arijigoku catches a rider (Touch__Q26BG10009ArijigokuFP11GroundQuery with state 1, the sand worm's bite in Update__Q26BG10005SwormFv with state 0): once
 * per player, into KirbyDoodlebug (StartDoodlebug) */
void BG1000::Arijigoku::Catch(KirbyHandle* obj, s32 state)
{
    s32 i = obj->GetPlayer();
    if (caught[i].kirby == NULL) {
        const Vec3* v;
        obj->StartDoodlebug();
        caught[i].kirby = obj;
        caught[i].state = state;
        v = &obj->GetPos();
        caught[i].pos.x = v->x;
        caught[i].pos.y = v->y;
        caught[i].pos.z = v->z;
    }
}

/* BG1000::Arijigoku: v is within antlionRadius of the pit center */
bool BG1000::Arijigoku::IsInside(const Vec& v) const
{
    f32 d = mag(pos - v);
    if (d <= infoOrIntense()->antlionRadius) {
        return true;
    }
    return false;
}

Vec BG1000::Arijigoku::GetThrowPos()
{
    f32 lo;
    f32 hi;
    f32 t;
    f32 a;

    if (infoOrIntense()->antlionShortcutRate > 100.0f * HSD_Randf()) {
        lo = infoOrIntense()->antlionShortcutY1;
        hi = infoOrIntense()->antlionShortcutY2;
        t = (hi - lo) * HSD_Randf() + lo;
        a = infoOrIntense()->antlionShortcutX;
    } else {
        lo = infoOrIntense()->antlionBlowbackY1;
        hi = infoOrIntense()->antlionBlowbackY2;
        t = (hi - lo) * HSD_Randf() + lo;
        a = infoOrIntense()->antlionBlowbackX;
    }
    ResultRoute res(a, t);
    {
        f32 x = res.pos.x;
        f32 y = res.pos.y;
        f32 z = res.pos.z;
        return Vec(x, y, z);
    }
}

/* BG1000::Arijigoku's pull toward the pit center at target: antlionPull, less antlionPullDecay % per meter of distance
 * (at least antlionRadius), km/h converted to per-frame units, never below 0.1 */
Vec BG1000::Arijigoku::GetPull(const Vec& target) const
{
    f32 x;
    f32 q;
    f32 k;
    f32 m;
    f32 n;
    f32 r;

    Vec v = sub(pos, target);
    k = PSVECMag(&v);
    m = k;
    if (k < info()->antlionRadius) {
        m = info()->antlionRadius;
    }
    if (!(PSVECMag(&v) <= 0.0f)) {
        PSVECNormalize(&v, &v);
    }
    x = info()->antlionPull;
    f32 unit = 1.0f;
    n = unit * (UnitPow<-1>(3600.0f) *
        (UnitPow<1>(1000.0f) * UnitPow<0>(unit)));
    q = (x * n) / unitMPerFrame();
    r = q - q * (m * (info()->antlionPullDecay / 100.0f));
    if (r < 0.1f) {
        r = 0.1f;
    }
    PSVECScale(&v, &v, r);
    return v;
}

static inline Vec scale(Vec a, f32 s)
{
    PSVECScale(&a, &a, s);
    return a;
}

static inline Vec calc(BG1000::Arijigoku* obj, const Vec& target)
{
    f32 m;
    f32 k;
    f32 r;
    Vec v = sub(obj->pos, target);
    m = PSVECMag(&v);
    if (m < infoOrIntense()->antlionRadius) {
        m = infoOrIntense()->antlionRadius;
    }
    if (!(PSVECMag(&v) <= 0.0f)) {
        PSVECNormalize(&v, &v);
    }
    f32 n;
    f32 x = infoOrIntense()->antlionPull;
    n = unitKmPerHour();
    k = (x * n) / unitMPerFrame();
    r = k - k * (m * (infoOrIntense()->antlionPullDecay / 100.0f));
    if (r < 0.1f) {
        r = 0.1f;
    }
    PSVECScale(&v, &v, r);
    return v;
}

/* BG1000::Arijigoku (BG1000 slot 8, the segment query's hit t): on "GROUND_ANA*", t's push becomes the pull
 * (GetPull__Q26BG10009ArijigokuCFRC3Vec's formula) scaled by 0.1 */
void BG1000::Arijigoku::OnSegmentHit(SegmentQuery* t)
{
    char* name = partName(t->part);
    if (FL_GlobMatch(groundName, name)) {
        Vec tp = t->pos;
        Vec v = scale(calc(this, tp), 0.1f);
        if (PSVECMag(&v) > 0.0f) {
            t->push = v;
        }
    }
}

/* km/h -> the game's speed unit: v * kmhNum() / kmhDen() (the same factors as BG4000::Bomb's) */
inline f32 kmhNum() { f32 unit = 1.0f; return unit * (UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(unit))); }
inline f32 kmhDen() { f32 unit = 1.0f; return unit * (UnitPow<-1>(0.016666668f) * (UnitPow<1>(unit) * UnitPow<0>(unit))); }
inline f32 kmh(f32 v) { f32 p = kmhNum(); f32 q = kmhDen(); f32 r = v * p / q; return r; }
inline Vec& operator*=(Vec& v, f32 s) { PSVECScale(&v, &v, s); return v; }
/* BG1000::Bomb::Bomb(void* desc, const Vec& pos, f32 angle, f32 scale): a sand shot thrown from pos at 'angle', its speed a
 * random pick in the BG1000Info sandShot ranges ('scale' scales the XZ part). The member ctors are the inlines below the
 * copy ctor's (they are defined here, before their first use). */
BG1000::Bomb::Bomb(void* desc, const Vec& pos, f32 angle, f32 scale)
    : CollSphere(4),
      model(desc),
      life(90), state(0), crashed(0)
{
    f32 t;
    f32 lo;
    f32 hi;
    FL_JObj_AddAnimByIndex(&model, 0, 1);
    HSD_ForeachAnim(model.jobj, 6, 0xFFFF, (void*)HSD_AObjSetRate, 1, 0.0);
    HSD_ForeachAnim(model.jobj, 6, 0xFFFF, (void*)HSD_AObjSetCurrentFrame, 1, 0.0);
    SetCenter(pos);
    SetRadius(0.5f);
    active = 0;
    t = BG1000_cos(angle);
    velocity.x = BG1000_sin(angle);
    velocity.y = 0.0f;
    velocity.z = t;
    lo = kmh(info()->sandShotMinSpeedXZ);
    hi = kmh(info()->sandShotMaxSpeedXZ);
    velocity *= scale * ((hi - lo) * HSD_Randf()) + lo;
    velocity *= scale;
    lo = kmh(info()->sandShotMinSpeedY);
    hi = kmh(info()->sandShotMaxSpeedY);
    velocity.y = (hi - lo) * HSD_Randf() + lo;
}

extern "C" f32 BG1000_cos(f32 x)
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

static inline void HSD_JObjSetTranslate(HSD_JObj* jobj, const Vec3* translate)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (translate == NULL) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate = *translate;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

/* BG1000::Bomb update: face the velocity, the fuse states, then fall, shadow and model follow until it crashes. */
void BG1000::Bomb::Update()
{
    Vec3 up;
    f32 h;
    CoursePerform* o;
    BG1000Info* p;
    CourseFactory* d;

    if (!(PSVECMag(&velocity) <= 0.0f)) {
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        Vec3 dir;
        dir.x = velocity.x;
        dir.y = velocity.y;
        dir.z = velocity.z;
        h = sqrtf(dir.x * dir.x + dir.z * dir.z);
        PSVECNormalize(&dir, &dir);
        FL_JObj_Roll(FL_JObj_FindJoint(&model, 0), &up, &dir, h);
    }
    switch (state) {
    case 0: {
        play(&effect1, 0x2774, FL_JObj_FindJoint(&model, 0));
        state = 1;
        break;
    }
    case 1:
        if (velocity.y < 0.0f) {
            active = 1;
            state = 2;
        }
        break;
    case 2:
        if (crashed == 1) {
            if (--life <= 0x50) {
                spin.armed = 0;
                state = 3;
            }
        }
        break;
    case 3:
        if (crashed == 1) {
            if (--life == 0) {
                state = 0x63;
            }
        }
        break;
    }
    if (crashed == 0) {
        o = (GetCourse(), CoursePerform_GetDesc());
        velocity.y -= 6.0f * (o->gravity / 3600.0f);
        if (GetCenter().y < -10.0f) {
            life = 0;
        }
        HSD_JObjSetTranslate(FL_JObj_FindJoint(&model, 0), &GetCenter());
        model.anim();
        d = GetCourseFactory();
        p = &BG1000_InfoIntense;
        if (d->yakumono == 1) {
            p = &BG1000_InfoNormal;
        }
        h = p->sandShotShadowRadius;
        {
            const Vec3& c = GetCenter();
            shadow.pos.x = c.x;
            shadow.pos.y = c.y;
            shadow.pos.z = c.z;
        }
        shadow.scale = h;
    }
}

/* BG1000::Bomb's CollSphere slot 9 (a ray hit): it crashes at the hit point */
void BG1000::Bomb::OnCourseHit(SegmentQuery* q)
{
    Vec3* d = &crashPos;
    Vec3* s = &q->pos;
    d->x = s->x;
    d->y = s->y;
    d->z = s->z;
    Crash();
}

/* BG1000::Bomb's CollSphere slot 10: it crashes where it is */
void BG1000::Bomb::OnSphereHit(CollSphere* other)
{
    const Vec3* s = &GetCenter();
    crashPos.x = s->x;
    crashPos.y = s->y;
    crashPos.z = s->z;
    Crash();
}

#define K0 0.0f
#define K1 1.0f
#define K68 3600.0f
#define K6C 1000.0f
#define K70 0.016666668f

static inline F32Value mkF1(f32 v)
{
    F32Value r;
    r.v = v;
    return r;
}

/* BG1000::Bomb crashes: stop effect1, burst effect0 at the center, sound, arm the sand spin there. */
void BG1000::Bomb::Crash()
{
    f32 k;
    f32 a;
    f32 b;
    f32 c;

    if (crashed != 0) {
        return;
    }
    crashed = 1;
    shadow.visible = 0;
    EffectHandle_Stop(&effect1, 0);
    EffectPos pos = *(EffectPos*)&GetCenter();
    EffectHandle_Kill(&effect0, 0);
    EffectSetAt(&effect0, 0x2777, 3, pos);
    SoundHandle_Play(&sound, SFX_a2d_map_larva_hit, &crashPos);
    spin.SetCenter(GetCenter());
    spin.SetRadius(info()->sandShotCrashRadius);
    spin.knockStun = (u32)info()->sandShotCrashStun;
    k = info()->sandShotCrashSpeed;
    f32 unit = 1.0f;
    a = unit * (UnitPow<-1>(K68) * (UnitPow<1>(K6C) * UnitPow<0>(unit)));
    b = unit * (UnitPow<-1>(K70) * (UnitPow<1>(unit) * UnitPow<0>(unit)));
    spin.knockSpeed = mkF1(k * a / b * (unit * (UnitPow<-1>(K68) * (UnitPow<1>(K6C) * UnitPow<0>(unit)))));
    spin.hitSpin = (s16)info()->sandShotSpinCount;
    spin.armed = 1;
    velocity.x = K0;
    velocity.y = K0;
    velocity.z = K0;
    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(&model, 0), 0x10);
}
#undef K0
#undef K1

/* Sabo's ctor: the model from desc, placed at j's world position */
BG1000::Sabo::Sabo(void* desc, HSD_JObj* j) : model(desc)
{
    Vec3 p;
    HSD_JObj* j2;
    Reset();
    HSD_JObjSetupMatrix(j);
    vset(&p, j->mtx[0][3], j->mtx[1][3], j->mtx[2][3]);
    j2 = FL_JObj_FindJoint(&this->model, 0);
    HSD_JObjSetTranslate(j2, &p);
    pos.x = p.x;
    pos.y = p.y;
    pos.z = p.z;
    FL_JObj_AddAnimByIndex(&this->model, 0, 1);
}

/* Sabo's start: a random animation rate and frame */
void BG1000::Sabo::Reset()
{
    f32 f;

    rate = 0.2f * HSD_Randf() + 0.9f;
    FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(&model, 0), 0xFFFF, rate);
    FL_JObj_SetAllAObjLoopRangeByFlags(FL_JObj_FindJoint(&model, 0), 0xFFFF, 0.0f, 120.0f);
    f = HSD_Randi(0x78);
    FL_JObj_SetAllAObjFrameByFlags(FL_JObj_FindJoint(&model, 0), 0xFFFF, f);
}

static inline void HSD_JObjGetTranslation(HSD_JObj* jobj, Vec3* t)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3E4, "jobj");
    }
    if (t == NULL) {
        __assert("jobj.h", 0x3E5, "translate");
    }
    t->x = jobj->translate.x;
    t->y = jobj->translate.y;
    t->z = jobj->translate.z;
}

/* Sabo's update */
void BG1000::Sabo::Update()
{
    Vec3 c;
    Vec3 b;
    Vec3 a;
    Vec3 v;

    v.x = v.y = v.z = 0.0f;
    HSD_JObjGetTranslation(FL_JObj_FindJoint(GetCourse()->model.ptr, 0), &v);
    a.x = v.x;
    a.y = v.y;
    a.z = v.z;
    b.x = pos.x;
    b.y = pos.y;
    b.z = pos.z;
    PSVECAdd(&b, &a, &b);
    c.x = b.x;
    c.y = b.y;
    c.z = b.z;
    HSD_JObjSetTranslate(FL_JObj_FindJoint(&model, 0), &c);
    if (BG1000_instance->sworm->state == 14) {
        FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(&model, 0), 0xFFFF, 3.0f * rate);
    } else {
        FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(&model, 0), 0xFFFF, rate);
    }
    model.anim();
}

/* the handles' and gimmicks' dtors, expanded in ~BG1000 */
inline BG1000::Kuzhashi::~Kuzhashi() {}
inline BG1000::KuzhashiHit::~KuzhashiHit() {}
inline BG1000::Sworm::~Sworm() {}
inline BG1000::Kuzyuka::~Kuzyuka() {}
inline BG1000::Kuziwa::~Kuziwa() {}

inline BG1000::~BG1000()
{
    u32 i;
    for (i = 0; i < kuzhashi.size; i++) {
        delete kuzhashi.data[i];
    }
    delete kuzhashiHit;
    delete sworm;
    delete kuzyuka;
    delete kuziwa;
    delete arijigoku;
    for (i = 0; i < sabo.size; i++) {
        delete sabo.data[i];
    }
    BG1000_instance = 0;
}

#define K20 0.0f
#define K24 1.0f
/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93). */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc) {
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        HSD_ASSERTSTR("object.h", 93, j->object.ref_count != HSD_OBJ_NOREF, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
    }
}
/* __ct__Q26BG10004BombFRCQ26BG10004Bomb = BG1000::Bomb::Bomb(const BG1000::Bomb&): the model, life, state,
 * crashed and x17C are copied, the shadow, the effects, the sound, crashPos and the spin are built new. */
inline BG1000::Bomb::Bomb(const BG1000::Bomb& o)
    : CollSphere(o), model(o.model),
      life(o.life), state(o.state), crashed(o.crashed), x17C(o.x17C)
{
}

/* the default again for the list functions, which are made here */

