/* Kirby states of six items: KirbyHammer, KirbyCandy, KirbyDebron, KirbyDrill, KirbyGikonoko and KirbyCoolen */
#include "game/a2d_rumbleinfo.h"
#include "types.h"
#include "msl/trig_inline.h"
#include "game/sfxid.h"
#include "game/kar_vec.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/fl_jobj.h"
#include "game/a2d_unit.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_topride.h"
#include "game/a2d_sound.h"
#include "game/a2d_effect.h"
#include "game/a2d_sector.h"
#include "game/a2d_commicsign.h"
#include "game/a2d_kirby.h"
#include "game/a2d_effector.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_kirbystate.h"
#include "game/a2d_kirbystate_inl.h"
#include "game/a2d_effectlists.h"

inline CurveRumbleHandle::CurveRumbleHandle(s32 port) : RumbleMgr::Handle(port) { reset(); }
inline CurveRumbleHandle::~CurveRumbleHandle() {}

KirbyHammer::KirbyHammer(KirbyWork* work)
    : KirbyNormal(work), angle(0.0f), spin(0.0f), var_turnAngle(0.0f), sound(this->work->owner->GetPlayer(), 1), blur(1, 0x10)
{
    HSD_JObjSetupMatrix(this->work->itemNull);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(this->work->ob2400.get(), 0), this->work->itemNull->mtx);
    FL_JObj_AddAnimByName(this->work->ob2400.get(), "AC_OB24_START", 1);
    HSD_ForeachAnim(this->work->ob2400->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(this->work->ob2400.get(), 0)->child, 0.0f);
    this->work->ob2400->anim();
    SoundHandle_Play(&this->work->sound_handle, SFX_a2d_it_hammer_get, 0);
    blur.fade = 1.0f;
    blur.baseColor.c[0] = 0xff;
    blur.baseColor.c[1] = 0xff;
    blur.baseColor.c[2] = 0xff;
    CommicSign_Show(&this->work->sign, 0, -1);
}

inline KirbyHandle* FirstKirbyHandle() { return dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); }
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }

static inline f32 perFrame(f32 x) { return x * unitPerFrame(); }
static inline f32 inRad(f32 x) { return x * unitDeg(); }
static inline bool operator>(f32 a, F32ValueOut b) { return a > b.v; }
static inline bool operator<(f32 a, F32ValueOut b) { return a < b.v; }
static inline F32ValueOut operator-(F32ValueOut a) { return F32ValueOut(-a.v); }

