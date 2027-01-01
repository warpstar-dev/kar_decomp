#ifndef _GAME_A2D_KIRBY_H_
#define _GAME_A2D_KIRBY_H_

/*
 * The a2d Kirby object and its state classes. Class names from the CW RTTI descriptors:
 *
 *   Kirby : KirbyHandle : ObjCollect<KirbyHandle>      804D2304 (80 slots; KirbyHandle 804BD95C, 78)
 *   KirbyOperate                                       804D1A98 (30 slots: 1 and 23..29 pure)
 *   KirbyNormal : KirbyOperate                         804D6F5C (54 slots: overrides 0, 1, 19, 23..29, new 30..53)
 *   Kirby<State> : KirbyNormal [: KirbyDamage]         KirbyBomb, KirbyFire, KirbyLantern, ... (34 classes)
 *   KirbySandSpin : KirbySpin : KirbyDamage            (KirbyDamage adds slots 54 / 55; QuickSpin / Footbas their own 54)
 * (RTTI base lists, every base at offset 0)
 *   FL_JObj                                            804F4E38 (3 slots)
 *
 * A Kirby keeps its current state object in state and passes &work to the state's ctor
 * (the switch in Kirby_TakeItem: `new (state) KirbyX(&work)`); KirbyOperate's ctor
 * stores that pointer at +4. The block at Kirby+0x80 has no RTTI of its own; it is
 * KirbyWork here. Its layout comes from the state classes' views of it; names only where the code says what a member is, the rest xNNN.
 *
 * Usable from C and C++ units (the polymorphic members are classes in C++, vt views in C).
 */

#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/sctypes.h"
#include "dolphin/gxcolor.h"
#include "game/a2d_sound.h"
#include "game/a2d_rumble.h"
#include "game/a2d_effect.h"
#include "game/a2d_commicsign.h"
#include "game/a2d_kirbydisp.h"
#include "game/a2d_wipeeffect.h"
#include "game/a2d_audience.h"
#include "game/a2d_postdraw.h"
#include "game/a2d_hermitcurve.h"
#include "game/a2d_unit.h"

struct ArcHdr;          /* game/fl_dvd.h */

struct Kirby;

#include "game/kar_cpp.h"
/* C++: KirbyWork's vectors are the a2d value class Vec (game/kar_vec.h), which derives from the SDK struct: the state
 * code copies them with Vec's copy ctor, and slices them into the SDK struct EffectHandle_Set's wrappers take by value.
 * A unit that spells its own Vec class (Update__11KirbyHammerFUc8F32Valuebf, GameCameraFPV::control) defines A2D_OWN_VEC and keeps the
 * SDK struct. */
#include "game/kar_vec.h"
#define KIRBYWORK_VEC 1

/* FL_JObj (vtable 804F4E38): the a2d wrapper of an HSD_JObj tree. Slot +0x08 the dtor, +0x0C
 * HSD_JObjAnimAll(jobj) (FL_JObj::anim), +0x10 three HSD_JObjDispAll passes (FL_JObj::disp);
 * FL_JObj_FindJoint(fl, name) (FL_JObj_FindJoint) returns the joint whose desc name matches the pattern `name`
 * (FL_GlobMatch glob, e.g. "*GOAL0*"; walks the JObjDesc and HSD_JObj trees together, FL_JObj_FindByName), or the
 * root jobj when name is NULL; ctors FL_JObj(desc) / FL_JObj(desc, flags) store the vtable, the desc at +8 and the loaded jobj. */
#include "sysdolphin/baselib/hsdproto.h"
class FL_JObj {
public:
    FL_JObj(void* desc);        /* FL_JObj::FL_JObj: vtable, desc, jobj = HSD_JObjLoadJoint(desc joint) */
    FL_JObj(void* desc, u32 flags);     /* flags & 2 loads the tree through FL_LoadJointIndirect */
    FL_JObj(const FL_JObj& o);  /* inline in its users (shares the HSD_JObj tree, ref_INC) */
    virtual ~FL_JObj() { if (jobj != 0) HSD_JObjUnref(jobj); }
    virtual void anim() { HSD_JObjAnimAll(jobj); }
    virtual void disp();
    struct HSD_JObj* jobj;  /* 0x04 */
    struct DynamicModelDesc* desc; /* 0x08 the model desc it was loaded from: the HSD_Joint, then the anim joint /
                                    * material / shape anim tables (FL_JObjAnimSubTreeFind's ctors index them) */
};

/* the joint tree the model was loaded from */
static inline HSD_Joint* jointDesc(FL_JObj* model) { return model->desc->joint; }

class KirbyHandle;

/* one entry of a state's animation table (KirbyWork::anims; the KirbySpeedUp / KirbyMissile / KirbyBomb tables): the
 * anim name, its length in frames (the states compare state_frame / dash_frame / air_frame with it), its blend value */
typedef struct KirbyAnimEntry {
    char* name;
    u16 len;
    u16 blend;
} KirbyAnimEntry;

/* KirbyWork's models and anim players: each owned by its member (KirbyWork::KirbyWork assigns them from auto_ptr
 * temporaries, ~KirbyWork deletes them) */
struct FL_JObjAnimSubTreeFind;
struct KirbyJointAnim;
typedef kar::auto_ptr<FL_JObj> FL_JObjPtr;
typedef kar::auto_ptr<FL_JObjAnimSubTreeFind> SubTreeFindPtr;
typedef kar::auto_ptr<KirbyJointAnim> KirbyJointAnimPtr;

