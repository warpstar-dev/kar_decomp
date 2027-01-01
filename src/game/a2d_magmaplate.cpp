/* The magma plates of the volcano course: MagmaPlate (one vent) and MagmaPlateContainer (BG4000::magmaPlates). */
#include "types.h"
#include "game/a2d_vec3.h"
#include "msl/ansi_files.h"
#include "msl/stdio.h"
#include "msl/stdlib.h"
#include "msl/string.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/random.h"
#include "game/heap.h"
#include "game/sfxid.h"
#include "game/kar_cpp.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_unit.h"
#include "game/a2d_gamelists.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"
#include "game/a2d_effector_inl.h"
#include "game/a2d_cpuobstaclehandle.h"
#include "game/fl_jobj.h"

static inline f32 fw(f32 x) { F32Value r; r.v = x; F32Value c = r; return c.v; }

/* the unit conversion 1000 / 3600 (km/h -> m/s) as the UnitPow* chain */
static inline f32 perSecond(f32 v)
{
    return v * unitKmPerHour();
}

void MagmaPlate::UpdateSteam()
{
    if (active) {
        HSD_JObj* j = jobj;
        Vec pos(j->translate.x, j->translate.y, j->translate.z);
        Vec dir(j->mtx[0][1], j->mtx[1][1], j->mtx[2][1]);
        switch (kind) {
        case 0: {
            f32 len, speed;
            if (dir.y > 0.5f) {
                speed = BG4000_GetInfo()->steamPowerV;
                len = BG4000_GetInfo()->steamHitHeightV;
            } else {
                speed = BG4000_GetInfo()->steamPowerH;
                len = BG4000_GetInfo()->steamHitHeightH;
            }
            Vec t(dir);
            PSVECScale(&t, &t, 0.5f);
            Vec u(t);
            PSVECSubtract(&pos, &u, &pos);
            PSVECScale(&dir, &dir, len);
            dir += pos;
            f32 h = BG4000_GetInfo()->steamHitRadius;
            burn.armed = 0;
            blow.armed = 1;
            blow.SetEnds(pos, dir);
            blow.SetRadii(h, 1.25f * h);
            blow.startSpeed.v = fw(perSecond(speed));
            blow.endSpeed.v = perSecond(GetZero());
            if (center != NULL) {
                HSD_JObj* c = center;
                HSD_JObjSetupMatrix(c);
                c = center;
                Vec wp(c->mtx[0][3], c->mtx[1][3], c->mtx[2][3]);
                pos.y += 3.0f;
                shortcut.armed = 1;
                shortcut.SetCenter(pos);
                shortcut.SetRadius(3.6f);
                u16 t = (u32)BG4000_GetInfo()->shortcutSpeed;
                shortcut.target.x = wp.x;
                shortcut.target.y = wp.y;
                shortcut.target.z = wp.z;
                shortcut.speed = t;
                CpuObstacleHandle_Enable(&cpuObstacle[0].item);
                CpuObstacleHandle_SetId(&cpuObstacle[0].item, 5);
                CpuObstacleHandle_SetRadius(&cpuObstacle[0].item, 1.0f);
                CpuObstacleHandle_Disable(&cpuObstacle[1].item);
            }
            break;
        }
        case 1: {
            f32 len;
            if (dir.y > 0.5f) {
                len = BG4000_GetInfo()->flameHitHeightV;
            } else {
                len = BG4000_GetInfo()->flameHitHeightH;
            }
            Vec t(dir);
            PSVECScale(&t, &t, 0.5f);
            Vec u(t);
            PSVECSubtract(&pos, &u, &pos);
            PSVECScale(&dir, &dir, len);
            dir += pos;
            f32 r = BG4000_GetInfo()->flameHitRadius;
            blow.armed = 0;
            shortcut.armed = 0;
            burn.armed = 1;
            burn.SetEnds(pos, dir);
            burn.SetRadii(r, r);
            burn.knockSpeed.v = fw(perSecond((f32)(u32)BG4000_GetInfo()->flameHitRiseSpeed));
            burn.knockStun = (u32)BG4000_GetInfo()->flameHitStun;
            burn.recoverInvincibleTime = (u32)BG4000_GetInfo()->flameHitInvincible;
            CpuObstacleHandle_Enable(&cpuObstacle[0].item);
            CpuObstacleHandle_SetId(&cpuObstacle[0].item, 2);
            CpuObstacleHandle_SetRadius(&cpuObstacle[0].item, 3.0f);
            CpuObstacleHandle_Enable(&cpuObstacle[1].item);
            CpuObstacleHandle_SetId(&cpuObstacle[1].item, 2);
            CpuObstacleHandle_SetRadius(&cpuObstacle[1].item, 3.0f);
            CpuObstacleHandle_MoveTo(&cpuObstacle[1].item, &dir);
            break;
        }
        }
    } else {
        blow.armed = 0;
        burn.armed = 0;
        shortcut.armed = 0;
        CpuObstacleHandle_Disable(&cpuObstacle[0].item);
        CpuObstacleHandle_Disable(&cpuObstacle[1].item);
    }
}

