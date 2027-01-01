#ifndef _GAME_A2D_KIRBYSTATE_H_
#define _GAME_A2D_KIRBYSTATE_H_

/*
 * The Kirby state classes' data. Every state is a KirbyNormal : KirbyOperate (a2d_kirby.h): the vtable
 * at 0, KirbyOperate::work at 4 (&kirby+0x80, the ctor's second argument), then the class's own members, from
 * the stores of its ctor (Kirby<State>_ctor(self, work), placed over Kirby::state by Kirby's state switches)
 * and the reads of its slot bodies. Class names and vtables from the RTTI; members are
 * named only where the code says what they are, the rest xNN. KirbyDamage, the base of the damage states, is in
 * game/a2d_kirby.h.
 */

#include "types.h"
#include "game/a2d_kirby.h"
#include "game/a2d_effect.h"
#include "game/a2d_blur.h"
#include "game/a2d_effector.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/a2d_topride.h"    /* TopRideItem_GetDataBase */

/* The states an item gives, as the Kirby's state switches (a2d_kirby.cpp) see them: they build one over Kirby::state. The classes are
 * further down (A2D_KIRBYITEM_CLASS), for the file that has them (tu_802FE890). */

/* KirbyHammer : KirbyNormal (vtable __vt__11KirbyHammer): ctor __ct__11KirbyHammerFP9KirbyWork; slots 23
 * Update__11KirbyHammerFUc8F32Valuebf, 24 UpdateModel__11KirbyHammerFUcf, 26 Draw__11KirbyHammerFv. */

/* KirbyDebron : KirbyNormal (vtable __vt__11KirbyDebron 804DCBE0): ctor __ct__11KirbyDebronFP9KirbyWork (it also sets
 * work->anims = KirbyDebron_AnimTable and press.owner = work->owner->GetPlayer()). */

/* KirbyDrill : KirbyNormal (vtable __vt__10KirbyDrill 804DCA14): ctor __ct__10KirbyDrillFP9KirbyWork. */

/* KirbyGikonoko : KirbyNormal (vtable __vt__13KirbyGikonoko 804DC914): ctor __ct__13KirbyGikonokoFP9KirbyWork. */

/* KirbyCandy : KirbyNormal (vtable __vt__10KirbyCandy 804DCCE0): ctor KirbyCandy::KirbyCandy, dtor
 * __dt__10KirbyCandyFv; slot 23 Update__10KirbyCandyFUc8F32Valuebf (arms the spin around work->pos with candy.hitRadius). */

/* the comic sign off, as CommicSign::CommicSign leaves it */
inline void KirbyWork_HideSign(KirbyWork* w)
{
    HSD_JObjSetFlagsAll(w->sign.jobj_, 0x10);
    w->sign.visible = 0;
    w->sign.kind = 2;
    w->sign.x1C = w->sign.x20 = w->sign.x24 = 0.0f;
    w->sign.time = 0;
}

/* KirbyMike: the microphone's state (work->ac0316 is its model); without members */
class KirbyMike : public KirbyNormal {
public:
    KirbyMike(KirbyWork* work);
    virtual ~KirbyMike()
    {
        if ((u32)TopRideItem_GetDataBase()->mike.rippleStart <= work->state_frame && work->state_frame < (u32)TopRideItem_GetDataBase()->mike.stopStart) {
            KirbyWork* w = work;
            w->voice.enabled = 0;
            w->voice.var_indOffset = -0.19999999f;
            w->voice.timeLeft = 0;
            w->voice.duration = 0;
            w->voice.var_jitter = 0;
        }
        KirbyWork_HideSign(work);
    }
    virtual u32 GetKind() { return 26; }
    virtual bool IsStarSlipOff() { return true; }
    virtual bool IsItemPickupOff() { return true; }
    virtual bool RepelsItems() { return true; }
    virtual void ApplyGravity();
    virtual bool CanQuickSpin() { return false; }
    virtual bool BlocksSpeedDown() { return IsInvincible(); }
    virtual bool IsFinished() { return work->state_frame > 44; }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateJointAnim();
    virtual void Draw();
    virtual void DrawAnimModel() {}
};

/* KirbyPiyorin: its ctor hands every other Kirby to the ChickMgr; without members */
class KirbyPiyorin : public KirbyNormal {
public:
    KirbyPiyorin(KirbyWork* work);
    virtual ~KirbyPiyorin() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 0; }
    virtual bool IsFinished() { return (f32)work->state_frame > 30.0f; }
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();
};

/* KirbyDareyanen: its ctor makes every other Kirby transparent; without members */
class KirbyDareyanen : public KirbyNormal {
public:
    KirbyDareyanen(KirbyWork* work);
    virtual ~KirbyDareyanen() {}
    virtual u32 GetKind() { return 0; }
    virtual bool IsFinished() { return true; }
};

/* an item parameter blended by the Kirby's boost and handicap (a2d_kirbynormal.cpp) */
extern "C" f32 KirbyOperate_BlendItemParam(KirbyOperate* p, f32* param);

/* The states an item gives (tu_802FE890): GetKind's numbers are the Kirby's state kinds, the item's parameters are in ItemInfo
 * (game/a2d_topride.h). */
