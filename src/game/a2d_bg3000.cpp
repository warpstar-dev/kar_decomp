/* a2d_bg3000.cpp (the assert file name): course 3's policy BG3000 (floating island, springboard bridge, turning island, the ships). */
#include "types.h"
#include "game/kar_vec.h"
#include "game/kar_cpp.h"
#include "game/sfxid.h"
#include "game/heap.h"
#include "game/objcollect.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_courseperform.h"
#include "game/a2d_effect.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_refract.h"
#include "game/a2d_sound.h"
#include "game/a2d_base.h"
#include "game/a2d_kirby.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/a2d_game_lib.h"
#include "game/fl_jobj.h"
#include "game/lbaudio.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/random.h"
#include "msl/math.h"
#include "msl/runtime.h"
#include "msl/string.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_bg3000.h"
#include "msl/trig_inline.h"
#include "game/a2d_stardustloops.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_maplists.h"
#include "game/a2d_rumbleinfo.h"
#include "game/a2d_sheettexmgr.h"

extern "C" {
f32 BG3000_cos(f32 x);
f32 BG3000_sin(f32 x);
void lbVector_EulerAnglesFromPartialONB(Vec3* result_angles, Vec3* dir, Vec3* up);
}

/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }
#include "game/a2d_windowlists.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"
extern "C" {
BG3000Info BG3000_InfoNormal = {180.0f, 4.0f, 8.799999f, 199.0f, 1.5f, 20.0f, 7.8f, 30.0f, 200.0f, 270.0f, 200.0f, 1.25f, 1.0f};
BG3000Info BG3000_InfoIntense = {100.0f, 4.3f, 10.799999f, 199.0f, 1.8f, 34.0f, 2.3f, 30.0f, 30.0f, 270.0f, 200.0f, 1.65f, 1.0f};
}

inline CourseFactory* GetCourseFactory() { return dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance); }

extern "C" BG3000Info* BG3000_GetInfo(void)
{
    CourseFactory* o = GetCourseFactory();
    return (o->yakumono == 1) ? &BG3000_InfoNormal : &BG3000_InfoIntense;
}

extern "C" BG3000Info* BG3000_GetInfoByIndex(u32 i)
{
    return i == 0 ? &BG3000_InfoNormal : &BG3000_InfoIntense;
}

extern "C" void BG3000_PrintInfo(BG3000Info* info)
{
    f32 fv;

    OSReport("/// BG3000情報\n");
    OSReport("static BG3000Info   infoDesc = {\n");
    fv = info->islandBobPeriod;
    OSReport("    ");
    OSReport("/// %s\n", "浮島上下周期[f]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->islandShakeAmp;
    OSReport("    ");
    OSReport("/// %s\n", "浮島振動振幅[m]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->islandSwitchHeight;
    OSReport("    ");
    OSReport("/// %s\n", "浮島スイッチ反応高度[m]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->islandJumpSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "浮島ジャンプ上昇速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->conveyorSpeedCoef;
    OSReport("    ");
    OSReport("/// %s\n", "ベルトコンベア速度係数");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->conveyorSlopeCoef;
    OSReport("    ");
    OSReport("/// %s\n", "ベルトコンベアによる登坂影響係数");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->springboardSpring;
    OSReport("    ");
    OSReport("/// %s\n", "跳ね板バネ係数");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->springboardShakeTime;
    OSReport("    ");
    OSReport("/// %s\n", "跳ね板振動時間[f]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->springboardWeight;
    OSReport("    ");
    OSReport("/// %s\n", "跳ね板ウエイト");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->springboardKirbyWeight;
    OSReport("    ");
    OSReport("/// %s\n", "跳ね板カービィウエイト");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->springboardJumpSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "跳ね板ジャンプ上昇速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->spinIslandSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "回転島回転速度[Deg/f]");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    fv = info->spinIslandReverseOk;
    OSReport("    ");
    OSReport("/// %s\n", "回転島逆回転数許可");
    OSReport("    ");
    OSReport("%ff,\n", fv);
    OSReport("};\n");
}

static inline u8 isPushStart(KirbyHandle* h) { return h->IsPushTriggered(); }

/* a ship idle and hidden again */
static void resetShip(BG3000_Ship* s)
{
    s->state = 0;
    s->rate = 0.0f;
    s->t = 0.0f;
    if (s->jobj != NULL) {
        HSD_JObjSetFlagsAll(s->jobj, 0x10);
    }
}

static inline HSD_JObj* findJoint(const char* name) { return FL_JObj_FindJoint(dynamic_cast<Course*>(Singleton<Course>::instance)->model.ptr, name); }

/* jobj.h's inlines as this file has them */
static inline u8 JObjMtxIsDirty(HSD_JObj* jobj)
{
    u32 f;
    u8 result;
    if (jobj == NULL) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    f = jobj->flags;
    result = FALSE;
    if (!(f & 0x800000) && (f & 0x40)) {
        result = TRUE;
    }
    return result;
}

static inline void JObjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline void JObjSetScaleX(HSD_JObj* jobj, f32 v)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x325, "jobj");
    }
    jobj->scale.x = v;
    if (!(jobj->flags & 0x2000000)) {
        JObjSetMtxDirty(jobj);
    }
}

static inline void JObjSetRotationZ(HSD_JObj* jobj, f32 v)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x2CC, "jobj");
    }
    if (jobj->flags & 0x20000) {
        __assert("jobj.h", 0x2CD, "!(jobj->flags & JOBJ_USE_QUATERNION)");
    }
    jobj->rotate.z = v;
    if (!(jobj->flags & 0x2000000)) {
        JObjSetMtxDirty(jobj);
    }
}

/* a jump pad's own animation, looped / run once when it throws a rider */
static inline void loopPad(HSD_JObj* j)
{
    FL_JObj_SetAllAObjLoopRangeByFlags(j, 0xFFFF, 1.0f, 100.0f);
    FL_JObj_ReqAllAObjByFlags(j, 0xFFFF, 1.0f);
    FL_JObj_SetAllAObjRateByFlags(j, 0xFFFF, 1.0f);
}

