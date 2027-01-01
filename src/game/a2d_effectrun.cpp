#include "game/a2d_base.h"
#include "types.h"
#include "game/kar_vec.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_effect.h"
#include "game/a2d_effectrun.h"
#include "game/a2d_kirby.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/fl_jobj.h"
#include "game/a2d_courseperform.h"
#include "game/sfxid.h"
#include "game/a2d_unit.h"

/* SpraySubMgr_Accumulate..EffectRun_Disable. The pool starts with a 2.0f, a 1.0f and the int->float magic of functions
 * that are not in the DOL: dead forcestrip seeds create them in pool order, the linker strips the seeds. */

#pragma section RX "forcestrip"
__declspec(section "forcestrip") static f32 seed_4B60(f32 x) { return (x - 2.0f) * (x - 1.0f); }
#pragma section RX "forcestrip"
__declspec(section "forcestrip") static f32 seed_4B68(s32 i) { return (f32)i; }

void SpraySubMgr_Accumulate(SpraySubMgr *m, u8 flag, f32 speed)
{
  f32 v;
  if (flag != 0)
  {
    v = 0.75f;
  }
  else
  {
    v = speed / 0.5f;
    if (v > 1.0f)
    {
      v = 1.0f;
    }
  }
  m->accum = (0.4f * (m->rate * v)) + m->accum;
}

u8 SpraySubMgr_TakeUnit(SpraySubMgr* m)
{
    f32 x = m->accum;
    if (x >= 1.0f) {
        m->accum = x - 1.0f;
        return 1;
    }
    if (x < 0.1f) {
        m->accum = 0.0f;
    }
    return 0;
}

static inline s32 __ir10(s32 v) { return v; }
static inline f32 __ir25(f32 v) { return v; }

void SpraySubMgr_Fire(SpraySubMgr* m, s32 kind, const Vec3* pos, const Vec3* dir, HSD_JObj* jobj, u8 flag, f32 dist)
{
    if (pos != NULL) {
        Vec3 v;
        Vec3 sc;
        s32 idx;
        f32 nz;
        f32 ny;
        f32 nx;
        EffectHandle* slot;
        s32 check;
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
        sc.x = 1.0f;
        sc.y = 1.0f;
        sc.z = 1.0f;
        idx = HSD_Randi(5);
        if (idx >= m->last) {
            idx++;
        }
        nz = -dir->z;
        ny = __ir25(-dir->y);
        nx = (-dir->x);
        m->last = idx;
        v.x = nx;
        v.y = ny;
        v.z = nz;
        { f32 k = 1.0471976f; lbVector_Rotate(&v, 2, ((2.0f * (f32)idx * k) / 5.0f) - k); }
        PSVECScale(&v, &v, m->scale * dist);
        PSVECAdd(&v, pos, &v);
        slot = &m->items[m->cur];
        check = (s32)slot->gen;
        if (((u32)(-check | check) >> 31) == 0) {
            Vec3 tmp = v;
            if ((u8)EffectHandle_Set(slot, kind, 3, 0, &tmp, 0)) {
                PSVECScale(&sc, &sc, m->scale);
                if (flag) {
                    PSVECScale(&sc, &sc, 1.2f);
                }
                EffectHandle_SetScale(&m->items[m->cur], &sc);
                EffectHandle_SetRotation(&m->items[m->cur], &jobj->rotate);
            }
        }
    } else {
        EffectHandle* item = &m->items[m->cur];
        EffectHandle_Kill(item, 0);
        EffectHandle_Set(item, kind, 1, jobj, 0, 0);
    }
    if (++m->cur >= 10) {
        m->cur = 0;
    }
}

static inline void setTranslate(HSD_JObj* jobj, const Vec3* t)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    if (t == NULL) {
        __assert("jobj.h", 0x3AA, "translate");
    }
    jobj->translate.x = t->x;
    jobj->translate.y = t->y;
    jobj->translate.z = t->z;
    if (!(jobj->flags & 0x02000000)) {
        if (jobj != NULL) {
            u32 f;
            BOOL result;
            if (jobj == NULL) {
                __assert("jobj.h", 0x25D, "jobj");
            }
            result = FALSE;
            f = jobj->flags;
            if (!(f & 0x800000) && (f & 0x40)) {
                result = TRUE;
            }
            if (!(u8)result) {
                HSD_JObjSetMtxDirtySub(jobj);
            }
        }
    }
}

