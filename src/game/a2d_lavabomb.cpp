/* the lava bombs of BG4000 (game/a2d_lavabomb.h) */
#include "types.h"
#include "game/kar_vec.h"
#include "msl/string.h"
#include "game/colldobjdesc.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_effect.h"
#include "game/a2d_bginfo.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/fl_jobj.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/a2d_math.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_gamelists.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"
#include "game/a2d_lavabomb.h"
#include "game/heap.h"

static const char* getName(GroundQuery* q)
{
    const char* name = q->part->ref->src[-1];
    return name != 0 ? name : "";
}

/* Update__8LavaBombFv's 1 -> 2 transition, a plain static compiled here: the original pools its 0.0f first; -inline auto
 * expands it into Update__8LavaBombFv. */
static void stopBomb(LavaBomb* b)
{
    if (b->state == 1) {
        b->state = 2;
        b->timer = FL_RandSpread(0x28, 0, 2);
        HSD_JObjReqAnimAll(b->jobj, 0.0f);
        FL_JObj_SetAllAObjRateByFlags(b->jobj, 0xFFFF, 0.0f);
    }
}

/* Update__8LavaBombFv's hit sphere, a plain static compiled here: the original pools its 3.0f before __ct__8LavaBombFP8HSD_JObjP8HSD_JObjP8HSD_JObjP8HSD_JObjPcPUsPUsll's 1.0f;
 * -inline auto expands it into Update__8LavaBombFv. */
static void setHitSphere(LavaBomb* b)
{
    Vec3& t = b->bulletjb->translate;
    Vec pos(t.x, t.y, t.z);
    b->sphereActive = 1;
    b->sphere.SetCenter(pos);
    b->sphere.SetRadius(3.0f);
}

LavaBomb::LavaBomb(HSD_JObj* jobj, HSD_JObj* bulletjb, HSD_JObj* crushjb, HSD_JObj* groundjb, char* groundName, u16* count,
                   u16* idle, s32 row, s32 index)
    : groundName(groundName), sphereActive(0), refractTimer(0)
{
    Vec3 sp;

    this->count = count;
    this->idle = idle;
    this->jobj = jobj;
    this->bulletjb = bulletjb;
    this->crushjb = crushjb;
    this->groundjb = groundjb;
    this->row = row;
    this->index = index;
    sp.z = 0.0f;
    sp.y = 0.0f;
    sp.x = 0.0f;
    switch (this->row) {
    case 0:
        switch (this->index) {
        case 0:
            sp.x = -21.7f;
            sp.y = 12.0f;
            sp.z = -5.6f;
            break;
        case 1:
            sp.x = -17.1f;
            sp.y = 13.0f;
            sp.z = -13.4f;
            break;
        case 2:
            sp.x = -8.0f;
            sp.y = 11.5f;
            sp.z = -13.3f;
            break;
        case 3:
            sp.x = -3.5f;
            sp.y = 9.0f;
            sp.z = -5.4f;
            break;
        }
        break;
    case 1:
        switch (this->index) {
        case 0:
            sp.x = 12.6f;
            sp.y = 10.0f;
            sp.z = -14.5f;
            break;
        case 1:
            sp.x = 25.4f;
            sp.y = 10.2f;
            sp.z = -13.3f;
            break;
        }
        break;
    case 2:
        sp.x = 19.2f;
        sp.y = 6.8f;
        sp.z = 12.5f;
        break;
    }
    CpuObstacleHandle_SetPos(&cpuObstacle.item, 3, &sp, 5.0f);
    CpuObstacleHandle_Disable(&cpuObstacle.item);
    Reset();
}

void LavaBomb::Reset()
{
    state = 2;
    LavaBomb_ReturnToIdle(this);
    var_hitSphereOn = 0;
}

extern "C" void LavaBomb_ReturnToIdle(LavaBomb* self) {
    if (self->state == 2) {
        self->state = 0;
        self->timer = 0;
        self->frame = 0;
        (*self->idle)++;
    }
}

