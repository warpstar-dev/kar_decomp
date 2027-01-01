/* a2d_bga000.cpp: the machine course's policy BGA000 (propellers, the big gear with its sub gear, the Y and Z gears, the blade shards). */
#define FL_JOBJ_SELF void /* game/fl_jobj.h */
#include "types.h"
#include "msl/math_ppc.h"
#include "game/kar_vec.h"
#include "game/kar_cpp.h"
#include "game/heap.h"
#include "game/kar_vector.h"
#include "game/kar_list.h"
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
#include "game/a2d_sector.h"
#include "game/fl_jobj.h"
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
#include "msl/runtime.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_bga000.h"
#include "game/a2d_maplists.h"
#include "msl/trig_inline.h"
/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
extern "C" {
BGA000Info BGA000_InfoNormal = {0.0f, 0.65f, 97.0f, 20.0f, 0.09f, -1.5f, 1.525f, -2.0f, -2.0f, -2.0f, 8.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 26.999998f, {{0.0f, 50.0f, 0.0f}, {90.0f, 50.0f, 0.0f}, {180.0f, 100.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}}, 3.0f, 3.0f, 3.0f, 1.0f, 2.0f, 1.0f, 20.0f, 21.0f, 120.0f, 150.0f, 1.5f, 20.0f, 8.0f, 1.0f, 180.0f, {0.003f, 0.01f, 0.03f}};
BGA000Info BGA000_InfoIntense = {0.0f, 0.75f, 97.0f, 45.0f, 0.12f, -1.5f, 1.695f, -2.0f, -2.0f, -2.0f, 6.0f, -1.2f, 1.2f, -1.2f, 1.2f, -1.2f, 24.999998f, {{0.0f, 50.0f, 0.0f}, {90.0f, 50.0f, 0.0f}, {180.0f, 100.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}}, 3.0f, 3.0f, 3.0f, 1.0f, 2.0f, 1.0f, 20.0f, 21.0f, 120.0f, 150.0f, 1.5f, 20.0f, 12.0f, 2.0f, 180.0f, {0.003f, 0.01f, 0.03f}};
}

inline Course* course() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
inline CourseFactory* courseFactory() { return dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance); }

/* jobj.h's inlines as this file has them */
static inline bool JObjMtxIsDirty(HSD_JObj* jobj)
{
    bool result;
    if (jobj == NULL) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    result = false;
    if (!(jobj->flags & 0x800000) && (jobj->flags & 0x40)) {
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

static inline void JObjGetTranslation(HSD_JObj* jobj, Vec3* translate)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3e4, "jobj");
    }
    if (translate == NULL) {
        __assert("jobj.h", 0x3e5, "translate");
    }
    translate->x = jobj->translate.x;
    translate->y = jobj->translate.y;
    translate->z = jobj->translate.z;
}

static inline void JObjCopyTranslation(HSD_JObj* jobj, Vec3* translate)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3E4, "jobj");
    }
    if (translate == NULL) {
        __assert("jobj.h", 0x3E5, "translate");
    }
    *translate = jobj->translate;
}

static inline f32 JObjGetTranslationY(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3FD, "jobj");
    }
    return jobj->translate.y;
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
    if (!(jobj->flags & 0x02000000)) {
        JObjSetMtxDirty(jobj);
    }
}

static inline void JObjSetTranslateCopy(HSD_JObj* jobj, Vec3* translate)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (translate == NULL) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate = *translate;
    if (!(jobj->flags & 0x02000000)) {
        JObjSetMtxDirty(jobj);
    }
}

static inline void JObjSetTranslateY(HSD_JObj* jobj, f32 y)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3C6, "jobj");
    }
    jobj->translate.y = y;
    if (!(jobj->flags & 0x02000000)) {
        JObjSetMtxDirty(jobj);
    }
}

static inline f32 JObjGetRotationX(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x2ec, "jobj");
    }
    return jobj->rotate.x;
}

static inline void JObjSetRotationX(HSD_JObj* jobj, f32 v)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x2a4, "jobj");
    }
    if (jobj->flags & 0x20000) {
        __assert("jobj.h", 0x2a5, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    }
    jobj->rotate.x = v;
    if (!(jobj->flags & 0x2000000)) {
        JObjSetMtxDirty(jobj);
    }
}

static inline f32 JObjGetRotationY(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x2FA, "jobj");
    }
    return jobj->rotate.y;
}

static inline void JObjSetRotationY(HSD_JObj* jobj, f32 y)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x2B8, "jobj");
    }
    if (jobj->flags & 0x20000) {
        __assert("jobj.h", 0x2B9, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    }
    jobj->rotate.y = y;
    if (!(jobj->flags & 0x02000000)) {
        JObjSetMtxDirty(jobj);
    }
}

static inline f32 JObjGetRotationZ(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x308, "jobj");
    }
    return jobj->rotate.z;
}

static inline void JObjSetRotationZ(HSD_JObj* jobj, f32 v)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x2cc, "jobj");
    }
    if (jobj->flags & 0x20000) {
        __assert("jobj.h", 0x2cd, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    }
    jobj->rotate.z = v;
    if (!(jobj->flags & 0x2000000)) {
        JObjSetMtxDirty(jobj);
    }
}

extern "C" BGA000Info* BGA000_GetInfo(void)
{
    CourseFactory* o = courseFactory();
    return (o->yakumono == 1) ? &BGA000_InfoNormal : &BGA000_InfoIntense;
}

extern "C" BGA000Info* BGA000_GetInfoByIndex(u32 i)
{
    return i == 0 ? &BGA000_InfoNormal : &BGA000_InfoIntense;
}

static inline void PRINTF(char* name, f32 v)
{
    OSReport("    ");
    OSReport("/// %s\n", name);
    OSReport("    ");
    OSReport("%ff,\n", v);
}

static inline void printIndent(u32 n)
{
    u32 i;
    for (i = 0; i < n; i++) {
        OSReport("    ");
    }
}

