#include "types.h"
#include "game/sfxid.h"
#include "game/kar_vec.h" /* first: its Vec derives from the SDK Vec3, declared here as C++ */
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/fl_jobj.h"
#include "game/a2d_topride.h"
#include "game/a2d_unit.h"
#include "game/a2d_sound.h"
#include "game/a2d_kirby.h"
#include "game/a2d_kirbystate.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_effector.h"
#include "game/a2d_kurakko.h"

/* KirbyDareyanen, KirbyMike and KirbyPiyorin: the states of three items that act on every other Kirby */

KirbyDareyanen::KirbyDareyanen(KirbyWork* work) : KirbyNormal(work)
{
    KirbyHandle* kirby;
    for (kirby = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); kirby != NULL; kirby = kirby->nextT()) {
        if (kirby != this->work->owner) {
            kirby->StartTransparent();
        }
    }
    SoundHandle_Play(&this->work->sound_handle, SFX_a2d_it_meta_get, 0);
    CommicSign_Show(&this->work->sign, 0, -1);
}

KirbyMike::KirbyMike(KirbyWork* work) : KirbyNormal(work)
{
    HSD_ForeachAnim(this->work->ac0316->jobj, 6, 0xffff,
                HSD_AObjSetCurrentFrame, 1, 0.0);
    HSD_ForeachAnim(this->work->ac0316->jobj, 6, 0xffff,
                HSD_AObjSetRate, 1, 1.0);
    UpdateJointAnim();
    SoundHandle_Play(&this->work->sound_handle, SFX_a2d_it_mic_get, 0);
    HSD_JObjClearFlagsAll(FL_JObj_FindJoint(this->work->ac0316.get(), "BodyLOD1M*"), 0x10);
    HSD_JObjSetFlagsAll(FL_JObj_FindJoint(this->work->ac0316.get(), "BodyDrawLOD1M*"), 0x10);
    CommicSign_Show(&this->work->sign, 0, -1);
    Vec3* vel = &this->work->vel;
    vel->x = 0.0f;
    vel->y = 0.0f;
    vel->z = 0.0f;
}

void KirbyMike::Update(u8 ctl, F32Value speed, bool move, f32 x)
{
    KirbyWork_Update(work);
    if (work->state_frame == (u32)TopRideItem_GetDataBase()->mike.rippleStart) {
        ItemInfo* g = TopRideItem_GetDataBase();
        EffectVoice_Start(&work->voice, (s32)TopRideItem_GetDataBase()->mike.rippleTime, g->mike.rippleStrength);
    }
    if (work->state_frame == (u32)TopRideItem_GetDataBase()->mike.stopStart) {
        KirbyHandle* o;
        for (o = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); o != NULL; o = o->nextT()) {
            if (o != work->owner) {
                if (!o->IsInvincible() || o->GetStateKind() == 1) {
                    o->StartNumb();
                }
            }
        }
    }
    if (work->state_frame == 6) {
        HSD_JObjSetFlagsAll(FL_JObj_FindJoint(work->ac0316.get(), "BodyLOD1M*"), 0x10);
        HSD_JObjClearFlagsAll(FL_JObj_FindJoint(work->ac0316.get(), "BodyDrawLOD1M*"), 0x10);
        SoundHandle_Play(&work->sound_handle, SFX_a2d_it_mic_atk, 0);
    }
    if (work->state_frame == 0x27) {
        HSD_JObjClearFlagsAll(FL_JObj_FindJoint(work->ac0316.get(), "BodyLOD1M*"), 0x10);
        HSD_JObjSetFlagsAll(FL_JObj_FindJoint(work->ac0316.get(), "BodyDrawLOD1M*"), 0x10);
    }
    ApplyGravity();
    PSVECAdd(&work->pos, &work->vel, &work->pos);
}

void KirbyMike::ApplyGravity()
{
    F32Value frame = UnitFrame(1.0f);
    F32Value dt = frame;
    f32 g = Kirby_GetParam()->hitGravity;
    { f32 d = g * unitMPerSecSq(); g = d * dt.v; }
    work->vel.y = work->vel.y - g / unitMPerFrame();
    {
        f32 k = Kirby_GetParam()->hitDamp;
        PSVECScale(&work->vel, &work->vel, k);
    }
}