void LavaBomb::Update()
{
    switch (state) {
    case 0:
        break;
    case 1:
        if (FL_JObj_IsAllAObjFinished(jobj) || FL_JObj_IsAnyAObjRewinded(jobj)) {
            stopBomb(this);
            var_hitSphereOn = 0;
        } else if (timer != 0) {
            timer--;
        } else {
            var_hitSphereOn = 0;
        }
        if (frame == 2) {
            void* j = bulletjb;
            EffectHandle_Kill(&bulletEffect, 0);
            EffectHandle_Set(&bulletEffect, 0x28B3, 1, j, 0, 0);
        }
        if (frame == 0x78) {
            void* j = crushjb;
            EffectHandle_Kill(&crushEffect, 0);
            EffectHandle_Set(&crushEffect, 0x28B6, 1, j, 0, 0);
        }
        if (frame >= 0x78 && EffectHandle_IsActive(&bulletEffect)) {
            EffectHandle_Stop(&bulletEffect, 1);
        }
        frame++;
        if (refractTimer != 0) {
            refractTimer--;
            if (refractTimer == 0 || refractTimer > 0x21C) {
                CpuObstacleHandle_Disable(&cpuObstacle.item);
            } else {
                CpuObstacleHandle_Enable(&cpuObstacle.item);
            }
        }
        break;
    case 2:
        if (timer != 0) {
            timer--;
        } else if (state == 2) {
            state = 0;
            timer = 0;
            frame = 0;
            (*idle)++;
        }
        break;
    }
    if (var_hitSphereOn != 0) {
        setHitSphere(this);
        return;
    }
    sphereActive = 0;
}

void LavaBomb::Draw()
{
}

void LavaBombContainer::Update()
{
    kar::for_each(bombs.data, bombs.data + bombs.size, kar::mem_fun(&LavaBomb::Update));
}

void LavaBombContainer::Draw()
{
    kar::for_each(bombs.data, bombs.data + bombs.size, kar::mem_fun(&LavaBomb::Draw));
}

void LavaBombContainer::Reset()
{
    idle = 0;
    kar::for_each(bombs.data, bombs.data + bombs.size, kar::mem_fun(&LavaBomb::Reset));
}

static inline LavaBomb* getBomb(const LavaBombContainer* self, u32 i)
{
    return self->bombs.data[i];
}

void LavaBombContainer::LaunchBig(u16 n, s32 type)
{
    LavaBomb* b;
    s32 cnt = n;
    u32 i;
    s32 max = rowCount[type];
    if (cnt > max) {
        cnt = max;
    }
    FL_RandPickIndices(cnt, max, sel);
    for (i = 0; i < bombs.size; i++) {
        b = bombs.data[i];
        if (type == b->row) {
            s32 j;
            for (j = 0; j < cnt; j++) {
                if (sel[j] == getBomb(this, i)->index) {
                    s32 state = b->state;
                    if (state == 0 || state == 2) {
                        if (state == 0) {
                            *b->idle -= 1;
                        }
                        b->state = 1;
                        HSD_JObjReqAnimAll(b->jobj, 0.0f);
                        FL_JObj_SetAllAObjRateByFlags(b->jobj, 0xFFFF, 1.0f);
                        b->timer = FL_RandSpread(0x78, 0, 2);
                        b->frame = 0;
                        b->refractTimer = 0x294;
                    }
                    break;
                }
            }
        }
    }
}

/* LavaBombContainer::OnGroundHit's burn hit, a plain static compiled here: the original pools its 0.1f / 3600.0f /
 * 1000.0f and the u32 -> f32 magic before LavaBombContainer::LaunchRandom's literals; -inline auto expands it into
 * LavaBombContainer::OnGroundHit. */
static void burnHit(KirbyHandle* snd, F32Value& vol)
{
    if (snd->GetGroundDist() < 0.1f && snd->IsPushing()) {
        f32 one = 1.0f;
        f32 cnt = (f32)(u32)BG4000_GetInfo()->flameHitRiseSpeed;
        f32 r = UnitPow<-1>(3600.0f) * (UnitPow<1>(1000.0f) * UnitPow<0>(one));
        vol.v = cnt * (one * r);
        snd->StartBurn((u32)(BG4000_GetInfo()->flameHitStun), vol, (u32)(BG4000_GetInfo()->flameHitInvincible));
    }
}