extern "C" void BGA000_PrintInfo(BGA000Info* info)
{
    u32 i;

    OSReport("/// BGA000情報\n");
    OSReport("static BGA000Info   infoDesc = {\n");
    PRINTF("ビッグギアの自動減速度", info->bigGearDecel);
    PRINTF("ビッグギアのプッシュ時プレイヤー速度の加算率[%]", info->bigGearPushPlayerRate);
    PRINTF("ビッグギアのプッシュ時ギア速度の乗算率[%]", info->bigGearPushGearRate);
    PRINTF("ビッグギア床速度係数", info->bigGearFloorSpeedCoef);
    PRINTF("ビッグギア最高速度", info->bigGearMaxSpeed);
    PRINTF("ビッグ補助ギアのギア比", info->bigSubGearRatio);
    PRINTF("Y軸ギアの衝突時ギア速度の加算率[%]", info->yGearHitSpeedRate);
    PRINTF("Y軸ギアA(下)のギア比", info->yGearARatio);
    PRINTF("Y軸ギアB(中)のギア比", info->yGearBRatio);
    PRINTF("Y軸ギアC(上)のギア比", info->yGearCRatio);
    PRINTF("Z軸ギア床速度係数", info->zGearFloorSpeedCoef);
    PRINTF("Z軸ギアAAのギア比", info->zGearAARatio);
    PRINTF("Z軸ギアABのギア比", info->zGearABRatio);
    PRINTF("Z軸ギアBAのギア比", info->zGearBARatio);
    PRINTF("Z軸ギアBBのギア比", info->zGearBBRatio);
    PRINTF("Z軸ギアBCのギア比", info->zGearBCRatio);
    PRINTF("プロペラの風力[km/h]", info->propellerWind);
    OSReport("    ");
    OSReport("/// プロペラのカービィ方向による風力補正[%]\n");
    OSReport("    ");
    OSReport("{\n");
    for (i = 0; i < (u32)countOf(info->propellerWindDir, 5); i++) {
        printIndent(2);
        OSReport("%ff, %ff, %ff,\n", info->propellerWindDir[i].x, info->propellerWindDir[i].y, info->propellerWindDir[i].z);
    }
    OSReport("    ");
    OSReport("},\n");
    PRINTF("プロペラAの半径[m]", info->propellerARadius);
    PRINTF("プロペラBの半径[m]", info->propellerBRadius);
    PRINTF("プロペラCの半径[m]", info->propellerCRadius);
    PRINTF("プロペラA風力の高さ[m]", info->propellerAHeight);
    PRINTF("プロペラB風力の高さ[m]", info->propellerBHeight);
    PRINTF("プロペラC風力の高さ[m]", info->propellerCHeight);
    PRINTF("ハネ破片の最低水平初速度[km/h]", info->bladeShardMinSpeedH);
    PRINTF("ハネ破片の最高水平初速度[km/h]", info->bladeShardMaxSpeedH);
    PRINTF("ハネ破片の最低垂直初速度[km/h]", info->bladeShardMinSpeedV);
    PRINTF("ハネ破片の最高垂直初速度[km/h]", info->bladeShardMaxSpeedV);
    PRINTF("ハネ破片の重力加速度倍率", info->bladeShardGravityScale);
    PRINTF("ハネ破壊速度[km/h]", info->bladeBreakSpeed);
    PRINTF("ハネ破壊ヒットストップ[f]", info->bladeBreakHitStop);
    PRINTF("ハネ出現枚数", info->bladeCount);
    PRINTF("次のハネが発生するまでの時間[f]", info->bladeRespawnTime);
    OSReport("    ");
    OSReport("/// ギア駆動音に対するギア速度係数\n");
    OSReport("    ");
    OSReport("{");
    for (i = 0; i < (u32)countOf(info->propellerWindDir, 5); i++) {
        OSReport("%ff, ", info->gearSoundSpeedCoef[i]);
    }
    OSReport("},\n");
    OSReport("};\n");
}

BGA000* BGA000_instance; /* set by the ctor, cleared by the dtor */

inline FL_JObj* courseModel() { return course()->model.ptr; }
/* BGA000_GetInfo inlined: BGA000_InfoNormal / BGA000_InfoIntense */
inline BGA000Info* tbl()
{
    if (courseFactory()->yakumono == 1) {
        return &BGA000_InfoNormal;
    }
    return &BGA000_InfoIntense;
}

/* the same with the model held in a local, for the big sub gear */
inline FL_JObj* courseModelLocal()
{
    FL_JObj* m = course()->model.ptr;
    return m;
}

inline void storeGear(BGA000_BigSubGear*& slot, BGA000_BigSubGear* gear) { slot = gear; }