BG3000* BG3000_instance;    /* the BG3000 (set by its ctor, cleared by its dtor) */

BG3000::BG3000()
{
    HSD_JObj* j;

    BG3000_instance = this;
    island = kar::auto_ptr<BG3000_Ukishima>(new BG3000_Ukishima(IsYakumonoOn()));
    springboard = kar::auto_ptr<BG3000_Namihashi>(new BG3000_Namihashi(IsYakumonoOn()));
    spinIsland = kar::auto_ptr<BG3000_Mawarushima>(new BG3000_Mawarushima(IsYakumonoOn()));

    cloud_ = findJoint("KUMO*");
    if (cloud_ == NULL) {
        __assert("a2d_bg3000.cpp", 0xB5, "cloud_");
    }
    ResetCloud();

    j = findJoint("*SHIP_A*");
    if (j == NULL) {
        __assert("a2d_bg3000.h", 0x229, "jobj");
    }
    leaves[0].jobj = j;
    leaves[0].speedMax = 0.2f;
    leaves[0].speedMin = 0.12f;
    resetShip(&leaves[0]);
    j = findJoint("*SHIP_B*");
    if (j == NULL) {
        __assert("a2d_bg3000.h", 0x229, "jobj");
    }
    leaves[1].jobj = j;
    leaves[1].speedMax = 0.12f;
    leaves[1].speedMin = 0.1f;
    resetShip(&leaves[1]);
    j = findJoint("*SHIP_C*");
    if (j == NULL) {
        __assert("a2d_bg3000.h", 0x229, "jobj");
    }
    leaves[2].jobj = j;
    leaves[2].speedMax = 0.24f;
    leaves[2].speedMin = 0.12f;
    resetShip(&leaves[2]);

    shipLineA0_ = findJoint("SLINE_AA*");
    shipLineA1_ = findJoint("SLINE_AB*");
    shipLineB0_ = findJoint("SLINE_BA*");
    shipLineB1_ = findJoint("SLINE_BB*");
    if (shipLineA0_ == NULL) {
        __assert("a2d_bg3000.cpp", 0xC3, "shipLineA0_");
    }
    if (shipLineA1_ == NULL) {
        __assert("a2d_bg3000.cpp", 0xC4, "shipLineA1_");
    }
    if (shipLineB0_ == NULL) {
        __assert("a2d_bg3000.cpp", 0xC5, "shipLineB0_");
    }
    if (shipLineB1_ == NULL) {
        __assert("a2d_bg3000.cpp", 0xC6, "shipLineB1_");
    }
    {
        HSD_JObj* j2 = shipLineA1_;
        lines.line[0].from = &shipLineA0_->translate;
        lines.line[0].to = &j2->translate;
    }
    {
        HSD_JObj* j4 = shipLineB1_;
        lines.line[1].from = &shipLineB0_->translate;
        lines.line[1].to = &j4->translate;
    }
    wool_ = findJoint("*WATAGE*");
    if (wool_ == NULL) {
        __assert("a2d_bg3000.cpp", 0xCE, "wool_");
    }
    jumpCount[0] = 0;
    jumpCount[1] = 0;
    jumpCount[2] = 0;
    jumpCount[3] = 0;
}

/* also inline in Reset */
void BG3000::ResetCloud()
{
    FL_JObj_SetAllAObjRateByFlags(cloud_, 0xFFFF, 0.25f);
    FL_JObj_SetAllAObjFrameByFlags(cloud_, 0xFFFF, 0.0f);
}