class KirbySpeedUp : public KirbyNormal {
public:
    KirbySpeedUp(KirbyWork* w);
    virtual ~KirbySpeedUp() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 17; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsFinished()
    {
        f32 time = KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->speedUp.time);
        return (f32)work->state_frame >= time;
    }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();
    virtual f32 GetAccelScale() const { return TopRideItem_GetDataBase()->speedUp.accelScale; }
    virtual void UpdateModelTransform();

    SimpleBlurMgr::Blur blur; /* 0x08 the ctor sets blur.x18 = 1 */
    HSD_JObj* obiR;         /* 0x30 work->model's "OBI_R*" joint */
    HSD_JObj* obiL;         /* 0x34 work->model's "OBI_L*" joint */
    EffectHandle effect;    /* 0x38 the ctor sets effect 0x1F on a joint of ob0200 */
};                          /* 0x84 */

/* KirbySpeedDown: a tire on the Kirby. Done after speedDown.time, or once the tire has been passed on. */
class KirbySpeedDown : public KirbyNormal {
public:
    KirbySpeedDown(KirbyWork* w, const Vec* pos, const Vec* dir);
    virtual ~KirbySpeedDown() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 18; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsFinished()
    {
        f32 time = KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->speedDown.time);
        if ((f32)work->state_frame >= time) {
            return true;
        }
        return KirbyEffector_Effector_PopHit(&tire, 0) != NULL;
    }
    virtual bool CanQuickSpin() { return false; }
    virtual bool BlocksSpeedDown() { return true; }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();
    virtual f32 GetAccelScale() const { return TopRideItem_GetDataBase()->speedDown.accelScale; }

    u32 passTimer;          /* 0x08 ctor (u32)speedDown.passTireTime when a pos is given, else 0; Update counts it down,
                             * then arms the tire */
    Vec pos;                /* 0x0C the ctor's pos (else work->pos) */
    Vec dir;                /* 0x18 the ctor's dir (else work->dir) */
    f32 turnSpeed;          /* 0x24 ctor 0.0f; UpdateModel eases it toward work->turn_speed and turns dir by it */
    EffectHandle effect;    /* 0x28 */
    EffectorTire tire;      /* 0x74 owner = work->owner->GetPlayer(), center = work->pos, radius = speedDown.passRadius */
    EffectOptionRun run;    /* 0xB0 on a joint of work->ob0300 */
    CurveRumbleHandle rumble; /* 0x418 */
};                          /* 0x444 */

class KirbyChargeUp : public KirbyNormal {
public:
    KirbyChargeUp(KirbyWork* w);
    virtual ~KirbyChargeUp() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 19; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsFinished()
    {
        f32 time = KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->chargeUp.time);
        return (f32)work->state_frame >= time;
    }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();
    virtual f32 GetDashAccelScale() const { return TopRideItem_GetDataBase()->chargeUp.dashAccelScale; }
    virtual u32 GetDashTime() const { return (u32)TopRideItem_GetDataBase()->chargeUp.chargeDashTime; }
    virtual f32 GetChargeSpeedScale() { return TopRideItem_GetDataBase()->chargeUp.chargeSpeedScale; }

    EffectHandle effect;    /* 0x08 Update sets effect 0x41 on the model while work->pushing, stops it otherwise */
};                          /* 0x54 */

/* KirbyFootbas: the football, a spin attack when the push ends at footbas.spinCharge or more */
class KirbyFootbas : public KirbyNormal {
public:
    KirbyFootbas(KirbyWork* w);
    virtual ~KirbyFootbas() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 20; }
    virtual bool IsStarSlipOff() { return spinTime != 0; }
    virtual bool IsBlurOff() { return spinTime != 0; }
    virtual bool RepelsItems() { return true; }
    virtual bool CanQuickSpin() { return spinTime != 0; }
    virtual bool IsInvincible() { return invincible; }
    virtual bool BlocksSpeedDown() { return spinTime != 0; }
    virtual bool IsTargetable() { return IsInvincible(); }
    virtual bool IsSpinning() { return spinTime != 0; }     /* 54 no caller */
    virtual bool IsFinished()
    {
        bool done = false;
        if ((f32)work->state_frame >= KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->footbas.time) && spinTime == 0) {
            done = true;
        }
        return done;
    }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();
    virtual f32 GetBlastRadiusScale() { return TopRideItem_GetDataBase()->footbas.radiusScale; }
    virtual f32 GetKnockScale() { return TopRideItem_GetDataBase()->footbas.knockScale; }
    virtual f32 GetSpinAngle()
    {
        if (var_turn_positive) {
            return angle;
        }
        return -angle;
    }

    f32 angle;              /* 0x08 the spin angle (a sound each full turn) */
    u32 spinTime;           /* 0x0C footbas.spinTime when the spin starts, counted down; spinning while != 0 */
    u8 var_turn_positive;   /* 0x10 work->turn_speed >= 0.0f when the spin starts */
    bool invincible;        /* 0x11 1 within footbas.invincibleStart .. + invincibleTime of the spin */
    EffectorSpin spin;      /* 0x14 */
    EffectHandle effect;    /* 0x58 */
    CurveRumbleHandle rumble; /* 0xA4 */
};