inline EffectorBurn::EffectorBurn()
{
    knockSpeed.v = perSecond(80.0f);
    knockStun = 0x5a; recoverInvincibleTime = 0x3c; owner = 0xffff;
    hit.b[0] = 0; hit.b[1] = 0; hit.b[2] = 0; hit.b[3] = 0;
}

MagmaPlate::MagmaPlate(HSD_JObj* jobj, HSD_JObj* center, s32 arg, u16* count, u16* total)
    : x4(arg)
{
    this->count = count;
    this->total = total;
    this->jobj = jobj;
    this->center = center;
    Reset();
}

void MagmaPlate::Reset()
{
    Vec3 v;

    phase = 0;
    kind = 2;
    lastKind = 2;
    StartWait();
    rate = 0.07f;
    EffectHandle_Stop(&effect, 0);
    active = 0;
    timer = 0;
    flares = 0;
    soundTimer = 0;
    CpuObstacleHandle_SetJObj(&cpuObstacle[0].item, 0, jobj, 0.0f);
    CpuObstacleHandle_Disable(&cpuObstacle[0].item);
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    CpuObstacleHandle_SetPos(&cpuObstacle[1].item, 0, &v, 0.0f);
    CpuObstacleHandle_Disable(&cpuObstacle[1].item);
}

void MagmaPlate::SetRate(f32 x)
{
    rate = x;
}

/* back to idle from the state after an eruption (or idle itself): a new cooldown, one more idle plate */
void MagmaPlate::StartWait()
{
    if (phase == 0 || phase == 3) {
        phase = 0;
        timer = FL_RandSpread(0x78, 0x5a, 2);
        (*total)++;
    }
}

static inline void playSfx(struct EffectHandle* h, s32 id, void* owner)
{
    EffectHandle_Kill(h, 0);
    EffectHandle_Set(h, id, 1, owner, 0, 0);
}

/* start an eruption (inlined into Update__10MagmaPlateFv too) */
inline void MagmaPlate::eruptBody()
{
    f32 t;
    f32 r;
    f32* a;
    f32* b;
    f32 d;

    phase = 2;
    if (kind == 2) {
        r = BG4000_GetInfo()->steamVsFlameRate / 100.0f;
        switch (lastKind) {
        case 0:
            if (BG4000_GetInfo()->steamVsFlameRate < 100.0f) {
                t = r - 0.2f;
            } else {
                t = 1.0f;
            }
            break;
        case 1:
            if (BG4000_GetInfo()->steamVsFlameRate > (t = 0.0f)) {
                t = 0.2f + r;
            } else {
                t = t;
            }
            break;
        case 2:
            t = r;
            break;
        }
        kind = HSD_Randf() > t ? 1 : 0;
    }
    if (kind == 1) {
        playSfx(&effect, 0x28A0, jobj);
    } else {
        playSfx(&effect, 0x28A6, jobj);
    }
    if (kind == 1) {
        a = &BG4000_GetInfo()->flameMaxTime;
        b = &BG4000_GetInfo()->flameMinTime;
    } else {
        a = &BG4000_GetInfo()->steamMaxTime;
        b = &BG4000_GetInfo()->steamMinTime;
    }
    d = 0.5f * (*a - *b);
    timer = FL_RandSpread(d + *b, d, 4);
    if (phase == 0) {
        (*total)--;
    }
    active = 1;
    soundTimer = HSD_Randi(3) + 4;
}

