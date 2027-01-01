#include "types.h"
#include "game/kar_vec.h" /* first: its Vec derives from the SDK Vec3, declared here as C++ */
#include "game/fl_texture.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/a2d_kirby.h"
#include "game/a2d_base.h"
#include "game/a2d_gamesession.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/fl_jobj.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_kirbyjointanim.h"
#include "game/a2d_audience.h"
#include "game/a2d_postdraw.h"
#include "game/fl_scene.h"
#include "game/a2d_math.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/a2d_unit.h"
#include "game/a2d_kirbystate_inl.h"
#include "game/kar_cpp.h"
#include "game/a2d_sound.h"
#include "game/mnglobal.h"
#include "dolphin/mtx.h"

template <int N>
f32 UnitPow(f32 x)
{
    return UnitPower<N>::of(x);
}

KirbyOperate::KirbyOperate(KirbyWork* arg) : work(arg)
{
    work->state_frame = 0;
    work->scale = 1.0f;
    KirbySound_UpdateCharge(&work->sound, 0, UnitPercent(0.0f));
    HSD_JObjSetRotationY(work->rotate, 0.0f);
}

/* what the acceleration a adds to a speed in the time t */
static inline f32 airPushAccel(KirbyPerform* kp, f32 handicap, const f32& boost) { return blend(kp->airPushAccel, handicap, boost); }
static inline f32 one(void) { return 1.0f; }
static inline f32 gain(f32 x, F32ValueOut k) { f32 speed; f32 frame; { f32 acc = x * (one() * (UnitPow<-2>(1.0f) * (UnitPow<1>(1.0f) * UnitPow<0>(1.0f)))); speed = acc; } speed *= k.v; frame = unitMPerFrame(); return speed / frame; }

void KirbyOperate::ApplyGravity()
{
    f32 gravity = gain(Kirby_GetParam()->gravity, UnitFrame(1.0f));
    KirbyWork* w = work;
    w->vel.y -= gravity;
    if (w->air_frame > w->push_frame && w->pushing) {
        work->vel.y -= gain(airPushAccel(Kirby_GetParam(), handicapClamped(work), boost(work)), UnitFrame(1.0f));
    }
    work->vel.y *= Kirby_GetParam()->vertDamp;
}

inline FL_JObjAnimSubTreeFind::~FL_JObjAnimSubTreeFind() {}
inline EffectHandle::~EffectHandle() { EffectHandle_Stop(this, 0); }
inline PostDrawEffect::~PostDrawEffect() {}
inline EffectLantern::~EffectLantern()
{
    if (jobj != NULL) {
        HSD_JObjUnref(jobj);
        jobj = 0;
    }
}
inline CommicSign::~CommicSign()
{
    HSD_JObjUnref(jobj_);
    jobj_ = 0;
}
inline GameScript::~GameScript() {}
inline KirbyDisplay::~KirbyDisplay() {}
inline KirbyJointAnim::~KirbyJointAnim()
{
    if (--KirbyJointAnim_Count == 0) {
        delete KirbyJointAnim_SharedMap;
        KirbyJointAnim_SharedMap = 0;
    }
}
inline CurveRumbleHandle::~CurveRumbleHandle() {}

/* The Kirby's animation-name tables (AC_<n>PCOLOR / AC_C_<n>PCOLOR / AC_<n>P_COLOR, 8 names each),
 * indexed by the player colour and handed to FL_JObjAnimSubTreeFind's ctor as its anim name
 * (__ct__9KirbyWorkFP6ArcHdrlllP11KirbyHandle, KirbyWork_SetPlayerColor) */

/* __ct__9KirbyWorkFP6ArcHdrlllP11KirbyHandle's inline functions: it uses up the inline size budget, so the larger ones stay calls and the compiler puts them behind it, the
 * last one used first */
inline FL_JObj* newSceneJObj(SceneDesc* h) { return new FL_JObj(FL_GetSceneModel(h, 0)); }
/* The class's ctor. As a member function it colours `this` and arc the other way round (r30 / r31), so it is a function
 * that builds the object in place. */