void LavaBombContainer::LaunchRandom(f32 f, s32 type)
{
    s32 max;
    LavaBomb* b;
    s32 off;
    u16* cp;
    u32 i;
    cp = &rowCount[type];
    for (i = 0, off = 0; i < bombs.size; off += 4, i++) {
        max = *cp;
        b = *(LavaBomb**)((u8*)bombs.data + off);
        if (type == b->row) {
            f32 inv = 1.0f / (f32)max;
            if ((inv > f && *b->idle == *b->count && 60.0f * HSD_Randf() < f / inv) ||
                (inv <= f && HSD_Randi(*b->idle) == 0 && inv * (f32)(*b->count - *b->idle) < f)) {
                s32 state = b->state;
                if (state == 0 || state == 2) {
                    if (state == 0) {
                        *b->idle -= 1;
                    }
                    b->state = 1;
                    HSD_JObjReqAnimAll(b->jobj, 0.0f);
                    FL_JObj_SetAllAObjRateByFlags(b->jobj, 0xFFFF, 1.0f);
                    b->timer = FL_RandSpread(0x78, 0, 2);
                    b->frame = 0;
                    b->refractTimer = 0x294;
                }
            }
        }
    }
}
/* the joints' names: the last two letters go up with the row and the number in it */
static char var_jointTemplate[] = "*YOGANDAN_AA";
static char var_jointName[] = "------------";

LavaBombContainer::LavaBombContainer(u8 make, FL_JObj* arc)
{
    s32 i;
    HSD_JObj* jobj;
    s32 n;
    char* groundName;
    HSD_JObj* bulletjb;
    HSD_JObj* crushjb;
    HSD_JObj* groundjb;
    u32 len;
    char* p;

    idle = 0;
    count = 0;
    for (i = 0; i < 3; i++) {
        rowCount[i] = 0;
        n = 0;
        while (len = strlen(var_jointTemplate), strcpy(var_jointName, var_jointTemplate),
               p = var_jointName, p += len, p[-2] += (s8)i, p[-1] += (s8)n,
               (jobj = FL_JObj_FindJoint(arc, var_jointName)) != 0) {
            if (count > 0x10) {
                break;
            }
            n++;
            if (jobj != 0) {
                groundName = FL_JObj_FindDObjNameUnder(arc, jobj, "GROUND_YOGANDAN*");
                bulletjb = FL_JObj_FindJointUnder(arc, jobj, "*PTCL_YOGANDAN_DA*");
                if (bulletjb == 0) {
                    __assert("a2d_lavabomb.cpp", 0x1aa, "bulletjb");
                }
                crushjb = FL_JObj_FindJointUnder(arc, jobj, "*PTCL_YOGANDAN_CR*");
                if (crushjb == 0) {
                    __assert("a2d_lavabomb.cpp", 0x1ae, "crushjb");
                }
                groundjb = FL_JObj_FindJointUnder(arc, jobj, "*hit*");
                if (groundjb == 0) {
                    __assert("a2d_lavabomb.cpp", 0x1b2, "groundjb");
                }
                if (groundName != 0 && bulletjb != 0 && groundjb != 0) {
                    HSD_ForeachAnim(jobj, 6, 0xFFFF, (void*)HSD_AObjSetRate, 1, 0.0);
                    HSD_ForeachAnim(jobj, 6, 0xFFFF, (void*)HSD_AObjClearFlags, 3, 0x20000000);
                    if (make) {
                        bombs.push_back(new LavaBomb(jobj, bulletjb, crushjb, groundjb, groundName, &count, &idle, i, rowCount[i]));
                    }
                    count++;
                    rowCount[i]++;
                }
            }
        }
    }
}

void LavaBombContainer::OnGroundHit(GroundQuery* q)
{
    KirbyHandle* snd;
    LavaBomb* b;
    s32 off;
    u32 i;
    const char* name;

    for (i = 0, off = 0; i < bombs.size; off += 4, i++) {
        snd = q->kirby;
        b = *(LavaBomb**)((u8*)bombs.data + off);
        if (snd != 0) {
            name = getName(q);
            if (strcmp(b->groundName, name) == 0) {
                F32Value vol;
                burnHit(snd, vol);
            }
        }
    }
}