typedef struct KirbyWork {
    /* the ctor builds these four out of line, from a number in their unit (a2d_kirbyoperate.cpp) */
    struct Percent : F32Value { Percent(f32 x); };
    struct PerFrame : F32Value { PerFrame(f32 x); };
    KirbyHandle* owner;        /* 0x000 the Kirby that owns this block (KirbyHandle below) */
    u8 color;               /* 0x004 the ctor's u8 argument, Kirby::color: the player colour 0..7
                             * (KirbyWork_SetPlayerColor(work, color) picks the "AC_C_<n>PCOLOR" / "AC_<n>P_COLOR"
                             * anims, the ctor the ac0316 "AC_<n>PCOLOR" one) */
    u8 x5[3];
    Vec pos;                /* 0x008 */
    Vec dir;                /* 0x014 ctor (0, 0, 1); KirbyNormal::Update turns it by turn_speed about y each frame,
                             * clears its y and normalizes it; UpdateModelTransform__11KirbyNormalFv turns the model to
                             * atan2(dir.x, dir.z) (pos - dir * t: Update__9KirbyFireFUc8F32Valuebf) */
    Vec vel;                /* 0x020 the velocity: KirbyNormal::Update takes it from CalcVelocity (plus carry_vel and
                             * blow_vel) and adds it to pos each frame, KirbyOperate::ApplyGravity takes the gravity off
                             * vel.y and damps it (KirbyPerform::gravity / vertDamp) */
    u8 pushing;             /* 0x02C set while the push is held (Update__11KirbyNormalFUc8F32Valuebf: the "プッシュ" rumble when it goes on, "ダッシュ"
                             * when released); KirbyMissile fires on its rising edge */
    u8 can_charge;          /* 0x02D ctor 1; Update__11KirbyNormalFUc8F32Valuebf clears it when the push is released and sets it again once the charge
                             * has drained to 0; the charge only builds while pushing with it set (UpdateMaxChargeFlash__11KirbyNormalFv resets the
                             * max-charge flash while !pushing || !can_charge) */
    u8 x2E[2];
    f32 push_blend;         /* 0x030 pushing eased to 0..1 (KirbyWork_Update moves it towards pushing each frame); UpdateModelTransform__11KirbyNormalFv raises
                             * the model by (1 - push_blend) */
    Percent charge;             /* 0x034 the charge [%] (KirbyPerform::chargeSpeed "チャージ溜まり速度[%/s]" adds to it while pushing,
                             * "最大チャージ" rumble at the cap; dashAddSpeed reads it); ctor 0 % */
    Percent prev_charge;        /* 0x038 last frame's charge: KirbyWork_Update copies charge into it at the frame start; ctor 0 */
    Percent dash_charge;        /* 0x03C the charge the push was released with (Update__11KirbyNormalFUc8F32Valuebf copies charge into it on release; the
                             * "ダッシュ" rumble and the dush_null effect (UpdateDashAnim__11KirbyNormalFv) scale with it) */
    PerFrame turn_speed;         /* 0x040 the turn speed: KirbyNormal::CalcTurnSpeed's result, the yaw Update__11KirbyNormalFUc8F32Valuebf rotates dir by; the input of
                             * KirbyPerformBasic::accelTurnFactor ("旋回速度[deg/s]に対する加速度係数", CalcAccel__11KirbyNormalCFRC3Vec8F32Value8F32Value) */
    f32 x44;                /* 0x044 ctor 1.0f */
    f32 x48;                /* 0x048 ctor 1.0f */
    f32 wall_accel_fix;     /* 0x04C ctor 1.0f; the wall hit (a2d_kirby.cpp) samples KirbyPerformBasic::wallAccelFix into it,
                             * CalcAccel__11KirbyNormalCFRC3Vec8F32Value8F32Value lerps the accel from it back to 1 over wallDecelTime */
    f32 wall_angle_fix;     /* 0x050 ctor 0.0f; the wall hit samples KirbyPerformBasic::wallAngleFix into it, CalcTurnSpeed__11KirbyNormalCFRC3Vec8F32Valuef adds it
                             * to the turn over wallAngleFixTime */
    f32 dash_factor;        /* 0x054 ctor 1.0f; Update__11KirbyNormalFUc8F32Valuebf sets it on the push's release: KirbyPerform::dashAddSpeedFix at the
                             * speed times dashFactor at the angle between dir and the velocity; the dash adds
                             * dashAddSpeed(charge) * dash_factor while dash_frame < the state's dash time */
    u32 state_frame;        /* 0x058 frames in the current operate state: KirbyOperate's ctor clears it, KirbyWork_Update counts it up */
    u32 push_frame;         /* 0x05C frames since the push went on (Update__11KirbyNormalFUc8F32Valuebf clears it then; KirbyWork_Update counts it up) */
    u32 prev_push_frame;    /* 0x060 push_frame as it was when the push last went on (Update__11KirbyNormalFUc8F32Valuebf copies it then), counted up
                             * by KirbyWork_Update like the frame counters state_frame..wall_frame: at a new push it holds the frames since the push
                             * before the last one, which Update__11KirbyNormalFUc8F32Valuebf compares with KirbyPerform::pushRepeatTime
                             * "連続プッシュ時間[f]" (a repeated push brakes the Kirby by pushRepeatDecel); ctor 0xFFFF */
    u32 max_charge_frame;   /* 0x064 frames since the charge reached the cap (Update__11KirbyNormalFUc8F32Valuebf clears it with the "最大チャージ" rumble) */
    u32 x68;
    u32 dash_frame;         /* 0x06C frames since the push was released (Update__11KirbyNormalFUc8F32Valuebf clears it; UpdateDashAnim__11KirbyNormalFv starts AC_S_DUSH at 0) */
    u32 x70;
    u32 air_frame;          /* 0x074 frames in the air (the ground probe clears it while airborne is 0) */
    u32 land_frame;         /* 0x078 frames since coming down near the ground (the ground probe clears it while ground_dist is
                             * high; at 2 Update__11KirbyNormalFUc8F32Valuebf plays the "着地" rumble) */
    u32 recover_frame;      /* 0x07C frames since the last damage state ended: the damage states' IsFinished bodies clear it
                             * when they end (KirbyBurn's with blink_time), KirbyWork_Update counts it up, the ctor sets 0xFFFF;
                             * Kirby::CanQuickSpin (the CPU's quick-spin gate) asks recover_frame > 30 (cmplwi) */
    u32 wall_frame;         /* 0x080 frames since the last wall hit (the ctor sets 0xFFFF, the wall hit clears it) */
    u32 blink_time;         /* 0x084 frames left of blinking: KirbyWork_Update counts it down to 0, and while it is non-zero every state's
                             * draw skips the model on even frames (`blink_time == 0 || (blink_time & 1)`); Kirby KirbyOperate::IsInvincible asks
                             * blink_time != 0; KirbyBurn sets it on leaving (IsFinished__9KirbyBurnFv: KirbyBurn::invincibleTime), KirbyGrind's ctor clears it */
    u32 hit_stop;           /* 0x088 the hit stop: the item states store their TopRide item's hitStop [f] here on a hit (hammer,
                             * candy, debron, drill, gikonoko) and only run KirbyWork_Update while it is non-zero */
    u32 var_wall_coll_off_time; /* 0x08C no wall collision while non-zero (Kirby_CollideWalls); KirbyWork_Update counts it down */
    s32 fire_count;         /* 0x090 ctor 0; KirbyFire's dtor counts it up: the KirbyFire run number. KirbyFire tags its
                             * embers with it (EmberMgr_AddEmber's u8, EmberMgr::Ember::fire_count) and EmberMgr_Update
                             * merges the hit flags of the embers with the same owner and run */
    u32 max_hit_players;    /* 0x094 ctor 0; Update__13KirbyGikonokoFUc8F32Valuebf raises it to the number of distinct players its saw
                             * has hit (an unsigned max: cmplw); KirbyHandle::GetMaxHitPlayers returns it:
                             * GameSession_Kirby_Update unlocks clear 0x17 at >= 3 */
    u8 airborne;            /* 0x098 ground_dist > KirbyPerform::groundHeight (the ground probe in a2d_kirby.cpp) */
    u8 jumping;             /* 0x099 ctor 0; set with airborne only by Kirby::Jump (the BG3000 pad jumps), cleared when
                             * the ground probe finds the Kirby grounded (no reader found) */
    u8 x9A[0x9C - 0x9A];
    f32 travel_dist;        /* 0x09C the distance travelled (KirbyWork_Update adds |vel| each frame); UpdateModelTransform__11KirbyNormalFv's sideways model
                             * wobble is sin(k * travel_dist) */
    f32 wobble_x;           /* 0x0A0 / 0x0A4: the landing wobble of the star tilt: UpdateStarTilt__11KirbyNormalFUcf adds them to the star_tilt_x /
                             * star_tilt_z targets; KirbyWork_Update springs them back to 0 (vel -= 0.1 * wobble, vel *= 0.7,
                             * bounced at +-1) */
    f32 wobble_z;
    f32 wobble_vel_x;       /* 0x0A8 / 0x0AC: their velocities; the ground probe (Kirby_CollideGround) kicks them on landing
                             * (10 * vel.y in a random direction) */
    f32 wobble_vel_z;
    u8 ground_hit;          /* 0x0B0 the ground probe (Kirby_CollideGround) clears it, and sets it when the probe pushes the Kirby out
                             * of the ground (its hit distance < 0); KirbyHandle::GetGroundHit: an airborne Kirby with it set lands
                             * (airborne = air_frame = 0: Update__11KirbyNormalFUc8F32Valuebf, the KirbyDamage anim update) */
    u8 xB1[0xB4 - 0xB1];
    s32 ground_kind;        /* 0x0B4 ctor -1; the kind of the ground the probe hit (GroundQuery::ground); KirbyHandle::GetGroundKind: the
                             * EffectRun picks its spray and run sound by it (EffectRun_UpdateKind / EffectRun_UpdateSound: 0 / 1, 8 / 9, 11 the course's) */
    f32 ground_dist;        /* 0x0B8 the ground probe's distance below the Kirby (compared with KirbyPerform::groundHeight) */
    Vec ground_normal;      /* 0x0BC the ground probe eases it towards the hit normal and normalizes it */
    Vec carry_vel;          /* 0x0C8 the velocity of what carries the Kirby: KirbyHandle::SetCarryVel sets it (BG5000's river
                             * GROUND_NAGARE_* and sea, BGA000::Zgear's conveyor, the blow effector), the ground probe clears
                             * it each frame; Update__11KirbyNormalFUc8F32Valuebf runs the Kirby's own motion on vel - carry_vel, then adds it back */
    f32 ground_drag[2];     /* 0x0D4 ctor 0.0f; the ground probe sets 1.0f, or the hit ground's two factors (GroundQuery::friction);
                             * CalcDrag__11KirbyNormalCFRC3Vec scales the KirbyPerformBasic dragForward / dragSide forces by ground_drag[alt]
                             * (alt: the basic[] set, pushing near the ground) */
    char* ground_name;      /* 0x0DC the ground name (the ground probe Kirby_CollideGround stores the hit joint's name, else
                             * Kirby_EmptyName, and hands it to KirbySound_PlayLanding for the landing sound (SFX_a2d_tyak_*); KirbyHandle::GetGroundName returns it for FL_GlobMatch) */
    KirbySound sound;         /* 0x0E0 __ct__10KirbySoundFlUl(&sound, ..) in the ctor (KirbyWork::KirbyWork); the Kirby's 11 sound handles */
    SoundHandle sound_handle;       /* 0x390 the ctor's __ct__11SoundHandleFv(&sound_handle); the states play their sounds on it */
    CurveRumbleHandle rumble; /* 0x3CC the ctor's three CurveRumbleHandle(kirby->GetPlayer()) (game/a2d_rumble.h) */
    CurveRumbleHandle var_event_rumble; /* plays the RumbleInfo rows for a speed change and an item pickup; KirbyWork wall hits set its scale */
    CurveRumbleHandle attack_rumble; /* 0x424: every play gives RumbleInfo "アタック" (attack) */
    Vec blow_vel;           /* 0x450 ctor 0.0f; the blow another Kirby's blast gives this one: KirbyHandle::SetBlowVel sets it (ApplyBlast__11KirbyNormalFv
                             * pushes every Kirby inside the blast radius by KirbyPerformBlast blowForce / blowAccelFix), SetDashBordVel
                             * runs KirbySound_PlayDashPanel on the KirbySound first; Update__11KirbyNormalFUc8F32Valuebf adds it to vel once and clears it */
    s32 x45C;               /* 0x45C ctor 0 */
    FL_JObjPtr model;          /* 0x460 the Kirby model: every named joint below is found in it */
    /* 0x464..0x47C: the ctor's (KirbyWork::KirbyWork) FL_JObj_FindJoint(model, pattern) results, named after the patterns */
    struct HSD_JObj* kirbyStand;    /* 0x464 "KIRBY_STAND*" */
    struct HSD_JObj* starControl;   /* 0x468 "STAR_CONTROL*"; the damage states move it (translate x/z) */
    struct HSD_JObj* rotate;        /* 0x46C "rotate*"; rotated by KirbyOperate's ctor */
    struct HSD_JObj* itemNull;      /* 0x470 "ITEM_NULL*" */
    struct HSD_JObj* newArrow;      /* 0x474 "new_arrow*" */
    struct HSD_JObj* coll;          /* 0x478 "COLL*" */
    struct HSD_JObj* dushNull;      /* 0x47C "dush_null*" */
    /* 0x480..0x498: the ctor's new FL_JObjAnimSubTreeFind(model, joint, anim), named after (joint, anim) */
    SubTreeFindPtr chargeAnim;        /* 0x480 "StarLOD1M*", "AC_S_CHARGE" */
    SubTreeFindPtr chargeEndLoopAnim; /* 0x484 "StarLOD1M*", "AC_S_CHARGE_END_LOOP" */
    SubTreeFindPtr chargeEndAnim;     /* 0x488 "StarLOD1M*", "AC_S_CHARGE_END" */
    SubTreeFindPtr dushAnim;          /* 0x48C "dush_null*", "AC_S_DUSH" */
    SubTreeFindPtr blustAnim;         /* 0x490 "wing_null", "AC_S_BLUST" */
    SubTreeFindPtr boostChargeAnim;   /* 0x494 "boost_effect_model", "AC_S_CHARGE" */
    SubTreeFindPtr boostNormalAnim;   /* 0x498 "boost_effect_model", "AC_S_NORMAL" */
    f32 star_tilt_x;        /* 0x49C / 0x4A0: the star tilt, STAR_CONTROL's translate x / z: UpdateStarTilt__11KirbyNormalFUcf eases them by
                             * KirbyPerform::starTiltFollow towards a target from ground_normal, KirbyPerform::starTilt and
                             * wobble_x / wobble_z; KirbyPress (UpdateModel__10KirbyPressFUcf) eases them too */
    f32 star_tilt_z;
    f32 scale;              /* 0x4A4 the model scale factor: KirbyOperate's ctor sets 1.0f, UpdateModel__10KirbyCandyFUcf scales the model's root
                             * joint by scale * Kirby_GetParam()->scale, KirbyDebron (UpdateModel__11KirbyDebronFUcf) eases it to debron.viewScale */
    FL_JObjPtr anim_model;          /* 0x4A8 the model KirbyJointAnim_ctor plays (KirbyJointAnim::model) */
    KirbyJointAnimPtr jointAnim; /* 0x4AC KirbyJointAnim_ctor(.., anim_model) (KirbyJointAnim_SetAnim(jointAnim, "AC_RUN_LOOP", 0)) */
    struct HSD_JObj* hand;  /* 0x4B0 "KIRBY_HAND", a joint of anim_model (KirbyWork's ctor) */
    FL_JObjPtr ac0316;        /* 0x4B4 "AC0316.tm": the ctor (KirbyWork::KirbyWork) loads it like the ob models, plays
                             * "AC_VOICE" on it and the player colour's animation on its "null8"; KirbyMike
                             * (tu_803065B8.cpp) starts its anims and shows it */
    f32 ac0316Mtx[3][4];    /* 0x4B8 ac0316's root joint matrix (UpdateJointAnim__9KirbyMikeFv: the camera-facing basis * scale, translated to kirbyStand) */
    struct HSD_AObj* faceAObjs[2];  /* 0x4E8 the KirbyWork ctor: the second TObj AObjs of "BodyLOD1M"'s DObjs 2 and 3; KirbyWork_SetFaceAnimFrame sets the frame of
                             * both (rate 0) */
    struct HSD_AObj* colorAObj; /* 0x4F0 the same of DObj 4; KirbyWork_SetColorAnimFrame */
    KirbyAnimEntry* anims;  /* 0x4F4 the state's animation table (KirbyAnimEntry entries: "AC_RUN_LOOP", ...);
                             * __ct__11KirbyNormalFP9KirbyWork sets the default one, the state ctors their own */
    /* 0x4F8..0x548: the archive FL_JObjs; the ctor (KirbyWork::KirbyWork) loads each word with FL_JObj(desc) from the
     * resource named in its comment, and the named ones are called after it (the states' animations in them are
     * "AC_OB0A_..") */
    FL_JObjPtr ob0200;         /* 0x4F8 "OB0200.tm" */
    FL_JObjPtr ob0300;         /* 0x4FC "OB0300.tm" */
    FL_JObjPtr ob0400;         /* 0x500 "OB0400.tm" */
    FL_JObjPtr ob0500;         /* 0x504 "OB0500.tm" */
    FL_JObjPtr ob0600;         /* 0x508 "OB0600.tm" */
    FL_JObjPtr ob0700;         /* 0x50C "OB0700.tm" */
    FL_JObjPtr ob0800;         /* 0x510 "OB0800.tm" */
    FL_JObjPtr ob0a00;         /* 0x514 "OB0a00.tm" */
    FL_JObjPtr ob0c00;         /* 0x518 "OB0c00.tm" */
    FL_JObjPtr ob0d00;         /* 0x51C "OB0d00.tm" */
    FL_JObjPtr ob1000;         /* 0x520 "OB1000.tm" */
    FL_JObjPtr ob1300;         /* 0x524 "OB1300.tm" */
    FL_JObjPtr ob1700;         /* 0x528 "OB1700.tm" */
    FL_JObjPtr ob1b00;         /* 0x52C "OB1b00.tm" */
    FL_JObjPtr ob2100;         /* 0x530 "OB2100.tm" */
    FL_JObjPtr ob2200;         /* 0x534 "OB2200.tm" */
    FL_JObjPtr ob2300;         /* 0x538 "OB2300.tm" */
    FL_JObjPtr ob2400;         /* 0x53C "OB2400.tm" */
    FL_JObjPtr ob2500;         /* 0x540 "OB2500.tm" */
    FL_JObjPtr ob2600;         /* 0x544 "OB2600.tm" */
    FL_JObjPtr ob2700;         /* 0x548 "OB2700.tm" */
    EffectHandle charge_effect;      /* 0x54C the ctor's __ct__12EffectHandleFv(&charge_effect); the charge effect (UpdateChargeAnim__11KirbyNormalFv) */
    EffectRearHide rearHide;            /* 0x598 (game/a2d_postdraw.h): the rear-hide effect of the ushiroyurerun item, EffectRearHide(&pos, &dir) in the ctor;
                             * the item starts it (EffectRearHide_SetTime: its time), ~KirbyUshiroyurerun stops it (time 0) */
    EffectVoice voice;      /* 0xA54 (game/a2d_postdraw.h): the ctor's EffectVoice::EffectVoice(&voice, &pos); KirbyMike
                             * starts its ripple (EffectVoice_Start(&voice, mike.rippleTime, mike.rippleStrength)) and
                             * its dtor stops it inline */
    EffectLantern lantern;  /* 0xACC (game/a2d_wipeeffect.h): the ctor's EffectLantern(&pos); KirbyLantern
                             * lights it (time / var_active from ItemInfoLantern.time, state 1, timer 60) */
    EffectLoupe loupe;      /* 0xAF4 (game/a2d_postdraw.h): the ctor's __ct__11EffectLoupeFv(&loupe) */
    EffectHandle var_oneshot_effect;      /* 0xB68 the ctor's __ct__12EffectHandleFv(&var_oneshot_effect) */
    CommicSign sign;        /* 0xBB4 the comic sign over the Kirby (game/a2d_commicsign.h): the ctor's
                             * CommicSign::CommicSign(&sign, ..), the states' CommicSign_Show(&sign, ..); they hide it
                             * inline (visible 0, kind 2, x1C..x24 0, time 0) */
    KirbyDisplay display;   /* 0xBE4 (game/a2d_kirbydisp.h): the ctor's __ct__12KirbyDisplayFv(&display). The states set
                             * display.mode with display.color (Update__16KirbyTransparentFUc8F32Valuebf: mode 3 with the dareyanen item's colour) or mode 1 / 4
                             * with a colour script on display.colorAnim (KirbyColorAnim_Start), and reset it (mode 0, colour and script
                             * cleared); KirbyDisplay_SetupDrawAnimModel..KirbyDisplay_SetupDrawArrow copy it to the refract globals */
    AudienceHandle audience; /* 0xC20 (game/a2d_audience.h): the ctor's __ct__14AudienceHandleFv(&audience);
                             * KirbyMgr_Update plays on it (AudienceHandle_Play) when the Kirby leaves the first or
                             * second place after more than 360 frames there */
    KirbyWork(ArcHdr* arc, s32 idx, s32 playerColor, s32 p7, KirbyHandle* owner);
#ifdef A2D_KIRBY_CLASS
    ~KirbyWork();
#endif
} KirbyWork;                /* 0xC34: Kirby's next member (+0xCB4) follows it (Kirby ctor Kirby::Kirby) */