extern "C" u8 __vt__14KirbyJointAnim[];
extern "C" inline KirbyJointAnim* KirbyJointAnim_ctor(void* mem, ArcHdr* arc, SceneDesc* scene, FL_JObj* model)
{
    KirbyJointAnim* self = (KirbyJointAnim*)mem;

    *(void**)self = __vt__14KirbyJointAnim;
    self->model = model;
    self->name = 0;
    self->from.ptr = 0;
    self->to.ptr = 0;
    self->from = kar::auto_ptr<FL_JObj>(newSceneJObj(scene));
    self->to = kar::auto_ptr<FL_JObj>(newSceneJObj(scene));
    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(self->from.get(), 0), 8);
    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(self->to.get(), 0), 8);
    if (KirbyJointAnim_Count++ == 0) {
        KirbyJointAnim_SharedMap = new KirbyJointAnimMap(arc);
    }
    self->blending = 0;
    self->blend = 0;
    self->frame = 0;
    self->blend_name = 0;
    return self;
}

extern "C" {
/* nothing calls it; the ctor names it, so the compiler writes it out there, and the link keeps it */
inline void fn_802D3D14(void) {}

}

inline EffectLoupe::EffectLoupe() : PostDrawEffect(640.0f, 640.0f)
{
    Vec3 center;

    type = 1;
    center.x = 320.0f;
    center.y = 240.0f;
    center.z = 0.0f;
    pos = center;
    var_indOffset = -0.37f;
    timeLeft = 0;
    x70 = 0;
    disable(center);
}

inline EffectVoice::EffectVoice(Vec3* pos) : PostDrawEffect(24.0f, 24.0f), owner_pos(pos)
{
    type = 0;
    enabled = 0;
    var_indOffset = -0.19999999f;
    timeLeft = 0;
    duration = 0;
    var_jitter = 0;
}

inline CurveRumbleHandle::CurveRumbleHandle(s32 port) : RumbleMgr::Handle(port) { reset(); }

inline KirbyWork::PerFrame::PerFrame(f32 x)
{
    f32 unit = 1.0f;
    f32 perFrame = unit * (UnitPow<-1>(0.016666668f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f)));
    v = x * perFrame;
}
inline KirbyWork::Percent::Percent(f32 x)
{
    f32 unit = 0.01f;
    f32 percent = unit * (UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f)));
    v = x * percent;
}

#define STOP4(res, nm)                                                \
    {                                                                 \
        HSD_DObj* d = FL_JObj_FindJoint(res, nm)->u.dobj;             \
        HSD_AObjStopAnim(d->mobj->tobj->aobj, 0, 0);                  \
        HSD_AObjStopAnim(d->next->mobj->tobj->aobj, 0, 0);            \
        HSD_AObjStopAnim(d->next->next->mobj->tobj->aobj, 0, 0);      \
        HSD_AObjStopAnim(d->next->next->next->mobj->tobj->aobj, 0, 0); \
    }
#define STOP1(res, nm) HSD_AObjStopAnim(FL_JObj_FindJoint(res, nm)->u.dobj->mobj->tobj->aobj, 0, 0)

/* the first model of a .tm image of the archive */
#define LOAD_SCENE(nm) FL_LoadScene(FL_ArchiveFindData(arc, nm))
#define LOADRES(m, nm)                                                \
    scene = LOAD_SCENE(nm);                                            \
    m = FL_JObjPtr(new FL_JObj(FL_GetSceneModel(scene, 0)))