BGA000::BGA000()
{
    BGA000_instance = this;
    propellers.reserve(3);
    propellers.push_back(new BGA000_Pera(Course_ControlPolicy_FindPart(this, "PERA_A*"), FL_JObj_FindJoint(courseModel(), "PERA_AS*"), "PERA_AN*", "GROUND_PERA_A*", &tbl()->propellerARadius, &tbl()->propellerAHeight, 0));
    propellers.push_back(new BGA000_Pera(Course_ControlPolicy_FindPart(this, "PERA_B*"), FL_JObj_FindJoint(courseModel(), "PERA_BS*"), "PERA_BN*", "GROUND_PERA_B*", &tbl()->propellerBRadius, &tbl()->propellerBHeight, 1));
    propellers.push_back(new BGA000_Pera(Course_ControlPolicy_FindPart(this, "PERA_C*"), FL_JObj_FindJoint(courseModel(), "PERA_CS*"), "PERA_CN*", "GROUND_PERA_C*", &tbl()->propellerCRadius, &tbl()->propellerCHeight, 2));
    bigGear = new BGA000_BigGear(FL_JObj_FindJoint(courseModel(), "BIGGEAR*"), "GROUND_BIGGEAR*");
    storeGear(bigSubGear, new BGA000_BigSubGear(FL_JObj_FindJoint(courseModelLocal(), "BIGGEARSUB*"), &tbl()->bigSubGearRatio));
    ygears.reserve(3);
    ygears.push_back(new Ygear(FL_JObj_FindJoint(courseModel(), "YGEAR_A*"), 0, &tbl()->yGearARatio));
    ygears.push_back(new Ygear(FL_JObj_FindJoint(courseModel(), "YGEAR_B*"), 1, &tbl()->yGearBRatio));
    ygears.push_back(new Ygear(FL_JObj_FindJoint(courseModel(), "YGEAR_C*"), 2, &tbl()->yGearCRatio));
    zgears.reserve(5);
    zgears.push_back(new Zgear(FL_JObj_FindJoint(courseModel(), "ZGEAR_AA*"), "GROUND_ZGEAR_AA*", &tbl()->zGearAARatio));
    zgears.push_back(new Zgear(FL_JObj_FindJoint(courseModel(), "ZGEAR_AB*"), "GROUND_ZGEAR_AB*", &tbl()->zGearABRatio));
    zgears.push_back(new Zgear(FL_JObj_FindJoint(courseModel(), "ZGEAR_BA*"), "GROUND_ZGEAR_BA*", &tbl()->zGearBARatio));
    zgears.push_back(new Zgear(FL_JObj_FindJoint(courseModel(), "ZGEAR_BB*"), "GROUND_ZGEAR_BB*", &tbl()->zGearBBRatio));
    zgears.push_back(new Zgear(FL_JObj_FindJoint(courseModel(), "ZGEAR_BC*"), "GROUND_ZGEAR_BC*", &tbl()->zGearBCRatio));
    shardDesc[0] = Course_ControlPolicy_FindPart(this, "HAHEN_A*")->desc;
    shardDesc[1] = Course_ControlPolicy_FindPart(this, "HAHEN_B*")->desc;
    shardDesc[2] = Course_ControlPolicy_FindPart(this, "HAHEN_C*")->desc;
    shardDesc[3] = Course_ControlPolicy_FindPart(this, "HAHEN_D*")->desc;
    bladeBreakCount[0] = 0;
    bladeBreakCount[1] = 0;
    bladeBreakCount[2] = 0;
    bladeBreakCount[3] = 0;
    propellerToggleCount[0] = 0;
    propellerToggleCount[1] = 0;
    propellerToggleCount[2] = 0;
    propellerToggleCount[3] = 0;
    Reset();
}

void BGA000::Reset()
{
    kar::for_each(propellers.data, propellers.data + propellers.size, kar::mem_fun(&BGA000_Pera::Reset));
    bigGear->Reset();
    bigSubGear->Reset();
    kar::for_each(ygears.data, ygears.data + ygears.size, kar::mem_fun(&BGA000::Ygear::Reset));
    kar::for_each(zgears.data, zgears.data + zgears.size, kar::mem_fun(&BGA000::Zgear::Reset));
}

void BGA000::Update()
{
    kar::for_each(propellers.data, propellers.data + propellers.size, kar::mem_fun(&BGA000_Pera::Update));
    bigGear->Update();
    bigSubGear->Update();
    kar::for_each(ygears.data, ygears.data + ygears.size, kar::mem_fun(&BGA000::Ygear::Update));
    kar::for_each(zgears.data, zgears.data + zgears.size, kar::mem_fun(&BGA000::Zgear::Update));
    {
        ShardList::iterator it = shards.begin();
        ShardList::iterator end = shards.end();
        for (; it != end; ++it) {
            it->Update();
        }
    }
    shards.remove_if(kar::mem_fun_ref(&BGA000::Hahen::IsDead));
}

/* the shards' remove_if predicate (Update passes its member pointer) */
bool BGA000::Hahen::IsDead()
{
    return fallen;
}

void BGA000::Draw()
{
    kar::for_each(propellers.data, propellers.data + propellers.size, kar::mem_fun(&BGA000_Pera::Draw));
    ShardList& list = shards;
    kar::for_each(list.begin(), list.end(), kar::mem_fun_ref(&BGA000::Hahen::Draw));
}

void BGA000::Hahen::Draw()
{
    model.disp();
}

void BGA000::OnWallHit(WallQuery* a)
{
    u32 i;
    for (i = 0; i < ygears.size; i++) {
        ygears.data[i]->OnWallHit(a);
    }
}

void BGA000::OnGroundHit(GroundQuery* q)
{
    u32 i;
    if (q->height < 1.0f) {
        bigGear->OnGroundHit(q);
        for (i = 0; i < zgears.size; i++) {
            zgears.data[i]->OnGroundHit(q);
        }
        for (i = 0; i < propellers.size; i++) {
            propellers.data[i]->OnGroundHit(q);
        }
    }
}

void BGA000::OnSegmentHit(SegmentQuery* q)
{
    u32 i;
    bigGear->OnSegmentHit(q);
    for (i = 0; i < ygears.size; i++) {
        ygears.data[i]->OnSegmentHit(q);
    }
    for (i = 0; i < zgears.size; i++) {
        zgears.data[i]->OnSegmentHit(q);
    }
}

inline SimpleShadowMgr::Shadow::~Shadow() {}

BGA000_Pera::BGA000_Pera(FL_JObj* model, HSD_JObj* switchJoint, char* name, char* groundName, f32* radius, f32* height, s32 kind)
    : model(model), switchJoint(switchJoint), x8(FL_JObj_FindJoint(model, name)), groundName(groundName),
      timer(0.0f), kind(kind), radius(radius), height(height)
{
    HSD_JObj* p;
    p = FL_JObj_FindJoint(this->model, 0);
    if (!p) __assert("jobj.h", 0x3e4, "jobj");
    if (!&soundPos) __assert("jobj.h", 0x3e5, "translate");
    soundPos.x = p->translate.x;
    soundPos.y = p->translate.y;
    soundPos.z = p->translate.z;
    Reset();
}

