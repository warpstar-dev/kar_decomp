/* Kirby states an item gives, the inline functions of the items' effects and the blur trail's vector */
#include "types.h"
#include "msl/string.h"
#include "game/sfxid.h"
#include "msl/vector_t.h" /* ahead of game/a2d_objlist.h: the compiler writes the instances in the order the templates stand in */
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "game/a2d_rumbleinfo.h"
#include "game/kar_vec.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/a2d_commicsign.h"
#include "game/colldobjdesc.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_maplists.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_base.h"
#include "game/a2d_kirby.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_effect.h"
#include "game/a2d_effector.h"
#include "game/a2d_nodepool.h"
#include "game/a2d_sound.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/fl_jobj.h"
#include "dolphin/mtx.h"
#include "msl/math_inline.h"
#include "msl/math.h"

/* The game's lists and managers in the order of their class records */
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
#include "game/a2d_itemlists.h"
#include "game/a2d_kirbyfull.h"
#include "msl/trig_inline.h"
inline MineMgr::Mine* FirstMine() { return dynamic_cast<MineMgr::Mine*>(ObjCollect<MineMgr::Mine>::head); }
inline MissileMgr::Missile* FirstMissile() { return dynamic_cast<MissileMgr::Missile*>(ObjCollect<MissileMgr::Missile>::head); }
inline GrenadeMgr::Grenade* FirstGrenade() { return dynamic_cast<GrenadeMgr::Grenade*>(ObjCollect<GrenadeMgr::Grenade>::head); }
inline KirbyHandle* FirstKirbyHandle() { return dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); }
inline GrenadeMgr* GetGrenadeMgr() { return dynamic_cast<GrenadeMgr*>(Singleton<GrenadeMgr>::instance); }
inline EmberMgr::Ember* FirstEmber() { return dynamic_cast<EmberMgr::Ember*>(ObjCollect<EmberMgr::Ember>::head); }
inline SmokeMgr::Smoke* FirstSmoke() { return dynamic_cast<SmokeMgr::Smoke*>(ObjCollect<SmokeMgr::Smoke>::head); }

KirbyAnimEntry KirbySpeedUp_AnimTable[17] = {
    { "AC_RUN_LOOP", 0x00, 8 },
    { "AC_RUN_LOOP", 0x50, 8 },
    { "AC_RUN_R", 0x14, 8 },
    { "AC_RUN_L", 0x14, 8 },
    { "AC_RUN_R_END", 0x50, 8 },
    { "AC_RUN_L_END", 0x50, 8 },
    { "AC_PUSH_START", 0x04, 4 },
    { "AC_PUSH", 0x12, 4 },
    { "AC_RUN_PUSH_R", 0x14, 4 },
    { "AC_RUN_PUSH_L", 0x14, 4 },
    { "AC_RUN_PUSH_R_END", 0x12, 4 },
    { "AC_RUN_PUSH_L_END", 0x12, 4 },
    { "AC_DUSH_1", 0x08, 0 },
    { "AC_DUSH_2_SPEEDUP", 0x19, 0 },
    { "AC_DUSH_3_SPEEDUP", 0x34, 0 },
    { "AC_JUMP_START", 0x11, 1 },
    { "AC_JUMP_END", 0x09, 1 },
};

inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }

#include "game/a2d_kirbystate.h"
#include "game/a2d_topride.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_blur.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_kirbystate_inl.h"
#include "sysdolphin/baselib/aobj.h"

extern "C" {
f32 KirbyBomb_cos(f32 x);
}

inline ModelEffect::~ModelEffect()
{
    HSD_JObjUnref(jobj_);
}
inline SimpleShadowMgr::Shadow::~Shadow() {}

inline CurveRumbleHandle::CurveRumbleHandle(s32 port) : RumbleMgr::Handle(port) { reset(); }
inline CurveRumbleHandle::~CurveRumbleHandle() {}

KirbySpeedUp::KirbySpeedUp(KirbyWork* w) : KirbyNormal(w)
{
    work->anims = KirbySpeedUp_AnimTable;
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0200.get(), 0), work->itemNull->mtx);
    FL_JObj_AddAnimByIndex(work->ob0200.get(), 0, 1);
    HSD_ForeachAnim(work->ob0200->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob0200->anim();
    blur.x18 = 1;
    obiR = FL_JObj_FindJoint(work->model.get(), "OBI_R*");
    obiL = FL_JObj_FindJoint(work->model.get(), "OBI_L*");
    restartEffect(&effect, 0x1f, 1, FL_JObj_FindJoint(work->ob0200.get(), "PTCL*"), 0);
    work->var_event_rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "スピード変化"), 0);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_sup_get, 0);
    CommicSign_Show(&work->sign, 0, -1);
}