KirbyWork::KirbyWork(ArcHdr* arc, s32 idx, s32 playerColor, s32 p7, KirbyHandle* owner)
    : owner(owner),
      color(playerColor),
      pos(0.0f, 0.0f, 0.0f),
      dir(0.0f, 0.0f, 1.0f),
      vel(0.0f, 0.0f, 0.0f),
      pushing(0),
      can_charge(1),
      push_blend(0.0f),
      charge(0.0f),
      prev_charge(0.0f),
      dash_charge(0.0f),
      turn_speed(0.0f),
      x44(1.0f),
      x48(1.0f),
      wall_accel_fix(1.0f),
      wall_angle_fix(0.0f),
      dash_factor(1.0f),
      state_frame(0xFFFF),
      push_frame(0xFFFF),
      prev_push_frame(0xFFFF),
      max_charge_frame(0xFFF),
      x68(0xFFFF),
      dash_frame(0xFFFF),
      x70(0xFFFF),
      air_frame(0xFFFF),
      land_frame(0xFFFF),
      recover_frame(0xFFFF),
      wall_frame(0xFFFF),
      blink_time(0),
      hit_stop(0),
      var_wall_coll_off_time(0),
      fire_count(0),
      max_hit_players(0),
      airborne(0),
      jumping(0),
      travel_dist(0.0f),
      wobble_x(0.0f),
      wobble_z(0.0f),
      wobble_vel_x(0.0f),
      wobble_vel_z(0.0f),
      ground_hit(0),
      ground_kind(-1),
      ground_dist(0.0f),
      ground_normal(0.0f, 1.0f, 0.0f),
      carry_vel(0.0f, 0.0f, 0.0f),
      ground_name(0),
      sound(owner->GetPlayer(), p7),
      rumble(owner->GetPlayer()),
      var_event_rumble(owner->GetPlayer()),
      attack_rumble(owner->GetPlayer()),
      blow_vel(0.0f, 0.0f, 0.0f),
      x45C(0),
      star_tilt_x(0.0f),
      star_tilt_z(0.0f),
      scale(1.0f),
      anims(0),
      rearHide(&pos, &dir),
      voice(&pos),
      lantern(&pos),
      sign(owner->GetPlayer())
{
    {
        char* nm[2] = { "STAR1500.tm", "STAR1600.tm" };
        SceneDesc* scene = LOAD_SCENE(nm[idx]);
        fn_802D3D14;
        model = FL_JObjPtr(new FL_JObj(FL_GetSceneModel(scene, 0)));
    }
    kirbyStand = FL_JObj_FindJoint(model.get(), "KIRBY_STAND*");
    starControl = FL_JObj_FindJoint(model.get(), "STAR_CONTROL*");
    rotate = FL_JObj_FindJoint(model.get(), "rotate*");
    itemNull = FL_JObj_FindJoint(model.get(), "ITEM_NULL*");
    newArrow = FL_JObj_FindJoint(model.get(), "new_arrow*");
    coll = FL_JObj_FindJoint(model.get(), "COLL*");
    dushNull = FL_JObj_FindJoint(model.get(), "dush_null*");
    chargeAnim = SubTreeFindPtr(new FL_JObjAnimSubTreeFind(model.get(), "StarLOD1M*", "AC_S_CHARGE"));
    chargeEndLoopAnim = SubTreeFindPtr(new FL_JObjAnimSubTreeFind(model.get(), "StarLOD1M*", "AC_S_CHARGE_END_LOOP"));
    chargeEndAnim = SubTreeFindPtr(new FL_JObjAnimSubTreeFind(model.get(), "StarLOD1M*", "AC_S_CHARGE_END"));
    dushAnim = SubTreeFindPtr(new FL_JObjAnimSubTreeFind(model.get(), "dush_null*", "AC_S_DUSH"));
    restart(dushAnim.get());
    blustAnim = SubTreeFindPtr(new FL_JObjAnimSubTreeFind(model.get(), "wing_null", "AC_S_BLUST"));
    restart(blustAnim.get());
    boostChargeAnim = SubTreeFindPtr(new FL_JObjAnimSubTreeFind(model.get(), "boost_effect_model", "AC_S_CHARGE"));
    restart(boostChargeAnim.get());
    boostNormalAnim = SubTreeFindPtr(new FL_JObjAnimSubTreeFind(model.get(), "boost_effect_model", "AC_S_NORMAL"));
    restart(boostNormalAnim.get());
    SceneDesc* scene = LOAD_SCENE("KIRBY.tm");
    anim_model = FL_JObjPtr(new FL_JObj(FL_GetSceneModel(scene, 0)));
    HSD_JObjCopyMtx(FL_JObj_FindJoint(anim_model.get(), 0), kirbyStand->mtx);
    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(anim_model.get(), 0), 8);
    KirbyJointAnim* anim = (KirbyJointAnim*)operator new(sizeof(KirbyJointAnim));
    if (anim) {
        anim = KirbyJointAnim_ctor(anim, arc, scene, anim_model.get());
    }
    jointAnim = KirbyJointAnimPtr(anim);
    hand = FL_JObj_FindJoint(anim_model.get(), "KIRBY_HAND");
    KirbyWork_SetPlayerColor(this, color);
    FL_JObj_AddAnimByName(anim_model.get(), "TEXTURE_ANIME", 1);
    {
        FL_JObjAnimSubTreeFind a1(anim_model.get(), "BodyLOD1M", "TEXTURE_ANIME");
        restart(&a1);
        setRate(&a1, 0.0);
        {
            HSD_DObj* d = FL_JObj_FindJoint(anim_model.get(), "BodyLOD1M")->u.dobj;
            HSD_AObjStopAnim(d->mobj->tobj->aobj, 0, 0);
            HSD_AObjStopAnim(d->next->mobj->tobj->aobj, 0, 0);
            HSD_AObjStopAnim(d->next->next->mobj->tobj->aobj, 0, 0);
            HSD_AObjStopAnim(d->next->next->next->mobj->tobj->aobj, 0, 0);
            faceAObjs[0] = d->next->mobj->tobj->next->aobj;
            faceAObjs[1] = d->next->next->mobj->tobj->next->aobj;
            colorAObj = d->next->next->next->mobj->tobj->next->aobj;
        }
        STOP1(anim_model.get(), "RHandLOD1M");
        STOP1(anim_model.get(), "LHandLOD1M");
        STOP1(anim_model.get(), "RFootLOD1M");
        STOP1(anim_model.get(), "LFootLOD1M");
        LOADRES(ac0316, "AC0316.tm");
        HSD_JObjModifyFlagsAll(FL_JObj_FindJoint(ac0316.get(), 0), 8, 8);
        char* tbl[8] = { "AC_1PCOLOR", "AC_2PCOLOR", "AC_3PCOLOR", "AC_4PCOLOR", "AC_5PCOLOR", "AC_6PCOLOR", "AC_7PCOLOR", "AC_8PCOLOR" };
        FL_JObjAnimSubTreeFind a2(ac0316.get(), "null8", tbl[color]);
        restart(&a2);
        setRate(&a2, 0.0);
        ac0316->anim();
        FL_JObj_AddAnimByName(ac0316.get(), "AC_VOICE", 1);
        HSD_ForeachAnim(ac0316->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
        STOP4(ac0316.get(), "BodyLOD1M");
        STOP4(ac0316.get(), "BodyDrawLOD1M_NEW");
        STOP1(ac0316.get(), "RHandLOD1M");
        STOP1(ac0316.get(), "LHandLOD1M");
        STOP1(ac0316.get(), "RFootLOD1M");
        STOP1(ac0316.get(), "LFootLOD1M");
        {
            SceneDesc* scene = LOAD_SCENE("OB0200.tm");
            ob0200 = FL_JObjPtr(new FL_JObj(FL_GetSceneModel(scene, 0)));
            LOADRES(ob0300, "OB0300.tm");
            LOADRES(ob0400, "OB0400.tm");
            LOADRES(ob0500, "OB0500.tm");
            LOADRES(ob0600, "OB0600.tm");
            LOADRES(ob0700, "OB0700.tm");
            LOADRES(ob0800, "OB0800.tm");
            LOADRES(ob0a00, "OB0a00.tm");
            LOADRES(ob0c00, "OB0c00.tm");
            LOADRES(ob0d00, "OB0d00.tm");
            LOADRES(ob1000, "OB1000.tm");
            LOADRES(ob1300, "OB1300.tm");
            LOADRES(ob1700, "OB1700.tm");
            LOADRES(ob1b00, "OB1b00.tm");
            LOADRES(ob2100, "OB2100.tm");
            LOADRES(ob2200, "OB2200.tm");
            LOADRES(ob2300, "OB2300.tm");
            LOADRES(ob2400, "OB2400.tm");
            LOADRES(ob2500, "OB2500.tm");
            FL_JObj_AddAnimByIndex(ob2500.get(), 0, 1);
            HSD_ForeachAnim(ob2500->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 0.0);
            LOADRES(ob2600, "OB2600.tm");
            LOADRES(ob2700, "OB2700.tm");
        }
        ground_drag[1] = 0.0f;
        ground_drag[0] = 0.0f;
    }
}