/* KirbyOperate (vtable 804D1A98): the base of every Kirby state class. Slots 1 (GetKind) and 23..29 (Update .. CalcVelocity) are
 * pure; the names are those of the bodies (KirbyNormal_*, <Class>_*). ApplyGravity is its one virtual that is not inline, so
 * a2d_kirbyoperate.cpp has the vtable: that unit defines A2D_KIRBYOPERATE_CLASS and gets the class. Everywhere else it is data (vt, work): the
 * state ctors / dtors store their vtables through vt. */
class KirbyOperate {
public:
    KirbyOperate(KirbyWork* work);
    virtual ~KirbyOperate() {}
    virtual u32 GetKind() = 0;                              /* 1 */
    virtual bool IsInputReversed() { return false; }        /* 2 */
    virtual bool IsStarSlipOff() { return false; }          /* 3 */
    virtual bool IsRunEffectOff() { return false; }         /* 4 */
    virtual bool IsBlurOff() { return false; }              /* 5 */
    virtual bool IsItemPickupOff() { return false; }        /* 6 */
    virtual bool RepelsItems() { return false; }            /* 7 */
    virtual void ApplyGravity();                            /* 8 */
    virtual bool IsCollisionOff() { return false; }         /* 9 */
    virtual f32 GetGroundBounce() { return 0.0f; }          /* 10 */
    virtual f32 GetGroundFriction() { return 1.0f; }        /* 11 */
    virtual bool IsWallAngleFixOff() { return false; }      /* 12 */
    virtual bool IsKirbyCollisionOff() { return false; }    /* 13 */
    virtual bool CanQuickSpin() { return true; }            /* 14 */
    virtual bool IsInvincible() { return work->blink_time != 0; } /* 15 */
    virtual bool BlocksSpeedDown() { return false; }        /* 16 */
    virtual bool IsTargetable() { return true; }            /* 17 */
    virtual bool slot18() { return true; }                  /* 18 no caller */
    virtual bool IsCursorVisible() { return true; }         /* 19 */
    virtual bool IsArrowOff() { return false; }             /* 20 */
    virtual bool IsShadowOff() { return false; }            /* 21 */
    virtual bool IsFinished() { return false; }             /* 22 */
    virtual void Update(u8 ctl, F32Value speed, bool move, f32 x) = 0; /* 23 */
    virtual void UpdateModel(u8 a, f32 x) = 0;              /* 24 */
    virtual void UpdateJointAnim() = 0;                     /* 25 */
    virtual void Draw() = 0;                                /* 26 */
    virtual void DrawAnimModel() = 0;                       /* 27 */
    virtual void DrawArrow() = 0;                           /* 28 */
    virtual Vec CalcVelocity(const Vec& vel, F32Value speed, F32Value turn, f32 x) const = 0; /* 29 */
    KirbyWork* work;        /* 0x04 &kirby+0x80 */
};