void BG3000::Reset()
{
    {
        BG3000_Ukishima* p = island.get();
        p->x38 = 0.0f;
        p->stopRequest = 0;
        p->x3d = 1;
        p->x40 = 0;
        p->switchTimer = 0;
        p->bobFrame = 0;
        p->switchCount[0] = 0;
        p->switchCount[1] = 0;
        p->switchCount[2] = 0;
        p->switchCount[3] = 0;

        HSD_JObjSetTranslateY(p->jobj_, 0.0f);

        JObjSetScaleX(p->jobjShadow_, 1.0f);

        p->ResetSwitch();

        FL_JObj_SetAllAObjLoopRangeByFlags(p->jobjJump_, 0xFFFF, 1.0f, 100.0f);
        FL_JObj_ReqAllAObjByFlags(p->jobjJump_, 0xFFFF, 1.0f);
        FL_JObj_SetAllAObjRateByFlags(p->jobjJump_, 0xFFFF, 1.0f);
        FL_JObj_SetAllAObjFrameByFlags(p->belt0jobj_, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjFrameByFlags(p->belt1jobj_, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjRateByFlags(p->belt0jobj_, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjRateByFlags(p->belt1jobj_, 0xFFFF, 0.0f);
        p->beltPhase = 0;
    }
    {
        BG3000_Namihashi* p = springboard.get();
        p->tilt = 0.0f;
        p->riderCount = 0.0f;
        p->tiltSpeed = 0.0f;
        p->tiltAccel = 0.0f;
        p->shakeTimer = 0;
        p->var_leaveTimer = 0;
        p->nearGround = 0;
        p->creakPlaying = 0;
        p->riderOn[0] = 0;
        p->riderOn[1] = 0;
        p->riderOn[2] = 0;
        p->riderOn[3] = 0;

        loopPad(p->jobjJumpA_);
        loopPad(p->jobjJumpB_);
        loopPad(p->jobjJumpC_);
    }
    {
        BG3000_Mawarushima* p = spinIsland.get();
        HSD_JObjSetRotationY(p->jobj_, 0.0f);

        p->startTimer = 0;
        p->timer = 0;
        p->reverse = 0;
        p->state = 0;
        p->turn = 0.0f;
    }

    resetShip(&leaves[0]);

    resetShip(&leaves[1]);

    resetShip(&leaves[2]);

    FL_JObj_SetAllAObjRateByFlags(cloud_, 0xFFFF, 0.25f);
    FL_JObj_SetAllAObjFrameByFlags(cloud_, 0xFFFF, 0.0f);

    jumpCount[0] = 0;
    jumpCount[1] = 0;
    jumpCount[2] = 0;
    jumpCount[3] = 0;
}

static inline void JObjSetTranslateRef(HSD_JObj* jobj, Vec3& v)
{
    if (jobj == 0) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (&v == 0) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate.x = v.x;
    jobj->translate.y = v.y;
    jobj->translate.z = v.z;
    if (!(jobj->flags & 0x02000000)) {
        JObjSetMtxDirty(jobj);
    }
}

static inline void updateShip(BG3000_Ship* l)
{
    switch (l->state) {
    case 1: {
        Vec3 d;
        Vec3 p;
        Vec3* src = l->from;
        f32 len;
        PSVECSubtract(l->to, src, &d);
        len = PSVECMag(&d);
        if (len > 0.0f) {
            PSVECNormalize(&d, &d);
            PSVECScale(&d, &d, len * l->t);
            PSVECAdd(&d, src, &p);
            HSD_JObjSetTranslate(l->jobj, &p);
        }
        l->t = l->t + l->rate;
        if (l->t >= 1.0f) {
            l->state = 2;
            JObjSetTranslateRef(l->jobj, *l->to);
            HSD_JObjSetFlagsAll(l->jobj, 0x10);
        }
        break;
    }
    case 2:
        l->state = 0;
        break;
    }
}

/* puts ship l on line n and turns it along the line */
static inline void startShip(BG3000* self, BG3000_Ship* l, s32 n)
{
    Vec3 d;
    Vec3* a = self->lines.get(n)->from;
    Vec3* b = self->lines.get(n)->to;
    l->from = a;
    l->to = b;
    l->t = 0.0f;
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    f32 r = (l->speedMax - l->speedMin) * HSD_Randf();
    PSVECSubtract(l->from, l->to, &d);
    l->rate = (r + l->speedMin) / PSVECMag(&d);
    l->state = 1;
    PSVECNormalize(&d, &d);
    Vec3 q;
    lbVector_EulerAnglesFromPartialONB(&q, &d, &up);
    HSD_JObjSetRotation(l->jobj, (Quaternion*)&q);
    HSD_JObjClearFlagsAll(l->jobj, 0x10);
}

void BG3000::Update()
{
    u32 i;
    u32 k;

    island->Update();
    springboard->Update();
    spinIsland->Update();
    BG3000_Ship* ships[3] = { &leaves[0], &leaves[1], &leaves[2] };
    s32 idx[3];
    idx[0] = 0;
    idx[1] = 1;
    idx[2] = 2;
    for (i = 0; i < 3; i++) {
        s32 r = HSD_Randi(3);
        s32 t = idx[r];
        idx[r] = idx[i];
        idx[i] = t;
    }
    for (i = 0; i < 3; i++) {
        BG3000_Ship* l = ships[idx[i]];
        s32 n;
        if (l->state != 1) {
            lines.release(l);
        }
        if (l->state == 0) {
            n = lines.findFree(l);
            if (n != 2) {
                startShip(this, l, n);
                break;
            }
        }
    }
    updateShip(&leaves[0]);
    updateShip(&leaves[1]);
    updateShip(&leaves[2]);
    if (woolEffect.gen == 0) {
        play(0x2841, 1, wool_);
    }
}

void BG3000::Draw()
{
}

void BG3000::OnGroundHit(GroundQuery* q)
{
    island->OnGroundHit(q);
    spinIsland->OnGroundHit(q);
    springboard->OnGroundHit(q);
}

void BG3000::OnSegmentHit(SegmentQuery* q)
{
    island->OnSegmentHit(q);
    spinIsland->OnSegmentHit(q);
}

BG3000_Ukishima::BG3000_Ukishima(u8 on)
{
    jobj_ = findJoint("UKISHIMA");
    if (jobj_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x14A, "jobj_");
    }
    jobjShadow_ = findJoint("UKIKAGE*");
    if (jobjShadow_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x14E, "jobjShadow_");
    }
    jobjJump_ = findJoint("UKISHIMA_JUMP_A");
    if (jobjJump_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x152, "jobjJump_");
    }
    switchjobj_ = findJoint("SWITCH*");
    if (switchjobj_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x156, "switchjobj_");
    }
    belt0jobj_ = findJoint("UKIHASHI00*");
    belt1jobj_ = findJoint("UKIHASHI01*");
    if (belt0jobj_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x15B, "belt0jobj_");
    }
    if (belt1jobj_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x15C, "belt1jobj_");
    }
    yakumonoOn = on;
    x38 = 0.0f;
    stopRequest = 0;
    x3d = 1;
    x40 = 0;
    switchTimer = 0;
    bobFrame = 0;
    switchCount[0] = 0;
    switchCount[1] = 0;
    switchCount[2] = 0;
    switchCount[3] = 0;

    HSD_JObjSetTranslateY(jobj_, 0.0f);
    JObjSetScaleX(jobjShadow_, 1.0f);

    ResetSwitch();
    FL_JObj_SetAllAObjLoopRangeByFlags(jobjJump_, 0xFFFF, 1.0f, 100.0f);
    FL_JObj_ReqAllAObjByFlags(jobjJump_, 0xFFFF, 1.0f);
    FL_JObj_SetAllAObjRateByFlags(jobjJump_, 0xFFFF, 1.0f);
    FL_JObj_SetAllAObjFrameByFlags(belt0jobj_, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjFrameByFlags(belt1jobj_, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(belt0jobj_, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(belt1jobj_, 0xFFFF, 0.0f);
    beltPhase = 0;

    if (yakumonoOn == 0) {
        FL_JObj_ReqAllAObjByFlags(jobj_, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjRateByFlags(jobj_, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjOnceRangeByFlags(switchjobj_, 0xFFFF, 64.0f, 79.0f);
        FL_JObj_ReqAllAObjByFlags(switchjobj_, 0xFFFF, 64.0f);
        FL_JObj_SetAllAObjRateByFlags(switchjobj_, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjFrameByFlags(jobjJump_, 0xFFFF, 1.0f);
        FL_JObj_SetAllAObjRateByFlags(jobjJump_, 0xFFFF, 0.0f);
    } else {
        Vec3 v0;
        Vec3 v1;
        Vec3 v2;
        v0.x = -16.8f;
        v0.y = 1.5f;
        v0.z = -2.4f;
        CpuObstacleHandle_SetPos(&cpuObstacle[0].item, 4, &v0, 4.5f);
        v1.x = -16.8f;
        v1.y = -1.5f;
        v1.z = -2.4f;
        CpuObstacleHandle_SetPos(&cpuObstacle[1].item, 4, &v1, 4.5f);
        v2.x = -16.8f;
        v2.y = -4.5f;
        v2.z = -2.4f;
        CpuObstacleHandle_SetPos(&cpuObstacle[2].item, 4, &v2, 4.5f);
    }
}

void BG3000_Ukishima::ResetSwitch()
{
    FL_JObj_SetAllAObjLoopRangeByFlags(switchjobj_, 0xFFFF, 0.0f, 15.0f);
    FL_JObj_ReqAllAObjByFlags(switchjobj_, 0xFFFF, 0.0f);
    state = 0;
}

static inline f32 dfStep(u32* n)
{
    return (f32)*n * (6.2831855f / BG3000_GetInfo()->islandBobPeriod);
}

static inline f32 dfRot(void)
{
    u32 kind = GetCourseFactory()->yakumono;
    BG3000Info* t = (kind == 1) ? &BG3000_InfoNormal : &BG3000_InfoIntense;
    return -10.0f * t->conveyorSpeedCoef;
}

static inline f32 dfShift(void)
{
    u32 kind = GetCourseFactory()->yakumono;
    BG3000Info* t = (kind == 1) ? &BG3000_InfoNormal : &BG3000_InfoIntense;
    return -0.005f * t->conveyorSlopeCoef;
}

/* the switch animation ranges: their frame constants are pooled here, ahead of Update's own; inlined
 * into it and into OnGroundHit */
static void switchAnimBack(BG3000_Ukishima* s)
{
    FL_JObj_SetAllAObjOnceRangeByFlags(s->switchjobj_, 0xFFFF, 32.0f, 47.0f);
    FL_JObj_ReqAllAObjByFlags(s->switchjobj_, 0xFFFF, 32.0f);
}

static void switchAnimA(BG3000_Ukishima* s)
{
    FL_JObj_SetAllAObjOnceRangeByFlags(s->switchjobj_, 0xFFFF, 16.0f, 31.0f);
    FL_JObj_ReqAllAObjByFlags(s->switchjobj_, 0xFFFF, 16.0f);
}

static void switchAnimB(BG3000_Ukishima* s)
{
    FL_JObj_SetAllAObjOnceRangeByFlags(s->switchjobj_, 0xFFFF, 48.0f, 63.0f);
    FL_JObj_ReqAllAObjByFlags(s->switchjobj_, 0xFFFF, 48.0f);
}

void BG3000_Ukishima::Update()
{
    f32 phase;
    f32 s;
    f32 r;

    if (yakumonoOn == 0) {
        return;
    }
    phase = dfStep(&bobFrame);
    s = BG3000_cos(phase) - 1.0f;
    if (switchTimer != 0) {
        switchTimer = switchTimer - 1;
    }
    switch (state) {
    case 0:
        break;
    case 1:
        bobFrame = bobFrame + 1;
        if (phase > 6.2831855f) {
            bobFrame = 0;
        }
        if (stopRequest != 0) {
            state = 3;
            switchTimer = 0x12C;
            stopRequest = 0;
        }
        HSD_JObjSetTranslateY(jobj_, s * BG3000_GetInfo()->islandShakeAmp);
        JObjSetScaleX(jobjShadow_, 1.25f * -(0.5f * s - 1.0f));
        break;
    case 2:
        if (FL_JObj_IsAllAObjFinished(switchjobj_) != 0) {
            switchAnimBack(this);
            state = 1;
        }
        break;
    case 3:
        if (FL_JObj_IsAllAObjFinished(switchjobj_) != 0) {
            FL_JObj_SetAllAObjLoopRangeByFlags(switchjobj_, 0xFFFF, 0.0f, 15.0f);
            FL_JObj_ReqAllAObjByFlags(switchjobj_, 0xFFFF, 0.0f);
            state = 0;
        }
        break;
    }
    r = s * dfRot();
    FL_JObj_SetAllAObjRateByFlags(belt0jobj_, 0xFFFF, r);
    FL_JObj_SetAllAObjRateByFlags(belt1jobj_, 0xFFFF, r);
    {
        f32 f = FL_JObj_GetMaxAObjFrame(belt0jobj_);
        phase = f - (f32)(((s32)f / 100) * 100);
    }
    if (phase < 0.0f) {
        phase = -phase;
    }
    if (r > 1.5f && (f32)beltPhase > phase) {
        s32 h = lbaudio_IsTrackHandlePlaying(beltSound.track);
        if (((u32)(-h | h) >> 31) == 0) {
            SoundHandle_Play(&beltSound, SFX_a2d_map_sky_belt, &switchjobj_->translate);
        }
    }
    beltPhase = (u32)phase;
    HSD_JObjSetupMatrix(belt0jobj_);
    HSD_JObjSetupMatrix(belt1jobj_);
    belt0Push.x = belt0jobj_->mtx[0][0];
    belt0Push.y = belt0jobj_->mtx[1][0];
    belt0Push.z = belt0jobj_->mtx[2][0];
    belt1Push.x = belt1jobj_->mtx[0][0];
    belt1Push.y = belt1jobj_->mtx[1][0];
    belt1Push.z = belt1jobj_->mtx[2][0];
    {
        f32 r2 = s * dfShift();
        PSVECScale(&belt0Push, &belt0Push, r2);
        PSVECScale(&belt1Push, &belt1Push, r2);
    }
    if (FL_JObj_GetMaxAObjFrame(jobjJump_) >= 117.0f) {
        FL_JObj_SetAllAObjLoopRangeByFlags(jobjJump_, 0xFFFF, 1.0f, 100.0f);
        FL_JObj_ReqAllAObjByFlags(jobjJump_, 0xFFFF, 1.0f);
        FL_JObj_SetAllAObjRateByFlags(jobjJump_, 0xFFFF, 1.0f);
    }
}

extern "C" f32 BG3000_cos(f32 x)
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

static inline char* GetName(CollHitPart* part)
{
    char* name = part->ref->src[-1];
    if (name) {
        return name;
    }
    return "";
}

void BG3000_Ukishima::OnGroundHit(GroundQuery* q)
{
    KirbyHandle* holder;

    if (yakumonoOn == 0) {
        return;
    }
    holder = q->kirby;
    if (holder == NULL) {
        return;
    }
    char* name;

    name = GetName(q->part);
    if (strcmp("GROUND_BELT1", name) == 0) {
        if (holder->GetGroundDist() < 1.2f) {
            Vec3* v = GetBeltPush(2);
            if (v != NULL) {
                Vec tmp(v->x, v->y, v->z);
                if (PSVECMag(&tmp) > 0.0f) {
                    holder->SetCarryVel(tmp);
                }
            }
        }
        return;
    }
    name = GetName(q->part);
    if (strcmp("GROUND_BELT2", name) == 0) {
        if (holder->GetGroundDist() < 1.2f) {
            Vec3* v = GetBeltPush(3);
            if (v != NULL) {
                Vec tmp(v->x, v->y, v->z);
                if (PSVECMag(&tmp) > 0.0f) {
                    holder->SetCarryVel(tmp);
                }
            }
        }
        return;
    }
    name = GetName(q->part);
    if (strcmp("GROUND_SWITCH1", name) == 0) {
        if (yakumonoOn != 0) {
            BG3000Info* ext = BG3000_GetInfo();
            if (holder->GetGroundDist() < ext->islandSwitchHeight) {
                u8 ok;
                if (switchTimer != 0) {
                    ok = 0;
                } else {
                    SoundHandle_Play(&switchSound, SFX_a2d_map_etc_switch, &switchjobj_->translate);
                    switch (state) {
                    case 0:
                        switchAnimA(this);
                        state = 2;
                        switchTimer = 0x12C;
                        break;
                    case 3:
                        FL_JObj_SetAllAObjLoopRangeByFlags(switchjobj_, 0xFFFF, 0.0f, 15.0f);
                        FL_JObj_ReqAllAObjByFlags(switchjobj_, 0xFFFF, 0.0f);
                        state = 0;
                        switchTimer = 0x12C;
                        break;
                    case 1:
                        stopRequest = 1;
                        switchAnimB(this);
                        break;
                    case 2:
                        switchAnimBack(this);
                        state = 1;
                        switchTimer = 0x12C;
                        break;
                    }
                    ok = 1;
                }
                if (ok && holder->IsHumanControlled()) {
                    if (switchCount[holder->GetPlayer()] < 0xFFFFFFFF) {
                        switchCount[holder->GetPlayer()]++;
                    }
                }
            }
        }
        return;
    }
    name = GetName(q->part);
    if (FL_GlobMatch("*JUMP_UK*", name) && isPushStart(holder) && holder->GetGroundDist() < 1.2f) {
        s32 kind = holder->GetStateKind();
        u8 hit;
        switch (kind) {
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            hit = 0;
            break;
        default:
            hit = 1;
            break;
        }
        if (hit) {
            f32 rate = BG3000_GetInfo()->islandJumpSpeed;
            f32 one = 1.0f;
            holder->Jump(F32ValueOut(rate * (one * (UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(1.0f))))));
            SoundHandle_Play(&jumpSound, SFX_a2d_map_sky_zjump_s, 0);
            if (holder->IsHumanControlled()) {
                BG3000_instance->CountJump(holder->GetPlayer());
            }
            FL_JObj_SetAllAObjOnceRangeByFlags(jobjJump_, 0xFFFF, 101.0f, 117.0f);
            FL_JObj_ReqAllAObjByFlags(jobjJump_, 0xFFFF, 101.0f);
            FL_JObj_SetAllAObjRateByFlags(jobjJump_, 0xFFFF, 1.0f);
        }
    }
}

static inline char* partName(char** s)
{
    char* n = s[-1];
    return n != NULL ? n : "";
}

void BG3000_Ukishima::OnSegmentHit(SegmentQuery* q)
{
    if (strcmp("GROUND_BELT1", partName(q->part->ref->src)) == 0) {
        Vec3* p = GetBeltPush(2);
        if (p != NULL) {
            Vec v(p->x, p->y, p->z);
            if (PSVECMag(&v) > 0.0f) {
                q->push.x = v.x;
                q->push.y = v.y;
                q->push.z = v.z;
            }
        }
    } else if (strcmp("GROUND_BELT2", partName(q->part->ref->src)) == 0) {
        Vec3* p = GetBeltPush(3);
        if (p != NULL) {
            Vec v(p->x, p->y, p->z);
            if (PSVECMag(&v) > 0.0f) {
                q->push.x = v.x;
                q->push.y = v.y;
                q->push.z = v.z;
            }
        }
    }
}

Vec3* BG3000_Ukishima::GetBeltPush(s32 belt)
{
    if (0.0f != (f32) bobFrame) {
        if (belt == 2) return &belt0Push;
        if (belt == 3) return &belt1Push;
    }
    return 0;
}

static inline FL_JObj* courseModel() { return dynamic_cast<Course*>(Singleton<Course>::instance)->model.ptr; }

BG3000_Namihashi::BG3000_Namihashi(u8 on)
{
    jobj_ = findJoint("NAMIHASHI*");
    if (jobj_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x29F, "jobj_");
    }
    jobjShadow_ = findJoint("NAMIKAGE*");
    if (jobjShadow_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x2A3, "jobjShadow_");
    }
    jobjJumpA_ = findJoint("NAMIHASHI_JUMP_A*");
    if (jobjJumpA_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x2A7, "jobjJumpA_");
    }
    nameJumpA_ = FL_JObj_FindDObjNameUnder(courseModel(), jobjJumpA_, "*JUMP_NA*");
    if (nameJumpA_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x2A9, "nameJumpA_");
    }
    jobjJumpB_ = findJoint("NAMIHASHI_JUMP_B*");
    if (jobjJumpB_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x2AC, "jobjJumpB_");
    }
    nameJumpB_ = FL_JObj_FindDObjNameUnder(courseModel(), jobjJumpB_, "*JUMP_NA*");
    if (nameJumpB_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x2AE, "nameJumpB_");
    }
    jobjJumpC_ = findJoint("NAMIHASHI_JUMP_C*");
    if (jobjJumpC_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x2B1, "jobjJumpC_");
    }
    nameJumpC_ = FL_JObj_FindDObjNameUnder(courseModel(), jobjJumpC_, "*JUMP_NA*");
    if (nameJumpC_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x2B3, "nameJumpC_");
    }
    HSD_JObjGetTranslation(jobj_, &pos);
    yakumonoOn = on;
    tilt = 0.0f;
    riderCount = 0.0f;
    tiltSpeed = 0.0f;
    tiltAccel = 0.0f;
    shakeTimer = 0;
    var_leaveTimer = 0;
    nearGround = 0;
    creakPlaying = 0;
    riderOn[0] = 0;
    riderOn[1] = 0;
    riderOn[2] = 0;
    riderOn[3] = 0;
    loopPad(jobjJumpA_);
    loopPad(jobjJumpB_);
    loopPad(jobjJumpC_);
    if (yakumonoOn == 0) {
        FL_JObj_ReqAllAObjByFlags(jobj_, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjRateByFlags(jobj_, 0xFFFF, 0.0f);
        JObjSetRotationZ(jobj_, -0.10471976f);
        FL_JObj_SetAllAObjFrameByFlags(jobjJumpA_, 0xFFFF, 1.0f);
        FL_JObj_SetAllAObjRateByFlags(jobjJumpA_, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjFrameByFlags(jobjJumpB_, 0xFFFF, 1.0f);
        FL_JObj_SetAllAObjRateByFlags(jobjJumpB_, 0xFFFF, 0.0f);
        FL_JObj_SetAllAObjFrameByFlags(jobjJumpC_, 0xFFFF, 1.0f);
        FL_JObj_SetAllAObjRateByFlags(jobjJumpC_, 0xFFFF, 0.0f);
    } else {
        Vec3 v0;
        Vec3 v1;
        Vec3 v2;
        Vec3 v3;
        Vec3 v4;
        Vec3 v5;
        Vec3 v6;
        Vec3 v7;
        Vec3 v8;
        v0.x = -7.0f; v0.y = 3.3f; v0.z = -21.3f;
        CpuObstacleHandle_SetPos(&cpuObstacleA[1].item, 6, &v0, 2.0f);
        v1.x = -6.0f; v1.y = 3.3f; v1.z = -19.3f;
        CpuObstacleHandle_SetPos(&cpuObstacleA[0].item, 6, &v1, 2.0f);
        v2.x = -6.0f; v2.y = 3.3f; v2.z = -17.3f;
        CpuObstacleHandle_SetPos(&cpuObstacleA[2].item, 6, &v2, 2.0f);
        v3.x = 5.0f; v3.y = 8.7f; v3.z = -23.5f;
        CpuObstacleHandle_SetPos(&cpuObstacleB[1].item, 6, &v3, 2.0f);
        v4.x = 6.0f; v4.y = 8.7f; v4.z = -21.5f;
        CpuObstacleHandle_SetPos(&cpuObstacleB[0].item, 6, &v4, 2.0f);
        v5.x = 6.0f; v5.y = 8.7f; v5.z = -19.5f;
        CpuObstacleHandle_SetPos(&cpuObstacleB[2].item, 6, &v5, 2.0f);
        v6.x = -19.4f; v6.y = 1.5f; v6.z = 3.3f;
        CpuObstacleHandle_SetPos(&cpuObstacleC[0].item, 6, &v6, 2.5f);
        v7.x = -19.4f; v7.y = -1.5f; v7.z = 3.3f;
        CpuObstacleHandle_SetPos(&cpuObstacleC[1].item, 6, &v7, 2.5f);
        v8.x = -19.4f; v8.y = -4.5f; v8.z = 3.3f;
        CpuObstacleHandle_SetPos(&cpuObstacleC[2].item, 6, &v8, 2.5f);
    }
}

static inline BOOL isPlaying(s32 h)
{
    s32 r = lbaudio_IsTrackHandlePlaying(h);
    return (u32)(-r | r) >> 31;
}

void BG3000_Namihashi::Update()
{
    f32 cnt;
    f32 t;
    f32 e18;
    f32 rate;
    f32 ang;
    f32 acc;
    f32 k;
    f32 damp;
    f32 a;
    u8 dec;
    s32 i;
    s32 n;
    if (yakumonoOn != 0) {
        cnt = 0.0f;
        for (n = 0; n < 4; n++) {
            if (riderOn[n] != 0) {
                cnt += 1.0f;
            }
        }
        t = riderCount;
        if (t < cnt) {
            riderCount = cnt;
        } else {
            if (t > cnt) {
                dec = 1;
            } else {
                dec = 0;
            }
            if (riderCount > 1.0f) {
                { f32 c = (f32)ceil(t); riderCount -= 0.012f * (c - cnt); }
            } else {
                riderCount -= 0.012f;
            }
            if (riderCount < 0.0f) {
                riderCount = 0.0f;
            }
            if (dec && riderCount < cnt) {
                var_leaveTimer = 0x3C;
            }
        }
        if (var_leaveTimer != 0) {
            var_leaveTimer--;
        }
        e18 = BG3000_GetInfo()->springboardSpring;
        rate = BG3000_GetInfo()->springboardWeight;
        { f32 q = tilt / 0.20943952f; ang = q * e18; }
        acc = 0.0f;
        k = CoursePerform_GetDesc()->gravity / 3600.0f;
        if (cnt > 0.0f) {
            shakeTimer = (u32)BG3000_GetInfo()->springboardShakeTime;
        }
        if (creakPlaying != 0) {
            if (!isPlaying(creakSound.track)) {
                creakPlaying = 0;
            }
        }
        k = k * BG3000_GetInfo()->springboardKirbyWeight;
        for (i = 0; i < 4; i++) {
            if (riderOn[i] != 0) {
                Vec3 tmp;
                Vec3 d;
                d.x = pos.x;
                d.y = pos.y;
                d.z = pos.z;
                PSVECSubtract(&d, &riderPos[i], &d);
                tmp.x = d.x;
                tmp.y = d.y;
                tmp.z = d.z;
                a = PSVECMag(&tmp) / 25.0f;
                if (a > 1.0f) {
                    a = 1.0f;
                }
                acc += a * k;
            }
        }
        if (ang < 0.0f) {
            ang *= 0.8f;
            if (creakPlaying == 0) {
                a = tiltSpeed;
                if (a < 0.0f) {
                    a = -a;
                }
                if (a > 0.007f) {
                    SoundHandle_Play(&creakSound, SFX_a2d_map_sky_haneyuka, &pos);
                    creakPlaying = 1;
                }
            }
        }
        if (shakeTimer != 0) {
            shakeTimer--;
            damp = 0.98f;
        } else {
            damp = 0.84f;
        }
        tiltAccel = (acc - ang) / rate;
        a = tiltAccel;
        if (a < 0.0f) {
            a = -a;
        }
        if (a < 0.001f) {
            tiltAccel = 0.0f;
        }
        tiltSpeed = tiltSpeed + tiltAccel;
        tiltSpeed = tiltSpeed * damp;
        a = tiltSpeed;
        if (a < 0.0f) {
            a = -a;
        }
        if (a < 0.001f) {
            tiltSpeed = 0.0f;
        }
        tilt = tilt + tiltSpeed;
        if (tilt > 0.20943952f) {
            tilt = 0.20943952f;
            tiltAccel = tiltSpeed = 0.0f;
        }
        JObjSetRotationZ(jobj_, -tilt);
        JObjSetScaleX(jobjShadow_, 1.0f - 0.5f * (tilt / 0.20943952f));
        riderOn[0] = 0;
        riderOn[1] = 0;
        riderOn[2] = 0;
        riderOn[3] = 0;
        if (FL_JObj_GetMaxAObjFrame(jobjJumpA_) >= 117.0f) {
            loopPad(jobjJumpA_);
        }
        if (FL_JObj_GetMaxAObjFrame(jobjJumpB_) >= 117.0f) {
            loopPad(jobjJumpB_);
        }
        if (FL_JObj_GetMaxAObjFrame(jobjJumpC_) >= 117.0f) {
            loopPad(jobjJumpC_);
        }
    }
}

static inline char* dec_name0(void* obj)
{
    char* name = *(char**)(*(u8**)(*(u8**)obj + 0x98) - 4);
    if (name) {
        return name;
    }
    return "";
}

static inline void dec_near(BG3000_Namihashi* self, KirbyHandle* h)
{
    f32 d = h->GetGroundDist();
    const Vec* v = &h->GetPos();
    s32 i = h->GetPlayer();
    if (d < 30.0f) {
        self->riderOn[i] = 1;
        self->riderPos[i].x = v->x;
        self->riderPos[i].y = v->y;
        self->riderPos[i].z = v->z;
    }
}

static inline u8 dec_hit(BG3000_Namihashi* self, KirbyHandle* h, GroundQuery* q)
{
    char* name = GetName(q->part);
    if (FL_GlobMatch("*JUMP_NA*", name)) {
        dec_near(self, h);
        if (h->GetGroundDist() > 1.0f) {
            self->nearGround = 0;
        } else {
            self->nearGround = 1;
        }
        if (isPushStart(h) && self->nearGround) {
            s32 kind = h->GetStateKind();
            u8 hit;
            switch (kind) {
            case 2:
            case 3:
            case 4:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
                hit = 0;
                break;
            default:
                hit = 1;
                break;
            }
            if (hit) {
                f32 rate = BG3000_GetInfo()->springboardJumpSpeed;
                f32 one = 1.0f;
                h->Jump(F32ValueOut(rate * (one * (UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(1.0f))))));
                SoundHandle_Play(&self->jumpSound, SFX_a2d_map_sky_zjump_s, 0);
                if (h->IsHumanControlled()) {
                    BG3000_instance->CountJump(h->GetPlayer());
                }
                return 1;
            }
        }
    }
    return 0;
}