void KirbySpeedUp::Update(u8 push, F32Value speed, bool move, f32 f)
{
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByIndex(work->ob0200.get(), 1, 1);
    }
    KirbyNormal::Update(push, speed, move, f);
}

void KirbySpeedUp::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjSetupMatrix(work->itemNull);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0200.get(), 0), work->itemNull->mtx);
    work->ob0200->anim();
}

void KirbySpeedUp::Draw()
{
    drawKirby(work);
    work->ob0200->disp();
}

/* Dead-stripped seed: the original file pooled 1.0f (0x805E3BB8) ahead of KirbySpeedUp::UpdateModelTransform's 0.25f (0x805E3BBC); the
 * link drops this function */
extern "C" void h756_stripped_floatorder_805E3BB8(f32* p) { *p = 1.0f; }

/* the Kirby's pose while speeding up: lean and bob on the KIRBY joint, yaw from the direction */
void KirbySpeedUp::UpdateModelTransform()
{
    Vec p = work->pos + Vec(0.0f, 0.25f * (1.0f - work->push_blend), 0.0f);
    if (work->pushing != 0) {
        Vec side = cross(work->dir, Vec(0.0f, 1.0f, 0.0f));
        f32 mag = value(PSVECMag(&work->vel));
        f32 charge = work->charge.v;
        p += side * KirbySpeedUp_sin(8.0f * work->travel_dist) * mag * 0.6f * inScalar(charge);
    } else if (work->dash_frame < 0x1E) {
        cross(work->dir, Vec(0.0f, 1.0f, 0.0f));
        f32 s = 1.0f - (f32)work->dash_frame / 30.0f;
        p += work->dir * KirbySpeedUp_sin(60.0f * s) * s * 0.25f;
    }
    p.y += 0.3f * (f32)fabs(KirbySpeedUp_sin((f32)work->state_frame));
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->model.get(), 0), &p);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->model.get(), 0), atan2(work->dir.x, work->dir.z));
    HSD_JObjSetRotationY(work->rotate, GetSpinAngle());
}

f32 KirbySpeedUp_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

inline SpraySubMgr::SpraySubMgr()
{
    last = -1;
    cur = 0;
    rate = 1.0f;
    scale = 1.0f;
    accum = 0.0f;
}
inline EffectOptionRun::EffectOptionRun(KirbyHandle* k, HSD_JObj* j)
{
    kirby = k;
    joint = j;
    EffectOptionRun_Reset(this);
    EffectOptionRun_Enable(this);
}
inline SpraySubMgr::~SpraySubMgr() {}

KirbySpeedDown::KirbySpeedDown(KirbyWork* w, const Vec* p, const Vec* v)
    : KirbyNormal(w),
      passTimer((u32)(p ? TopRideItem_GetDataBase()->speedDown.passTireTime : 0.0f)),
      pos(p ? *p : work->pos),
      dir(v ? *v : work->dir),
      turnSpeed(0.0f),
      run(work->owner, FL_JObj_FindJoint(work->ob0300.get(), "PTCL_OB03_LOOP*")),
      rumble(work->owner->GetPlayer())
{
    tire.owner = work->owner->GetPlayer();
    tire.SetCenter(work->pos);
    tire.SetRadius(TopRideItem_GetDataBase()->speedDown.passRadius);
    if (passTimer != 0) {
        FL_JObj_AddAnimByIndex(work->ob0300.get(), 1, 1);
    } else {
        FL_JObj_AddAnimByIndex(work->ob0300.get(), 0, 1);
    }
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->ob0300.get(), 0), &pos);
    HSD_ForeachAnim(work->ob0300->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    f32 scale = Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->ob0300.get(), 0), &Vec(scale, scale, scale));
    work->ob0300->anim();
    restartEffect(&effect, 0x21, 1, FL_JObj_FindJoint(work->ob0300.get(), "PTCL*"), 0);
    work->var_event_rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\203_\203E\203\223"), 0);
    rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\x83\x5e\x83\x43\x83\x84\x82\xd0\x82\xab\x82\xb8\x82\xe8"), 1);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_item_get_bad, 0);
    CommicSign_Show(&work->sign, 0, -1);
}