extern "C" void KirbyWork_SetPlayerColor(KirbyWork* self, s32 idx)
{
    char* t1[8] = { "AC_C_1PCOLOR", "AC_C_2PCOLOR", "AC_C_3PCOLOR", "AC_C_4PCOLOR", "AC_C_5PCOLOR", "AC_C_6PCOLOR", "AC_C_7PCOLOR", "AC_C_8PCOLOR" };
    FL_JObjAnimSubTreeFind r1(self->model.get(), "new_arrow*", t1[idx]);
    restart(&r1);
    setRate(&r1, 0.0);
    {
        char* t2[8] = { "AC_1P_COLOR", "AC_2P_COLOR", "AC_3P_COLOR", "AC_4P_COLOR", "AC_5P_COLOR", "AC_6P_COLOR", "AC_7P_COLOR", "AC_8P_COLOR" };
        FL_JObjAnimSubTreeFind r2(self->anim_model.get(), "BodyLOD1M", t2[idx]);
        restart(&r2);
        setRate(&r2, 0.0);
        KirbyJointAnim_Update(self->jointAnim.get());
    }
}

/* KirbyWork per-frame counters (KirbyWork.state_frame is the first) */
void KirbyWork_Update(KirbyWork* p) {
    p->prev_charge.v = p->charge.v;
    p->state_frame++;
    p->push_frame++;
    p->prev_push_frame++;
    p->max_charge_frame++;
    p->x68++;
    p->dash_frame++;
    p->x70++;
    p->air_frame++;
    p->land_frame++;
    p->recover_frame++;
    p->wall_frame++;
    if (p->blink_time != 0) {
        p->blink_time--;
    }
    if (p->hit_stop != 0) {
        p->hit_stop--;
    }
    if (p->var_wall_coll_off_time != 0) {
        p->var_wall_coll_off_time--;
    }
    p->push_blend += 0.4f * (p->pushing - p->push_blend);
    p->travel_dist += PSVECMag(&p->vel);
    p->wobble_vel_x = 0.1f * -p->wobble_x + p->wobble_vel_x;
    p->wobble_vel_x *= 0.7f;
    p->wobble_x = p->wobble_x + p->wobble_vel_x;
    if (p->wobble_x > 1.0f) {
        p->wobble_x = 1.0f;
        p->wobble_vel_x = -p->wobble_vel_x;
    } else if (p->wobble_x < (-1.0f)) {
        p->wobble_x = (-1.0f);
        p->wobble_vel_x = -p->wobble_vel_x;
    }
    p->wobble_x = p->wobble_x + p->wobble_vel_x;
    p->wobble_vel_z = 0.1f * -p->wobble_z + p->wobble_vel_z;
    p->wobble_vel_z *= 0.7f;
    p->wobble_z = p->wobble_z + p->wobble_vel_z;
    if (p->wobble_z > 1.0f) {
        p->wobble_z = 1.0f;
        p->wobble_vel_z = -p->wobble_vel_z;
    } else if (p->wobble_z < (-1.0f)) {
        p->wobble_z = (-1.0f);
        p->wobble_vel_z = -p->wobble_vel_z;
    }
    p->wobble_z = p->wobble_z + p->wobble_vel_z;
}