class KirbyFumdon : public KirbyNormal {
public:
    KirbyFumdon(KirbyWork* w);
    virtual ~KirbyFumdon() {}
    virtual u32 GetKind() { return 21; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsFinished() { return mines != 0; }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();

    s32 mines;              /* 0x08 Update counts the mines it lays (MineMgr) */
};                          /* 0x0C */

class KirbyMissile : public KirbyNormal {
public:
    KirbyMissile(KirbyWork* w);
    virtual ~KirbyMissile() {}
    virtual u32 GetKind() { return 22; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsFinished() { return shots != 0; }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f); /* fires on the rising edge of work->pushing (MissileMgr) */
    virtual void UpdateJointAnim();
    virtual void Draw();

    s32 shots;              /* 0x08 Update counts the missiles fired */
    u8 prev_pushing;        /* 0x0C ctor 1; work->pushing of the last frame */
};                          /* 0x10 */

class KirbyFire : public KirbyNormal {
public:
    KirbyFire(KirbyWork* w);
    virtual ~KirbyFire() { work->fire_count++; }
    virtual u32 GetKind() { return 23; }
    virtual bool RepelsItems() { return true; }
    virtual bool CanQuickSpin() { return frame == 0; }
    virtual bool IsFinished() { return frame > (u32)TopRideItem_GetDataBase()->fire.fireTime; }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();

    Vec pos;                /* 0x08 ctor (0, 100, 0); Update drops an ember (EmberMgr) once work->pos is fire.flameSpacing
                             * away from it, then sets it to work->pos */
    u32 frame;              /* 0x14 Update's frame counter (0 = not started) */
    EffectHandle effect;    /* 0x18 the ctor sets effect 0x2C on ob0600's joint */
};                          /* 0x64 */

class KirbySmoke : public KirbyNormal {
public:
    KirbySmoke(KirbyWork* w);
    virtual ~KirbySmoke() {}
    virtual u32 GetKind() { return 24; }
    virtual bool RepelsItems() { return true; }
    virtual bool CanQuickSpin() { return frame == 0; }
    virtual bool IsFinished() { return (f32)frame > TopRideItem_GetDataBase()->smoke.smokeTime; }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();

    u32 frame;              /* 0x08 Update's frame counter (0 = not started) */
    EffectHandle effect;    /* 0x0C Update sets effect 0x54 on "PTCL_OB17*" */
};                          /* 0x58 */

class KirbyBomb : public KirbyNormal {
public:
    KirbyBomb(KirbyWork* w);
    virtual ~KirbyBomb() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 25; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsFinished() { return (f32)shots >= TopRideItem_GetDataBase()->bomb.count; }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateJointAnim();
    virtual void Draw();

    u16 shots;              /* 0x08 Update counts the bombs thrown (GrenadeMgr) */
    u16 holdFrame;          /* 0x0A Update counts the frames work->pushing is held, 0 after a throw */
    u16 throwTimer;         /* 0x0C 20 when the push is released, counted down, the bomb thrown at 13; Draw draws the bomb while
                             * throwTimer is 0 or > 12 */
    EffectHandle effect;    /* 0x10 */
};                          /* 0x5C */

/* The states of the items that run beside the Kirby (the kurakko, KirbyWork::rearHide, KirbyWork::lantern, the ItemBall): without members;
 * the Kirby's state switch (a2d_kirby.cpp) is their only user, so their tables stand there. */
class KirbyClacco : public KirbyNormal {
public:
    KirbyClacco(KirbyWork* w);
    virtual ~KirbyClacco();
    virtual u32 GetKind() { return 0; }
    virtual bool IsFinished() { return true; }
};

class KirbyUshiroyurerun : public KirbyNormal {
public:
    KirbyUshiroyurerun(KirbyWork* w);
    virtual ~KirbyUshiroyurerun()
    {
        work->rearHide.time = 0;
        KirbyWork_HideSign(work);
    }
    virtual u32 GetKind() { return 0; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsFinished() { return (f32)work->state_frame > TopRideItem_GetDataBase()->ushiroyurerun.time; }
};

class KirbyLantern : public KirbyNormal {
public:
    KirbyLantern(KirbyWork* w);
    virtual ~KirbyLantern() {}
    virtual u32 GetKind() { return 0; }
};

class KirbyKusdama : public KirbyNormal {
public:
    KirbyKusdama(KirbyWork* w);
    virtual ~KirbyKusdama() {}
    virtual u32 GetKind() { return 0; }
    virtual bool IsFinished() { return true; }
};

/* The spin attack and the states a hit, a course part or an item puts a Kirby in (tu_802F18D8.cpp). GetKind's numbers are the Kirby's
 * state kinds (KirbyHandle::GetStateKind). */
class KirbyQuickSpin : public KirbyNormal {
public:
    KirbyQuickSpin(KirbyWork* w);
    virtual ~KirbyQuickSpin()
    {
        f32 zero = 0.0f;
        work->turn_speed.v = zero * unitPerFrame();
    }
    virtual u32 GetKind() { return 1; }
    virtual bool IsStarSlipOff() { return true; }
    virtual bool IsBlurOff() { return true; }
    virtual bool IsItemPickupOff() { return true; }
    virtual bool CanQuickSpin() { return false; }
    virtual bool IsInvincible();
    virtual bool BlocksSpeedDown() { return true; }
    virtual bool IsTargetable() { return !IsInvincible(); }
    virtual bool IsFinished();
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();
    virtual void Draw();
    virtual bool slot54() { return true; }                  /* 54 no caller */
    virtual f32 GetSpinAngle()
    {
        if (var_turn_positive) {
            return -angle;
        }
        return angle;
    }