void BGA000_Pera::Reset()
{
    state = 0;
    trigger = 0;
    HSD_ForeachAnim(model->jobj, 6, 0xffff, HSD_AObjSetRate, 1, 0.0);
    if (BGA000_instance->GetYakumono()) {
        SetAnim(0);
    } else {
        SetAnim(4);
    }
    blow.armed = 0;
}

/* expanded in Update */
static void playAnim(BGA000_Pera* p, const char* name)
{
    FL_JObj_AddAnimByName(p->model, name, 1);
    HSD_ForeachAnim(p->model->jobj, 6, 0xffff, HSD_AObjSetCurrentFrame, 1, 0.0);
    HSD_ForeachAnim(p->model->jobj, 6, 0xffff, HSD_AObjSetRate, 1, 1.0);
}

u32 BGA000_Pera::SetAnim(s32 mode)
{
    f32 a;
    f32 b;
    switch (mode) {
    case 0:
        a = 1.0f;
        b = 16.0f;
        break;
    case 1:
        a = 17.0f;
        b = 32.0f;
        break;
    case 2:
        a = 33.0f;
        b = 48.0f;
        break;
    case 3:
        a = 49.0f;
        b = 64.0f;
        break;
    case 4:
        a = 65.0f;
        b = 80.0f;
        break;
    }
    FL_JObj_SetAllAObjLoopRangeByFlags(switchJoint, 0xffff, a, b);
    FL_JObj_SetAllAObjFrameByFlags(switchJoint, 0xffff, a);
    FL_JObj_SetAllAObjRateByFlags(switchJoint, 0xffff, 1.0f);
    return b - a;
}

static inline BGA000Info* getParams(void) {
    return courseFactory()->yakumono == 1 ? &BGA000_InfoNormal : &BGA000_InfoIntense;
}

static inline void setSize(BGA000_Pera* p, F32Value a, F32Value b) { p->blow.startSpeed = a; p->blow.endSpeed = b; }

static inline void setRange(BGA000_Pera* p, f32 a, f32 b)
{
    FL_JObj_SetAllAObjLoopRangeByFlags(p->switchJoint, 0xffff, a, b);
    FL_JObj_SetAllAObjFrameByFlags(p->switchJoint, 0xffff, a);
    FL_JObj_SetAllAObjRateByFlags(p->switchJoint, 0xffff, 1.0f);
}

static inline void reset(BGA000_Pera* p)
{
    p->state = 0;
    p->trigger = 0;
    HSD_ForeachAnim(p->model->jobj, 6, 0xffff, HSD_AObjSetRate, 1, 0.0);
    if (BGA000_instance->GetYakumono()) {
        setRange(p, 1.0f, 16.0f);
    } else {
        setRange(p, 65.0f, 80.0f);
    }
    p->blow.armed = 0;
}

static inline f32 animLength(BGA000_Pera* p)
{
    return FL_JObj_GetMaxAObjEndFrame(FL_JObj_FindJoint(p->model, 0));
}

void BGA000_Pera::Update()
{
    const char* name;

    model->anim();
    if (BGA000_instance->GetYakumono()) {
        f32 base = getParams()->propellerWind;
        setSize(this, UnitKmPerHour(base), UnitKmPerHour(base));
        blow.SetRadii(*radius, *radius);
        {
            Vec a;
            Vec b;
            JObjCopyTranslation(FL_JObj_FindJoint(model, 0), &a);
            a.y += *height;
            b = a;
            b.x = 40.0f;
            blow.SetEnds(a, b);
        }
        if (timer > 0.0f) {
            timer -= 1.0f;
        }
        switch (state) {
        case 0:
            state = 1;
            trigger = 0;
            break;
        case 1:
            if (trigger) {
                setRange(this, 17.0f, 32.0f);
                {
                    f32 t = 15.0f; /* a literal (u32)15.0f folds; the original converts at run time */
                    timer = (u32)t;
                }
                SoundHandle_Play(&switchSound, SFX_a2d_map_etc_switch, &switchJoint->translate);
                state = 2;
            }
            break;
        case 2:
            if (timer <= 0.0f) {
                setRange(this, 33.0f, 48.0f);
                switch (kind) {
                case 0: name = "AC_PERA_A_START"; break;
                case 1: name = "AC_PERA_B_START"; break;
                case 2: name = "AC_PERA_C_START"; break;
                }
                playAnim(this, name);
                AudienceHandle_Play(&audience, 0, 1);
                SoundHandle_Play(&startSound, SFX_a2d_map_fan_start, &soundPos);
                timer = animLength(this);
                state = 10;
            }
            break;
        case 10:
            if (timer <= 0.0f) {
                switch (kind) {
                case 0: name = "AC_PERA_A_LOOP"; break;
                case 1: name = "AC_PERA_B_LOOP"; break;
                case 2: name = "AC_PERA_C_LOOP"; break;
                }
                playAnim(this, name);
                timer = animLength(this);
                trigger = 0;
                blow.armed = 1;
                SoundHandle_Play(&loopSound, SFX_a2d_map_machine_kaze_lp, 0);
                state = 20;
            }
            break;
        case 20:
            if (timer <= 0.0f) {
                timer += animLength(this);
            }
            if (trigger) {
                setRange(this, 49.0f, 64.0f);
                {
                    f32 t = 15.0f; /* a literal (u32)15.0f folds; the original converts at run time */
                    timer = (u32)t;
                }
                SoundHandle_Play(&switchSound, SFX_a2d_map_etc_switch, &switchJoint->translate);
                SoundHandle_Stop(&loopSound);
                state = 21;
            }
            break;
        case 21:
            if (timer <= 0.0f) {
                setRange(this, 1.0f, 16.0f);
                blow.armed = 0;
                state = 22;
            }
            break;
        case 22:
            if (timer <= 0.0f) {
                switch (kind) {
                case 0: name = "AC_PERA_A_END"; break;
                case 1: name = "AC_PERA_B_END"; break;
                case 2: name = "AC_PERA_C_END"; break;
                }
                playAnim(this, name);
                timer = animLength(this);
                state = 30;
            }
            break;
        case 30:
            if (timer <= 0.0f) {
                reset(this);
            }
            break;
        }
    }
}