/* The 10-entry history of stick positions at Kirby::stickHist (a2d_stickinput.cpp: the ctor's StickHist_Clear, Kirby_Update's
 * StickHist_Push / StickHist_SpinDir, GetStickSpeed's StickHist_LastSpeed): n is the next slot, a / b the x / y positions scaled
 * by 81. */
extern "C" void StickHist_Clear(struct StickHist* p);
typedef struct StickHist {
    u32 n;
    s8 a[10];
    s8 b[10];
    StickHist() { StickHist_Clear(this); }
} StickHist;            /* 0x18 */

/* KirbyHandle (vtable 804BD95C, 78 slots) / Kirby (vtable 804D2304, 80 slots). KirbyHandle is the interface every user
 * of a Kirby reaches: `dynamic_cast<KirbyHandle*>` over ObjCollect<KirbyHandle> (the per-TU RTTI copies
 * __RTTI__11KirbyHandle_805D9AF8/805D94E8/... name "KirbyHandle"), and KirbyWork::owner. Its vtable has the
 * ObjCollect<KirbyHandle> slots 1..7 and ZERO words for slots 8..77: those are pure virtual, implemented only by Kirby,
 * which adds slots 78 and 79. Signatures from the slot definitions in Kirby's vtable (register use, extensions,
 * compares) and the callers. No slot has a name in the DOL (no symbol table, no strings); slots 1..7 take the
 * ObjCollect<T> roles (objcollect.h), the others are named after what the body does and what the callers use it for;
 * "-> KirbyX" = deletes the current state at +0x7C and constructs a KirbyX at +0x7C over &kirby+0x80 with the args.
 * KirbyScalar: the 4-byte f32 value class that slots 18/19/26/33 return by value (hidden result pointer in r3), built
 * from the stored value; not polymorphic, its real name is unknown. */