    f32 angle;              /* 0x08 the spin angle (sound 0x60008 each full turn) */
    u8 var_turn_positive;   /* 0x0C work->turn_speed >= 0.0f when the spin starts */
    EffectorSpin spin;      /* 0x10 the spin's knock-back sphere (the ctor fills knockStun / hitSpin / knockSpeed) */
    EffectHandle effect;    /* 0x54 */
};                          /* 0xA0 */

/* KirbyTransparent: KirbyDareyanen's effect on the other Kirbys; without members */
class KirbyTransparent : public KirbyNormal {
public:
    KirbyTransparent(KirbyWork* w);
    virtual ~KirbyTransparent();
    virtual u32 GetKind() { return 16; }
    virtual bool IsStarSlipOff() { return true; }
    virtual bool IsRunEffectOff() { return true; }
    virtual bool IsBlurOff() { return true; }
    virtual bool IsItemPickupOff() { return true; }
    virtual bool CanQuickSpin() { return false; }
    virtual bool BlocksSpeedDown() { return false; }
    virtual bool IsCursorVisible() { return false; }
    virtual bool IsFinished() { return (f32)work->state_frame > TopRideItem_GetDataBase()->dareyanen.time; }
    virtual void Update(u8 push, F32Value speed, bool move, f32 f);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();
    virtual void Draw();
    virtual void UpdateMaxChargeFlash() {}
};

/* KirbyDamage: the base of the damage states. Its ctor is inlined into theirs; the Kirby's state switches (a2d_kirby.cpp) construct them in
 * Kirby::state over &kirby->work. */
class KirbyDamage : public KirbyNormal {
public:
    KirbyDamage(KirbyWork* w, const char* rumbleName);  /* rumbleName: the RumbleInfo curve to play, NULL for none */
    virtual ~KirbyDamage() { work->var_event_rumble.reset(); }
    virtual bool IsStarSlipOff() { return true; }
    virtual bool IsRunEffectOff() { return true; }
    virtual bool IsBlurOff() { return true; }
    virtual bool IsItemPickupOff() { return true; }
    virtual bool RepelsItems() { return true; }
    virtual void ApplyGravity();
    virtual bool CanQuickSpin() { return false; }
    virtual bool BlocksSpeedDown() { return true; }
    virtual bool slot54() { return true; }                  /* 54 true in every damage state, no caller */
    virtual bool IsArrowOff() { return true; }
    virtual void UpdateLandEffect();
    virtual void ApplySpeedLimit();                         /* 55 vel not above hitSpeedLimit */

    CurveRumbleHandle rumble;   /* 0x08 */
};                          /* 0x34 */

class KirbyPress : public KirbyDamage {
public:
    KirbyPress(KirbyWork* w);
    virtual ~KirbyPress() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 2; }
    virtual bool IsKirbyCollisionOff() { return true; }
    virtual bool IsFinished()
    {
        if ((f32)work->state_frame >= endFrame) {
            work->recover_frame = 0;
            return true;
        }
        return false;
    }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();
    virtual void ApplySpeedLimit() {}
    virtual f32 GetStarTiltScale() { return 0.0f; }

    u32 holdTime;           /* 0x34 debron.holdTime (frames) */
    f32 endFrame;           /* 0x38 starts as holdTime; Update lowers it by the mash recovery (not below a fraction of holdTime) */
};

/* the ground's friction for a Kirby that is knocked away: none once it falls slower than hitBounceMinSpeed */
inline F32Value KirbyDamage_BounceMinSpeed(f32 base) { F32Value l; f32 c0 = unitKmPerHour(); l.v = base * c0 / unitKmPerHour(); return l; }
inline f32 KirbyDamage_ToKmPerHour(f64 x) { f32 c2 = unitMPerFrame(); f32 c3 = unitMPerFrame(); return (f32)x * c2 / c3 * unitKmPerHour(); }
inline f64 KirbyDamage_FallSpeed(KirbyOperate* p) { return __fabs(p->work->vel.y); }

class KirbyCrush : public KirbyDamage {
public:
    KirbyCrush(KirbyWork* w, u32 kind, const Vec& dir); /* then KirbyCrush_Knock(this, kind, dir) */
    virtual ~KirbyCrush() { 
        KirbyWork* w = work;
        w->vel.x = 0.0f;
        w->vel.y = 0.0f;
        w->vel.z = 0.0f;
    }
    virtual u32 GetKind() { return 3; }
    virtual f32 GetGroundBounce() { return Kirby_GetParam()->hitGroundBounce; }
    virtual f32 GetGroundFriction()
    {
        F32Value lim = KirbyDamage_BounceMinSpeed(Kirby_GetParam()->hitBounceMinSpeed);
        F32Value lim2 = lim;
        if (KirbyDamage_ToKmPerHour(KirbyDamage_FallSpeed(this)) > lim2.v) {
            return Kirby_GetParam()->hitGroundFriction;
        }
        return 0.0f;
    }
    virtual bool IsFinished()
    {
        if ((f32)work->state_frame >= endFrame) {
            work->recover_frame = 0;
            return true;
        }
        return false;
    }
    virtual bool IsInvincible() { return work->state_frame < 10; }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();