void BGA000_Pera::Draw()
{
    model->disp();
}

/* the name of the part that was hit */
static inline const char* getname(CollHit* t)
{
    const char* s = t->part->ref->src[-1];
    return s ? s : "";
}
void BGA000_Pera::OnGroundHit(GroundQuery* t)
{
    if (trigger == 0 && FL_GlobMatch(groundName, getname(t))) {
        KirbyHandle* o = t->kirby;
        if (o->IsPushing() == 1) {
            trigger = 1;
            if (o->IsHumanControlled()) {
                if (state == 1 || state == 0x14) {
                    s32 i = o->GetPlayer();
                    if (BGA000_instance->propellerToggleCount[i] < 0xff) {
                        BGA000_instance->propellerToggleCount[i]++;
                    }
                }
            }
        }
    }
}

BGA000_BigGear::BGA000_BigGear(HSD_JObj* j, char* name) : jobj(j), pos(0.0f), name(name)
{
    JObjGetTranslation(jobj, &pos);
    HSD_JObjRemoveAnimAll(jobj);
    Reset();
}

void BGA000_BigGear::Reset()
{
    x18 = 0;
    prevSpeed = 0.0f;
    speed = 0.0f;
}

static inline BGA000Info* getParam(void)
{
    return courseFactory()->yakumono == 1 ? &BGA000_InfoNormal : &BGA000_InfoIntense;
}

void BGA000_BigGear::Update()
{
    f32 d;
    f32 r;
    f32 a;

    d = 0.0001f * getParam()->bigGearDecel;
    if (speed > 0.0f) {
        speed -= d;
        if (speed < 0.0f) {
            speed = 0.0f;
        }
    } else if (speed < 0.0f) {
        speed += d;
        if (speed > 0.0f) {
            speed = 0.0f;
        }
    }
    r = HSD_JObjGetRotationY(jobj);
    r += speed;
    if (r > 6.283185307179586) {
        r -= 6.283185307179586;
    }
    if (r < -6.283185307179586) {
        r += 6.283185307179586;
    }
    JObjSetRotationY(jobj, r);
    if (speed != prevSpeed) {
        { f64 t = __fabs(speed); a = t; }
        if (a >= getParam()->gearSoundSpeedCoef[2]) {
            if (soundId != SFX_a2d_map_machine_move3_lp) {
                SoundHandle_Play(&sound, SFX_a2d_map_machine_move3_lp, 0);
                soundId = SFX_a2d_map_machine_move3_lp;
            }
        } else if (a >= getParam()->gearSoundSpeedCoef[1]) {
            if (soundId != SFX_a2d_map_machine_move2_lp) {
                SoundHandle_Play(&sound, SFX_a2d_map_machine_move2_lp, 0);
                soundId = SFX_a2d_map_machine_move2_lp;
            }
        } else if (a >= getParam()->gearSoundSpeedCoef[0]) {
            if (soundId != SFX_a2d_map_machine_move1_lp) {
                SoundHandle_Play(&sound, SFX_a2d_map_machine_move1_lp, 0);
                soundId = SFX_a2d_map_machine_move1_lp;
            }
        } else if (soundId != 0) {
            SoundHandle_Stop(&sound);
            soundId = 0;
        }
    }
    prevSpeed = speed;
}