/* the frame a set stands at */
static inline void setFrame(FL_JObjAnimSubTreeFind* a, f64 frame) { HSD_ForeachAnim(a->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, frame); }

extern "C" void KirbyWork_ResetBoostAnims(KirbyWork* self, f32 rate)
{
    restart(self->chargeAnim.get());
    setFrame(self->chargeAnim.get(), 0.0);
    setRate(self->chargeAnim.get(), rate);
    setRate(self->dushAnim.get(), rate);
    setFrame(self->dushAnim.get(), 0.0);
    setRate(self->blustAnim.get(), rate);
    setFrame(self->blustAnim.get(), 0.0);
    EffectHandle_Stop(&self->charge_effect, 0);
}

void KirbyWork_SetFaceAnimFrame(KirbyWork* work, u32 frame) {
    HSD_AObjSetCurrentFrame(work->faceAObjs[0], (f32) frame);
    HSD_AObjSetCurrentFrame(work->faceAObjs[1], (f32) frame);
    HSD_AObjSetRate(work->faceAObjs[0], 0.0f);
    HSD_AObjSetRate(work->faceAObjs[1], 0.0f);
}

void KirbyWork_SetColorAnimFrame(KirbyWork* work, u32 frame) {
    HSD_AObjSetCurrentFrame(work->colorAObj, (f32) frame);
    HSD_AObjSetRate(work->colorAObj, 0.0f);
}