void KirbySpeedDown::Update(u8 push, F32Value speed, bool move, f32 f)
{
    if (work->state_frame == 5 && passTimer == 0) {
        FL_JObj_AddAnimByIndex(work->ob0300.get(), 1, 1);
    }
    KirbyNormal::Update(push, speed, move, f);
    if (passTimer != 0) {
        passTimer--;
    } else {
        tire.armed = 1;
    }
}

static inline const f32& minf(const f32& a, const f32& b)
{
    return (b < a) ? b : a;
}

/* how far the tire is off the Kirby, up to 4 frames */
static inline f32 frames(KirbyWork* t)
{
    return minf((f32)t->state_frame, 4.0f);
}

template <class T> static inline T value_(T v) { return v; }
/* the slowed Kirby's pose: the tire turns with turnSpeed, rolls back while passTimer counts down */
void KirbySpeedDown::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    Vec pos;
    Vec dir;
    dir = work->dir;
    turnSpeed += 0.05f * (inPerFrame(work->turn_speed) - turnSpeed);
    rotate(&dir, Vec(0.0f, 1.0f, 0.0f), turnSpeed * 20.0f);
    PSVECNormalize(&dir, &dir);
    pos = work->pos - dir * 3.8f * frames(work) * 0.25f;
    if (passTimer) {
        f32 t = 1.0f - (f32)passTimer / TopRideItem_GetDataBase()->speedDown.passTireTime;
        pos = HermiteVec(this->pos, Vec(0.0f, 30.0f, 0.0f), pos, Vec(0.0f, -30.0f, 0.0f), t);
        HSD_JObjSetRotationZ(FL_JObj_FindJoint(work->ob0300.get(), 0), 0.3f * (f32)passTimer);
    } else {
        HSD_JObjSetRotationZ(FL_JObj_FindJoint(work->ob0300.get(), 0), 0.0f);
    }
    tire.SetCenter(pos);
    pos.y += 1.0f;
    f32 scale = Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->ob0300.get(), 0), &Vec(scale, scale, scale));
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->ob0300.get(), 0), &pos);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->ob0300.get(), 0), atan2(dir.x, dir.z));
    work->ob0300->anim();
}

void KirbySpeedDown::Draw()
{
    drawKirby(work);
    work->ob0300->disp();
}

KirbyChargeUp::KirbyChargeUp(KirbyWork* w) : KirbyNormal(w)
{
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0a00.get(), 0), work->rotate->mtx);
    FL_JObj_AddAnimByName(work->ob0a00.get(), "AC_OB0A_START", 1);
    HSD_ForeachAnim(work->ob0a00->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob0a00->anim();
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_charge_get, 0);
    CommicSign_Show(&work->sign, 0, -1);
}

void KirbyChargeUp::Update(u8 push, F32Value speed, bool move, f32 f)
{
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByName(work->ob0a00.get(), "AC_OB0A_LOOP", 1);
    }
    KirbyNormal::Update(push, speed, move, f);
    if (work->push_frame == 0) {
        FL_JObj_AddAnimByName(work->ob0a00.get(), "AC_OB0A_CHARGE_LOOP", 1);
    } else if (work->dash_frame == 0) {
        FL_JObj_AddAnimByName(work->ob0a00.get(), "AC_OB0A_LOOP", 1);
    }
    if (work->pushing != 0 && effect.gen == NULL) {
        restartEffect(&effect, 0x41, 1, FL_JObj_FindJoint(work->model.get(), 0), 0);
    } else {
        EffectHandle_Stop(&effect, 0);
    }
}

void KirbyChargeUp::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjSetupMatrix(work->itemNull);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0a00.get(), 0), work->itemNull->mtx);
    work->ob0a00->anim();
}

void KirbyChargeUp::Draw()
{
    drawKirby(work);
    work->ob0a00->disp();
}

KirbyFootbas::KirbyFootbas(KirbyWork* w)
    : KirbyNormal(w), angle(0.0f), spinTime(0), var_turn_positive(0), invincible(0), rumble(w->owner->GetPlayer())
{
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0400.get(), 0), work->rotate->mtx);
    FL_JObj_AddAnimByName(work->ob0400.get(), "AC_OB04_START", 1);
    HSD_ForeachAnim(work->ob0400->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob0400->anim();
    HSD_ForeachAnim(work->blustAnim->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_tobasu_get, 0);
    spin.owner = work->owner->GetPlayer();
    spin.knockStun = (u32)TopRideItem_GetDataBase()->footbas.knockStun;
    spin.knockSpeed = F32Value(UnitKmPerHour(TopRideItem_GetDataBase()->footbas.knockSpeed));
    CommicSign_Show(&work->sign, 0, -1);
}