void EffectRun_Update(EffectHandle* item)
{
    EffectRun* m = (EffectRun*)item->hook_arg;

    m->onWater = 0;
    EffectRun_UpdateKind(m);
    EffectRun_UpdateSound(m);
    if (m->splashPending != 0) {
        if (m->kirby->GetGroundDist() < 1.0f) {
            HSD_JObj* offs;
            const Vec3* vel;
            Vec3 pos;
            offs = FL_JObj_FindJoint(m->kirby->GetAnimModel(), 0);
            vel = &m->kirby->GetDir();
            pos.x = vel->x;
            pos.y = vel->y;
            pos.z = vel->z;
            PSVECScale(&pos, &pos, 2.0f);
            PSVECAdd(&pos, &m->kirby->GetPos(), &pos);
            EffectHandle_Kill(&m->splash, 0);
            EffectHandle_Set(&m->splash, 0x2910, 1, offs, 0, 0);
            EffectHandle_SetRotation(&m->splash, &offs->rotate);
            m->splashPending = 0;
        }
    }
    if (m->onWater != 0 && m->kirby->IsPushing() && m->kirby->GetGroundDist() < 1.0f && m->kirby->GetStateKind() != 9) {
        const Vec3* p = &m->kirby->GetPos();
        if (m->model.active == 0) {
            HSD_JObj* j;
            HSD_JObjClearFlagsAll(m->model.jobj_, 0x10);
            HSD_JObjReqAnimAll(m->model.jobj_, 0.0f);
            m->model.active = 1;
            j = m->model.jobj_;
            j->translate.x = p->x;
            j->translate.y = p->y;
            j->translate.z = p->z;
        } else {
            setTranslate(m->model.jobj_, p);
        }
    } else if (m->model.active != 0) {
        HSD_JObjSetFlagsAll(m->model.jobj_, 0x10);
        m->model.active = 0;
    }
    if (m->kind != 0x7531) {
        f32 sc;
        f32 mag = PSVECMag(&m->kirby->GetVel());
        if (m->kind == 0x2908 && m->kirby->GetGroundDist() < 1.0f && m->kirby->GetStateKind() != 9) {
            f32 t = mag / 0.5f;
            const Vec3* p;
            if (t > 1.0f) {
                t = 1.0f;
            }
            sc = 2.0f * (0.5f + t);
            if (sc > 2.4f) {
                sc = 2.4f;
            }
            p = &m->kirby->GetPos();
            m->ripple.pos.x = p->x;
            m->ripple.pos.y = p->y;
            m->ripple.pos.z = p->z;
            m->ripple.active = 1;
            m->ripple.rate = sc;
            m->ripple.animRate = sc;
        } else {
            m->ripple.active = 0;
        }
        if (m->kind == 0x2A30) {
            if (m->kirby->GetStateKind() == 0xE) {
                if (SpraySubMgr_Update(&m->spray, m->kind, 0, &m->kirby->GetDir(), FL_JObj_FindJoint(m->kirby->GetModel(), 0), m->kirby->IsPushing(), 0.5f, 4.0f)) {
                    EffectRun_PlaySound(m);
                }
            }
        } else if (m->kirby->GetGroundDist() < 1.0f) {
            if (SpraySubMgr_Update(&m->spray, m->kind, &m->kirby->GetPos(), &m->kirby->GetDir(), FL_JObj_FindJoint(m->kirby->GetModel(), 0), m->kirby->IsPushing(), mag, 1.94f)) {
                EffectRun_PlaySound(m);
            }
        }
    }
}

u8 SpraySubMgr_Update(SpraySubMgr* m, s32 kind, const Vec3* pos, const Vec3* dir, HSD_JObj* jobj, u8 flag, f32 speed, f32 dist)
{
    u8 result = 0;

    SpraySubMgr_Accumulate(m, flag, speed);
    while (SpraySubMgr_TakeUnit(m)) {
        if (pos != NULL) {
            Vec3 sc;
            Vec3 v;
            s32 idx;
            f32 nz;
                f32 ny;
            f32 nx;
            u8* slot;
            s32 check;
            v.z = 0.0f;
            v.y = 0.0f;
            v.x = 0.0f;
            sc.x = 1.0f;
            sc.y = 1.0f;
            sc.z = 1.0f;
            idx = HSD_Randi(5);
            if (idx >= m->last) {
                idx++;
            }
            nz = -dir->z;
            ny = __ir25(-dir->y);
            nx = (-dir->x);
            m->last = idx;
            v.x = nx;
            v.y = ny;
            v.z = nz;
            { f32 k = 1.0471976f; lbVector_Rotate(&v, 2, ((2.0f * (f32)idx * k) / 5.0f) - k); }
            PSVECScale(&v, &v, m->scale * dist);
            PSVECAdd(&v, pos, &v);
            slot = (u8*)m + m->cur * 0x4C;
            check = __ir10(*(s32*)(slot + 0x50));
            if (((u32)(-check | check) >> 31) == 0) {
                Vec3 tmp = v;
                if ((u8)EffectHandle_Set((EffectHandle*)(slot + 0x14), kind, 3, 0, &tmp, 0)) {
                    PSVECScale(&sc, &sc, m->scale);
                    if (flag) {
                        PSVECScale(&sc, &sc, 1.2f);
                    }
                    EffectHandle_SetScale(&m->items[m->cur], &sc);
                    EffectHandle_SetRotation(&m->items[m->cur], &jobj->rotate);
                }
            }
        } else {
            EffectHandle* item = &m->items[m->cur];
            EffectHandle_Kill(item, 0);
            EffectHandle_Set(item, kind, 1, jobj, 0, 0);
        }
        if (++m->cur >= 10) {
            m->cur = 0;
        }
        result = 1;
    }
    return result;
}