void KirbyHammer::Update(u8 push, F32Value speed, bool move, f32 x)
{
    if (work->state_frame == 0x1E) {
        FL_JObj_AddAnimByName(work->ob2400.get(), "AC_OB24_LOOP", 1);
    }
    if (work->state_frame >= 0x1E) {
        spin += inPerFrame(work->turn_speed) * TopRideItem_GetDataBase()->hammer.spinEase;
        spin = spin * TopRideItem_GetDataBase()->hammer.spinDecel;
        f32 turn = perFrame(spin);
        F32ValueOut limit(UnitRpm(TopRideItem_GetDataBase()->hammer.spinMaxSpeed));
        if (turn > limit) {
            turn = limit.v;
        }
        if (turn < F32ValueOut(-limit.v)) {
            turn = -limit.v;
        }
        spin = turn / unitPerFrame();
        f32 ratio = (turn / unitPerFrame()) / inPerFrame(limit);
        if (ratio < 0.0f) {
            ratio = -ratio;
        }
        Vec dir;
        Vec side;
        dir = work->dir;
        rotate(&dir, Vec(0.0f, 1.0f, 0.0f), angle);
        side = dir;
        rotate(&side, Vec(0.0f, 1.0f, 0.0f), 1.5707964f * (spin >= 0.0f ? 1.0f : -1.0f));
        u8 hit = 0;
        for (KirbyHandle* kirby = FirstKirbyHandle(); kirby != NULL; kirby = kirby->nextT()) {
            if (kirby->GetPlayer() == work->owner->GetPlayer()) continue;
            if (kirby->IsInvincible()) continue;
            if (kirby->GetStateKind() == 8) continue;
            if (kirby->GetStateKind() == 2) continue;
            if (kirby->GetStateKind() == 5) continue;
            f32 dist = vecMag(kirby->GetPos() - work->pos);
            f32 toward = atan2(dot(kirby->GetPos() - work->pos, side), dot(kirby->GetPos() - work->pos, dir));
            if (dist < TopRideItem_GetDataBase()->hammer.hitRadius) {
                f32 swing = spin;
                if ((swing > 0.0f && 0.0f <= toward && toward < 0.5f + swing) ||
                    (swing < 0.0f && 0.0f <= toward && toward < 0.5f - swing)) {
                    u32 stun = ratio * TopRideItem_GetDataBase()->hammer.knockStun;
                    if (stun != 0) {
                        f32 up = inRad(TopRideItem_GetDataBase()->hammer.knockAngle);
                        Vec knock = side;
                        knock.y = 0.0f;
                        PSVECNormalize(&knock, &knock);
                        knock.y = KirbyHammer_sin(up / unitDeg());
                        knock.x *= KirbyHammer_cos(up / unitDeg());
                        knock.z *= KirbyHammer_cos(up / unitDeg());
                        kirby->StartStrike(stun, knock * inMPerFrame(UnitKmPerHour(TopRideItem_GetDataBase()->hammer.knockSpeed).v), (u32)(ratio * TopRideItem_GetDataBase()->hammer.hitSpinYaw), (u32)(ratio * TopRideItem_GetDataBase()->hammer.hitSpinPitch));
                        restartEffect(&effect, 0x71, 2, 0, (Vec3*)&kirby->GetPos());
                        work->attack_rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\x83\x41\x83\x5E\x83\x62\x83\x4E" /* アタック */), 0);
                        hit = 1;
                    }
                }
            }
        }
        if (hit) {
            work->hit_stop = (u32)TopRideItem_GetDataBase()->hammer.hitStop;
        }
    }
    if (work->hit_stop == 0) {
        KirbyNormal::Update(push, speed, move, x);
        angle = angle - spin;
        if ((f32)__fabs(spin) > 0.05f) {
            blur.visible = 1;
            Vec dir = work->dir;
            rotate(&dir, Vec(0.0f, 1.0f, 0.0f), angle);
            Vec inner = work->pos + dir * 2.0f + Vec(0.0f, 1.8f, 0.0f);
            Vec outer = work->pos + dir * 3.5f + Vec(0.0f, 1.8f, 0.0f);
            if (spin > 0.0f) {
                blur.cur.a = outer;
                blur.cur.b = inner;
                blur.var_manualCur = 1;
            } else {
                blur.cur.a = inner;
                blur.cur.b = outer;
                blur.var_manualCur = 1;
            }
        } else {
            blur.visible = 0;
            blur.count = 0;
        }
        blur.shift = work->vel;
    } else {
        KirbyWork_Update(work);
    }
    var_turnAngle = var_turnAngle + spin;
    if (var_turnAngle < -6.2831855f) {
        var_turnAngle += 6.2831855f;
        SoundHandle_Play(&sound, SFX_a2d_it_hammer_swish, 0);
    } else if (var_turnAngle > 6.2831855f) {
        var_turnAngle -= 6.2831855f;
        SoundHandle_Play(&sound, SFX_a2d_it_hammer_swish, 0);
    }
}

f32 KirbyHammer_cos(f32 x)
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

f32 KirbyHammer_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

void KirbyHammer::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjSetupMatrix(work->rotate);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob2400.get(), 0),
                    work->rotate->mtx);
    HSD_JObjSetRotationY(FL_JObj_FindJoint(work->ob2400.get(), 0)->child, angle);
    work->ob2400->anim();
}

void KirbyHammer::Draw()
{
    drawKirby(work);
    work->ob2400->disp();
}