void KirbyFootbas::Update(u8 push, F32Value speed, bool move, f32 f)
{
    if (spinTime != 0) {
        spin.armed = 1;
        spin.SetCenter(work->pos);
        spin.SetRadius(4.0f * inM(work->owner->GetCollRadius()));
        KirbyHandle* hit = KirbyEffector_Effector_PopHit(&spin, 0);
        if (hit != NULL && hit != work->owner) {
            work->hit_stop = (u32)TopRideItem_GetDataBase()->footbas.hitStop;
            rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\x83\x41\x83\x5E\x83\x62\x83\x4E"), 0);
        }
        if (work->hit_stop == 0) {
            KirbyNormal::Update(push, speed, move, f);
        } else {
            KirbyWork_Update(work);
        }
        f32 time = TopRideItem_GetDataBase()->footbas.spinTime;
        f32 t = (TopRideItem_GetDataBase()->footbas.spinTime - (f32)spinTime) / time;
        f32 last = angle;
        t = pow(t, 0.3f);
        f32 full = 3.1415927f * (2.0f * TopRideItem_GetDataBase()->footbas.spinCount);
        angle += full * t - angle;
        if ((u32)(angle / 2.0f / 3.1415927f) > (u32)(last / 2.0f / 3.1415927f)) {
            SoundHandle_Play(&work->sound_handle, SFX_a2d_spin_atk, 0);
        }
        {
            u32 passed = (u32)TopRideItem_GetDataBase()->footbas.spinTime - spinTime;
            bool inv = false;
            if (TopRideItem_GetDataBase()->footbas.invincibleStart <= (f32)passed &&
                passed <= (u32)TopRideItem_GetDataBase()->footbas.invincibleStart + (u32)TopRideItem_GetDataBase()->footbas.invincibleTime) {
                inv = true;
            }
            invincible = inv;
        }
        spinTime--;
        if (work->dash_frame == 3) {
            FL_JObj_AddAnimByName(work->ob0400.get(), "AC_OB04_SPIN_LOOP", 1);
        }
        if (spinTime == 0) {
            FL_JObj_AddAnimByName(work->ob0400.get(), "AC_OB04_LOOP", 1);
            EffectHandle_Stop(&effect, 0);
        }
    } else {
        spin.armed = 0;
        if (work->state_frame == 5) {
            FL_JObj_AddAnimByName(work->ob0400.get(), "AC_OB04_LOOP", 1);
        }
        angle = 0.0f;
        KirbyNormal::Update(push, speed, move, f);
        if (work->push_frame == 0) {
            FL_JObj_AddAnimByName(work->ob0400.get(), "AC_OB04_SPIN_CHARGE_LOOP", 1);
        }
        if (inPercent(work->dash_charge) >= TopRideItem_GetDataBase()->footbas.spinCharge && work->dash_frame == 0) {
            spinTime = (u32)TopRideItem_GetDataBase()->footbas.spinTime;
            angle = 0.0f;
            var_turn_positive = work->turn_speed >= F32ValueOut(0.0f);
            FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
            KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, 0.0f);
            KirbyWork_ResetBoostAnims(work, 0.0f);
            s32 hitSpin = (s32)TopRideItem_GetDataBase()->footbas.hitSpin;
            if (work->turn_speed > F32ValueOut(0.0f)) {
                hitSpin = -hitSpin;
            }
            spin.hitSpin = hitSpin;
            FL_JObj_AddAnimByName(work->ob0400.get(), "AC_OB04_SPIN_START", 1);
            restartEffect(&effect, 0x24, 1, FL_JObj_FindJoint(work->ob0400.get(), "PTCL*"), 0);
        }
    }
}

void KirbyFootbas::UpdateModel(u8 a, f32 x)
{
    if (spinTime != 0) {
        if (work->hit_stop != 0) {
            return;
        }
        UpdateStarTilt(a, x);
        f32 scale = work->scale * Kirby_GetParam()->scale;
        HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
        UpdateModelTransform();
        KirbyWork_ResetBoostAnims(work, 0.0f);
        work->model->anim();
        UpdateLandEffect();
        HSD_JObjSetupMatrix(work->rotate);
        HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob2300.get(), 0), work->rotate->mtx);
        work->ob2300->anim();
    } else {
        KirbyNormal::UpdateModel(a, x);
    }
    HSD_JObjSetupMatrix(work->rotate);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0400.get(), 0), work->rotate->mtx);
    work->ob0400->anim();
}

void KirbyFootbas::Draw()
{
    drawKirby(work);
    work->ob0400->disp();
}