static inline void dec_anim(void* j)
{
    FL_JObj_SetAllAObjOnceRangeByFlags(j, 0xFFFF, 101.0f, 117.0f);
    FL_JObj_ReqAllAObjByFlags(j, 0xFFFF, 101.0f);
    FL_JObj_SetAllAObjRateByFlags(j, 0xFFFF, 1.0f);
}

void BG3000_Namihashi::OnGroundHit(GroundQuery* q)
{
    KirbyHandle* h;
    char* name;
    if (yakumonoOn != 0) {
        h = q->kirby;
        if (h != NULL) {
            name = dec_name0(q);
            if (FL_GlobMatch("hit3", name)) {
                dec_near(this, h);
            }
            name = GetName(q->part);
            if (strcmp(nameJumpA_, name) == 0) {
                if (dec_hit(this, h, q)) {
                    dec_anim(jobjJumpA_);
                }
            }
            name = GetName(q->part);
            if (strcmp(nameJumpB_, name) == 0) {
                if (dec_hit(this, h, q)) {
                    dec_anim(jobjJumpB_);
                }
            }
            name = GetName(q->part);
            if (strcmp(nameJumpC_, name) == 0) {
                if (dec_hit(this, h, q)) {
                    dec_anim(jobjJumpC_);
                }
            }
        }
    }
}