KirbyCandy::KirbyCandy(KirbyWork* work) : KirbyNormal(work)
{
    spin.owner = this->work->owner->GetPlayer();
    spin.knockStun = (u32)TopRideItem_GetDataBase()->candy.knockStun;
    spin.knockSpeed = F32Value(UnitKmPerHour(TopRideItem_GetDataBase()->candy.knockSpeed));
    spin.hitSpin = TopRideItem_GetDataBase()->candy.hitSpin;
    restart(this->work->chargeEndAnim.get());
    setRate(this->work->chargeEndAnim.get(), 1.0);
    restart(this->work->chargeEndLoopAnim.get());
    setRate(this->work->chargeEndLoopAnim.get(), 1.0);
    HSD_ForeachAnim(this->work->chargeEndAnim->jobj, 6, 0xFFFF, HSD_AObjSetFlags, 3, 0x20000000);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(this->work->ob0d00.get(), 0), this->work->rotate->mtx);
    FL_JObj_AddAnimByIndex(this->work->ob0d00.get(), 1, 1);
    HSD_ForeachAnim(this->work->ob0d00->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    this->work->ob0d00->anim();
    flash(this->work, 1, 4);
    SoundHandle_Play(&this->work->sound_handle, SFX_a2d_it_candy_get, 0);
    restartEffect(&effect, 0x51, 1, FL_JObj_FindJoint(this->work->ob0d00.get(), "PTCL_OB0D*"), 0);
    CommicSign_Show(&this->work->sign, 0, -1);
}

void KirbyCandy::Update(u8 push, F32Value speed, bool move, f32 x)
{
    void* r;
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByIndex(work->ob0d00.get(), 0, 1);
    }
    spin.armed = 1;
    spin.SetCenter(work->pos);
    spin.SetRadius(TopRideItem_GetDataBase()->candy.hitRadius);
    r = KirbyEffector_Effector_PopHit(&spin, 0);
    if (r != NULL && r != work->owner) {
        work->hit_stop = TopRideItem_GetDataBase()->candy.hitStop;
        work->attack_rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\x83\x41\x83\x5E\x83\x62\x83\x4E" /* アタック */), 0);
    }
    KirbyNormal::Update(push, speed, move, x);
}

void KirbyCandy::UpdateModel(u8 a, f32 x)
{
    UpdateStarTilt(a, x);
    f32 scale = work->scale * Kirby_GetParam()->scale;
    HSD_JObjSetScale(FL_JObj_FindJoint(work->model.get(), 0), &Vec(scale, scale, scale));
    UpdateModelTransform();
    UpdateBlastAnim();
    UpdateDashAnim();
    HSD_JObjModifyFlagsAll(FL_JObj_FindJoint(work->model.get(), 0), 8, 8);
    work->model->anim();
    UpdateLandEffect();
}

void KirbyCandy::UpdateJointAnim()
{
    KirbyNormal::UpdateJointAnim();
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0d00.get(), 0), work->rotate->mtx);
    work->ob0d00->anim();
}

void KirbyCandy::Draw()
{
    drawKirby(work);
    work->ob0d00->disp();
}

extern "C" {
/* KirbyDebron's animation table: name, length in frames, blend */
KirbyAnimEntry KirbyDebron_AnimTable[17] = {
    {"AC_MACRON_START", 0x32, 0},
    {"AC_RUN_LOOP", 0x50, 0},
    {"AC_RUN_R", 0x14, 8},
    {"AC_RUN_L", 0x14, 8},
    {"AC_RUN_R_END", 0x50, 8},
    {"AC_RUN_L_END", 0x50, 8},
    {"AC_PUSH_START", 0x4, 4},
    {"AC_PUSH", 0x12, 4},
    {"AC_RUN_PUSH_R", 0x14, 4},
    {"AC_RUN_PUSH_L", 0x14, 4},
    {"AC_RUN_PUSH_R_END", 0x12, 4},
    {"AC_RUN_PUSH_L_END", 0x12, 4},
    {"AC_DUSH_1", 0x8, 0},
    {"AC_DUSH_2", 0x19, 0},
    {"AC_DUSH_3", 0x34, 0},
    {"AC_JUMP_START", 0xf, 1},
    {"AC_JUMP_END", 0x5, 1},
};
}