struct Vec;                 /* the a2d value class (game/kar_vec.h): the vector type of the C++ slots */
class Kirby_ControlPolicy; /* game/a2d_base.h */
struct KirbyScalar {
    f32 v;
    KirbyScalar() {}
    KirbyScalar(const F32Value& o) : v(o.v) {}
};

class KirbyNormal; /* at the end */

/* The slots have the names of their bodies (Kirby_<Role>). slot42 / slot43 have no reader and no caller. */
class KirbyHandle : public ObjCollect<KirbyHandle> {
public:
    virtual ~KirbyHandle();
    virtual u32 GetStateKind() const = 0;       /* 8  the current state's GetKind (13 = KirbyDoodlebug) */
    virtual u8 IsFinished() = 0;            /* 9  */
    virtual u32 GetPlayer() = 0;            /* 10 the player index callers use for per-player arrays */
    virtual bool IsHumanControlled() const = 0; /* 11 the policy's IsHumanControlled, false without a policy */
    virtual s32 GetColor() = 0;             /* 12 the player colour (an int: CpuControl::CpuControl stores the result as a word, no clrlwi) */
    virtual u32 GetResultRank() = 0;        /* 13 the placing by race time (GameSession_Kirby_Update compares the full word: cmplwi, no clrlwi) */
    virtual s32 GetRank() = 0;              /* 14 the running position, 0 = first (an int: CpuControl::GetInput adds 4 to it with no clrlwi) */
    virtual u32 GetRaceFrames() = 0;        /* 15 */
    virtual u32 GetLastLapFrames() = 0;     /* 16 */
    virtual s32 GetLap() const = 0;         /* 17 max(lap, 0) */
    virtual KirbyScalar GetRouteDist() = 0; /* 18 */
    virtual KirbyScalar GetRaceDist() = 0;  /* 19 */
    virtual f32 GetHandicapClamped() = 0;   /* 20 handicap clamped to [0, 1] */
    virtual f32 GetHandicap() = 0;          /* 21 */
    virtual f32 GetBoost() = 0;             /* 22 */
    virtual u8 IsPushing() = 0;             /* 23 */
    virtual bool IsPushTriggered() = 0;     /* 24 work.push_frame == 0, the frame the push starts */
    virtual BOOL fn_IsDashing() const = 0;      /* 25 not pushing and charge > 0: from the release until the charge is used up; no caller */
    virtual KirbyScalar GetCharge() = 0;    /* 26 */
    virtual const Vec& GetPos() = 0;        /* 27 */
    virtual void SetPos(const Vec& v) = 0;  /* 28 */
    virtual const Vec& GetDir() = 0;        /* 29 */
    virtual void SetDir(const Vec& v) = 0;  /* 30 */
    virtual const Vec& GetVel() = 0;        /* 31 */
    virtual void SetVel(const Vec& v) = 0;  /* 32 */
    virtual KirbyScalar GetCollRadius() = 0; /* 33 KirbyPerform::collRadius (the this pointer is unused) */
    virtual u8 GetGroundHit() = 0;          /* 34 */
    virtual f32 GetGroundDist() = 0;        /* 35 */
    virtual s32 GetGroundKind() = 0;        /* 36 */
    virtual void* GetGroundNormal() = 0;    /* 37 */
    virtual FL_JObj* GetAnimModel() = 0;    /* 38 */
    virtual FL_JObj* GetModel() = 0;        /* 39 */
    virtual void SetBlowVel(const Vec& v) = 0; /* 40 the velocity a blast adds for one frame (KirbyWork::blow_vel) */
    virtual void SetDashBordVel(const Vec& v) = 0; /* 41 the dash panel's sound, then SetBlowVel(v) */
    virtual void slot42(f32 x) = 0;         /* 42 work.x44 = x; no caller, nothing reads x44 */
    virtual void slot43(f32 x) = 0;         /* 43 work.x48 = x; no caller, nothing reads x48 */
    virtual bool CanQuickSpin() = 0;        /* 44 the state's CanQuickSpin && recover_frame > 30 */
    virtual bool IsInvincible() const = 0;        /* 45 the state's IsInvincible */
    virtual bool IsTargetable() const = 0;       /* 46 the state's IsTargetable */
    virtual void StartGrind() = 0;          /* 47 -> KirbyGrind, with the light rail's entry sound */
    virtual void EndGrind() = 0;         /* 48 -> KirbyNormal, with the light rail's exit sound (the rail calls it when the rider has left) */
    virtual void StartDoodlebug() = 0;      /* 49 -> KirbyDoodlebug */
    virtual void StartDoodlebugOut(const Vec& mid, const Vec& end, u16 leg1, u16 leg2) = 0; /* 50 -> KirbyDoodlebugOut */
    virtual void SetCarryVel(const Vec& v) = 0; /* 51 the velocity of what carries the Kirby (river, turning island, propeller) */
    virtual void Jump(F32Value speed) = 0;  /* 52 airborne = jumping = 1, air_frame = 0, vel.y = speed (BG3000 island / springboard jump speed) */
    virtual bool StartPress() = 0;          /* 53 -> KirbyPress unless IsInvincible() or already one */
    typedef F32Value BurnArg;               /* the 4-byte POD StartBurn takes and forwards by value (an f32:
                                             * LavaBombContainer::OnGroundHit passes the BG4000 flame hit rise speed,
                                             * scaled) */
    virtual bool StartBurn(u32 frames, F32Value speed, u32 invincibleFrames) = 0; /* 54 -> KirbyBurn unless
                                             * IsInvincible() or burning/electrified; LavaBombContainer::OnGroundHit
                                             * passes the BG4000 flameHitStun / flameHitInvincible as u32 in frames /
                                             * invincibleFrames */
    virtual bool StartFreeze() = 0;         /* 55 -> KirbyFreeze */
    virtual bool StartCrush(u32 kind, const Vec* dir) = 0; /* 56 -> KirbyCrush (or re-crush the current one) */
    virtual bool StartExplode(u32 frames, const Vec& vel, u16 spinYaw, u16 spinPitch) = 0; /* 57 -> KirbyExplode */
    virtual bool StartStrike(u32 frames, const Vec& vel, u32 spinYaw, u32 spinPitch) = 0; /* 58 -> KirbyStrike; the spins are words: neither its
                                             * caller KirbyHammer::Update nor the definer Kirby::StartStrike extends them */
    virtual bool StartSpin(u32 frames, const Vec& vel, s16 spin) = 0; /* 59 -> KirbySpin; the caller (EffectorSpin slot 11; EffectorSandSpin
                                             * calls StartSandSpin) passes the s16 hitSpin unextended (lha, no clrlwi) */
    virtual bool StartSandSpin(u32 frames, const Vec& vel, s16 spin) = 0; /* 60 -> KirbySandSpin (guarded by KirbySpin);
                                             * the args of __ct__9KirbySpinFP9KirbyWorkUlRC3Vecs, as StartSpin (caller:
                                             * EffectorSandSpin slot 11) */
    virtual void StartWhirlpool(const Vec& mid, const Vec& end, u16 leg1, u16 leg2) = 0; /* 61 -> KirbyWhirlpool */
    virtual void StartNumb() = 0;           /* 62 -> KirbyNumb unless in KirbyDoodlebug */
    virtual void StartElec(u32 frames) = 0; /* 63 -> KirbyElec unless in KirbyDoodlebug */
    virtual void StartConfuse(u32 loopSound) = 0; /* 64 -> KirbyConfuse unless in KirbyDoodlebug */
    virtual void StartShortcut(const Vec& start, const Vec& target, u16 frames) = 0; /* 65 -> KirbyShortcut */
    virtual u8 StartSpeedDown(const Vec* pos) = 0; /* 66 -> KirbySpeedDown (its definition Kirby::StartSpeedDown passes
                                             * pos on to __ct__14KirbySpeedDownFP9KirbyWorkPC3VecPC3Vec; EffectorTire
                                             * slot 11 passes its center) */
    virtual bool StartTransparent() = 0;    /* 67 -> KirbyTransparent */
    virtual s32 PopPickedItem() = 0;        /* 68 pickedItem, then pickedItem = -1 */
    virtual u8 IsRadioControl() = 0;        /* 69 (WidgetKirbyFolder's ctor: mr, clrlwi. at the test) */
    virtual f32 GetStickSpeed() = 0;        /* 70 StickHist_LastSpeed(&stickHist), an f32 (its definition returns f1) */
    virtual void SetHitStop(s32 frames) = 0; /* 71 */
    virtual void GetScreenPos(s32* x, s32* y) = 0; /* 72 */
    virtual bool IsWallHit() = 0;           /* 73 work.wall_frame == 0 (GameSession_Kirby_Update keeps it in a byte: mr, clrlwi. at the test) */
    virtual u32 GetMaxHitPlayers() = 0;     /* 74 (GameSession_Kirby_Update: unsigned compare) */
    virtual u8 IsRacing() = 0;              /* 75 */
    virtual const char* GetGroundName() = 0; /* 76 CpuControl::GetInput: FL_GlobMatch("GROUND_JUMP_UK*", GetGroundName()) */
    virtual void ClearTurnSpeed() = 0;      /* 77 */
};