    f32 endFrame;           /* 0x34 UpdateModel eases over endFrame frames (work->state_frame / endFrame) */
    u16 duration;
    u16 hitCount;           /* 0x3A KirbyCrush_Knock indexes the drill / gikonoko per-hit tables with it, then counts it up (capped) */
    f32 hitSpinYaw;         /* 0x3C UpdateModel scales the starControl joint's translate x by it */
    f32 hitSpinPitch;       /* 0x40 ... and translate z */
    SoundHandle sound;      /* 0x44 */
};

/* one knock of a drill / gikonoko: the ctor and, while the state lasts, Kirby::StartCrush */
extern "C" void KirbyCrush_Knock(KirbyCrush* self, u32 kind, const Vec& dir);

class KirbyExplode : public KirbyDamage {
public:
    KirbyExplode(KirbyWork* w, u32 frames, const Vec& vel, u16 spinYaw, u16 spinPitch);
    virtual ~KirbyExplode() { 
        KirbyWork* w = work;
        w->vel.x = 0.0f;
        w->vel.y = 0.0f;
        w->vel.z = 0.0f;
    }
    virtual u32 GetKind() { return 4; }
    virtual f32 GetGroundBounce() { return Kirby_GetParam()->hitGroundBounce; }
    virtual f32 GetGroundFriction()
    {
        F32Value lim = KirbyDamage_BounceMinSpeed(Kirby_GetParam()->hitBounceMinSpeed);
        F32Value lim2 = lim;
        if (KirbyDamage_ToKmPerHour(KirbyDamage_FallSpeed(this)) > lim2.v) {
            return Kirby_GetParam()->hitGroundFriction;
        }
        return 0.0f;
    }
    virtual bool IsFinished()
    {
        if ((f32)work->state_frame >= endFrame) {
            work->recover_frame = 0;
            return true;
        }
        return false;
    }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();

    u32 duration;
    f32 endFrame;           /* 0x38 */
    u16 hitSpinYaw;         /* 0x3C as KirbyCrush's */
    u16 hitSpinPitch;       /* 0x3E */
    SoundHandle sound;      /* 0x40 */
};

class KirbyStrike : public KirbyDamage {
public:
    KirbyStrike(KirbyWork* w, u32 frames, const Vec& vel, u32 spinYaw, u32 spinPitch);
    virtual ~KirbyStrike() { 
        KirbyWork* w = work;
        w->vel.x = 0.0f;
        w->vel.y = 0.0f;
        w->vel.z = 0.0f;
    }
    virtual u32 GetKind() { return 5; }
    virtual f32 GetGroundBounce() { return Kirby_GetParam()->hitGroundBounce; }
    virtual f32 GetGroundFriction()
    {
        F32Value lim = KirbyDamage_BounceMinSpeed(Kirby_GetParam()->hitBounceMinSpeed);
        F32Value lim2 = lim;
        if (KirbyDamage_ToKmPerHour(KirbyDamage_FallSpeed(this)) > lim2.v) {
            return Kirby_GetParam()->hitGroundFriction;
        }
        return 0.0f;
    }
    virtual bool IsFinished()
    {
        if ((f32)work->state_frame >= endFrame) {
            work->recover_frame = 0;
            return true;
        }
        return false;
    }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();

    u32 duration;
    f32 endFrame;           /* 0x38 */
    u16 hitSpinYaw;
    u16 hitSpinPitch;
    SoundHandle sound;      /* 0x40 */
};


class KirbySpin : public KirbyDamage {
public:
    KirbySpin(KirbyWork* w, u32 frames, const Vec& vel, s16 spin);
    virtual ~KirbySpin();
    virtual u32 GetKind() { return 6; }
    virtual bool IsWallAngleFixOff() { return true; }
    virtual bool IsFinished()
    {
        if ((f32)work->state_frame >= endFrame) {
            work->recover_frame = 0;
            return true;
        }
        return false;
    }
    virtual void ApplyGravity()
    {
        F32Value frame = UnitFrame(1.0f);
        f32 gravity = Kirby_GetParam()->hitGravity;
        f32 accel = gravity * unitMPerSecSq();
        gravity = accel * frame.v;
        work->vel.y -= gravity / unitMPerFrame();
        ApplySpeedLimit();
    }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);

    u16 duration;           /* 0x34 the mash recovery keeps endFrame above a share of it */
    s16 hitSpin;            /* 0x36 Update turns by hitSpin / endFrame turns per frame */
    f32 endFrame;           /* 0x38 */
    SoundHandle sound;      /* 0x3C */
};

class KirbySandSpin : public KirbySpin {
public:
    KirbySandSpin(KirbyWork* w, u32 frames, const Vec& vel, s16 spin);
    virtual ~KirbySandSpin() {}