BG3000_Mawarushima::BG3000_Mawarushima(u8 on)
{
    jobj_ = findJoint("MAWARUSHIMA*");
    jobjShadowA_ = findJoint("MAWARUKAGE_A*");
    jobjShadowB_ = findJoint("MAWARUKAGE_B*");
    jobjShadowC_ = findJoint("MAWARUKAGE_C*");
    if (jobj_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x3B0, "jobj_");
    }
    if (jobjShadowA_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x3B1, "jobjShadowA_");
    }
    if (jobjShadowB_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x3B2, "jobjShadowB_");
    }
    if (jobjShadowC_ == NULL) {
        __assert("a2d_bg3000.cpp", 0x3B3, "jobjShadowC_");
    }
    HSD_JObj* ja = FL_JObj_FindJoint(dynamic_cast<Course*>(Singleton<Course>::instance)->model.ptr, "MAWARUISEKI_A*");
    HSD_JObj* jb = FL_JObj_FindJoint(dynamic_cast<Course*>(Singleton<Course>::instance)->model.ptr, "MAWARUISEKI_B*");
    HSD_JObj* jc = FL_JObj_FindJoint(dynamic_cast<Course*>(Singleton<Course>::instance)->model.ptr, "MAWARUISEKI_C*");
    if (ja == NULL) {
        __assert("a2d_bg3000.cpp", 0x3B8, "ja");
    }
    if (jb == NULL) {
        __assert("a2d_bg3000.cpp", 0x3B9, "jb");
    }
    if (jc == NULL) {
        __assert("a2d_bg3000.cpp", 0x3BA, "jc");
    }
    CpuObstacleHandle_SetJObj(&cpuObstacleA.item, 4, ja, 9.0f);
    CpuObstacleHandle_SetJObj(&cpuObstacleB.item, 4, jb, 3.5f);
    CpuObstacleHandle_SetJObj(&cpuObstacleC.item, 4, jc, 5.0f);
    yakumonoOn = on;
    HSD_JObjSetRotationY(jobj_, 0.0f);
    startTimer = 0;
    timer = 0;
    reverse = 0;
    state = 0;
    turn = 0.0f;
}