class Kirby;                /* the object behind the handle, defined in game/a2d_kirbyfull.h */

/* KirbyPerform: the Kirby tuning-parameter block Kirby_GetParam returns (performDesc, 0x218C bytes;
 * __ct__14GameModeTuningFP25GameModeOperate_Component registers it with that size). Type name and layout from its debug dump KirbyPerform_Print, which prints it
 * as a C initializer ("/// カービィ性能", "static KirbyPerform   performDesc = {") with one label per member, in
 * member order (sub-blocks: KirbyHermitCurve_Print, KirbyPerformStarSlip_Print, KirbyPerformQuickSpin_Print, HermitCurve_Print); member names translate those
 * labels. The [4] rows are the four WidgetKirbyFolder::Set pages (__ct__Q217WidgetKirbyFolder3SetFPcl indexes them by its
 * set number; KirbyHermitCurve_Print labels the curves 通常用 / ブースト用 / ハンデ通常用 / ハンデブースト用: normal, boost,
 * handicap normal, handicap boost). Sub-block types are named after their WidgetKirbyFolder::Set::* pages. */
typedef struct KirbyHermitCurve {
    HermitCurveCP key[5];   /* x ascending (HermitCurve::GetKeyCount counts the keys until x drops); WidgetHermitCurveEdit(.., 5) */
} KirbyHermitCurve;         /* 0x3C */

/* "/// スタースリップ" (KirbyPerformStarSlip_Print; WidgetKirbyFolder::Set::StarSlip) */
typedef struct KirbyPerformStarSlip {
    KirbyHermitCurve accel[4];          /* 0x000 スター経過時間[f]に対する加速度[m/s/s] */
    f32 activeTime[4];                  /* 0x0F0 有効時間[f] */
    f32 suction[4];                     /* 0x100 吸い込み引力[m*m*m/s/s] */
    f32 shootSpeed[4];                  /* 0x110 射出速度[km/h] */
    f32 airDrag[4];                     /* 0x120 空気抵抗係数[1/m] */
    f32 life[4];                        /* 0x130 寿命[f] */
    KirbyHermitCurve starPerSpeed[4];   /* 0x140 速度[km/h]に対するスター量[/s] */
    KirbyHermitCurve starPerTurn[4];    /* 0x230 角速度[deg/s]に対するスター量[/s] */
    KirbyHermitCurve starPerDashTime[4];/* 0x320 ダッシュからの経過時間[s]に対するスター量[/s] */
    KirbyHermitCurve spreadPerDashTime[4]; /* 0x410 ダッシュからの経過時間[s]に対する拡散角[deg] */
} KirbyPerformStarSlip;                 /* 0x500 */

/* "/// ブラスト" (WidgetKirbyFolder::Set::Blast) */
typedef struct KirbyPerformBlast {
    f32 radius[4];                      /* 0x000 半径[m] */
    f32 spreadTime[4];                  /* 0x010 広がりきるまでの時間[f] */
    KirbyHermitCurve blowForce[4];      /* 0x020 広がり率に対する吹き飛ばし力[m/s/s] */
    KirbyHermitCurve blowAccelFix[4];   /* 0x110 角度に対する吹き飛ばし加速度修正[%] */
} KirbyPerformBlast;                    /* 0x200 */

/* "/// クイックスピン" (KirbyPerformQuickSpin_Print; WidgetKirbyFolder::Set::QuickSpin) */
typedef struct KirbyPerformQuickSpin {
    f32 inputTime[4];                   /* 0x00 入力受付時間[f] */
    f32 spinTime[4];                    /* 0x10 スピン時間[f] */
    f32 invincibleStart[4];             /* 0x20 無敵開始時間[f] */
    f32 invincibleTime[4];              /* 0x30 無敵時間[f] */
    f32 spinCount[4];                   /* 0x40 回転数 */
    f32 attackRadius[4];                /* 0x50 攻撃半径[m] */
    f32 offsetZ[4];                     /* 0x60 オフセットz[m] */
    f32 blowSpeed[4];                   /* 0x70 吹き飛ばし速度[km/h] */
    f32 blowStun[4];                    /* 0x80 吹き飛ばし硬直[f] */
    f32 hitSpinCount[4];                /* 0x90 やられ回転数 */
    f32 hitStop[4];                     /* 0xA0 ヒットストップ */
} KirbyPerformQuickSpin;                /* 0xB0 */

/* one element of "/// 基本性能" (WidgetKirbyFolder::Set::Basic) */
typedef struct KirbyPerformBasic {
    KirbyHermitCurve accel[4];          /* 0x000 向きと速度の角度差[deg]に対する加速度[m/s/s] */
    KirbyHermitCurve accelTurnFactor[4];/* 0x0F0 旋回速度[deg/s]に対する加速度係数 */
    KirbyHermitCurve dragForward[4];    /* 0x1E0 前後方向の速度[km/h]に対する空気抵抗[m/s/s] */
    KirbyHermitCurve dragSide[4];       /* 0x2D0 左右方向の速度[km/h]に対する空気抵抗[m/s/s] */
    f32 speedLimit[4];                  /* 0x3C0 速度リミッタ[km/h] */
    KirbyHermitCurve turnSpeed[4];      /* 0x3D0 速度[km/h]に対する旋回速度[deg/s] */
    KirbyHermitCurve turnFactor[4];     /* 0x4C0 向きと速度の角度差[deg]に対する旋回速度係数 */
    KirbyHermitCurve turnFix[4];        /* 0x5B0 向きと速度の角度差[deg]に対する補正角度[deg/s] */
    f32 wallDecelTime[4];               /* 0x6A0 壁衝突時減速時間[f] */
    KirbyHermitCurve wallAccelFix[4];   /* 0x6B0 壁衝突時加速修正 */
    f32 wallAngleFixTime[4];            /* 0x7A0 壁衝突時角度補正時間[f] */
    KirbyHermitCurve wallAngleFix[4];   /* 0x7B0 壁衝突時角度補正 */
    KirbyHermitCurve wallReflect[4];    /* 0x8A0 壁衝突時の向き[deg]に対する反射率 */
} KirbyPerformBasic;                    /* 0x990 */