    EffectHandle effect;    /* 0x78 effect 10 following work->pos */
};

class KirbyNumb : public KirbyDamage {
public:
    KirbyNumb(KirbyWork* w);
    virtual ~KirbyNumb() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 7; }
    virtual void ApplyGravity()
    {
        KirbyOperate::ApplyGravity();
        ApplySpeedLimit();
    }
    virtual bool IsFinished()
    {
        if ((f32)work->state_frame >= endFrame) {
            work->recover_frame = 0;
            return true;
        }
        return false;
    }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateJointAnim();

    u32 duration;
    f32 endFrame;           /* 0x38 Update lowers it by the mash recovery */
    u8 x3C;
    EffectHandle effect;    /* 0x40 */
    SoundHandle sound;      /* 0x8C */
};

class KirbyElec : public KirbyDamage {
public:
    KirbyElec(KirbyWork* w, u32 frames);
    virtual ~KirbyElec() {}
    virtual u32 GetKind() { return 8; }
    virtual bool IsFinished() { return work->state_frame >= endFrame; }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateJointAnim();

    u32 endFrame;
    EffectHandle effect;
    SoundHandle sound;
};

/* KirbyWhirlpool, KirbyDoodlebugOut: Update moves work->pos from start to mid over leg1Frames frames, then on to end over leg2Frames */
class KirbyWhirlpool : public KirbyDamage {
public:
    KirbyWhirlpool(KirbyWork* w, const Vec& mid, const Vec& end, u16 leg1, u16 leg2);
    virtual ~KirbyWhirlpool() {}
    virtual u32 GetKind() { return 9; }
    virtual bool IsFinished() { return work->state_frame > (u32)(leg1Frames + leg2Frames); }
    virtual bool IsInvincible() { return true; }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);

    Vec mid;                /* 0x34 */
    Vec end;
    Vec start;
    u16 leg1Frames;
    u16 leg2Frames;
    EffectHandle effect;    /* 0x5C */
    SoundHandle sound;      /* 0xA8 */
};

class KirbyBurn : public KirbyDamage {
public:
    KirbyBurn(KirbyWork* w, u32 frames, F32Value speed, u32 invincibleFrames);
    virtual ~KirbyBurn() {}
    virtual u32 GetKind() { return 10; }
    virtual void ApplyGravity()
    {
        F32Value frame = UnitFrame(1.0f);
        f32 gravity = Kirby_GetParam()->hitGravity;
        f32 accel = gravity * unitMPerSecSq();
        gravity = accel * frame.v;
        work->vel.y -= gravity / unitMPerFrame();
        work->vel.y *= Kirby_GetParam()->hitDamp;
        ApplySpeedLimit();
    }
    virtual bool IsFinished()
    {
        if ((f32)work->state_frame >= endFrame) {
            work->blink_time = invincibleTime;
            work->recover_frame = 0;
            return true;
        }
        return false;
    }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();

    f32 endFrame;           /* 0x34 */
    u16 duration;           /* 0x38 */
    u16 invincibleTime;     /* 0x3A BG4000Info flameHitInvincible: IsFinished copies it into work->blink_time */
    EffectHandle effect;    /* 0x3C */
    SoundHandle sound;      /* 0x88 */
};

inline void KirbyFreeze_SetEndEffect(EffectHandle* s, Vec3 q) { EffectHandle_Set(s, 0x6b, 3, 0, &q, 0); }

class KirbyFreeze : public KirbyDamage {
public:
    KirbyFreeze(KirbyWork* w);
    virtual ~KirbyFreeze() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 11; }
    virtual void ApplyGravity()
    {
        KirbyOperate::ApplyGravity();
        ApplySpeedLimit();
    }
    virtual bool IsFinished()
    {
        if ((f32)work->state_frame >= endFrame) {
            work->recover_frame = 0;
            EffectHandle* a = &work->var_oneshot_effect;
            Vec3 v = work->pos;
            EffectHandle_Kill(a, 0);
            KirbyFreeze_SetEndEffect(a, v);
            KirbyWork* w = work;
            w->display.mode = 1;
            w->display.color.r = w->display.color.g = w->display.color.b = w->display.color.a = 0;
            KirbyColorAnim_Start(&w->display.colorAnim, 5);
            return true;
        }
        return false;
    }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();
    virtual void Draw();

    u32 duration;
    f32 endFrame;           /* 0x38 Update lowers it by the mash recovery */
    EffectHandle effect;    /* 0x3C */
};

class KirbyConfuse : public KirbyNormal {
public:
    KirbyConfuse(KirbyWork* w, u32 loopSound);  /* (u8)loopSound: play the piyo loop */
    virtual ~KirbyConfuse() {}
    virtual u32 GetKind() { return 12; }
    virtual bool CanQuickSpin() { return false; }
    virtual bool IsInputReversed() { return true; }
    virtual bool IsFinished() { return (f32)work->state_frame > TopRideItem_GetDataBase()->piyorin.time; }
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();
    virtual void Draw();

    EffectHandle effect;
    SoundHandle sound;
};