static inline f32 spinStep(void)
{
    BG3000Info* e;
    f32 deg;
    CourseFactory* dc = GetCourseFactory();
    e = (dc->yakumono == 1) ? &BG3000_InfoNormal : &BG3000_InfoIntense;
    return 0.017453292f * e->spinIslandSpeed;
}

void BG3000_Mawarushima::Update()
{
    f32 scale;
    f32 ang;
    if (yakumonoOn != 0) {
        if (startTimer < 0xF0) {
            startTimer++;
            return;
        }
        scale = 1.0f;
        ang = spinStep();
        switch (state) {
        case 0:
            if (BG3000_GetInfo()->spinIslandReverseOk > 0.0f) {
                if (++timer != 0 && timer >= 0x190) {
                    state = 1;
                    timer = 0;
                }
            }
            break;
        case 1:
            scale *= BG3000_cos(1.5707964f * ((f32)timer / 300.0f));
            if (++timer != 0 && timer >= 0x12C) {
                state = 2;
                timer = 0;
            }
            break;
        case 2:
            if (++timer != 0 && timer >= 0x3C) {
                state = 3;
                timer = 0;
                reverse = !reverse;
            }
            scale = 0.0f;
            break;
        case 3:
            scale *= BG3000_sin(1.5707964f * ((f32)timer / 300.0f));
            if (++timer != 0 && timer >= 0x12C) {
                state = 0;
                timer = 0;
            }
            break;
        }
        if (reverse != 0) {
            ang = ang * scale;
        } else {
            ang = ang * -scale;
        }
        HSD_JObjSetRotationY(jobj_, ang + HSD_JObjGetRotationY(jobj_));
        HSD_JObjSetRotationY(jobjShadowA_, HSD_JObjGetRotationY(jobjShadowA_) - ang);
        HSD_JObjSetRotationY(jobjShadowB_, HSD_JObjGetRotationY(jobjShadowB_) - ang);
        HSD_JObjSetRotationY(jobjShadowC_, HSD_JObjGetRotationY(jobjShadowC_) - ang);
        turn = ang;
    }
}

