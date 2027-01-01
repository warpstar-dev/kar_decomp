#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "dolphin/mtx.h"
#include "game/a2d_effect.h"
#include "game/a2d_kirby.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/a2d_effectrun.h"
#include "game/a2d_base.h"
#include "game/a2d_courseperform.h"

/* a2d_effectrun.cpp's SpraySubMgr functions, as this C++ caller sees them (SpraySubMgr_TakeUnit returns a byte: clrlwi.) */

static inline void spray(EffectOptionRun* m, Vec3* vel, f32 mag, s32 kind, Vec3* pos, HSD_JObj* jobj2, u8 flag)
{
    SpraySubMgr_Accumulate(&m->spray, flag, mag);
    while (SpraySubMgr_TakeUnit(&m->spray) != 0) {
        SpraySubMgr_Fire(&m->spray, kind, vel, pos, jobj2, flag, 1.94f);
    }
}

/* the EffectOptionRun's per-frame hook (EffectOptionRun_Enable: updateHandle.hook, hook_arg the run) */
extern "C" void EffectOptionRun_Update(EffectHandle* h)
{
    EffectOptionRun* m = (EffectOptionRun*)h->hook_arg;
    EffectOptionRun_UpdateKind(m);
    if (m->kind != 0x7531 && m->kind != 0x2A30) {
        f32 mag = PSVECMag(&m->kirby->GetVel());
        if (m->kirby->GetGroundDist() < 1.0f) {
            Vec3 vel;
            HSD_JObjSetupMatrix(m->joint);
            {
                f32 x;
                f32 y;
                f32 z;
                x = m->joint->mtx[0][3];
                z = m->joint->mtx[2][3];
                y = m->joint->mtx[1][3];
                vel.x = x;
                vel.y = y;
                vel.z = z;
            }
            spray(m, &vel, mag, m->kind, (Vec3*)&m->kirby->GetDir(), m->joint, m->kirby->IsPushing());
        }
    }
}

void EffectOptionRun_Reset(EffectOptionRun* p)
{
    p->kind = 0x7531;
    p->spray.last = -1;
    p->spray.cur = 0;
    p->spray.rate = 1.0f;
    p->spray.scale = 1.0f;
    p->spray.accum = 0.0f;
}

void EffectOptionRun_Enable(EffectOptionRun* s)
{
    if (s->updateHandle.id == 0x7531) {
        EffectHandle_Kill(&s->updateHandle, 0);
        EffectHandle_Set(&s->updateHandle, -1, 0, 0, 0, 0);
    }
    s->updateHandle.hook = EffectOptionRun_Update;
    s->updateHandle.hook_arg = s;
}

/* picks the trail's effect kind from the Kirby's slot 36 (EffectRun_UpdateKind's switch for EffectRun) */
void EffectOptionRun_UpdateKind(EffectOptionRun* s)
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
