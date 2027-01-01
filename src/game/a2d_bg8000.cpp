/* Course 8's policy BG8000 (space: grind rails and the breakable poles), from BG8000_GetInfo to its dtor and the two
 * empty virtuals behind it */
#include "types.h"
#include "game/sfxid.h"
#include "game/kar_vec.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_bginfo.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "game/a2d_effect.h"
#include "game/fl_jobj.h"
#include "game/kar_cpp.h"
#include "game/heap.h"
#include "game/objcollect.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_sound.h"
#include "game/a2d_gamesession.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/a2d_base.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/a2d_math.h"
#include "game/a2d_kirby.h"
#include "msl/string.h"
#include "game/a2d_lavabomb.h"
#include "game/a2d_game_lib.h"
#include "game/vecinline.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_bg8000.h"
#include "game/a2d_stardustloops.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_maplists.h"
#include "game/a2d_rumbleinfo.h"
#include "game/a2d_sheettexmgr.h"
/* jobj.h's inlines are not expanded here: the copies below carry this file's assert strings */

/* RTTI names and base lists, PMF constants, the two BG8000Info tables and the CourseFactory names, defined before the
 * first function; the RTTI records {name, base list} name these objects. */
/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"
extern "C" {
BG8000Info BG8000_InfoNormal = {0.02f, 150.0f, 50.0f, 50.0f, 50.0f, 1.0f, 380.0f, 140.0f, 600.0f, 250.0f, 15.0f, 4.0f, 7.0f, 180.0f, 350.0f, 180.0f, 15.0f, 3.0f, 6.0f, 180.0f, 280.0f, 180.0f, 20.0f, 3.0f, 6.0f, 100.0f, 410.0f, 280.0f, 10.0f, 3.0f, 6.0f, 160.0f, 300.0f, 160.0f, 20.0f, 3.0f, 6.0f, 100.0f, 270.0f, 160.0f, 20.0f, 3.0f, 6.0f, 100.0f, 600.0f, 3.0f, 50.0f, 8.0f, 30.0f};
BG8000Info BG8000_InfoIntense = {0.04f, 200.0f, 50.0f, 50.0f, 50.0f, 2.0f, 320.0f, 220.0f, 350.0f, 250.0f, 55.0f, 3.0f, 6.0f, 180.0f, 350.0f, 250.0f, 52.0f, 3.0f, 6.0f, 180.0f, 260.0f, 200.0f, 55.0f, 2.0f, 4.0f, 100.0f, 320.0f, 220.0f, 53.0f, 3.0f, 6.0f, 160.0f, 230.0f, 190.0f, 53.0f, 3.0f, 6.0f, 80.0f, 260.0f, 200.0f, 53.0f, 3.0f, 6.0f, 90.0f, 300.0f, 6.0f, 70.0f, 10.0f, 90.0f};
}
inline CourseFactory* GetCourseFactory() { return dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance); }

extern "C" {
BG8000Info* BG8000_GetInfo(void)
{
    CourseFactory* o = GetCourseFactory();
    return (o->yakumono == 1) ? &BG8000_InfoNormal : &BG8000_InfoIntense;
}
}

extern "C" {

BG8000Info* BG8000_GetInfoByIndex(u32 i)
{
    return i == 0 ? &BG8000_InfoNormal : &BG8000_InfoIntense;
}
}

