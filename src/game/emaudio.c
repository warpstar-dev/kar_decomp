#include "types.h"
#include "game/emwork.h"
#include "game/lbaudio.h"
#include "game/sfxid.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/cmlib.h"
#include "msl/string.h"

void Enemy_InitAudio(EmWork* p) {
    s32 i;
    for (i = 0; i < 2; i++) {
        p->sfx.slot[i] = lbaudio_AllocEnemySingleTrack();
        p->sfx.handles[i] = -1;
    }
    p->sfx.emitter = lbaudio_AllocEnemyEmitter(p->spawn_index);
}

void Enemy_UpdateAudioEmitter(EmWork* p) {
    s32 h = p->sfx.emitter;
    if (h != -1) {
        switch (p->kind) {
        case 0x4D:
            lbaudio_SetEmitterPosition(h, &p->pos, 450.0f);
            break;
        case 0x4C:
            lbaudio_SetEmitterPosition(h, &p->pos, 30.0f);
            break;
        case 0x4E:
            lbaudio_SetEmitterPosition(h, &p->pos, 100.0f);
            break;
        default:
            lbaudio_SetEmitterPosition(h, &p->pos, 1.0f);
            break;
        }
    }
}

EmWorkSfx var_emSfxSlotsInit = { { 0, 0 }, { -1, -1 }, -1 };

/* stops the enemy's sound slots (EmWork.sfx.slot) and releases its emitter */
void Enemy_FreeAudio(EmWork* p) {
    s32 i;
    if (p->sfx.emitter != -1) {
        for (i = 0; i < 2; i++) {
            if (p->sfx.slot[i] != 0) {
                lbaudio_StopTrack(p->sfx.slot[i], 4);
                lbaudio_ReleaseTrack(p->sfx.slot[i]);
            }
        }
        if (p->sfx.emitter != -1) {
            lbaudio_ReleaseEmitter(p->sfx.emitter);
        }
        p->sfx = var_emSfxSlotsInit;
    }
}

void Enemy_StopSFX(EmWork* p, s32 i) {
    if (p->sfx.emitter != -1) {
        lbaudio_StopTrack(p->sfx.slot[i], 4);
    }
}

s32 Enemy_PlaySFX(EmWork* p, SfxId id, s32 idx) {
    if (id >= 0 && p->sfx.emitter != -1 && p->sfx.slot[idx] != 0) {
        switch (Enemy_GetSFXPlayMode(&p->pos, id)) {
        case 1:
            break;
        case -1:
            break;
        case 0:
        case 2:
            return p->sfx.handles[idx] = lbaudio_StartTrack(id, p->sfx.slot[idx], p->sfx.emitter);
        }
    }
    return p->sfx.handles[idx] = -1;
}

s32 Enemy_PlaySFXWithVolume(EmWork* p, SfxId id, s32 b, s32 idx) {
    if (id >= 0 && p->sfx.emitter != -1 && p->sfx.slot[idx] != 0) {
        switch (Enemy_GetSFXPlayMode(&p->pos, id)) {
        case 1:
            break;
        case -1:
            break;
        case 0:
        case 2:
            return p->sfx.handles[idx] = lbaudio_StartTrackWithVolume(id, p->sfx.slot[idx], p->sfx.emitter, b);
        }
    }
    return p->sfx.handles[idx] = -1;
}

f32 var_emListenerMaxDist = 1455.9999f;
EmSoundListeners emSoundListeners;
EmKindSound emKindSounds[0x4F]; /* [kind] */

/* 1 when p lies closer than var_emListenerMaxDist to any registered sound listener (Enemy_SoundThink fills the table). */
static inline s32 nearListener(Vec3* p)
{
    EmSoundListeners* t = &emSoundListeners;
    s32 i;
    for (i = 0; i < t->count; i++) {
        if (PSVECDistance(&t->pos[i], p) < var_emListenerMaxDist) {
            return 1;
        }
    }
    return 0;
}