void MagmaPlate::Erupt()
{
    if (phase == 0 || phase == 1 || phase == 3) {
        eruptBody();
    }
}

/* one more flare, the first from idle (inlined into Update twice) */
inline void MagmaPlate::flare()
{
    f32 t;
    f32 r;

    if (phase == 0) {
        phase = 1;
        flares = FL_RandSpread(3, 1, 2);
        r = BG4000_GetInfo()->steamVsFlameRate / 100.0f;
        switch (lastKind) {
        case 0:
            if (BG4000_GetInfo()->steamVsFlameRate < 100.0f) {
                t = r - 0.2f;
            } else {
                t = 1.0f;
            }
            break;
        case 1:
            if (BG4000_GetInfo()->steamVsFlameRate > (t = 0.0f)) {
                t = 0.2f + r;
            } else {
                t = t;
            }
            break;
        case 2:
            t = r;
            break;
        }
        kind = HSD_Randf() > t ? 1 : 0;
        (*total)--;
    } else if (phase == 1) {
        EffectHandle_Stop(&effect, 0);
    } else {
        return;
    }
    if (kind == 1) {
        playSfx(&effect, 0x28A3, jobj);
    } else {
        playSfx(&effect, 0x28A9, jobj);
    }
    switch (kind) {
    case 0:
        SoundHandle_Play(&sound, SFX_a2d_map_etc_blow_steam_s, &jobj->translate);
        break;
    case 1:
        SoundHandle_Play(&sound, SFX_a2d_map_etc_blow_fire_s, &jobj->translate);
        break;
    }
    timer = FL_RandSpread(0x37, 5, 2);
    if (flares != 0) {
        flares--;
    }
}

void MagmaPlate::Update()
{
    s32 state;
    f32 inv;
    f32 lvl;

    state = phase;
    switch (state) {
    case 0:
        lvl = 0.01f * (rate * BG4000_GetInfo()->ventRateCoef);
        if (lvl >= 1.0f) {
            if (phase == 0 || phase == 1 || phase == 3) {
                eruptBody();
            }
        } else if (timer != 0) {
            timer--;
        } else {
            inv = 1.0f / (f32)*count;
            if ((inv > lvl && *total == *count && 60.0f * HSD_Randf() < lvl / inv) ||
                (inv <= lvl && HSD_Randi(*total) == 0 && inv * (f32)(*count - *total) < lvl)) {
                flare();
            }
        }
        break;
    case 1:
        if (timer != 0) {
            timer--;
        } else if (flares != 0) {
            flare();
        } else if (state == 0 || state == 1 || state == 3) {
            eruptBody();
        }
        break;
    case 2:
        if (timer != 0) {
            if (active) {
                if (soundTimer != 0) {
                    soundTimer--;
                } else {
                    soundTimer = HSD_Randi(3) + 4;
                    switch (kind) {
                    case 0:
                        SoundHandle_Play(&sound, SFX_a2d_map_etc_blow_steam_ss, &jobj->translate);
                        break;
                    case 1:
                        SoundHandle_Play(&sound, SFX_a2d_map_etc_blow_fire_ss, &jobj->translate);
                        break;
                    }
                }
            }
            switch (kind) {
            case 0:
                if (active && timer <= 15) {
                    active = 0;
                }
                break;
            case 1:
                if (active && timer <= 15) {
                    active = 0;
                }
                break;
            }
            timer--;
        } else {
            lastKind = kind;
            kind = 2;
            if (phase == 2) {
                phase = 3;
                timer = FL_RandSpread(0x28, 0, 2);
                EffectHandle_Stop(&effect, 0);
                active = 0;
            }
        }
        break;
    case 3:
        if (timer != 0) {
            timer--;
        } else {
            StartWait();
        }
        break;
    }
    UpdateSteam();
}