static inline Vec cross(Vec a, const Vec& b)
{
    PSVECCrossProduct((Vec3*)&a, (Vec3*)&b, (Vec3*)&a);
    return a;
}

void KirbyMike::UpdateJointAnim()
{
    Vec n;
    Vec eye;
    f32 s;

    HSD_CObjGetEyeVector(getInstance<GameCamera>()->cobj, &eye);
    eye = -eye;
    n = cross(Vec(0.0f, 1.0f, 0.0f), eye);
    PSVECNormalize((Vec3*)&n, (Vec3*)&n);
    {
        Vec c = cross(eye, n);
        s = Kirby_GetParam()->scale;
        work->ac0316Mtx[0][0] = n.x * s;
        work->ac0316Mtx[1][0] = n.y * s;
        work->ac0316Mtx[2][0] = n.z * s;
        work->ac0316Mtx[0][1] = c.x * s;
        work->ac0316Mtx[1][1] = c.y * s;
        work->ac0316Mtx[2][1] = c.z * s;
        work->ac0316Mtx[0][2] = eye.x * s;
        work->ac0316Mtx[1][2] = eye.y * s;
        work->ac0316Mtx[2][2] = eye.z * s;
    }
    HSD_JObjSetupMatrix(work->kirbyStand);
    work->ac0316Mtx[0][3] = work->kirbyStand->mtx[0][3];
    work->ac0316Mtx[1][3] = work->kirbyStand->mtx[1][3];
    work->ac0316Mtx[2][3] = work->kirbyStand->mtx[2][3];
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ac0316.get(), 0), work->ac0316Mtx);
    work->ac0316->anim();
}

void KirbyMike::Draw()
{
    KirbyWork* t = work;
    if (t->blink_time == 0 || (t->blink_time & 1)) {
        t->newArrow->flags |= 0x10;
        work->model->disp();
        t = work;
        if (t->land_frame < 14) {
            t->ob2500->disp();
        }
    }
    work->ac0316->disp();
}

KirbyPiyorin::KirbyPiyorin(KirbyWork* work) : KirbyNormal(work)
{
    u8 first = 1;
    KirbyHandle* kirby;
    for (kirby = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); kirby != NULL; kirby = kirby->nextT()) {
        if (kirby != this->work->owner) {
            ChickMgr* chicks = dynamic_cast<ChickMgr*>(Singleton<ChickMgr>::instance);
            chicks->AddChick(this->work->owner, kirby, first);
            first = 0;
        }
    }
    HSD_JObjSetupMatrix(FL_JObj_FindJoint(this->work->model.get(), 0));
    HSD_JObjCopyMtx(FL_JObj_FindJoint(this->work->ob2700.get(), 0),
                    FL_JObj_FindJoint(this->work->model.get(), 0)->mtx);
    FL_JObj_AddAnimByIndex(this->work->ob2700.get(), 0, 1);
    HSD_ForeachAnim(this->work->ob2700->jobj, 6, 0xFFFF, HSD_AObjSetCurrentFrame, 1,
                0.0);
    this->work->ob2700->anim();
    SoundHandle_Play(&this->work->sound_handle, SFX_a2d_it_piyo_get, 0);
    CommicSign_Show(&this->work->sign, 0, -1);
}

/* KirbyNormal's, then the Piyorin model takes the matrix of the star model */
void KirbyPiyorin::UpdateModel(u8 a, f32 x)
{
    KirbyNormal::UpdateModel(a, x);
    HSD_JObjSetupMatrix(FL_JObj_FindJoint(work->model.get(), 0));
    HSD_JObjCopyMtx(FL_JObj_FindJoint(work->ob2700.get(), 0), FL_JObj_FindJoint(work->model.get(), 0)->mtx);
    work->ob2700->anim();
}

void KirbyPiyorin::Draw()
{
    KirbyWork* t = work;
    if (t->blink_time == 0 || (t->blink_time & 1)) {
        t->newArrow->flags |= 0x10;
        work->model->disp();
        t = work;
        if (t->land_frame < 14) {
            t->ob2500->disp();
        }
    }
    work->ob2700->disp();
}