class KirbyDoodlebugOut : public KirbyDamage {
public:
    KirbyDoodlebugOut(KirbyWork* w, const Vec& mid, const Vec& end, u16 leg1, u16 leg2);
    virtual ~KirbyDoodlebugOut() {}
    virtual u32 GetKind() { return 13; }
    virtual bool IsInvincible() { return true; }
    virtual bool IsCollisionOff() { return true; }
    virtual bool IsKirbyCollisionOff() { return true; }
    virtual bool IsFinished() { return work->state_frame > (u32)(leg1Frames + leg2Frames); }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);

    Vec mid;
    Vec end;
    Vec start;
    u16 leg1Frames;
    u16 leg2Frames;
    SoundHandle sound;      /* 0x5C */
};

/* KirbyGrind: riding a rail; without members, the ctor is inlined into the state switch */
class KirbyGrind : public KirbyDamage {
public:
    KirbyGrind(KirbyWork* w);
    virtual ~KirbyGrind()
    {
        work->pushing = 0;
        work->rumble.reset();
    }
    virtual u32 GetKind() { return 14; }
    virtual bool IsInvincible() { return true; }
    virtual bool IsShadowOff() { return true; }
    virtual bool IsRunEffectOff() { return false; }
    virtual void Update(u8 push, F32Value speed, bool move, f32 x);
};

/* KirbyDoodlebug: caught by a doodlebug (BG1000::Arijigoku); without members, everything stands still */
class KirbyDoodlebug : public KirbyDamage {
public:
    KirbyDoodlebug(KirbyWork* w) : KirbyDamage(w, 0) {}
    virtual ~KirbyDoodlebug() {}
    virtual u32 GetKind() { return 13; }
    virtual bool IsInvincible() { return true; }
    virtual bool IsCollisionOff() { return true; }
    virtual bool IsKirbyCollisionOff() { return true; }
    virtual bool IsShadowOff() { return true; }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x) {}
};

class KirbyShortcut : public KirbyDamage {
public:
    KirbyShortcut(KirbyWork* w, const Vec& start, const Vec& target, u16 frames);
    virtual ~KirbyShortcut() {}
    virtual u32 GetKind() { return 15; }
    virtual bool IsInvincible() { return true; }
    virtual bool IsCollisionOff() { return true; }
    virtual bool IsKirbyCollisionOff() { return true; }
    virtual bool IsFinished() { return work->state_frame > frames; }
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);

    Vec start;
    Vec target;
    u16 frames;
    SoundHandle sound;
};
/* an item parameter blended by the Kirby's boost and handicap (a2d_kirbynormal.cpp) */
extern "C" f32 KirbyOperate_BlendItemParam(KirbyOperate* p, f32* param);

/* The states of the hammer, candy, debron, drill, gikonoko and coolen items (tu_80307644). GetKind's numbers are
 * the Kirby's state kinds; each state lasts its item's time (IsFinished), blended by the Kirby's boost and handicap. */
class KirbyHammer : public KirbyNormal {
public:
    KirbyHammer(KirbyWork* work);
    virtual ~KirbyHammer() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 27; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsFinished() { return work->state_frame >= KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->hammer.time); }
    virtual void Update(u8 push, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();

    f32 angle;              /* 0x08 the hammer's angle about y: Update lowers it by spin each frame and UpdateModel sets it as the hammer joint's y rotation */
    f32 spin;               /* 0x0C Update adds work->turn_speed * hammer.spinEase to it, scales it by hammer.spinDecel and limits it to hammer.spinMaxSpeed */
    f32 var_turnAngle;      /* 0x10 Update adds spin, wraps it at a full turn and plays sound 0x70003 each time */
    SoundHandle sound;      /* 0x14 */
    EffectHandle effect;    /* 0x50 Update sets effect 0x71 on it */
    SlideBlur blur;         /* 0x9C the trail of the hammer's head */
};                          /* 0x138 */