extern "C" {

void BG8000_PrintInfo(BG8000Info* info) {
    f32 v0;
    f32 v1;
    f32 v2;
    f32 v3;
    f32 v4;
    f32 v5;
    f32 v6;
    f32 v7;
    f32 v8;
    f32 v9;
    f32 v10;
    f32 v11;
    f32 v12;
    f32 v13;
    f32 v14;
    f32 v15;
    f32 v16;
    f32 v17;
    f32 v18;
    f32 v19;
    f32 v20;
    f32 v21;
    f32 v22;
    f32 v23;
    f32 v24;
    f32 v25;
    f32 v26;
    f32 v27;
    f32 v28;
    f32 v29;
    f32 v30;
    f32 v31;
    f32 v32;
    f32 v33;
    f32 v34;
    f32 v35;
    f32 v36;
    f32 v37;
    f32 v38;
    f32 v39;
    f32 v40;
    f32 v41;
    f32 v42;
    f32 v43;
    f32 v44;
    f32 v45;
    f32 v46;
    f32 v47;
    f32 v48;
    OSReport("/// BG8000情報\n");
    OSReport("static BG8000Info   infoDesc = {\n");
    v0 = info->spaceAnimRate;
    OSReport("    ");
    OSReport("/// %s\n", "背景の宇宙アニメーション再生レート");
    OSReport("    ");
    OSReport("%ff,\n", v0);
    v1 = info->railAvgWait;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレールの平均出現待機フレーム[f]");
    OSReport("    ");
    OSReport("%ff,\n", v1);
    v2 = info->rail1ARate;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１でＡが選択される確率[%]");
    OSReport("    ");
    OSReport("%ff,\n", v2);
    v3 = info->rail2ARate;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２でＡが選択される確率[%]");
    OSReport("    ");
    OSReport("%ff,\n", v3);
    v4 = info->rail3ARate;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３でＡが選択される確率[%]");
    OSReport("    ");
    OSReport("%ff,\n", v4);
    v5 = info->railMaxCount;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレールの同時最大出現数");
    OSReport("    ");
    OSReport("%ff,\n", v5);
    v6 = info->railOpenMaxTime;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレールのオープン状態最大時間[f]");
    OSReport("    ");
    OSReport("%ff,\n", v6);
    v7 = info->railOpenMinTime;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレールのオープン状態最小時間[f]");
    OSReport("    ");
    OSReport("%ff,\n", v7);
    v8 = info->rail1AMaxSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ａでの最高速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v8);
    v9 = info->rail1AMinSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ａでの最低速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v9);
    v10 = info->rail1ADecel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ａでの速度減少率[%]");
    OSReport("    ");
    OSReport("%ff,\n", v10);
    v11 = info->rail1AAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ａでの加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v11);
    v12 = info->rail1APushAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ａでのプッシュ時加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v12);
    v13 = info->rail1APushSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ａプッシュ増加速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v13);
    v14 = info->rail1BMaxSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ｂでの最高速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v14);
    v15 = info->rail1BMinSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ｂでの最低速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v15);
    v16 = info->rail1BDecel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ｂでの速度減少率[%]");
    OSReport("    ");
    OSReport("%ff,\n", v16);
    v17 = info->rail1BAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ｂでの加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v17);
    v18 = info->rail1BPushAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ｂでのプッシュ時加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v18);
    v19 = info->rail1BPushSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール１Ｂプッシュ増加速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v19);
    v20 = info->rail2AMaxSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ａでの最高速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v20);
    v21 = info->rail2AMinSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ａでの最低速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v21);
    v22 = info->rail2ADecel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ａ速度減少率[%]");
    OSReport("    ");
    OSReport("%ff,\n", v22);
    v23 = info->rail2AAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ａでの加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v23);
    v24 = info->rail2APushAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ａでのプッシュ時加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v24);
    v25 = info->rail2APushSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ａでのプッシュ増加速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v25);
    v26 = info->rail2BMaxSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ｂでの最高速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v26);
    v27 = info->rail2BMinSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ｂでの最低速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v27);
    v28 = info->rail2BDecel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ｂ速度減少率[%]");
    OSReport("    ");
    OSReport("%ff,\n", v28);
    v29 = info->rail2BAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ｂでの加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v29);
    v30 = info->rail2BPushAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ｂでのプッシュ時加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v30);
    v31 = info->rail2BPushSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール２Ｂでのプッシュ増加速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v31);
    v32 = info->rail3AMaxSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ａでの最高速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v32);
    v33 = info->rail3AMinSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ａでの最低速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v33);
    v34 = info->rail3ADecel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ａ速度減少率[%]");
    OSReport("    ");
    OSReport("%ff,\n", v34);
    v35 = info->rail3AAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ａでの加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v35);
    v36 = info->rail3APushAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ａでのプッシュ時加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v36);
    v37 = info->rail3APushSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ａでのプッシュ増加速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v37);
    v38 = info->rail3BMaxSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ｂでの最高速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v38);
    v39 = info->rail3BMinSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ｂでの最低速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v39);
    v40 = info->rail3BDecel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ｂ速度減少率[%]");
    OSReport("    ");
    OSReport("%ff,\n", v40);
    v41 = info->rail3BAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ｂでの加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v41);
    v42 = info->rail3BPushAccel;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ｂでのプッシュ時加速度[m/f/f]");
    OSReport("    ");
    OSReport("%ff,\n", v42);
    v43 = info->rail3BPushSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "グラインドレール３Ｂでのプッシュ増加速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v43);
    v44 = info->pillarAvgWait;
    OSReport("    ");
    OSReport("/// %s\n", "柱の平均待機フレーム[f]");
    OSReport("    ");
    OSReport("%ff,\n", v44);
    v45 = info->pillarMaxCount;
    OSReport("    ");
    OSReport("/// %s\n", "柱の同時出現数");
    OSReport("    ");
    OSReport("%ff,\n", v45);
    v46 = info->pillarBreakSpeed;
    OSReport("    ");
    OSReport("/// %s\n", "柱の破壊可能速度[km/h]");
    OSReport("    ");
    OSReport("%ff,\n", v46);
    v47 = info->pillarBreakHitStop;
    OSReport("    ");
    OSReport("/// %s\n", "柱の破壊によるヒットストップ[f]");
    OSReport("    ");
    OSReport("%ff,\n", v47);
    v48 = info->pillarBreakTurnAngle;
    OSReport("    ");
    OSReport("/// %s\n", "柱の破壊による方向修正角度[Deg]");
    OSReport("    ");
    OSReport("%ff,\n", v48);
    OSReport("};\n");
}
}