KirbyDebron::KirbyDebron(KirbyWork* work) : KirbyNormal(work)
{
    this->work->anims = KirbyDebron_AnimTable;
    press.owner = this->work->owner->GetPlayer();
    SoundHandle_Play(&this->work->sound_handle, SFX_a2d_it_tobig_get, 0);
    CommicSign_Show(&this->work->sign, 0, -1);
}

void KirbyDebron::Update(u8 push, F32Value speed, bool move, f32 x)
{
    void* r;
    press.armed = (u32)KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->debron.time) - 0x19 > work->state_frame;
    press.SetCenter(work->pos);
    press.SetRadius(4.0f * inM(work->owner->GetCollRadius()));
    press.dir = work->vel;
    r = KirbyEffector_Effector_PopHit(&press, 0);
    if (r != NULL && r != work->owner) {
        work->hit_stop = TopRideItem_GetDataBase()->debron.hitStop;
        work->attack_rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\x83\x41\x83\x5E\x83\x62\x83\x4E" /* アタック */), 0);
        Quake_StartSmall(dynamic_cast<Quake*>(Singleton<Quake>::instance));
    }
    if (work->hit_stop == 0) {
        KirbyNormal::Update(push, speed, move, x);
    } else {
        KirbyWork_Update(work);
    }
}

void KirbyDebron::UpdateModel(u8 a, f32 x)
{
    u32 n = KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->debron.time);
    if (work->state_frame < 50) {
        work->scale = 1.0f + ((f32)work->state_frame * (TopRideItem_GetDataBase()->debron.viewScale - 1.0f)) / 50.0f;
    } else if (work->state_frame == n - 50) {
        SoundHandle_Play(&work->sound_handle, SFX_a2d_it_endbig_get, 0);
    } else if (work->state_frame > n - 50) {
        work->scale = ((f32)work->state_frame - ((f32)n - 50.0f)) / 50.0f;
        work->scale = TopRideItem_GetDataBase()->debron.viewScale - 1.175f * work->scale;
    } else {
        work->scale = TopRideItem_GetDataBase()->debron.viewScale;
    }
    KirbyNormal::UpdateModel(a, x);
}

KirbyDrill::KirbyDrill(KirbyWork* work)
    : KirbyNormal(work), sound(this->work->owner->GetPlayer(), 1), rumble(this->work->owner->GetPlayer()), hits(0)
{

    drill.owner = this->work->owner->GetPlayer();
    HSD_JObjCopyMtx(FL_JObj_FindJoint(this->work->ob0500.get(), 0), this->work->rotate->mtx);
    FL_JObj_AddAnimByIndex(this->work->ob0500.get(), 0, 1);
    HSD_ForeachAnim(this->work->ob0500->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    this->work->ob0500->anim();
    SoundHandle_Play(&this->work->sound_handle, SFX_a2d_it_drill_get, 0);
    SoundHandle_Play(&sound, SFX_a2d_it_drill_run_lp, 0);
    CommicSign_Show(&this->work->sign, 0, -1);
    rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\x91\x95\x94\xF5\x92\x86" /* 装備中 */), 1);
}

void KirbyDrill::Update(u8 push, F32Value speed, bool move, f32 x)
{
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByIndex(work->ob0500.get(), 1, 1);
    }
    Vec start;
    Vec end;
    start = work->pos + work->dir * inM(work->owner->GetCollRadius()) * 2.0f;
    end = start + work->dir * TopRideItem_GetDataBase()->drill.cylLength;
    drill.SetEnds(start, end);
    f32 radius = TopRideItem_GetDataBase()->drill.cylRadius;
    drill.SetRadii(radius, radius);
    drill.armed = 1;
    if (KirbyEffector_Effector_PopHit(&drill, 0)) {
        work->hit_stop = TopRideItem_GetDataBase()->drill.hitStop;
        restartEffect(&hitEffect, 0x26, 1, FL_JObj_FindJoint(work->ob0500.get(), "PTCL_OB05_HIT"), 0);
        SoundHandle_Stop(&sound);
        SoundHandle_Play(&sound, SFX_a2d_it_drill_run_lp, 0);
        work->attack_rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\x83\x41\x83\x5E\x83\x62\x83\x4E" /* アタック */), 0);
        hits++;
    }
    if (work->hit_stop == 0) {
        KirbyNormal::Update(push, speed, move, x);
    } else {
        KirbyWork_Update(work);
    }
}