KirbyFumdon::KirbyFumdon(KirbyWork* w) : KirbyNormal(w), mines(0)
{
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob1000.get(), 0), FL_JObj_FindJoint(work->ob1000.get(), 0)->mtx);
    PSMTXCopy(FL_JObj_FindJoint(work->model.get(), 0)->mtx, FL_JObj_FindJoint(work->ob1000.get(), 0)->mtx);
    FL_JObj_AddAnimByIndex(work->ob1000.get(), 0, 1);
    HSD_ForeachAnim(work->ob1000->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob1000->anim();
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_fdon_get, 0);
    CommicSign_Show(&work->sign, 0, -1);
}

void KirbyFumdon::Update(u8 push, F32Value speed, bool move, f32 f)
{
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByIndex(work->ob1000.get(), 1, 1);
    }
    KirbyNormal::Update(push, speed, move, f);
    if (work->push_frame == 0) {
        const HSD_JObj* m = FL_JObj_FindJoint(work->ob1000.get(), 0)->child;
        Vec v(m->mtx[0][3], m->mtx[1][3], m->mtx[2][3]);
        MineMgr_AddMine(dynamic_cast<MineMgr*>(Singleton<MineMgr>::instance), &v);
        mines++;
    }
}

extern "C" void MineMgr_AddMine(MineMgr* p, const Vec* pos)
{
    if (0x20 - p->list.size() != 0) {
        MineMgr::Mine o(*pos);
        p->list.push_back(o);
    }
}

/* turns the joint to front (level), scaled */
static inline void setFront(HSD_JObj* joint, const Vec& front, f32 scale)
{
    Vec side = cross(Vec(0.0f, 1.0f, 0.0f), front);
    joint->mtx[0][0] = side.x * scale;
    joint->mtx[1][0] = 0.0f;
    joint->mtx[2][0] = side.z * scale;
    joint->mtx[0][1] = 0.0f;
    joint->mtx[1][1] = scale;
    joint->mtx[2][1] = 0.0f;
    joint->mtx[0][2] = front.x * scale;
    joint->mtx[1][2] = 0.0f;
    joint->mtx[2][2] = front.z * scale;
}

void KirbyFumdon::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObj* kirby = FL_JObj_FindJoint(work->model.get(), 0);
    HSD_JObj* sign = FL_JObj_FindJoint(work->ob1000.get(), 0);
    sign->mtx[0][3] = kirby->mtx[0][3];
    sign->mtx[1][3] = kirby->mtx[1][3];
    sign->mtx[2][3] = kirby->mtx[2][3];
    f32 scale = Kirby_GetParam()->scale;
    sign->mtx[0][1] = scale;
    sign->mtx[1][1] = scale;
    sign->mtx[2][1] = 0.0f;
    f32 frontX;
    f32 frontZ = kirby->mtx[2][2];
    frontX = kirby->mtx[0][2];
    f32 signZ = sign->mtx[2][2];
    Vec front(sign->mtx[0][2], 0.0f, signZ);
    front += (Vec(frontX, 0.0f, frontZ) - front) * 0.05f;
    PSVECNormalize(&front, &front);
    setFront(sign, front, scale);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob1000.get(), 0), FL_JObj_FindJoint(work->ob1000.get(), 0)->mtx);
    work->ob1000->anim();
}

void KirbyFumdon::Draw()
{
    drawKirby(work);
    work->ob1000->disp();
}

KirbyAnimEntry KirbyMissile_AnimTable[17] = {
    { "AC_MISS_START", 0x09, 0 },
    { "AC_MISS_RUN_LOOP", 0x50, 8 },
    { "AC_MISS_RUN_R", 0x14, 8 },
    { "AC_MISS_RUN_L", 0x14, 8 },
    { "AC_MISS_RUN_R_END", 0x50, 8 },
    { "AC_MISS_RUN_L_END", 0x50, 8 },
    { "AC_MISS_FIRE", 0x04, 4 },
    { "AC_MISS_FIRE", 0x12, 4 },
    { "AC_RUN_PUSH_R", 0x14, 4 },
    { "AC_RUN_PUSH_L", 0x14, 4 },
    { "AC_RUN_PUSH_R_END", 0x12, 4 },
    { "AC_RUN_PUSH_L_END", 0x12, 4 },
    { "AC_MISS_RUN_LOOP", 0x50, 8 },
    { "AC_MISS_RUN_LOOP", 0x50, 8 },
    { "AC_MISS_RUN_LOOP", 0x50, 8 },
    { "AC_JUMP_START", 0x0F, 1 },
    { "AC_JUMP_END", 0x05, 1 },
};

