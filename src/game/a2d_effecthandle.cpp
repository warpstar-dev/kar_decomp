/* EffectHandle: copy ctor, clear / kill / set / stop, position / rotation / scale and the active test. The C-named
 * functions are extern "C". */
#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/a2d_effect.h"
#include "sysdolphin/baselib/particle.h"
#include "game/a2d_sound.h"
#include "game/a2d_gameeffect.h"

extern "C" {
void lbVector_EulerAnglesFromONB(Quaternion*, Vec3*, Vec3*, Vec3*);
extern HSD_Generator* activeGenerator;  /* the live generators */
}

/* the RTTI of Singleton<GameEffect> / GameEffect that EffectHandle_Set's __dynamic_cast of the GameEffect instance reads:
 * type names and base list open the file's .data, the two records its .sdata */

inline GameEffect* GetGameEffect() { return dynamic_cast<GameEffect*>(Singleton<GameEffect>::instance); }

/* EffectHandle::EffectHandle(const EffectHandle&) (include/game/a2d_effect.h), a real C++ copy ctor. */

EffectHandle::EffectHandle(const EffectHandle& o)
{
    EffectHandle_Clear(this);
    if (o.id != 0x7531) {
        if (o.id == -1) {
            EffectHandle_Set(this, -1, 0, (void*)0, (Vec3*)0, (Quaternion*)0);
        } else {
            switch (o.mode) {
            case 0: EffectHandle_Set(this, o.id, 0, (void*)0, (Vec3*)0, (Quaternion*)0); break;
            case 1: EffectHandle_Set(this, o.id, 1, (void*)o.attach, (Vec3*)0, (Quaternion*)0); break;
            case 2: { Vec3 t = o.pos; EffectHandle_Set(this, o.id, 3, (void*)0, &t, (Quaternion*)0); } break;
            case 3: EffectHandle_Set(this, o.id, 2, (void*)0, o.posp, (Quaternion*)0); break;
            default: EffectHandle_Set(this, -1, 0, (void*)0, (Vec3*)0, (Quaternion*)0); break;
            }
        }
    }
}

extern "C" void EffectHandle_Clear(EffectHandle* p)
{
    p->id = 0x7531;
    p->mode = 0;
    p->frame = 0;
    p->hook = 0;
    p->hook_arg = 0;
    p->gen = 0;
    p->var_autoStop = 0;
    p->var_posSet = 0;
    p->gen_id = 0;
    p->attach = 0;
    p->posp = 0;
    p->rotp = 0;
    p->velp = 0;
}

extern "C" void EffectHandle_Kill(EffectHandle* handle, u8 keep)
{
    if (handle->gen != NULL) {
        if (handle->gen->jobj != 0) {
            keep = 1;
        }
        if (keep) {
            psKillFamily(handle->gen_id, 0);
        } else {
            psKillGeneratorByID(handle->gen_id);
        }
    }
}

#ifdef PERMUTER
#define __declspec(x)
#endif

#define ASSERT2(line, cond, file, str) \
    ((cond) ? ((void)0) : __assert((char*)file, line, (char*)&str))

static inline void SetParticleKeep(EffectHandle* handle, u8 arg1) {
    HSD_Generator* particle = handle->gen;
    u8 keep = arg1;

    if (particle != NULL) {
        if (particle->jobj != 0) {
            keep = 1;
        }
        if (keep != 0) {
            psKillFamily(handle->gen_id, 0);
            return;
        }
        psKillGeneratorByID(handle->gen_id);
    }
}

extern "C" s32 EffectHandle_Set(EffectHandle* handle, s32 id, s32 mode, void* jobj, Vec3* pos, Quaternion* rot) {
    handle->id = 0x7531;
    handle->mode = 0;
    handle->frame = 0;
    handle->hook = 0;
    handle->hook_arg = 0;
    handle->gen = 0;
    handle->var_autoStop = 0;
    handle->var_posSet = 0;
    handle->gen_id = 0;
    handle->attach = 0;
    handle->posp = 0;
    handle->rotp = 0;
    handle->velp = 0;
    if (id == -1) {
        handle->id = -1;
        return 1;
    }
    if (mode == 1) {
        u8 ok;

        ASSERT2(0x9F, jobj != 0, "a2d_effecthandle.cpp", "jobj");
        handle->gen = psCreateGeneratorOnJObj(
            0,
            (u16)GameEffect_GetBank(GetGameEffect(),
                             id),
            id, jobj);
        if (handle->gen != NULL) {
            handle->mode = 1;
            handle->id = id;
            handle->attach = (s32)jobj;
            handle->gen_id = handle->gen->idnum;
            if (handle->gen->appsrt != NULL) {
                handle->gen->appsrt->gp = handle->gen;
            }
            handle->gen->callback = (void (*)(HSD_Generator*))&GameEffect_OnGenKill;
            ok = 1;
        } else {
            ok = 0;
        }
        if (ok != 0) {
            return 1;
        }
        goto ret0;
    }
    handle->gen = psCreateGenerator(
        0,
        (u16)GameEffect_GetBank(GetGameEffect(),
                         id),
        id);
    if (handle->gen != NULL) {
        if (pos != NULL || rot != NULL) {
            if (handle->gen->appsrt == NULL && psAddGeneratorAppSRT_begin(handle->gen, 0) == NULL) {
                SetParticleKeep(handle, 1);
                handle->gen = 0;
                return 0;
            }
            handle->id = id;
            handle->mode = mode;
            handle->gen_id = handle->gen->idnum;
            if (pos != NULL) {
                handle->gen->appsrt->translate = *pos;
            }
            if (rot != NULL) {
                *(Quaternion*)&handle->gen->appsrt->rot = *rot;  /* rot and the word after it, as a Quaternion */
            }
            switch (handle->mode) {
            case 3:
                handle->pos.x = pos->x;
                handle->pos.y = pos->y;
                handle->pos.z = pos->z;
                handle->var_posSet = 1;
                break;
            case 2:
                handle->posp = pos;
                handle->rotp = rot;
                break;
            default:
                ASSERT2(0x104, 0, "a2d_effecthandle.cpp", "0");
                break;
            }
            handle->gen->appsrt->gp = handle->gen;
            handle->gen->callback = (void (*)(HSD_Generator*))&GameEffect_OnGenKill;
            return 1;
        }
        handle->mode = 0;
        return 1;
    }
ret0:
    return 0;
}