void KirbyDrill::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0500.get(), 0), work->rotate->mtx);
    work->ob0500->anim();
}

void KirbyDrill::Draw()
{
    drawKirby(work);
    work->ob0500->disp();
}

KirbyGikonoko::KirbyGikonoko(KirbyWork* work)
    : KirbyNormal(work), sound(work->owner->GetPlayer(), 1), rumble(work->owner->GetPlayer())
{

    hitPlayers[0] = 0;
    hitPlayers[1] = 0;
    hitPlayers[2] = 0;
    hitPlayers[3] = 0;
    effector[0].owner = this->work->owner->GetPlayer();
    effector[1].owner = this->work->owner->GetPlayer();
    HSD_JObjCopyMtx(FL_JObj_FindJoint(this->work->ob0c00.get(), 0), this->work->rotate->mtx);
    FL_JObj_AddAnimByIndex(this->work->ob0c00.get(), 0, 1);
    HSD_ForeachAnim(this->work->ob0c00->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1, 0.0);
    this->work->ob0c00->anim();
    SoundHandle_Play(&this->work->sound_handle, SFX_a2d_it_noko_get, 0);
    SoundHandle_Play(&sound, SFX_a2d_it_noko_run_lp, 0);
    CommicSign_Show(&this->work->sign, 0, -1);
    rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\x91\x95\x94\xF5\x92\x86" /* 装備中 */), 1);
}

template <class T> inline const T& max(const T& a, const T& b) { return (a < b) ? b : a; }

void KirbyGikonoko::Update(u8 push, F32Value speed, bool move, f32 x)
{
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByIndex(work->ob0c00.get(), 1, 1);
    }
    Vec start;
    Vec end;
    Vec side = cross(work->dir, Vec(0.0f, 1.0f, 0.0f));
    start = work->pos + side * inM(work->owner->GetCollRadius()) * 1.2f;
    end = start + side * TopRideItem_GetDataBase()->gikonoko.cylLength;
    effector[0].SetEnds(start, end);
    start = work->pos - side * inM(work->owner->GetCollRadius()) * 1.2f;
    end = start - side * TopRideItem_GetDataBase()->gikonoko.cylLength;
    effector[1].SetEnds(start, end);
    f32 radius = TopRideItem_GetDataBase()->gikonoko.cylRadius;
    effector[0].SetRadii(radius, radius);
    effector[1].SetRadii(radius, radius);
    u8 hitRight = 0;
    u8 hitLeft = 0;
    effector[0].armed = 1;
    effector[1].armed = 1;
    for (s32 i = 0; i < 4u; i++) {
        KirbyHandle* kirby = KirbyEffector_Effector_PopHit(&effector[0], i);
        if (kirby) {
            hitPlayers[kirby->GetPlayer()] = 1;
            hitLeft = 1;
        }
        kirby = KirbyEffector_Effector_PopHit(&effector[1], i);
        if (kirby) {
            hitPlayers[kirby->GetPlayer()] = 1;
            hitRight = 1;
        }
    }
    if (hitLeft || hitRight) {
        work->hit_stop = TopRideItem_GetDataBase()->gikonoko.hitStop;
        SoundHandle_Stop(&sound);
        SoundHandle_Play(&sound, SFX_a2d_it_noko_run_lp, 0);
        if (hitLeft) {
            restartEffect(&hitEffect[0], 0x4b, 1, FL_JObj_FindJoint(work->ob0c00.get(), "PTCL_OB0C_HIT"), 0);
        }
        if (hitRight) {
            restartEffect(&hitEffect[1], 0x4b, 1, FL_JObj_FindJoint(work->ob0c00.get(), "PTCL_OB0C_HIT_1"), 0);
        }
        work->attack_rumble.play(RumbleInfo_GetByName(GetRumbleInfo(), "\x83\x41\x83\x5E\x83\x62\x83\x4E" /* アタック */), 0);
    }
    u32 players = 0;
    for (u32 j = 0; j < 4; j++) {
        if (hitPlayers[j]) {
            players++;
        }
    }
    work->max_hit_players = max(work->max_hit_players, players);
    if (work->hit_stop == 0) {
        KirbyNormal::Update(push, speed, move, x);
    } else {
        KirbyWork_Update(work);
    }
}