typedef struct KirbyPerform {
    KirbyHermitCurve chargeSpeed[4];    /* 0x000 角度[deg]に対するチャージ溜まり速度[%/s] */
    f32 airPushAccel[4];                /* 0x0F0 空中時プッシュ加速度[m/s/s] */
    f32 dashTime[4];                    /* 0x100 ダッシュ時間[f] */
    KirbyHermitCurve dashAddSpeed[4];   /* 0x110 チャージ[%]に対するダッシュ追加速度[km/h] */
    KirbyHermitCurve dashAddSpeedFix[4];/* 0x200 ダッシュ時速度[km/h]に対するダッシュ追加速度修正 */
    KirbyHermitCurve dashFactor[4];     /* 0x2F0 向きと速度の角度差[deg]に対するダッシュ係数 */
    KirbyHermitCurve dashAngleFix[4];   /* 0x3E0 ダッシュ時向きと速度角度[deg]に対する角度補正[%] */
    f32 pushRepeatTime[4];              /* 0x4D0 連続プッシュ時間[f] */
    f32 pushRepeatDecel[4];             /* 0x4E0 連続プッシュ減速度[km/h] */
    KirbyPerformStarSlip starSlip;      /* 0x4F0 */
    KirbyPerformBlast blast;            /* 0x9F0 */
    KirbyPerformQuickSpin quickSpin;    /* 0xBF0 */
    KirbyPerformBasic basic[2];         /* 0xCA0 [0] ノーマル時設定 (normal), [1] プッシュ時設定 (pushing): the menu's labels */
    KirbyHermitCurve starTilt;          /* 0x1FC0 速度[km/h]に対するスター傾き */
    f32 starTiltFollow;                 /* 0x1FFC スター傾き追従度 */
    f32 kirbyBounce;                    /* 0x2000 カービィ間衝突弾性率 */
    KirbyHermitCurve rearSpin;          /* 0x2004 速度[km/h]に対する追突スピン角度[deg] */
    KirbyHermitCurve rearSpinFix;       /* 0x2040 追突角度[deg]に対するスピン角度修正 */
    f32 rearSideSpeed;                  /* 0x207C not in the dump; the menu's 追突時横方向速度[km/h] */
    KirbyHermitCurve topLerpNormal;     /* 0x2080 トップからの距離[m]に対する補間度合い（通常ブースト） */
    KirbyHermitCurve topLerpStrong;     /* 0x20BC トップからの距離[m]に対する補間度合い（強めブースト） */
    f32 scale;                          /* 0x20F8 カービィ基本サイズスケール */
    f32 collRadius;                     /* 0x20FC カービィ衝突球半径 */
    f32 gravity;                        /* 0x2100 通常走行時重力加速度[m/s/s] */
    f32 vertDamp;                       /* 0x2104 通常走行時垂直方向速度減衰率 */
    f32 groundHeight;                   /* 0x2108 接地判定高さ */
    f32 hitGravity;                     /* 0x210C やられ時重力加速度[m/s/s] */
    f32 hitDamp;                        /* 0x2110 やられ時速度減衰率 */
    f32 hitGroundBounce;                /* 0x2114 やられ時地面弾性係数 */
    f32 hitGroundFriction;              /* 0x2118 やられ時地面摩擦係数 */
    f32 hitBounceMinSpeed;              /* 0x211C やられバウンド下限速度[km/h] */
    f32 mashRecover[4];                 /* 0x2120 レバガチャ回復率 */
    f32 hitSpeedKeep[4];                /* 0x2130 やられ時速度引継ぎ率 */
    KirbyHermitCurve hitSpeedLimit;     /* 0x2140 やられ速度リミッタ */
    f32 wallReflectSpeedLimit;          /* 0x217C 壁反射速度リミッタ[km/h] */
    f32 wallHitStop;                    /* 0x2180 壁衝突時ヒットストップ[f] */
    f32 hitStopMinWallSpeed;            /* 0x2184 ヒットストップ最低壁衝突速度[km/h] */
    f32 hitStopMinWallAngle;            /* 0x2188 ヒットストップ最低壁衝突角度[deg] */
} KirbyPerform;                         /* 0x218C */

/* KirbyJointAnim (vtable 804BD5F0, built by KirbyJointAnim_ctor; KirbyWork::jointAnim): the motion player
 * of a Kirby model. SetAnim(name, blend) switches to the named animation (blend 0 = 1 frame; a no-op when
 * `name` is already playing), Update blends or advances it once per frame, SetFrame(blend, frame) jumps.
 * Kirby_GetParam returns the KirbyPerform tuning block below (the WidgetKirbyFolder debug menu edits it).
 * CommicSign (game/a2d_commicsign.h; KirbyWork+0xBB4): the comic sign over a Kirby; Show(kind, time) loads
 * animation `kind` (0 surprise, 1 lever mash) for `time` frames (-1 with kind 0: CommicSignInfo::surpriseTime) and
 * unhides it. */