BG8000* BG8000_instance;    /* the BG8000 (set by its ctor, cleared by its dtor) */

static inline FL_JObj* courseModel() { return dynamic_cast<Course*>(Singleton<Course>::instance)->model.ptr; }

BG8000::BG8000() : grind(IsYakumonoOn(), courseModel()), poles(IsYakumonoOn(), courseModel(), Course_ControlPolicy_FindPart(this, "*BREAK*"))
{
    BG8000_instance = this;
    spaceAnimRate = BG8000_GetInfo()->spaceAnimRate;
    spaceJObj_ = FL_JObj_FindJoint(courseModel(), "*SPACE*");
    if (spaceJObj_ == NULL) {
        __assert("a2d_bg8000.cpp", 0x13e, "spaceJObj_");
    }
    FL_JObj_SetAllAObjRateByFlags(spaceJObj_, 0xffff, spaceAnimRate);
    grind.Reset();
    poles.Reset();
}

void BG8000::Reset()
{
    grind.Reset();
    poles.Reset();
}

void BG8000::Update()
{
    if (effect.id != 0x7531) {
        EffectHandle_Kill(&effect, 0);
        EffectHandle_Set(&effect, 0x2a3b, 0, (void*)0, (Vec3*)0, (Quaternion*)0);
    }
    if (grind.active) {
        grind.railA.Update();
        grind.railB.Update();
        grind.railC.Update();
    }
    poles.Update();
}

void BG8000::Draw()
{
    poles.Draw();
}

static inline void touchPoles(BG8000::PoleContainer* c, WallQuery* q)
{
    for (u32 i = 0; i < c->poles.size; i++) {
        c->poles.data[i]->Touch(q);
    }
}

/* the wall query's hit: while the poles are active, each of them is checked against it */
void BG8000::OnWallHit(WallQuery* q)
{
    if (poles.active) {
        touchPoles(&poles, q);
    }
}

void BG8000::OnGroundHit(GroundQuery* q)
{
    grind.OnGroundHit(q);
}

/* BG8000::Pole::Pole (the HASHIRA pole): a real ctor. The member EffectHandle / SoundHandle ctors are the real
 * inline ones. */