static inline void stop(EffectHandle* s, u8 f)
{
    if (s->gen != NULL) {
        if (s->gen->jobj != 0) {
            f = 1;
        }
        if (f) {
            psKillFamily(s->gen_id, 0);
        } else {
            psKillGeneratorByID(s->gen_id);
        }
    }
}

extern "C" void EffectHandle_Stop(EffectHandle* handle, u8 keep)
{
    stop(handle, keep);
    handle->id = 0x7531;
    handle->mode = 0;
    handle->frame = 0;
    handle->hook = 0;
    handle->hook_arg = 0;
    handle->gen = 0;
    handle->var_autoStop = 0;
    handle->var_posSet = 0;
    handle->gen_id = 0;
    handle->attach = 0;
    handle->posp = 0;
    handle->rotp = 0;
    handle->velp = 0;
}

extern "C" BOOL EffectHandle_SetOffset(EffectHandle* handle, Vec3* pos)
{
    if (handle->mode == 2) {
        handle->pos.x = pos->x;
        handle->pos.y = pos->y;
        handle->pos.z = pos->z;
        handle->var_posSet = 1;
        return TRUE;
    }
    return FALSE;
}

extern "C" s32 EffectHandle_SetRotation(EffectHandle* s, const Quaternion* rot)
{
    HSD_psAppSRT* o;
    o = s->gen->appsrt;
    if (o != NULL) {
        o->rot.x = rot->x; o->rot.y = rot->y; o->rot.z = rot->z; o->rot.w = rot->w;
    } else if (psAddGeneratorAppSRT_begin(s->gen, 0) != NULL) {
        o = s->gen->appsrt; o->rot.x = rot->x; o->rot.y = rot->y; o->rot.z = rot->z; o->rot.w = rot->w;
    } else {
        return 0;
    }
    return 1;
}

extern "C" s32 EffectHandle_SetOrientation(EffectHandle* s, Vec3* back, Vec3* left, Vec3* up)
{
    Quaternion q;
    HSD_psAppSRT* o;
    lbVector_EulerAnglesFromONB(&q, back, left, up);
    o = s->gen->appsrt;
    if (o != NULL) {
        o->rot.x = q.x; o->rot.y = q.y; o->rot.z = q.z; o->rot.w = q.w;
    } else if (psAddGeneratorAppSRT_begin(s->gen, 0) != NULL) {
        o = s->gen->appsrt; o->rot.x = q.x; o->rot.y = q.y; o->rot.z = q.z; o->rot.w = q.w;
    } else {
        return 0;
    }
    return 1;
}

extern "C" s32 EffectHandle_SetScale(EffectHandle* s, Vec3* scale)
{
    HSD_psAppSRT* o = s->gen->appsrt;
    if (o != NULL) {
        o->scale.x = scale->x; o->scale.y = scale->y; o->scale.z = scale->z;
    } else if (psAddGeneratorAppSRT_begin(s->gen, 0) != NULL) {
        o = s->gen->appsrt; o->scale.x = scale->x; o->scale.y = scale->y; o->scale.z = scale->z;
    } else {
        return 0;
    }
    return 1;
}

extern "C" void EffectHandle_SetVelPtr(EffectHandle* p, Vec3* vel) {
    p->velp = vel;
}

static inline bool find(HSD_Generator* n, u16 k)
{
    for (; n != NULL; n = n->next) {
        if (n->idnum == k) {
            return true;
        }
    }
    return false;
}

extern "C" bool EffectHandle_IsActive(EffectHandle* handle)
{
    return find(activeGenerator, handle->gen_id);
}