/* nothing to draw: the plates are part of the course model */
void MagmaPlate::Draw()
{
}

void MagmaPlateContainer::Update()
{
    kar::for_each(plates.data, plates.data + plates.size, kar::mem_fun(&MagmaPlate::Update));
}

void MagmaPlateContainer::Draw()
{
    kar::for_each(plates.data, plates.data + plates.size, kar::mem_fun(&MagmaPlate::Draw));
}

void MagmaPlateContainer::Reset()
{
    total = 0;
    kar::for_each(plates.data, plates.data + plates.size, kar::mem_fun(&MagmaPlate::Reset));
}

/* every plate at once; nothing calls it */
inline void MagmaPlateContainer::Erupt()
{
    kar::for_each(plates.data, plates.data + plates.size, kar::mem_fun(&MagmaPlate::Erupt));
}

/* BG4000 passes the eruption ratio */
void MagmaPlateContainer::SetRate(f32 rate)
{
    kar::for_each(plates.data, plates.data + plates.size, kar::bind2nd(kar::mem_fun(&MagmaPlate::SetRate), rate));
}

/* when `load`, a MagmaPlate for each of the archive's `n` numbered plate joints. Each name is its pattern with the plate number
 * added to the two digits before the last character. */
MagmaPlateContainer::MagmaPlateContainer(u8 load, FL_JObj* model, s32 n)
{
    static char pattern[] = "*HUKIDASHI00*";
    static char name[] = "-------------";
    static char exitPattern[] = "*HUKIDASHIEXIT00*";
    static char exitName[] = "-----------------";
    char* nameBuf;
    char* exitBuf;
    s32 i;
    HSD_JObj* joint;
    s32 len;
    s32 len2;
    HSD_JObj* joint2;
    HSD_JObj* center;

    total = 0;
    count = 0;
    if (!load) {
        return;
    }
    nameBuf = name;
    exitBuf = exitName;
    for (i = 0; i < n; i++) {
        len = strlen(pattern);
        strcpy(name, pattern);
        if (i >= 10) {
            nameBuf[len - 3] += (s8)((i % 100) / 10);
        }
        nameBuf[len - 2] += (s8)(i % 10);
        /* the (s32) round trip has no meaning; the original's registers need it */
        joint = FL_JObj_FindJoint(model, (char*)(s32)nameBuf);
        len = strlen(pattern);
        strcpy(name, pattern);
        if (i >= 10) {
            nameBuf[len - 3] += (s8)((i % 100) / 10);
        }
        nameBuf[len - 2] += (s8)(i % 10);
        joint2 = FL_JObj_FindJoint(model, nameBuf);
        len2 = strlen(exitPattern);
        strcpy(exitName, exitPattern);
        if (i >= 10) {
            exitBuf[len2 - 3] += (s8)((i % 100) / 10);
        }
        exitBuf[len2 - 2] += (s8)(i % 10);
        center = FL_JObj_FindJoint(model, exitBuf);
        if (joint != NULL && joint2 != NULL) {
            HSD_JObjRemoveAnimAll(joint);
            plates.push_back(new MagmaPlate(joint, center, 0, &count, &total));
            count++;
        }
    }
}

void MagmaPlateContainer::OnGroundHit()
{
}