BG8000::Pole::Pole(HSD_JObj* a1, HSD_JObj* hidejobj, FL_JObj* a3, s32 a4, char* a5) : wallName(a5)
{
    Vec3 t;
    HSD_JObj* j;
    if (a1 == NULL) __assert("a2d_bg8000.cpp", 0x178, "jobj");
    if (hidejobj == 0) __assert("a2d_bg8000.cpp", 0x179, "hidejobj");
    joint = a1;
    HSD_JObjSetupMatrix(joint->child->child);
    j = joint->child->child;
    t.x = j->mtx[0][3];
    t.y = j->mtx[1][3];
    t.z = j->mtx[2][3];
    hideJObj = hidejobj;
    var_hashiraKind = a4;
    breakmodelset_ = a3->desc;
    if (breakmodelset_ == NULL) __assert("a2d_bg8000.cpp", 0x186, "breakmodelset_");
    breakjobj_ = HSD_JObjLoadJoint(a3->desc->joint);
    if (breakjobj_ == NULL) __assert("a2d_bg8000.cpp", 0x18a, "breakjobj_");
    FL_JObj_AddModelSetAnim(breakjobj_, breakmodelset_, 0);
    HSD_JObjSetTranslate(breakjobj_, &t);
    Reset();
}

extern "C" {

/* BG8000::Pole: back to the wait state (the ctor's and PoleContainer slot 1's call) */
void BG8000::Pole::Reset() {
    EnterWait();
}
}