#define TWO_PI 6.283185307179586
#define PI 3.141592653589793
#define HALF_PI 1.5707963267948966
#define QUARTER_PI (0.7853981633974483)

extern "C" f32 BG3000_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

void BG3000_Mawarushima::OnGroundHit(GroundQuery* q)
{
    KirbyHandle** hp = (KirbyHandle**)&q->kirby;
    if (*hp != NULL) {
        KirbyHandle* h = *hp;
        char* name = GetName(q->part);
        if (FL_GlobMatch("GROUND_MAWARUSHIMA*", name) && h->IsPushing() &&
            h->GetGroundDist() < 1.2f) {
            Vec d(h->GetPos());
            Vec r;
            Vec3 c;
            HSD_JObjSetupMatrix(jobj_);
            {
                Vec3 up;
                Vec w(jobj_->mtx[0][3], jobj_->mtx[1][3], jobj_->mtx[2][3]);
                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                PSVECSubtract(&d, &w, &d);
                c.x = d.x;
                c.y = d.y;
                c.z = d.z;
                PSVECCrossProduct(&c, &up, &c);
                r = c;
                PSVECNormalize(&r, &r);
                r.x = r.x;
                r.y = r.y;
                r.z = r.z;
                {
                    f32 m = PSVECMag(&d);
                    PSVECScale(&r, &r, turn * -m);
                }
                h->SetCarryVel(r);
            }
        }
    }
}

void BG3000_Mawarushima::OnSegmentHit(SegmentQuery* q)
{
    char* name = GetName(q->part);
    if (FL_GlobMatch("GROUND_MAWARUSHIMA*", name)) {
        Vec d(q->pos);
        Vec r;
        Vec3 c;
        HSD_JObjSetupMatrix(jobj_);
        {
            Vec3 up;
            Vec w(jobj_->mtx[0][3], jobj_->mtx[1][3], jobj_->mtx[2][3]);
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            PSVECSubtract(&d, &w, &d);
            c.x = d.x;
            c.y = d.y;
            c.z = d.z;
            PSVECCrossProduct(&c, &up, &c);
            r = c;
            PSVECNormalize(&r, &r);
            r.x = r.x;
            r.y = r.y;
            r.z = r.z;
            {
                f32 m = PSVECMag(&d);
                PSVECScale(&r, &r, turn * -m);
            }
            q->push.x = r.x;
            q->push.y = r.y;
            q->push.z = r.z;
        }
    }
}

BG3000::~BG3000() { BG3000_instance = 0; }