KirbyMissile::KirbyMissile(KirbyWork* w) : KirbyNormal(w), shots(0), prev_pushing(1)
{
    work->anims = KirbyMissile_AnimTable;
    HSD_JObjSetupMatrix(work->hand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0700.get(), 0), work->hand->mtx);
    FL_JObj_AddAnimByIndex(work->ob0700.get(), 0, 1);
    HSD_ForeachAnim(FL_JObj_FindJoint(work->ob0700.get(), 0), 6, 0xFFFF, HSD_AObjClearFlags, 3, 0x20000000);
    HSD_ForeachAnim(work->ob0700->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    HSD_ForeachAnim(work->ob0700->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
    work->ob0700->anim();
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_missile_get, 0);
    CommicSign_Show(&work->sign, 0, -1);
}

inline MissileMgr* GetMissileMgr() { return dynamic_cast<MissileMgr*>(Singleton<MissileMgr>::instance); }

void KirbyMissile::Update(u8 push, F32Value speed, bool move, f32 f)
{
    KirbyNormal::Update(push, speed, move, f);
    if (work->pushing != 0 && prev_pushing == 0) {
        MissileMgr_AddMissile(GetMissileMgr(), work->owner);
        SoundHandle_Play(&work->sound_handle, SFX_a2d_it_missile_shot, 0);
        shots++;
    }
    prev_pushing = work->pushing;
}

extern "C" void MissileMgr_AddMissile(MissileMgr* p, KirbyHandle* owner)
{
    if (0x40 - p->list.size() != 0) {
        MissileMgr::Missile o(owner);
        p->list.push_back(o);
    }
}

static inline f32 turnPerFrame(KirbyWork*& w) { return inPerFrame(w->turn_speed); }

void KirbyMissile::UpdateJointAnim()
{
    f32 frame = 0.0f;
    u32 idx;
    if (work->airborne != 0) {
        idx = 15;
        if ((f32)work->air_frame < (f32)work->anims[15].len) {
            KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, (f32)work->air_frame);
            FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 0.0f);
        } else {
            idx = 1;
            FL_JObj_SetAllAObjRateByFlags(FL_JObj_FindJoint(work->jointAnim->model, 0), 0x20, 1.0f);
        }
        if (work->owner->GetGroundHit()) {
            work->airborne = 0;
            work->air_frame = 0;
        }
    } else if (work->airborne == 0 && work->land_frame < work->anims[16].len) {
        idx = 16;
    } else if (work->pushing != 0 && prev_pushing == 0) {
        if (work->push_frame < work->anims[6].len) {
            idx = 6;
        } else if (work->turn_speed > F32ValueOut(2.0f)) {
            idx = 10;
        } else if (work->turn_speed < F32ValueOut(-2.0f)) {
            idx = 11;
        } else {
            idx = 7;
        }
    } else if (inPercent(work->dash_charge) < 50.0f && work->dash_frame < work->anims[12].len) {
        idx = 12;
    } else if (inPercent(work->dash_charge) < 100.0f && work->dash_frame < work->anims[13].len) {
        idx = 13;
    } else if (100.0f == inPercent(work->dash_charge) && work->dash_frame < work->anims[14].len) {
        idx = 14;
    } else if (work->state_frame < work->anims[0].len) {
        idx = 0;
    } else if (turnPerFrame(work) > 0.02f) {
        idx = 4;
    } else if (turnPerFrame(work) > 0.01f) {
        idx = 2;
        frame = (turnPerFrame(work) - 0.03f) / 0.01f;
    } else if (turnPerFrame(work) < -0.02f) {
        idx = 5;
    } else if (turnPerFrame(work) < -0.01f) {
        idx = 3;
        frame = (-turnPerFrame(work) - 0.03f) / 0.01f;
    } else {
        idx = 1;
    }

    if (work->jointAnim->name == NULL || strcmp(work->jointAnim->name, work->anims[idx].name) != 0) {
        KirbyJointAnim_SetAnim(work->jointAnim.get(), work->anims[idx].name, work->anims[idx].blend);
    }
    if (0.0f != frame) {
        KirbyJointAnim_SetFrame(work->jointAnim.get(), 0, 20.0f * frame);
    }
    HSD_JObjSetupMatrix(work->kirbyStand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->anim_model.get(), 0), work->kirbyStand->mtx);
    KirbyJointAnim_Update(work->jointAnim.get());
    HSD_JObjSetupMatrix(work->hand);
    HSD_JObjSetupMatrix(work->hand);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0700.get(), 0), work->hand->mtx);
    work->ob0700->anim();
}