static inline const s32& max(const s32& a, const s32& b) { return a < b ? b : a; }
static inline const s32& min(const s32& a, const s32& b) { return b < a ? b : a; }

void EffectRun_PlaySound(EffectRun* s) {
    if (s->soundWait > 0.0f) {
        s->soundWait = s->soundWait - 0.75f;
        return;
    }
    if ((s->kirby->IsPushing() || (u32)(s->soundId - 0x60000) == 0x13) && s->soundId != -1) {
        f32 mag = PSVECMag(&s->kirby->GetVel());
        F32Value vol;
        s32 v;
        f32 range;
        f32 e;
        vol.v = mag * unitMPerFrame();
        SoundHandle_Play(&s->sound, s->soundId, 0);
        SoundHandle_SetPitch(&s->sound, HSD_Randi(200) - 100);
        const F32ValueResult& pan = FL_Abs<KmPerHourUnit>(vol);
        range = unitKmPerHour();
        e = KirbySound_GetTuningTable()->running.volumeBase;
        v = pan.v / range * KirbySound_GetTuningTable()->running.volumeRate + e;
        v = max(v, 0);
        v = min(v, 255);
        SoundHandle_SetVolume(&s->sound, v);
        s->soundWait += 1.0f;
    }
}

void EffectRun_Reset(EffectRun* s)
{
    s->kind = 30001;
    s->splashPending = 0;
    s->onWater = 0;
    s->soundId = -1;
    s->soundWait = 0.0f;
    if (s->model.active) {
        HSD_JObjSetFlagsAll(s->model.jobj_, 0x10);
        s->model.active = 0;
    }
    s->ripple.active = 0;
    s->spray.last = -1;
    s->spray.cur = 0;
    s->spray.rate = 1.0f;
    s->spray.scale = 1.0f;
    s->spray.accum = 0.0f;
}

void EffectRun_Enable(EffectRun* s)
{
    if (s->updateHook.id == 0x7531) {
        EffectHandle_Kill(&s->updateHook, 0);
        EffectHandle_Set(&s->updateHook, -1, 0, 0, 0, 0);
    }
    s->updateHook.hook = EffectRun_Update;
    s->updateHook.hook_arg = s;
}

void EffectRun_Disable(EffectRun* s)
{
    if (s->updateHook.id != 0x7531) {
        s->updateHook.hook = 0;
        s->updateHook.hook_arg = s;
    }
    s->kind = 0x7531;
    s->splashPending = 0;
    s->onWater = 0;
    s->soundId = -1;
    s->soundWait = 0.0f;
    if (s->model.active != 0) {
        HSD_JObjSetFlagsAll(s->model.jobj_, 0x10);
        s->model.active = 0;
    }
    s->ripple.active = 0;
    s->spray.last = -1;
    s->spray.cur = 0;
    s->spray.rate = 1.0f;
    s->spray.scale = 1.0f;
    s->spray.accum = 0.0f;
}

/* picks the spray effect kind from the Kirby's slot 36 */
void EffectRun_UpdateKind(EffectRun* s)
{
    switch (s->kirby->GetGroundKind()) {
    case 0:
        s->kind = 10000;
        break;
    case 1:
        s->kind = 10001;
        break;
    case 2:
        s->kind = 10004;
        break;
    case 3:
        s->kind = 10304;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        s->kind = 30001;
        break;
    case 8:
    case 9:
        if (s->kind != 10504) {
            s->splashPending = 1;
            s->xEC = 0;
        }
        s->onWater = 1;
        s->kind = 10504;
        break;
    case 11:
        s->kind = CourseFactory_GetGroundSpray(dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance));
        break;
    default:
        s->kind = 30001;
        break;
    }
}

/* picks the run's sound from the Kirby's slot 36 (EffectRun_UpdateKind's switch for the spray kind) */
void EffectRun_UpdateSound(EffectRun* s)
{
    switch (s->kirby->GetGroundKind()) {
    case 0:
    case 1:
        s->soundId = SFX_a2d_eff_kusa;
        break;
    case 8:
    case 9:
        s->soundId = SFX_a2d_eff_mizu;
        break;
    case 11:
        s->soundId = CourseFactory_GetGroundSound(dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance));
        break;
    default:
        s->soundId = SFX_a2d_eff_etc;
        break;
    }
}