void KirbyGikonoko::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob0c00.get(), 0), work->rotate->mtx);
    work->ob0c00->anim();
}

void KirbyGikonoko::Draw()
{
    drawKirby(work);
    work->ob0c00->disp();
}

KirbyCoolen::KirbyCoolen(KirbyWork* work) : KirbyNormal(work)
{
    var_nearFreeze.owner = (u16)this->work->owner->GetPlayer();
    var_farFreeze.owner = (u16)this->work->owner->GetPlayer();
    var_nearEnd = this->work->pos + this->work->dir * inM(this->work->owner->GetCollRadius()) * 1.2f + this->work->dir * (0.3f * TopRideItem_GetDataBase()->coolen.cylLength);
    var_farEnd = this->work->pos + this->work->dir * inM(this->work->owner->GetCollRadius()) * 1.2f + this->work->dir * TopRideItem_GetDataBase()->coolen.cylLength;
    HSD_JObjCopyMtx(FL_JObj_FindJoint(this->work->ob1b00.get(), 0), this->work->rotate->mtx);
    FL_JObj_AddAnimByIndex(this->work->ob1b00.get(), 0, 1);
    HSD_ForeachAnim(this->work->ob1b00->jobj, 6, 0xffff, HSD_AObjSetCurrentFrame, 1, 0.0);
    this->work->ob1b00->anim();
    restartEffect(&effect, 0x5d, 1, FL_JObj_FindJoint(this->work->ob1b00.get(), "PTCL_OB1B_ICE*"), 0);
    EffectHandle_SetVelPtr(&effect, &this->work->vel);
    SoundHandle_Play(&this->work->sound_handle, SFX_a2d_it_ice_get, 0);
    SoundHandle_Play(&sound, SFX_a2d_it_ice_run_lp, 0);
    CommicSign_Show(&this->work->sign, 0, -1);
}

void KirbyCoolen::Update(u8 push, F32Value speed, bool move, f32 x)
{
    if (work->state_frame == 5) {
        FL_JObj_AddAnimByIndex(work->ob1b00.get(), 1, 1);
    }
    Vec a = work->pos + work->dir * inM(work->owner->GetCollRadius()) * 1.2f + work->dir * (0.3f * TopRideItem_GetDataBase()->coolen.cylLength);
    Vec b = work->pos + work->dir * inM(work->owner->GetCollRadius()) * 1.2f + work->dir * TopRideItem_GetDataBase()->coolen.cylLength;
    a = var_nearEnd * 0.0f + a * 1.0f;
    b = var_farEnd * 0.96f + b * 0.04f;
    b.x += work->vel.x;
    b.z += work->vel.z;
    f32 dist = vecMag(b - a);
    f32 lim = 0.7f * TopRideItem_GetDataBase()->coolen.cylLength;
    if (dist > lim) {
        b -= normalize(b - a) * (dist - lim);
    }
    var_nearFreeze.SetEnds(work->pos + work->dir * inM(work->owner->GetCollRadius()) * 1.2f, a);
    var_farFreeze.SetEnds(a, b);
    var_nearEnd = a;
    var_farEnd = b;
    f32 z = TopRideItem_GetDataBase()->coolen.cylRadius;
    var_nearFreeze.SetRadii(z, z);
    var_nearFreeze.armed = 1;
    var_farFreeze.SetRadii(z, z);
    var_farFreeze.armed = 1;
    KirbyNormal::Update(push, speed, move, x);
    Vec t = work->dir * 2.0f;
    t.y += 1.2f;
    EffectHandle_SetOffset(&effect, &t);
}

void KirbyCoolen::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob1b00.get(), 0), work->rotate->mtx);
    work->ob1b00->anim();
}

void KirbyCoolen::Draw()
{
    drawKirby(work);
    work->ob1b00->disp();
}