void KirbyMissile::Draw()
{
    drawKirby(work);
    work->ob0700->disp();
}

KirbyFire::KirbyFire(KirbyWork* w) : KirbyNormal(w), pos(0.0f, 100.0f, 0.0f), frame(0)
{
    HSD_JObjSetupMatrix(work->itemNull);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0600.get(), 0), work->itemNull->mtx);
    FL_JObj_AddAnimByIndex(work->ob0600.get(), 0, 1);
    HSD_ForeachAnim(work->ob0600->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob0600->anim();
    restartEffect(&effect, 0x2c, 1, FL_JObj_FindJoint(work->ob0600.get(), "PTCL_OB06*"), 0);
    EffectHandle_SetVelPtr(&effect, &work->vel);
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_fire_get, 0);
    CommicSign_Show(&work->sign, 0, -1);
}

inline EmberMgr* GetEmberMgr() { return dynamic_cast<EmberMgr*>(Singleton<EmberMgr>::instance); }

void KirbyFire::Update(u8 push, F32Value speed, bool move, f32 f)
{
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByIndex(work->ob0600.get(), 1, 1);
    }
    KirbyNormal::Update(push, speed, move, f);
    if (frame != 0) {
        if (vecMag(work->pos - pos) > TopRideItem_GetDataBase()->fire.flameSpacing) {
            EmberMgr_AddEmber(GetEmberMgr(), work->pos - work->dir * inM(work->owner->GetCollRadius()), work->owner->GetPlayer(), work->fire_count);
            pos = work->pos;
            SoundHandle_Start(&work->sound_handle, SFX_a2d_it_fire_dasi, 0);
        }
        frame++;
    } else if (work->push_frame == 0) {
        frame = 1;
        restartEffect(&effect, 0x2f, 1, FL_JObj_FindJoint(work->ob0600.get(), "PTCL_OB06*"), 0);
    }
    Vec ofs = work->dir * 2.0f;
    ofs.y += 1.2f;
    EffectHandle_SetOffset(&effect, &ofs);
}

void KirbyFire::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjSetupMatrix(work->itemNull);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0600.get(), 0), work->itemNull->mtx);
    work->ob0600->anim();
}

void KirbyFire::Draw()
{
    drawKirby(work);
    work->ob0600->disp();
}

inline SmokeMgr* GetSmokeMgr() { return dynamic_cast<SmokeMgr*>(Singleton<SmokeMgr>::instance); }

KirbySmoke::KirbySmoke(KirbyWork* w) : KirbyNormal(w), frame(0)
{
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob1700.get(), 0), work->rotate->mtx);
    FL_JObj_AddAnimByIndex(work->ob1700.get(), 0, 1);
    HSD_ForeachAnim(work->ob1700->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob1700->anim();
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_smoke_get, 0);
    CommicSign_Show(&work->sign, 0, -1);
}

void KirbySmoke::Update(u8 push, F32Value speed, bool move, f32 f)
{
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByIndex(work->ob1700.get(), 1, 1);
    }
    KirbyNormal::Update(push, speed, move, f);
    if (frame != 0) {
        u32 n = (u32)TopRideItem_GetDataBase()->smoke.smokeCount;
        u32 k = (u32)TopRideItem_GetDataBase()->smoke.smokeTime / n;
        if (frame % k == 0) {
            const Vec& behind = work->pos - work->dir * inM(work->owner->GetCollRadius());
            SmokeMgr_AddSmoke(GetSmokeMgr(), behind, work->dir, work->owner->GetPlayer());
            SoundHandle_Start(&work->sound_handle, SFX_a2d_it_smoke_shot, 0);
        }
        frame++;
    } else if (work->push_frame == 0) {
        frame = 1;
        restartEffect(&effect, 0x54, 1, FL_JObj_FindJoint(work->ob1700.get(), "PTCL_OB17*"), 0);
    }
}

void KirbySmoke::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob1700.get(), 0), work->rotate->mtx);
    work->ob1700->anim();
}

void KirbySmoke::Draw()
{
    drawKirby(work);
    work->ob1700->disp();
}