extern "C" {

static inline BG8000Info* getParam(void)
{
    CourseFactory* d = GetCourseFactory();
    BG8000Info* p = &BG8000_InfoIntense;
    if (d->yakumono == 1) {
        p = &BG8000_InfoNormal;
    }
    return p;
}

/* BG8000::Pole: enter state 0 (wait pillarAvgWait * HSD_Randf() + 1 frames) and reset the joint's animation */
void BG8000::Pole::EnterWait()
{
    BG8000Info* p;
    state = 0;
    p = getParam();
    timer = (u32)(p->pillarAvgWait * HSD_Randf()) + 1;
    FL_JObj_SetAllAObjOnceRangeByFlags(joint, 0xFFFF, 0.0f, 5.0f);
    FL_JObj_ReqAllAObjByFlags(joint, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(joint, 0xFFFF, 0.0f);
}
}

extern "C" {

/* Update__Q26BG80004PoleFv's steps: state 1 (the rise, anim frames 6..60), state 2 (61..90) and the broken pole's pieces */
static inline void startRise(BG8000_Pole* self)
{
    self->state = 1;
    FL_JObj_SetAllAObjOnceRangeByFlags(self->joint, 0xFFFF, 6.0f, 60.0f);
    FL_JObj_ReqAllAObjByFlags(self->joint, 0xFFFF, 6.0f);
    FL_JObj_SetAllAObjRateByFlags(self->joint, 0xFFFF, 1.0f);
}

static inline void startTop(BG8000_Pole* self)
{
    self->state = 2;
    FL_JObj_SetAllAObjOnceRangeByFlags(self->joint, 0xFFFF, 61.0f, 90.0f);
    FL_JObj_ReqAllAObjByFlags(self->joint, 0xFFFF, 6.0f);
    FL_JObj_SetAllAObjRateByFlags(self->joint, 0xFFFF, 1.0f);
}

static inline void moveParts(BG8000_Pole* self)
{
    Vec3* p;
    HSD_JObj* j;
    u32 i;
    j = self->breakjobj_->child;
    for (i = 0; i < 4; i++) {
        self->pieceVel[i].y -= 0.05f;
        PSVECAdd(&self->piecePos[i], &self->pieceVel[i], &self->piecePos[i]);
        p = &self->piecePos[i];
        HSD_JObjSetTranslate(j, p);
        j = j->next;
    }
}

static inline void moveParts_w1(BG8000_Pole* self) { moveParts(self); }
static inline void moveParts_w1w(BG8000_Pole* self) { moveParts_w1(self); }

/* the steps' 6/60/61/90/0.05 were pooled here, before Break__Q26BG80004PoleFv's literals, by code that did not reach the DOL
 * (dead-stripped). This "forcestrip" stand-in (dbcamera.c idiom) expands the steps at that point to pool them in
 * that order; mwld strips it, and the section keeps it out of .text. */
#pragma section RX "forcestrip"
__declspec(section "forcestrip") static void tu_pool_order_(BG8000_Pole* self) {
    startRise(self);
    startTop(self);
    moveParts(self);
}

extern "C" inline void* GetGameCamera() { return dynamic_cast<GameCamera*>(Singleton<GameCamera>::instance); }

void BG8000::Pole::Break()
{
    u8 order[4];
    Vec3 pos;
    Vec3 eye;
    HSD_JObj* j;
    u8* p;
    u8 i;
    u32 n;

    state = 4;
    FL_JObj_SetAllAObjOnceRangeByFlags(joint, 0xFFFF, 0.0f, 5.0f);
    FL_JObj_ReqAllAObjByFlags(joint, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(joint, 0xFFFF, 0.0f);
    FL_JObj_ReqAllAObjByFlags(breakjobj_, 0xFFFF, 0.0f);
    j = breakjobj_;
    EffectHandle_Kill(&effect, 0);
    EffectHandle_Set(&effect, 0x2A35, 1, j, 0, 0);
    HSD_JObjSetupMatrix(breakjobj_);
    j = breakjobj_;
    vecSet(&pos, j->mtx[0][3], j->mtx[1][3], j->mtx[2][3]);
    SoundHandle_Play(&sound, SFX_a2d_map_light_obj_crash, &pos);
    timer = 0x118;
    HSD_CObjGetEyeVector(((struct GameCamera*)GetGameCamera())->cobj, &eye);
    eye.y = 0.0f;
    if (0.0f == eye.x && 0.0f == eye.z) {
        eye.z = 1.0f;
    } else {
        PSVECNormalize(&eye, &eye);
    }
    order[0] = 0;
    order[1] = 1;
    order[2] = 2;
    order[3] = 3;
    p = order;
    for (i = 0; i < 4; i++) {
        u8 r = HSD_Randi(4);
        u8 t = p[r];
        p[r] = p[i];
        p[i] = t;
    }
    for (n = 0; n < 4; n++) {
        u8 k = *p;
        f32 q = 1.5707964f;
        f32 a = (f32)n * q + 0.69813168f * (HSD_Randf() - 0.5f) - 3.1415927f;
        Vec3 v = eye;
        lbVector_Rotate(&v, 2, a);
        v.y = 2.5f + (HSD_Randf() - 0.5f);
        PSVECScale(&v, &v, 0.6f);
        pieceVel[k].x = v.x;
        pieceVel[k].y = v.y;
        pieceVel[k].z = v.z;
        piecePos[k].z = 0.0f;
        piecePos[k].y = 0.0f;
        piecePos[k].x = 0.0f;
        p++;
    }
}

static inline BG8000Info* getBG8000Info(void)
{
    CourseFactory* m = GetCourseFactory();
    BG8000Info* p = &BG8000_InfoIntense;
    if (m->yakumono == 1) {
        p = &BG8000_InfoNormal;
    }
    return p;
}

static inline void reset(BG8000_Pole* self)
{
    self->state = 0;
    self->timer = (u32)(getBG8000Info()->pillarAvgWait * HSD_Randf()) + 1;
    FL_JObj_SetAllAObjOnceRangeByFlags(self->joint, 0xFFFF, 0.0f, 5.0f);
    FL_JObj_ReqAllAObjByFlags(self->joint, 0xFFFF, 0.0f);
    FL_JObj_SetAllAObjRateByFlags(self->joint, 0xFFFF, 0.0f);
}

static inline void __blk1(BG8000_Pole* self, u32 cnt) {
            u32 i;
            BG8000* m = BG8000_instance;
            f32 fc;
            CourseFactory* md;
            BG8000Info* pp;
            for (i = 0; i < m->poles.poles.size; i++) {
                if (m->poles.poles.data[i]->state != 0) {
                    cnt++;
                }
            }
            md = GetCourseFactory();
            pp = &BG8000_InfoIntense;
            fc = (f32)cnt;
            if (md->yakumono == 1) {
                pp = &BG8000_InfoNormal;
            }
            if (fc < pp->pillarMaxCount) {
                startRise(self);
            } else {
                reset(self);
            }
        }
void BG8000::Pole::Update()
{

    switch (state) {
    case 0:
        if (timer != 0) {
            timer--;
        } else { __blk1(this, 0); }
        break;
    case 1:
        if (FL_JObj_IsAllAObjFinished(joint)) {
            startTop(this);
        }
        break;
    case 2:
        if (FL_JObj_IsAllAObjFinished(joint)) {
            state = 3;
        }
        break;
    case 3:
        break;
    case 4: {
        if (timer != 0) {
            timer--;
        } else {
            state = 5;
            timer = 300;
        }
        HSD_JObjAnimAll(breakjobj_);
        moveParts_w1w(this);
        break;
    }
    case 5:
        if (timer != 0) {
            timer--;
        } else {
            reset(this);
        }
        break;
    }
}
}

extern "C" {
/* BG8000::Pole draw (PoleContainer slot 3): the flying pieces of a broken pole */
void BG8000::Pole::Draw()
{
    if (state == 4) {
        HSD_JObjDispAll(breakjobj_, 0, 1, 0);
        HSD_JObjDispAll(breakjobj_, 0, 4, 0);
        HSD_JObjDispAll(breakjobj_, 0, 2, 0);
    }
}
}

void BG8000::Pole::Touch(WallQuery* q)
{
    KirbyHandle* e;
    const char* name;
    Vec3 v;
    f32 r;
    f32 a;
    f32 b;
    Vec* obj;
    BG8000Info* p;
    u32* cnt;
    f32 one = 1.0f;

    if (state == 2 || state == 3) {
        e = q->kirby;
        if (e != NULL) {
            name = q->part->ref->src[-1] ? q->part->ref->src[-1] : "";
            if (FL_GlobMatch(wallName, name)) {
                v = q->dir;
                r = getParam()->pillarBreakSpeed;
                a = one * (UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(1.0f)));
                b = one * (UnitPow<-1>(0.016666668f) * (UnitPow<1>(1.0f) * UnitPow<0>(1.0f)));
                if (PSVECMag(&v) > (r * a) / b) {
                    Break();
                    e->SetHitStop((u32)getParam()->pillarBreakHitStop);
                    obj = (Vec*)&e->GetDir();
                    p = getParam();
                    {
                        f32 t = HSD_Randf() - 0.5f;
                        f32 s = 2.0f * t;
                        lbVector_Rotate(obj, 2, s * (0.017453292f * p->pillarBreakTurnAngle));
                    }
                    e->SetDir(*obj);
                    if (e->IsHumanControlled()) {
                        s32 i = e->GetPlayer();
                        BG8000* t = BG8000_instance;
                        if (t->poles.breakCount[i] < 0xFFFFFFFF) {
                            t->poles.breakCount[i]++;
                        }
                    }
                }
            }
        }
    }
}

BG8000::PoleContainer::PoleContainer(u8 on, FL_JObj* model, FL_JObj* break_top) : active(on)
{
    HSD_JObj* j;
    if (break_top == NULL) {
        __assert("a2d_bg8000.cpp", 0x27E, "break_top");
    }
    {
        char name[] = "*HASHIRA_AA*";
        char modelName[] = "*HASHIRA_MODEL_AA*";
        s32 nameLen = strlen(name);
        s32 modelLen = strlen(modelName);
        while ((j = FL_JObj_FindJoint(model, name)) != 0) {
            char* wall = FL_JObj_FindDObjNameUnder(model, j, "*WALL_HASHIRA*");
            poles.push_back(new Pole(j, FL_JObj_FindJoint(model, modelName), break_top, 0, wall));
            name[nameLen - 2]++;
            modelName[modelLen - 2]++;
        }
    }
    {
        char name[] = "*HASHIRA_BA*";
        char modelName[] = "*HASHIRA_MODEL_BA*";
        s32 nameLen = strlen(name);
        s32 modelLen = strlen(modelName);
        while ((j = FL_JObj_FindJoint(model, name)) != 0) {
            char* wall = FL_JObj_FindDObjNameUnder(model, j, "*WALL_HASHIRA*");
            poles.push_back(new Pole(j, FL_JObj_FindJoint(model, modelName), break_top, 1, wall));
            name[nameLen - 2]++;
            modelName[modelLen - 2]++;
        }
    }
}

BG8000::~BG8000() { BG8000_instance = 0; }