class KirbyCandy : public KirbyNormal {
public:
    KirbyCandy(KirbyWork* work);
    virtual ~KirbyCandy()
    {
        KirbyWork* w = work;
        w->display.mode = 0;
        w->display.color.r = w->display.color.g = w->display.color.b = w->display.color.a = 0;
        w->display.colorAnim.script = 0;
        w->display.colorAnim.pos = 0;
        w->display.colorAnim.wait = 0;
        w->display.colorAnim.loopPos = 0;
        w->display.colorAnim.loopCount = 0;
        w->display.colorAnim.var_paused = 0;
        w->display.colorAnim.looping = 0;
        FL_JObjAnimSubTreeFind* a = work->chargeEndAnim.get();
        HSD_ForeachAnim(a->jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
        HSD_ForeachAnim(a->jobj, 6, 0xFFFF, HSD_AObjSetFlags, 3, 0x20000000);
        HSD_ForeachAnim(work->chargeEndAnim->jobj, 6, 0xFFFF, HSD_AObjClearFlags, 3, 0x20000000);
        KirbyWork_HideSign(work);
        SoundHandle_Stop(&work->sound_handle);
    }
    virtual u32 GetKind() { return 28; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsInvincible() { return true; }
    virtual bool BlocksSpeedDown() { return true; }
    virtual bool CanQuickSpin() { return false; }
    virtual bool IsFinished() { return work->state_frame >= KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->candy.time); }
    virtual void Update(u8 push, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();
    virtual void Draw();
    virtual f32 GetAccelScale() const { return TopRideItem_GetDataBase()->candy.accelScale; }
    virtual void UpdateMaxChargeFlash() {}

    EffectorSpin spin;      /* 0x08 the ctor fills owner / knockStun / knockSpeed / hitSpin from candy */
    EffectHandle effect;    /* 0x4C */
};                          /* 0x98 */

class KirbyDebron : public KirbyNormal {
public:
    KirbyDebron(KirbyWork* work);
    virtual ~KirbyDebron() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 29; }
    virtual bool RepelsItems() { return true; }
    virtual bool CanQuickSpin() { return false; }
    virtual bool IsFinished() { return work->state_frame >= KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->debron.time); }
    virtual void Update(u8 push, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual f32 GetAccelScale() const { return TopRideItem_GetDataBase()->debron.accelScale; }
    virtual f32 GetStarTiltScale() { return TopRideItem_GetDataBase()->debron.starTiltScale; }

    EffectorPress press;    /* 0x08 */
};                          /* 0x50 */

class KirbyDrill : public KirbyNormal {
public:
    KirbyDrill(KirbyWork* work);
    virtual ~KirbyDrill() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 30; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsArrowOff() { return true; }
    virtual bool IsFinished()
    {
        f32 time = KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->drill.time);
        return hits * TopRideItem_GetDataBase()->drill.hitTimeLoss + work->state_frame >= time;
    }
    virtual void Update(u8 push, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();

    EffectorDrill drill;    /* 0x08 */
    SoundHandle sound;      /* 0x54 the drill sound, restarted on each hit */
    EffectHandle hitEffect; /* 0x90 Update sets effect 0x26 at "PTCL_OB05_HIT" on each hit */
    CurveRumbleHandle rumble; /* 0xDC */
    u32 hits;               /* 0x108 counted by Update; each one takes drill.hitTimeLoss frames off the state */
};                          /* 0x10C */

class KirbyGikonoko : public KirbyNormal {
public:
    KirbyGikonoko(KirbyWork* work);
    virtual ~KirbyGikonoko() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 31; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsFinished() { return work->state_frame >= KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->gikonoko.time); }
    virtual void Update(u8 push, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();

    EffectorGikonoko effector[2]; /* 0x08 one saw to each side */
    SoundHandle sound;      /* 0xA0 */
    EffectHandle hitEffect[2]; /* 0xDC Update sets effect 0x4B on [i] when effector[i] hit a Kirby */
    CurveRumbleHandle rumble; /* 0x174 */
    u8 hitPlayers[4];       /* 0x1A0 one flag per player hit; work->max_hit_players keeps the largest count */
};                          /* 0x1A4 */

class KirbyCoolen : public KirbyNormal {
public:
    KirbyCoolen(KirbyWork* work);
    virtual ~KirbyCoolen() { KirbyWork_HideSign(work); }
    virtual u32 GetKind() { return 32; }
    virtual bool RepelsItems() { return true; }
    virtual bool IsArrowOff() { return true; }
    virtual bool IsFinished() { return work->state_frame >= KirbyOperate_BlendItemParam(this, TopRideItem_GetDataBase()->coolen.time); }
    virtual void Update(u8 push, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void Draw();
    f32 ratio();

    EffectorFreeze var_nearFreeze;      /* 0x08: the freeze cylinder from 1.2 speed vectors ahead of the rider to var_nearEnd */
    EffectorFreeze var_farFreeze;       /* 0x54: the freeze cylinder from var_nearEnd to var_farEnd */
    Vec var_nearEnd;                  /* 0xA0: ctor: 1.2 speed vectors ahead of the rider, then 0.3 of coolen.cylLength along dir; follows the rider at once */
    Vec var_farEnd;                   /* 0xAC: ... and the whole cylLength; follows by 0.04 a frame */
    SoundHandle sound;        /* 0xB8 SFX_a2d_it_ice_run_lp */
    EffectHandle effect;       /* 0xF4 effect 0x5D at the ice model's PTCL_OB1B_ICE joint */
};

/* The state ctors: (self, work), what Kirby's state switches pass (Kirby_TakeItem: the state slot, &kirby->work),
 * forwarded to __ct__11KirbyNormalFP9KirbyWork. */
/* KirbyQuickSpin : KirbyNormal (vtable __vt__14KirbyQuickSpin 804DA408, game/tu_802F4380): ctor
 * KirbyQuickSpin::KirbyQuickSpin (802F18D8), dtor __dt__14KirbyQuickSpinFv (KirbyQuickSpin::~KirbyQuickSpin; it clears
 * work->turn_speed); slots 15 IsInvincible__14KirbyQuickSpinFv, 17 IsTargetable__14KirbyQuickSpinFv (!IsInvincible), 22
 * IsFinished__14KirbyQuickSpinFv, 46 GetSpinAngle__14KirbyQuickSpinFv (angle, negated while var_turn_positive is
 * set). */

extern "C" {
/* functions defined in the a2d files of this header's classes */
f32 KirbySpeedUp_sin(f32 x);
f32 KirbyHammer_cos(f32 x);
f32 KirbyHammer_sin(f32 x);
}

#endif