struct KirbyJointAnim {
    virtual ~KirbyJointAnim();
    FL_JObj* model;            /* 0x04 the ctor's last argument: the Kirby's KirbyWork::anim_model model */
    char* name;             /* 0x08 the animation SetAnim was last given (ctor 0) */
    kar::auto_ptr<FL_JObj> from; /* 0x0C / 0x10 the two copies below, owned: the ctor assigns them from auto_ptr temporaries */
    kar::auto_ptr<FL_JObj> to;
    u32 blend;              /* 0x14 SetAnim / SetFrame: the blend length in frames (ctor 0) */
    u32 frame;              /* 0x18 the blend frame: SetAnim / SetFrame clear it, Update counts it up to blend */
    u8 blending;            /* 0x1C set while blending (SetAnim / SetFrame), cleared by Update at the end; else Update animates model */
    char* blend_name;                   /* 0x20: the animation of the last blended SetAnim: SetAnim skips a blend to it again,
                             * Update plays it on model at the blend's end */
};                          /* 0x24 */
extern "C" {
KirbyPerform* Kirby_GetParam(void);
void KirbyPerform_Print(KirbyPerform* self);    /* the debug dump */
/* KirbyNormal as the base of the state classes whose ctors are C++: __ct__11KirbyNormalFP9KirbyWork, then the derived class's vtable (second
 * argument, or stored by the class in its first initialiser) */
/* the class names for the C half of a mixed unit (tu_802F18D8.cpp) */
typedef struct KirbyDamage KirbyDamage;
typedef struct KirbyPress KirbyPress;
typedef struct KirbyCrush KirbyCrush;
typedef struct KirbyExplode KirbyExplode;
typedef struct KirbyStrike KirbyStrike;
typedef struct KirbySpin KirbySpin;
typedef struct KirbySandSpin KirbySandSpin;
typedef struct KirbyNumb KirbyNumb;
typedef struct KirbyElec KirbyElec;
typedef struct KirbyFreeze KirbyFreeze;
typedef struct KirbyBurn KirbyBurn;
typedef struct KirbyGrind KirbyGrind;
typedef struct KirbyDoodlebug KirbyDoodlebug;
typedef struct KirbyConfuse KirbyConfuse;
typedef struct KirbyWhirlpool KirbyWhirlpool;
typedef struct KirbyDoodlebugOut KirbyDoodlebugOut;
typedef struct KirbyShortcut KirbyShortcut;
void KirbyJointAnim_SetAnim(KirbyJointAnim* ja, char* name, u32 blend);
void KirbyJointAnim_Update(KirbyJointAnim* ja);
void KirbyJointAnim_CopyTreeSRT(HSD_JObj* a, HSD_JObj* b);
void KirbyJointAnim_SetFrame(KirbyJointAnim* ja, u32 blend, f32 frame);
void KirbyWork_SetFaceAnimFrame(KirbyWork* work, u32 frame);   /* faceAObjs to `frame`, rate 0 */
void KirbyWork_SetColorAnimFrame(KirbyWork* work, u32 frame);   /* colorAObj to `frame`, rate 0 */
void CommicSign_Show(struct CommicSign* sign, s32 kind, u32 time); /* the definition (CommicSign_Show) compares time with
                                                         0xFFFFFFFF and converts the default f32 to u32 */

/* functions defined in the a2d files of this header's classes */
void KirbyHermitCurve_Print(KirbyHermitCurve* self, char* name, u32 indent); /* prints self[0..3] */
f32 KirbyHermitCurve_EvalPercent(KirbyHermitCurve* curve, F32Value t, f32 handicap, f32 boost); /* curve[4] */
f32 KirbyHermitCurve_EvalKmh(KirbyHermitCurve* curve, F32Value t, f32 handicap, f32 boost); /* curve[4] (KirbyPerform::dashAddSpeedFix) */
f32 KirbyHermitCurve_EvalDeg(KirbyHermitCurve* curve, F32Value t, f32 handicap, f32 boost); /* curve[4] (KirbyPerform::dashFactor) */
f32 fn_KirbyHermitCurve_EvalDegPerSec(KirbyHermitCurve* curve, F32Value t, f32 handicap, f32 boost); /* curve[4] */
/* the Kirby file's (a2d_kirby.cpp) samplers of a KirbyPerform [4] curve row at t (in its unit: 1/60 s, km/h, deg, ...):
 * lerp(lerp(row[0], row[1], boost), lerp(row[2], row[3], boost), handicap) with Kirby::boost and GetHandicapClamped (the clamped
 * Kirby::handicap) */
struct KirbyPerformQuickSpin;
struct KirbyPerformStarSlip;
void KirbyPerformStarSlip_Print(struct KirbyPerformStarSlip* p, u32 n);
void KirbyPerformQuickSpin_Print(struct KirbyPerformQuickSpin* p, u32 n);
void HermitCurve_Print(HermitCurveCP* self, char* name, u32 indent);

F32ValueOut FL_LerpValue(const F32Value& a, const F32Value& b, f32 t);
void KirbyWork_Update(KirbyWork* p);
void KirbyWork_SetPlayerColor(KirbyWork* self, s32 idx);
void KirbyWork_ResetBoostAnims(KirbyWork* self, f32 rate);
void Kirby_Update(struct Kirby* self, u32 mode);
void Kirby_CollideWalls(struct Kirby* self, const Vec3* start);
F32ValueOut KirbyPerformBlast_CalcForce(KirbyPerformBlast* blast, f32 a, f32 b, f32 c);
f32 KirbyNormal_sin(f32 x);

void StickHist_Push(struct StickHist* p, f32 x, f32 y);
s32 StickHist_SpinDir(struct StickHist* p);
f32 StickHist_LastSpeed(const struct StickHist& h);

}

extern "C" {
void Kirby_CollideGround(Kirby* self);
void Kirby_TakeItem(Kirby* self, s32 state);
void Kirby_DropItem(Kirby* self, u8 noPickup);   /* drops the copy ability of a state of kind 0x11 .. 0x20 as an item */
#ifdef A2D_SUBTREEFIND_FLAT
/* FL_JObjAnimSubTreeFind's two ctors by symbol, for the units with the flat view */
#endif
}

#include "game/fl_jobj.h"       /* FL_Lerp */
#include "sysdolphin/baselib/displayfunc.h"

/* KirbyNormal (vtable 804D6F5C, 54 slots): the plain driving state, and the class every other state derives from. The slots it takes over
 * from KirbyOperate as they are have no line here. GetKind is its first virtual that is not inline: a2d_kirbynormal.cpp has the vtable. */
class KirbyNormal : public KirbyOperate {
public:
    KirbyNormal(KirbyWork* work);
#ifdef A2D_KIRBY_CLASS /* the file defines it behind the state switches: the DOL has it there */
    virtual ~KirbyNormal();
#else
    virtual ~KirbyNormal() { KirbyJointAnim_SetAnim(work->jointAnim.get(), "AC_RUN_LOOP", 0); }
#endif
    virtual u32 GetKind();
    virtual bool IsCursorVisible() { return !work->sign.visible; }
    virtual void Update(u8 push, F32Value speed, bool move, f32 x);
    virtual void UpdateModel(u8 a, f32 x);
    virtual void UpdateJointAnim();
    virtual void Draw()
    {
        if (work->blink_time == 0 || (work->blink_time & 1)) {
            work->newArrow->flags |= 0x10;
            work->model->disp();
            if (work->land_frame < 14) {
                work->ob2500->disp();
            }
        }
    }
    virtual void DrawAnimModel()
    {
        if (work->blink_time == 0 || (work->blink_time & 1)) {
            work->anim_model->disp();
        }
    }
    virtual void DrawArrow()
    {
        work->newArrow->flags &= ~0x10;
        HSD_JObjDisp(work->newArrow, 0, 1, 0);
    }
    virtual Vec CalcVelocity(const Vec& vel, F32Value speed, F32Value turn, f32 x) const;
    virtual Vec CalcDriveForce(const Vec& vel, F32Value speed, F32Value turn) const;
    virtual F32ValueOut CalcAccel(const Vec& vel, F32Value speed, F32Value turn) const;
    virtual Vec CalcDrag(const Vec& vel) const;
    virtual Vec ApplyTurnFix(const Vec& vel, F32Value turn) const;
    virtual Vec ApplySpeedLimit(const Vec& vel) const;
    virtual KirbyScalar CalcTurnSpeed(const Vec& vel, F32Value turn, f32 x) const;
    virtual F32ValueOut GetExtraAccel() const
    {
        f32 zero = 0.0f;
        return F32ValueOut(zero * unitMPerSecSq());
    }
    virtual f32 GetAccelScale() const { return 1.0f; }
    virtual F32ValueOut GetExtraDashAccel() const
    {
        f32 zero = 0.0f;
        return F32ValueOut(zero * unitMPerSecSq());
    }
    virtual f32 GetDashAccelScale() const { return 1.0f; }
    virtual u32 GetDashTime() const
    {
        f32 boost = work->owner->GetBoost();
        f32 handicap = work->owner->GetHandicapClamped();
        KirbyPerform* p = Kirby_GetParam();
        f32 hi;
        f32 lo;
        lo = FL_Lerp(p->dashTime[0], p->dashTime[1], boost);
        hi = FL_Lerp(p->dashTime[2], p->dashTime[2], boost);
        f32 frames = FL_Lerp(lo, hi, handicap);
        f32 unit = 1.0f;
        f32 a = unit * (UnitPow<1>(0.016666668f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f)));
        f32 b = unitFrame();
        return frames * a / b;
    }
    virtual f32 GetChargeSpeedScale() { return 1.0f; }
    virtual void ApplyBlast();
    virtual f32 GetBlastRadiusScale() { return 1.0f; }
    virtual f32 GetKnockScale() { return 1.0f; }
    virtual f32 GetStarTiltScale() { return 1.0f; }
    virtual f32 GetSpinAngle() { return 0.0f; }
    virtual void UpdateStarTilt(u8 pushing, f32 x);
    virtual void UpdateModelTransform();
    virtual void UpdateBlastAnim();
    virtual void UpdateChargeAnim();
    virtual void UpdateDashAnim();
    virtual void UpdateLandEffect();
    virtual void UpdateMaxChargeFlash();
};

#endif