static inline Vec operator-(Vec a, const Vec3& b)
{
    PSVECSubtract((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

static inline BGA000Info* GetTbl()
{
    CourseFactory* md = courseFactory();
    BGA000Info* tbl = &BGA000_InfoIntense;
    if (md->yakumono == 1) {
        tbl = &BGA000_InfoNormal;
    }
    return tbl;
}

static inline CourseFactory* GetMode()
{
    return courseFactory();
}

#define TBL() ((GetMode()->yakumono == 1) ? &BGA000_InfoNormal : &BGA000_InfoIntense)

static inline Vec Cross(Vec a, const Vec& b)
{
    PSVECCrossProduct((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

static inline void SafeNormalize(Vec* v)
{
    if (!(PSVECMag((Vec3*)v) <= 0.0f)) {
        PSVECNormalize((Vec3*)v, (Vec3*)v);
    }
}

void BGA000_BigGear::OnGroundHit(GroundQuery* arg)
{
    KirbyHandle* obj;
    const char* nm;
    f32 dot;
    f32 mag;

    if (BGA000_instance->GetYakumono() == 0) {
        return;
    }
    nm = getname(arg);
    if (!FL_GlobMatch(name, nm)) {
        return;
    }
    obj = arg->kirby;
    if (obj == NULL) {
        return;
    }
    if (!obj->IsPushing()) {
        return;
    }
    {
        f32 x = arg->pos.x; f32 y = arg->pos.y; f32 z = arg->pos.z;
        Vec d = Vec(x, y, z) - pos;
        Vec n(d);
        n.y = 0.0f;
        SafeNormalize(&n);
        {
            {
                Vec c = Cross(Vec(0.0f, 1.0f, 0.0f), n);
                SafeNormalize(&c);
                {
                    Vec u(obj->GetVel());
                    SafeNormalize(&u);
                    dot = PSVECDotProduct((Vec3*)&c, (Vec3*)&u);
                }
            }
        }
    }
    mag = PSVECMag(&obj->GetVel());
    speed = speed * (0.01f * TBL()->bigGearPushGearRate);
    AddSpeed(0.01f * (mag * dot * TBL()->bigGearPushPlayerRate));
}

static inline Vec operator*(Vec a, f32 s)
{
    PSVECScale((Vec3*)&a, (Vec3*)&a, s);
    return a;
}
static inline Vec scaleFloorVel(Vec a)
{
    PSVECScale((Vec3*)&a, (Vec3*)&a, 0.05f);
    return a;
}
void BGA000_BigGear::OnSegmentHit(SegmentQuery* t)
{
    if (FL_GlobMatch(name, getname(t))) {
        Vec d = scaleFloorVel(GetFloorVel(static_cast<const Vec&>(t->pos)));
        if (PSVECMag((Vec3*)&d) > 0.0f) {
            t->push.x = d.x;
            t->push.y = d.y;
            t->push.z = d.z;
        }
    }
}

static inline Vec cross(Vec a, const Vec& b)
{
    PSVECCrossProduct((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

/* the big gear's floor push at p (OnSegmentHit__14BGA000_BigGearFP12SegmentQuery): the horizontal offset from its centre turned a quarter round, scaled by
 * its distance and speed */
Vec BGA000_BigGear::GetFloorVel(const Vec& p) const
{
    Vec v = p - pos;
    f32 len;
    BGA000Info* prm;

    v.y = 0.0f;
    if (!(PSVECMag((Vec3*)&v) <= 0.0f)) {
        len = PSVECMag((Vec3*)&v);
        PSVECNormalize((Vec3*)&v, (Vec3*)&v);
        {
            f32 r = speed;
            v = cross(Vec(0.0f, 1.0f, 0.0f), v) * len * r;
        }
        {
            CourseFactory* m = courseFactory();
            PSVECScale((Vec3*)&v, (Vec3*)&v, (m->yakumono == 1 ? &BGA000_InfoNormal : &BGA000_InfoIntense)->bigGearFloorSpeedCoef);
        }
    }
    return v;
}

void BGA000_BigGear::AddSpeed(f32 d)
{
    BGA000Info* t;
    f32 lim;
    speed += d;
    t = (courseFactory()->yakumono == 1) ? &BGA000_InfoNormal : &BGA000_InfoIntense;
    lim = t->bigGearMaxSpeed;
    if (speed > lim) {
        speed = lim;
    }
    lim = -lim;
    if (speed < lim) {
        speed = lim;
    }
}

BGA000_BigSubGear::BGA000_BigSubGear(HSD_JObj* j, f32* ratio) : jobj(j), pos(0.0f), ratio(ratio)
{
    JObjGetTranslation(jobj, &pos);
    HSD_JObjRemoveAnimAll(jobj);
    Reset();
}

void BGA000_BigSubGear::Reset()
{
}

void BGA000_BigSubGear::Update()
{
    f32 d = BGA000_instance->bigGear->speed;
    d *= *ratio;
    JObjSetRotationX(jobj, d + JObjGetRotationX(jobj));
}

BGA000::Ygear::Ygear(HSD_JObj* jobj, s32 kind, f32* ratio)
    : jobj(jobj), pos(0.0f), ratio(ratio), x38(0.0f), hitNormal(0.0f), kind(kind), breakPos(0.0f)
{
    HSD_JObjRemoveAnimAll(this->jobj);
    Init();
}

/* Each Y gear's four blade joints (blade, found by Init__Q26BGA0005YgearFv) and the wall joint patterns that
 * OnWallHit__Q26BGA0005YgearFP9WallQuery matches against what hit them (wall) */
const BGA000::Ygear::Blade StructWithStructs_8[3][4] = {
    {{"YGEARHANE_A1*", "WALL_A1*"}, {"YGEARHANE_A3*", "WALL_A3*"}, {"YGEARHANE_A2*", "WALL_A2*"}, {"YGEARHANE_A4*", "WALL_A4*"}},
    {{"YGEARHANE_B1*", "WALL_B1*"}, {"YGEARHANE_B3*", "WALL_B3*"}, {"YGEARHANE_B2*", "WALL_B2*"}, {"YGEARHANE_B4*", "WALL_B4*"}},
    {{"YGEARHANE_C1*", "WALL_C1*"}, {"YGEARHANE_C3*", "WALL_C3*"}, {"YGEARHANE_C2*", "WALL_C2*"}, {"YGEARHANE_C4*", "WALL_C4*"}},
};
static inline HSD_JObj* findJObj(char* name) {
    struct Course* h = course();
    return (HSD_JObj*)FL_JObj_FindJoint(h->model.ptr, name);
}

void BGA000::Ygear::Init()
{
    u32 i;
    HSD_JObj* j;

    JObjGetTranslation(jobj, &pos);
    for (i = 0; i < 4; i++) {
        bladeUp[i] = 0;
        j = findJObj(StructWithStructs_8[kind][i].blade);
        blades[i] = j;
        if (j == NULL) {
            __assert("jobj.h", 0x3FD, "jobj");
        }
        bladeY[i] = j->translate.y;
        JObjSetTranslateY(j, bladeY[i] - 5.0f);
    }
    switch (kind) {
    case 0:
        groundName = "GROUND_YGEAR_A*";
        break;
    case 1:
        groundName = "GROUND_YGEAR_B*";
        break;
    case 2:
        groundName = "GROUND_YGEAR_C*";
        break;
    }
    Reset();
}

/* BGA000::Ygear's reset (BGA000's Reset calls it through its member pointer; the ctor's last call) */
void BGA000::Ygear::Reset()
{
    s32 i;
    for (i = 0; i < 4; i++) {
        x6C[i] = 0;
        broken[i] = 0;
        respawnTimer[i] = 0;
    }
    bladeNum = 0;
}

inline Quake* GetQuake() { return dynamic_cast<Quake*>(Singleton<Quake>::instance); }

/* set(id, 3 = at a fixed position): the position is passed by value and set() gets its copy's address */
static inline void setAt(EffectHandle* e, s32 id, Vec3 pos)
{
    EffectHandle_Set(e, id, 3, 0, &pos, 0);
}

#define RESET() for (k = 0; k < 4; k++) { if (bladeUp[k] == 0) { respawnTimer[k] = getParam()->bladeRespawnTime; } }
void BGA000::Ygear::Update()
{
    u32 i;

    f32 r = BGA000_instance->bigGear->speed;
    u32 k;
    r *= *ratio;
    r += JObjGetRotationY(jobj);
    JObjSetRotationY(jobj, r);
    if (BGA000_instance->GetYakumono() == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (bladeUp[i] != 0) {
            HSD_JObj* j = blades[i];
            if (broken[i] != 0) {
                broken[i] = 0;
                breakPos = Vec(j->mtx[0][3], j->mtx[1][3], j->mtx[2][3]);
                for (k = 0; k < 4; k++) {
                    if (0x18 - BGA000_instance->shards.size()) {
                        BGA000_instance->shards.push_back(BGA000::Hahen(BGA000_instance->shardDesc[k], breakPos));
                    }
                }
                JObjSetTranslateY(j, bladeY[i] - 5.0f);
                bladeUp[i] = 0;
                bladeNum--;
                RESET();
                {
                    Vec3 v = breakPos;
                    EffectHandle_Kill(&effects[i], 0);
                    setAt(&effects[i], 0x2AFC, v);
                }
                SoundHandle_Play(&sounds[i], SFX_a2d_map_machine_obj_crash, &breakPos);
                Quake_StartMid(GetQuake());
            } else {
                f32 y = (1.0f / 24.0f) + JObjGetTranslationY(j);
                if (y > bladeY[i]) {
                    y = bladeY[i];
                }
                JObjSetTranslateY(j, y);
            }
        } else if (0.0f != BGA000_instance->bigGear->speed) {
            if (respawnTimer[i] != 0) {
                respawnTimer[i]--;
            }
            if (bladeNum < (u32)getParam()->bladeCount && respawnTimer[i] == 0) {
                u32 n;
                for (n = 0; n < 4; n++) {
                    if (bladeUp[n] == 0) {
                        break;
                    }
                }
                if (n < 4) {
                    bladeUp[n] = 1;
                    broken[n] = 0;
                    bladeNum++;
                }
                RESET();
            }
        }
    }
}

static inline void* nameOf(void* p)
{
    void* n = *(void**)((u8*)p - 4);
    if (n != NULL) {
        return n;
    }
    return "";
}

static inline BGA000Info* rate()
{
    CourseFactory* m = courseFactory();
    BGA000Info* p = &BGA000_InfoIntense;
    if (m->yakumono == 1) {
        p = &BGA000_InfoNormal;
    }
    return p;
}

static inline Vec copyOf(Vec o)
{
    return o;
}

static inline KirbyHandle* getB(WallQuery* a)
{
    KirbyHandle* b = a->kirby;
    return b;
}

static inline Vec sub(Vec a, const Vec3& b)
{
    PSVECSubtract((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

void BGA000::Ygear::OnWallHit(WallQuery* arg)
{
    u32 i;

    for (i = 0; i < 4; i++) {
        void* nm = nameOf(arg->part->ref->src);
        if (FL_GlobMatch(StructWithStructs_8[kind][i].wall, (char*)nm) != 0) {
            KirbyHandle* b = getB(arg);
            hitNormal = arg->nrm;
            Vec n(b->GetVel());
            if (PSVECDotProduct(&hitNormal, (Vec3*)&n) < 0.0f) {
                BGA000_BigGear* r;
                f32 lim;
                f32 a;
                f32 t1;
                f32 t2;
                Vec e = sub(copyOf(arg->pos), pos);
                Vec c = cross(e, n);
                f32 len = PSVECMag((Vec3*)&c);
                f32 sgn = (c.y > 0.0f) ? -1 : 1;
                f32 on = (PSVECMag((Vec3*)&e) < 0.1f) ? 0 : 1;
                f32 push = on * (0.01f * (len * sgn * rate()->yGearHitSpeedRate));
                r = BGA000_instance->bigGear;
                r->speed += push;
                lim = rate()->bigGearMaxSpeed;
                if (r->speed > lim) {
                    r->speed = lim;
                }
                if (r->speed < -lim) {
                    r->speed = -lim;
                }
                a = rate()->bladeBreakSpeed;
                {
                    f32 one = 1.0f;
                    t1 = one * (UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(1.0f)));
                    t2 = unitMPerFrame();
                }
                if (len > (a * t1) / t2) {
                    if (broken[i] == 0) {
                        broken[i] = 1;
                        b->SetHitStop((u32)rate()->bladeBreakHitStop);
                        if (b->IsHumanControlled()) {
                            u32 idx = b->GetPlayer();
                            BGA000* q = BGA000_instance;
                            if (q->bladeBreakCount[idx] < 0xFF) {
                                q->bladeBreakCount[idx]++;
                            }
                        }
                    }
                }
            }
        }
    }
}

void BGA000::Ygear::OnSegmentHit(SegmentQuery* t)
{
    if (FL_GlobMatch(groundName, getname(t))) {
        Vec d = scaleFloorVel(GetFloorVel(static_cast<const Vec&>(t->pos)));
        if (PSVECMag((Vec3*)&d) > 0.0f) {
            t->push.x = d.x;
            t->push.y = d.y;
            t->push.z = d.z;
        }
    }
}

Vec BGA000::Ygear::GetFloorVel(const Vec& p) const
{
    Vec v = p - pos;
    f32 len;

    v.y = 0.0f;
    if (!(PSVECMag((Vec3*)&v) <= 0.0f)) {
        len = PSVECMag((Vec3*)&v);
        PSVECNormalize((Vec3*)&v, (Vec3*)&v);
        {
            f32 r = BGA000_instance->bigGear->speed;
            v = cross(Vec(0.0f, 1.0f, 0.0f), v) * len * r;
        }
        PSVECScale((Vec3*)&v, (Vec3*)&v, *ratio);
        {
            CourseFactory* m = courseFactory();
            PSVECScale((Vec3*)&v, (Vec3*)&v, (m->yakumono == 1 ? &BGA000_InfoNormal : &BGA000_InfoIntense)->bigGearFloorSpeedCoef);
        }
    }
    return v;
}

BGA000::Zgear::Zgear(HSD_JObj* jobj, char* groundName, f32* ratio) : jobj(jobj), groundName(groundName), ratio(ratio)
{
    Reset();
}

void BGA000::Zgear::Reset()
{
}

void BGA000::Zgear::Update()
{
    f32 d = BGA000_instance->bigGear->speed;
    d *= *ratio;
    JObjSetRotationZ(jobj, d + JObjGetRotationZ(jobj));
}

void BGA000::Zgear::OnGroundHit(GroundQuery* t)
{
    if (FL_GlobMatch(groundName, getname(t))) {
        KirbyHandle* o = t->kirby;
        if (o != NULL) {
            Vec d = GetFloorVel();
            if (PSVECMag((Vec3*)&d) > 0.0f) {
                o->SetCarryVel(d);
            }
        }
    }
}

void BGA000::Zgear::OnSegmentHit(SegmentQuery* t)
{
    if (FL_GlobMatch(groundName, getname(t))) {
        Vec d = GetFloorVel();
        if (PSVECMag((Vec3*)&d) > 0.0f) {
            t->push.x = d.x;
            t->push.y = d.y;
            t->push.z = d.z;
        }
    }
}

Vec BGA000::Zgear::GetFloorVel()
{
    f32 m;
    f32 x = BGA000_instance->bigGear->speed;
    f32 s = x;
    if (*ratio < 0.0f) {
        s = -x;
    }
    m = GetTbl()->zGearFloorSpeedCoef;
    Vec w = Vec(-1.0f, 0.0f, 0.0f) * s * m;
    return Vec(w.x, w.y, w.z);
}

extern "C" {
f32 BGA000_cos(f32);
f32 BGA000_sin(f32);
}

static inline f32 getVal(f32 p) {
    f32 a = unitKmPerHour();
    f32 r = (p * a) / unitMPerFrame();
    return r;
}

BGA000::Hahen::Hahen(void* desc, const Vec& at) : model(desc), pos(at), vel(0.0f), fallen(0)
{
    f32 ang;
    f32 s;
    f32 lo;
    f32 hi;

    JObjSetTranslate(FL_JObj_FindJoint(&model, 0), &at);
    ang = 2.0f * (3.1415927f * HSD_Randf());
    s = BGA000_cos(ang);
    vel.x = BGA000_sin(ang);
    vel.y = 0.0f;
    vel.z = s;
    lo = getVal(getParam()->bladeShardMinSpeedH);
    hi = getVal(getParam()->bladeShardMaxSpeedH);
    ang = (hi - lo) * HSD_Randf() + lo;
    PSVECScale(&vel, &vel, ang);
    lo = getVal(getParam()->bladeShardMinSpeedV);
    hi = getVal(getParam()->bladeShardMaxSpeedV);
    vel.y = (hi - lo) * HSD_Randf() + lo;
}

#define PI 3.141592653589793
#define HALF_PI 1.5707963267948966
#define QUARTER_PI 0.7853981633974483

f32 BGA000_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

f32 BGA000_cos(f32 x)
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

void BGA000::Hahen::Update()
{
    Vec3 up;
    Vec3 dir;
    f32 h;

    if (pos.y < -10.0f) fallen = 1;
    Vec* p = &pos;
    JObjSetTranslateCopy((HSD_JObj*)FL_JObj_FindJoint(&model, 0), p);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    dir.x = vel.x;
    dir.y = vel.y;
    dir.z = vel.z;
    PSVECNormalize(&dir, &dir);
    if (!(PSVECMag(&dir) <= 0.0f)) {
        h = sqrtf(vel.x * vel.x + vel.z * vel.z);
        FL_JObj_Roll((HSD_JObj*)FL_JObj_FindJoint(&model, 0), &up, &dir, 3.0f * h);
    }
    model.anim();
    shadow.pos = pos;
    shadow.scale = 2.0f;
    { Vec3* a = &pos; PSVECAdd(a, &vel, a); }
    {
        CoursePerform* o = (course(), CoursePerform_GetDesc());
        CourseFactory* d = courseFactory();
        BGA000Info* info;
        h = o->gravity / 3600.0f;
        info = &BGA000_InfoIntense;
        if (d->yakumono == 1) info = &BGA000_InfoNormal;
        vel.y -= h * info->bladeShardGravityScale;
    }
}

/* the templates the list's remove_if and ctor use, made ahead of them: the compiler writes list members whose own templates are
 * still open a pass later */
template struct kar::mem_fun_ref_t<bool, BGA000::Hahen>;
inline BGA000::~BGA000()
{
    u32 i;

    for (i = 0; i < propellers.size; i++) {
        delete propellers.data[i];
    }
    for (i = 0; i < ygears.size; i++) {
        delete ygears.data[i];
    }
    for (i = 0; i < zgears.size; i++) {
        delete zgears.data[i];
    }
    delete bigGear;
    delete bigSubGear;
    BGA000_instance = 0;
}

/* the texts of object.h's ref_INC assert, ahead of the class data: the list's insert, which copies the model, comes behind it */
char String__object_h__1[] = "object.h";
char String__HSD_OBJ_o_ref_count_HSD_OBJ_NOREF__1[] = "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF";

/* FL_JObj's copy shares the source's HSD_JObj tree and takes a reference on it (object.h ref_INC, line 93) */
inline FL_JObj::FL_JObj(const FL_JObj& o) : jobj(o.jobj), desc(o.desc)
{
    HSD_JObj* j = jobj;
    if (j != NULL) {
        j->object.ref_count++;
        HSD_ASSERTSTR(String__object_h__1, 93, j->object.ref_count != HSD_OBJ_NOREF, String__HSD_OBJ_o_ref_count_HSD_OBJ_NOREF__1);
    }
}