s32 Enemy_GetSFXPlayMode(Vec3* p, s32 msg)
{
    s32 r = -1;

    switch (msg) {
    case SFX_emy_futtobi1:
    case SFX_emy_futtobi2:
    case SFX_emy_futtobi3:
    case SFX_emy_bomb:
    case SFX_emy_vehicle_bomb:
    case SFX_emy_sword_atk_m:
    case SFX_emy_sword_atk_l:
    case SFX_emy_bomb_bomb:
    default:
        r = 0;
        break;
    case SFX_emy_runnoize_sword_lp:
    case SFX_emy_runnoize_waddle_lp:
    case SFX_emy_runnoize_broom_lp:
    case SFX_emy_runnoize_chilly_lp:
    case SFX_emy_runnoize_wheelie_lp:
    case SFX_emy_runnoize_syata_lp:
    case SFX_emy_ballon_crash1:
    case SFX_emy_ballon_crash2:
        break;
    case SFX_emy_fire_fire1:
    case SFX_emy_fire_fire2:
    case SFX_emy_fire_wing1:
    case SFX_emy_fire_wing2:
    case SFX_emy_plasma_elec1:
    case SFX_emy_plasma_elec2:
    case SFX_emy_plasma_tame:
    case SFX_emy_plasma_shot:
    case SFX_emy_flap_wing1:
    case SFX_emy_flap_wing2:
    case SFX_emy_broom_hokori_atk:
        if (!nearListener(p)) {
            r = 1;
        } else {
            r = 2;
        }
        break;
    }
    return r;
}

static inline void resetEnts(void) {
    int k;
    for (k = 0; k < 0x4F; k++) {
        emKindSounds[k].prev = emKindSounds[k].cur;
        emKindSounds[k].cur = 0;
        emKindSounds[k].dist = var_emListenerMaxDist;
    }
}

/* [kind]: the running noise of an enemy kind (lbaudio id), -1 = none */
s32 var_emKindNoiseIds[0x4F] = {
    -1, -1, -1, -1, -1, -1, -1, -1, 0x50004, -1, -1, 0x50003,
    -1, -1, -1, -1, -1, -1, -1, -1, 0x50005, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, 0x50004, -1, -1, 0x50003,
    -1, -1, -1, -1, -1, -1, -1, -1, 0x50005, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, 0x50004, -1, -1, 0x50003,
    -1, -1, -1, -1, -1, -1, -1, -1, 0x50005, -1, -1, -1,
    0x50002, 0x50000, 0x50001, -1, -1, -1, -1,
};

void Enemy_SoundThink(HSD_GObj* gobj) {
    int i;
    int n;
    int k;
    HSD_GObj* o;
    EmWork* d;
    int j;
    s32 v;
    s32 c;
    f32 f;
    s32* t;

    emSoundListeners.count = camGetCameraMax();
    i = 0;
    n = 0;
    for (; i < emSoundListeners.count && i < 0x20; i++) {
        if (camIsActive(i) && camGetEye(i, &emSoundListeners.pos[n])) {
            n++;
        }
    }
    emSoundListeners.count = n;
    resetEnts();
    for (o = HSD_GObjPLinkHead[12]; o != 0; o = o->next) {
        d = o->user_data;
        if (var_emKindNoiseIds[d->kind] != -1 && d->state > 10) {
            for (i = 0; i < emSoundListeners.count; i++) {
                f = PSVECDistance(&emSoundListeners.pos[i], &d->pos);
                if (f < emKindSounds[d->kind].dist) {
                    emKindSounds[d->kind].dist = f;
                    emKindSounds[d->kind].cur = o;
                }
            }
        }
    }
    for (i = 0; i < 0x4F; i++) {
        if (var_emKindNoiseIds[i] != -1) {
            o = emKindSounds[i].cur;
            if (o != 0) {
                if (emKindSounds[i].prev != 0) {
                    if (emKindSounds[i].prev != o) {
                        d = o->user_data;
                        if ((v = var_emKindNoiseIds[d->kind]) != -1 && (c = d->sfx.emitter) != -1) {
                            lbaudio_StartTrack(v, emKindSounds[d->kind].track, c);
                        }
                    }
                } else {
                    d = o->user_data;
                    if ((v = var_emKindNoiseIds[d->kind]) != -1 && (c = d->sfx.emitter) != -1) {
                        lbaudio_StartTrack(v, emKindSounds[d->kind].track, c);
                    }
                }
            } else if (emKindSounds[i].prev != 0) {
                lbaudio_StopTrack(emKindSounds[i].track, 4);
            }
        }
    }
}

void Enemy_InitSounds(struct HSD_GObj* g) {
    s32 i;
    memset(emKindSounds, 0, sizeof(emKindSounds));
    memset(&emSoundListeners, 0, sizeof(EmSoundListeners));
    for (i = 0; i < 0x4F; i++) {
        if (var_emKindNoiseIds[i] != -1) {
            emKindSounds[i].track = lbaudio_AllocEnemySingleTrack();
        }
    }
    HSD_GObj_SetupProc(g, Enemy_SoundThink, 0);
}