KirbyAnimEntry KirbyBomb_AnimTable[17] = {
    { "AC_GRE_START", 0x0B, 4 },
    { "AC_GRE_RUN_LOOP", 0x50, 8 },
    { "AC_GRE_RUN_R", 0x14, 8 },
    { "AC_GRE_RUN_L", 0x14, 8 },
    { "AC_GRE_RUN_R_END", 0x50, 8 },
    { "AC_GRE_RUN_L_END", 0x50, 8 },
    { "AC_GRE_PUSH_START", 0x04, 4 },
    { "AC_GRE_PUSH", 0x12, 4 },
    { "AC_RUN_PUSH_R", 0x14, 4 },
    { "AC_RUN_PUSH_L", 0x14, 4 },
    { "AC_RUN_PUSH_R_END", 0x12, 4 },
    { "AC_RUN_PUSH_L_END", 0x12, 4 },
    { "AC_GRE_FIRE", 0x0A, 0 },
    { "AC_GRE_FIRE", 0x0A, 0 },
    { "AC_GRE_FIRE", 0x0A, 0 },
    { "AC_JUMP_START", 0x0F, 1 },
    { "AC_JUMP_END", 0x05, 1 },
};

KirbyBomb::KirbyBomb(KirbyWork* w) : KirbyNormal(w), shots(0), holdFrame(0), throwTimer(0)
{
    work->anims = KirbyBomb_AnimTable;
    Vec zero;
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->ob0800.get(), 0), &zero);
    f32 scale = Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->ob0800.get(), 0), &Vec(scale, scale, scale));
    FL_JObj_AddAnimByIndex(work->ob0800.get(), 0, 1);
    HSD_ForeachAnim(work->ob0800->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    work->ob0800->anim();
    SoundHandle_Play(&work->sound_handle, SFX_a2d_it_bomb_get, 0);
    CommicSign_Show(&work->sign, 0, -1);
}

static inline Vec launchOfsY(Vec v)
{
    f32 k = TopRideItem_GetDataBase()->bomb.launchOfsY;
    PSVECScale(&v, &v, k);
    return v;
}

static inline Vec launchOfsZ(Vec v)
{
    f32 k = TopRideItem_GetDataBase()->bomb.launchOfsZ;
    PSVECScale(&v, &v, k);
    return v;
}

void KirbyBomb::Update(u8 push, F32Value speed, bool move, f32 f)
{
    if (work->state_frame == 9) {
        FL_JObj_AddAnimByIndex(work->ob0800.get(), 1, 1);
    }
    KirbyNormal::Update(push, speed, move, f);
    if (throwTimer != 0) {
        if (throwTimer == 13) {
            ItemInfoBomb* info = &TopRideItem_GetDataBase()->bomb;
            f32 angle = inScalar(UnitDeg(info->launchAngle).v);
            Vec dir(work->dir.x * KirbyBomb_cos(angle), KirbySpeedUp_sin(angle), work->dir.z * KirbyBomb_cos(angle));
            f32 charge = work->dash_charge.v;
            f32 speed = FL_Lerp(info->launchSpeedMin, info->launchSpeedMax, inScalar(charge));
            PSVECScale(&dir, &dir, inMPerFrame(UnitKmPerHour(speed).v));
            const Vec& pos = work->pos + launchOfsY(Vec(0.0f, 1.0f, 0.0f)) + launchOfsZ(work->dir);
            GrenadeMgr_AddGrenade(GetGrenadeMgr(), work->pos + Vec(0.0f, 1.0f, 0.0f), pos, UnitM(1.0f), dir, work->owner->GetPlayer());
            shots++;
            holdFrame = 0;
        }
        throwTimer--;
    } else {
        if (work->pushing == 0 && holdFrame != 0) {
            throwTimer = 20;
        }
        if (work->pushing != 0) {
            holdFrame++;
        }
    }
    if (work->state_frame >= 5 && (throwTimer == 0 || throwTimer > 12)) {
        if (!EffectHandle_IsActive(&effect)) {
            restartEffect(&effect, 0x3d, 1, FL_JObj_FindJoint(work->ob0800.get(), "PTCL*"), 0);
        }
    } else {
        EffectHandle_Stop(&effect, 0);
    }
}

f32 KirbyBomb_cos(f32 x)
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

void KirbyBomb::UpdateJointAnim()
{
    KirbyNormal::UpdateJointAnim();
    HSD_JObjSetupMatrix(work->hand);
    Vec pos;
    pos = Vec(work->hand->mtx[0][3], work->hand->mtx[1][3], work->hand->mtx[2][3]);
    HSD_JObjSetTranslate(FL_JObj_FindJoint(work->ob0800.get(), 0), &pos);
    work->ob0800->anim();
}

void KirbyBomb::Draw()
{
    drawKirby(work);
    if (work->state_frame >= 5 && (throwTimer == 0 || throwTimer > 12)) {
        work->ob0800->disp();
    }
}
