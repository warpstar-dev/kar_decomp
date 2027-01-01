#include "types.h"
#include "game/vcwork.h"
#include "game/lbaudio.h"
#include "game/vcdata.h"
#include "game/machine.h"
#include "game/mnlib.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbairride.h"
#include "game/flagbits.h"
#include "game/grlib.h"
#include "dolphin/mtx.h"

void vcInitAudio(VcWork* p) {
    p->emitter = lbaudio_AllocPlayerEmitter(5);
    p->track = lbaudio_AllocMachineMultiTrack();
    p->track0 = lbaudio_AllocMachineSingleTrack();
    p->landing_track = lbaudio_AllocMachineSingleTrack();
    p->patch_track = lbaudio_AllocMachineSingleTrack();
    p->track1 = lbaudio_AllocMachineSingleTrack();
    p->radius = vcSoundCommon->radius;
    lbaudio_SetEmitterPosition(p->emitter, &p->pos, p->radius);
}

void vcFreeAudio(VcWork* p) {
    lbaudio_StopTrack(p->track, 2);
    lbaudio_ReleaseTrack(p->track);
    lbaudio_StopTrack(p->track0, 2);
    lbaudio_ReleaseTrack(p->track0);
    lbaudio_StopTrack(p->landing_track, 2);
    lbaudio_ReleaseTrack(p->landing_track);
    lbaudio_StopTrack(p->patch_track, 2);
    lbaudio_ReleaseTrack(p->patch_track);
    lbaudio_StopTrack(p->track1, 2);
    lbaudio_ReleaseTrack(p->track1);
    lbaudio_ReleaseEmitter(p->emitter);
}

void vcStopStateSFX(VcWork* p) {
    lbaudio_StopTrack(p->track1, 2);
}

void vcRestartSurfaceLoop(VcWork* p) {
    if (p->loop_fgm_instance != -1 && lbaudio_IsTrackHandlePlaying(p->loop_fgm_instance) == 0) {
        lbaudio_StopTrackHandleChain(p->loop_fgm_instance);
        p->loop_fgm_kind = p->loop_fgm_instance = -1;
        vcStartSurfaceLoop(p);
    }
}

static inline int getSurfaceLoop(VcWork* p) {
    VcSoundKind* en;
    if (p->var_no_rail_sfx == 0 && p->on_rail != 0) {
        return vcSoundCommon->rows[grGetMaterialSoundRow(grGetRailGroundType(p->mv.rail.rail_id, p->mv.rail.param))].rail_loop;
    } else {
        en = vcSoundKind[p->kind];
        en = &en[p->machine_kind];
        return en->offrail_loop;
    }
}

static inline void setLoopInstance(VcWork* p, s32 loop_fgm_instance, f32 loop_volume) {
    p->loop_fgm_instance = loop_fgm_instance;
    p->loop_volume = loop_volume;
}

static inline void changeLoop(VcWork* p, s32 id) {
    if (id != p->loop_fgm_kind) {
        if (p->loop_fgm_instance != -1) {
            lbaudio_StopTrackHandleChain(p->loop_fgm_instance);
        }
        if (id != -1) {
            p->loop_fgm_instance = vcPlaySFX(p, id, 0.0f);
        } else {
            setLoopInstance(p, -1, 0.0f);
        }
        p->loop_fgm_kind = id;
    }
}

void vcStartSurfaceLoop(VcWork* p) {
    changeLoop(p, getSurfaceLoop(p));
}

void vcUpdateSurfaceLoop(VcWork* p) {
    VcSoundKind* en;
    f32 t;
    f32 d;
    f32 v;
    if (p->engine_off) {
        if (p->loop_fgm_instance != -1) {
            lbaudio_StopTrackHandleChain(p->loop_fgm_instance);
            p->loop_fgm_instance = -1;
            p->loop_volume = 0.0f;
            p->loop_fgm_kind = -1;
        }
    } else {
        vcStartSurfaceLoop(p);
    }
    if (p->loop_fgm_instance != -1) {
        en = &vcSoundKind[p->kind][p->machine_kind];
        t = PSVECMag(&p->move_delta);
        if (t > en->speed_cap) {
            t = en->speed_cap;
        }
        d = (t * en->loop_pitch_scale + en->loop_pitch_base) - p->loop_pitch;
        if (d > en->loop_pitch_step) {
            d = en->loop_pitch_step;
        } else if (d < -en->loop_pitch_step) {
            d = -en->loop_pitch_step;
        }
        p->loop_pitch += d;
        lbaudio_SetVoicePitch(p->loop_fgm_instance, p->loop_pitch);
        v = t * en->loop_volume_scale + en->loop_volume_base;
        if (p->ground_or_air == 1) {
            v *= en->loop_volume_air;
        }
        if (p->quick_spin) {
            v *= en->loop_volume_quick_spin;
        }
        if (p->var_no_rail_sfx == 0 && p->on_rail != 0) {
            v *= en->loop_volume_rail;
        }
        v -= p->loop_volume;
        if (v > en->loop_volume_step) {
            v = en->loop_volume_step;
        } else if (v < -en->loop_volume_step) {
            v = -en->loop_volume_step;
        }
        p->loop_volume += v;
        vcSetSFXVolume(p->loop_fgm_instance, p->loop_volume);
    }
}

void vcRestartEngineLoop(VcWork* p) {
    if (p->engine_fgm_instance != -1 && lbaudio_IsTrackHandlePlaying(p->engine_fgm_instance) == 0) {
        lbaudio_StopTrackHandleChain(p->engine_fgm_instance);
        p->engine_fgm_instance = -1;
        vcStartEngineLoop(p);
    }
}

void vcStartEngineLoop(VcWork* p) {
    if (p->engine_fgm_instance == -1) {
        p->engine_fgm_instance = vcPlaySFX(p, vcSoundKind[p->kind][p->machine_kind].engine_loop, 0.0f);
    }
}

void vcUpdateEngineLoop(VcWork* p) {
    VcSoundKind* e;
    f32 v;
    f32 d;
    if (p->engine_off) {
        if (p->engine_fgm_instance != -1) {
            lbaudio_StopTrackHandleChain(p->engine_fgm_instance);
            p->engine_fgm_instance = -1;
            p->engine_volume = 0.0f;
        }
    } else {
        e = &vcSoundKind[p->kind][p->machine_kind];
        vcStartEngineLoop(p);
        v = p->engine_level * e->engine_pitch_scale;
        if (v > 1.0f) {
            v = 1.0f;
        }
        d = v * (e->engine_pitch_max - e->engine_pitch_min) + e->engine_pitch_min - p->engine_pitch;
        if (d > e->engine_pitch_step) {
            d = e->engine_pitch_step;
        } else if (d < -e->engine_pitch_step) {
            d = -e->engine_pitch_step;
        }
        p->engine_pitch += (s32)d;
        if (p->engine_pitch > 0x960) {
            p->engine_pitch = 0x960;
        }
        lbaudio_SetVoicePitch(p->engine_fgm_instance, p->engine_pitch);
        v = p->engine_level * e->engine_volume_scale + e->engine_volume_base;
        if (p->ground_or_air == 1) {
            v *= e->engine_volume_air;
        }
        if (p->quick_spin) {
            v *= e->engine_volume_quick_spin;
        }
        d = v - p->engine_volume;
        if (d > e->engine_volume_step) {
            d = e->engine_volume_step;
        } else if (d < -e->engine_volume_step) {
            d = -e->engine_volume_step;
        }
        p->engine_volume += d;
        if (p->engine_volume > 1.0f) {
            p->engine_volume = 1.0f;
        }
        vcSetSFXVolume(p->engine_fgm_instance, p->engine_volume);
    }
}

void vcPlaySpawnSound(VcWork* p) {
    s32 id;
    p->loop_fgm_instance = -1;
    p->loop_pitch = 0.0f;
    p->loop_volume = 0.0f;
    p->loop_fgm_kind = -1;
    vcStartSurfaceLoop(p);
    p->engine_pitch = 0;
    p->engine_volume = 0.0f;
    p->engine_fgm_instance = -1;
    vcStartEngineLoop(p);
    p->charge_fgm_instance = -1;
    p->charge_fgm_kind = -1;
    p->ground_rumble_fgm_instance = -1;
    p->ground_rumble_fgm_kind = -1;
    vcInitRumbleLoop(p);
    p->wind_fgm_instance = -1;
    p->wind_level = 0.0f;
    vcInitGroundLoop(p);
}

void vcUpdateAudioEmitter(VcWork* p) {
    VcSoundKind* e;
    s32 id;
    s32 n;
    f32 v;
    f32 f;
    vcUpdateSurfaceLoop(p);
    vcUpdateEngineLoop(p);
    if (p->charge_applied && p->charge_loop_on) {
        e = &vcSoundKind[p->kind][p->machine_kind];
        if (p->charge_value < e->charge_split[0]) {
            id = e->charge_loop[0];
        } else if (p->charge_value < e->charge_split[1]) {
            id = e->charge_loop[1];
        } else {
            id = e->charge_loop[2];
        }
        if (id != p->charge_fgm_kind) {
            if (p->charge_fgm_instance != -1) {
                lbaudio_StopTrackHandleChain(p->charge_fgm_instance);
            }
            p->charge_fgm_instance = vcPlaySFX(p, id, 1.0f);
            p->charge_fgm_kind = id;
        }
    } else if (p->charge_fgm_instance != -1) {
        lbaudio_StopTrackHandleChain(p->charge_fgm_instance);
        p->charge_fgm_instance = -1;
        p->charge_fgm_kind = -1;
    }
    v = 0.0f;
    if (p->rough_ratio != v) {
        f = PSVECMag(&p->move_delta);
        if (f > vcSoundCommon->speed_range) {
            v = (f - vcSoundCommon->speed_range) / (vcSoundCommon->speed_range_max - vcSoundCommon->speed_range);
            if (v > 1.0f) {
                v = 1.0f;
            }
        }
    }
    if (v) {
        id = vcSoundCommon->rows[grGetMaterialSoundRow(p->rough_material)].ground_rumble_loop;
        if (id != p->ground_rumble_fgm_kind) {
            if (p->ground_rumble_fgm_instance != -1) {
                lbaudio_StopTrackHandleChain(p->ground_rumble_fgm_instance);
            }
            if (id != -1) {
                p->ground_rumble_fgm_instance = vcPlaySFX(p, id, 0.0f);
            }
            p->ground_rumble_fgm_kind = id;
        }
        if (p->ground_rumble_fgm_instance != -1) {
            vcSetSFXVolume(p->ground_rumble_fgm_instance, v);
        }
    } else if (p->ground_rumble_fgm_instance != -1) {
        lbaudio_StopTrackHandleChain(p->ground_rumble_fgm_instance);
        p->ground_rumble_fgm_instance = -1;
        p->ground_rumble_fgm_kind = -1;
    }
    p->wind_level += vcSoundCommon->wind_level_rate * (p->trail_force - p->wind_level);
    v = 0.0f;
    if (p->wind_level != v) {
        v = p->wind_level * vcSoundCommon->wind_volume_scale;
        if (v > 1.0f) {
            v = 1.0f;
        }
        n = p->wind_level * vcSoundCommon->wind_pitch_scale * (vcSoundCommon->wind_pitch_max - vcSoundCommon->wind_pitch_min) + vcSoundCommon->wind_pitch_min;
        if (n > 0x960) {
            n = 0x960;
        }
    }
    if (v) {
        if (p->wind_fgm_instance == -1) {
            p->wind_fgm_instance = vcPlaySFX(p, vcSoundCommon->wind_loop, 0.0f);
        }
        if (p->wind_fgm_instance != -1) {
            vcSetSFXVolume(p->wind_fgm_instance, v);
            lbaudio_SetVoicePitch(p->wind_fgm_instance, n);
        }
    } else if (p->wind_fgm_instance != -1) {
        lbaudio_StopTrackHandleChain(p->wind_fgm_instance);
        p->wind_fgm_instance = -1;
    }
    vcGroundSFXThink(p);
    lbaudio_SetEmitterPosition(p->emitter, &p->pos, p->radius);
}

void vcPlaySFXOnTrack(VcWork* p, s32 b, SfxId c, f32 f) {
    lbaudio_StartTrackWithVolume(c, b, p->emitter, 255.0f * f);
}

s32 vcPlaySFX(VcWork* p, SfxId id, f32 f) {
    return lbaudio_StartTrackWithVolume(id, p->track, p->emitter, 255.0f * f);
}

void fn_vcPlaySFXUntracked(VcWork* p, s32 a, s32 c) {
    vcPlaySFXOnTrack(p, 0, a, c);
}

void fn_vcPlayStateSFX(VcWork* p, s32 a, f32 f) {
    vcPlaySFXOnTrack(p, p->track1, a, f);
}

void vcSetSFXVolume(s32 a, f32 f) {
    lbaudio_FadeVoiceVolume(a, 255.0f * f, 1);
}

s32 vcPlayGroundLandingSFX(VcWork* p, s32 a) {
    s32 id = vcSoundCommon->rows[grGetMaterialSoundRow(a)].landing;
    if (id != -1) {
        return vcPlaySFX(p, id, 1.0f);
    }
    return -1;
}

void vcSetEmitterInstance(VcWork* p, s32 v) {
    lbaudio_SetPlayerEmitterInstance(p->emitter, v);
}

s32 vcPlayImpactSFX(VcWork* p, s32 a, f32 f) {
    VcSoundCommon* c = vcSoundCommon;
    f32 t;
    if (f >= c->oneshot_threshold && p->oneshot_cooldown == 0) {
        t = (f - c->oneshot_range) / (c->oneshot_range_max - c->oneshot_range);
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
        vcPlaySFX(p, a, t * (c->oneshot_volume_max - c->oneshot_volume_min) + c->oneshot_volume_min);
        p->oneshot_cooldown = vcSoundCommon->oneshot_cooldown;
        return 1;
    }
    return 0;
}

void vcPlayBoostSFX(VcWork* p) {
    f32 f = p->charge_value;
    VcSoundKind* e = &vcSoundKind[p->kind][p->machine_kind];
    s32 id;
    if (f >= e->boost_threshold) {
        if (f >= e->boost_l_threshold) {
            id = e->boost_l;
        } else if (f >= e->boost_m_threshold) {
            id = e->boost_m;
        } else {
            id = e->boost_s;
        }
        vcPlaySFXOnTrack(p, p->track0, id, 1.0f);
    }
}

void vcInitRumbleLoop(VcWork* p) {
    p->rumble_fgm_instance = -1;
}

void vcSetRumbleLoopLevel(VcWork* p, f32 f) {
    s32 k = p->kind;
    f32 v = f * vcSoundKindParam[k].rumble_scale;
    if (v) {
        if (v > 1.0f) {
            v = 1.0f;
        }
        if (p->rumble_fgm_instance == -1) {
            p->rumble_fgm_instance = vcPlaySFX(p, vcSoundKind[k][p->machine_kind].rumble_loop, 0.0f);
        }
        if (p->rumble_fgm_instance != -1) {
            vcSetSFXVolume(p->rumble_fgm_instance, v);
        }
    } else if (p->rumble_fgm_instance != -1) {
        lbaudio_StopTrackHandleChain(p->rumble_fgm_instance);
        p->rumble_fgm_instance = -1;
    }
}

void vcUpdateRumbleLoop(VcWork* p) {
    vcSetRumbleLoopLevel(p, p->skid_level);
}

void vcInitSFXHandle(s32* p) {
    *p = -1;
}

void vcInitGroundLoop(VcWork* p) {
    p->skid_fgm_instance = -1;
}

void vcStopSFX(s32* p) {
    if (*p != -1) {
        lbaudio_StopTrackHandleChain(*p);
        *p = -1;
    }
}

static inline void updateLoopByCurve(s32* h, VcSoundCurve* s, f32 f) {
    f32 v;
    f32 w;
    s32 n;
    s32 hh = *h;
    if (hh != -1) {
        v = f * s->volume_scale;
        if (v > 1.0f) { v = 1.0f; }
        vcSetSFXVolume(hh, v);
        w = f * s->pitch_scale;
        if (w > 1.0f) { w = 1.0f; }
        { f32 lo = s->pitch_min; n = w * (s->pitch_max - lo) + lo; }
        if (n > 0x960) { n = 0x960; }
        lbaudio_SetVoicePitch(*h, n);
    }
}

void fn_vcUpdateSkidLoop(VcWork* p, s32* h, VcSoundCurve* s, void (*cb)(VcWork*)) {
    f32 f;
    if (p->ground_contact && PSVECMag(&p->move_delta) >= s->start_speed) {
        f = vcGetSpeedRatio(p);
        if (f) {
            cb(p);
            updateLoopByCurve(h, s, f);
            return;
        }
    }
    vcStopSFX(&p->skid_fgm_instance);
}

static inline void upd_24(s32* h, VcSoundCurve* s, f32 f) {
    f32 v;
    f32 w;
    s32 n;
    s32 hh = *h;
    if (hh != -1) {
        v = f * s->volume_scale;
        if (v > 1.0f) { v = 1.0f; }
        vcSetSFXVolume(hh, v);
        w = f * s->pitch_scale;
        if (w > 1.0f) { w = 1.0f; }
        n = w * (s->pitch_max - s->pitch_min) + s->pitch_min;
        if (n > 0x960) { n = 0x960; }
        lbaudio_SetVoicePitch(*h, n);
    }
}

void vcGroundSFXThink(VcWork* p) {
    VcSoundCurve* s = &vcSoundKindParam[p->kind].ground_loop;
    f32 f;
    s32 id;
    if (p->ground_contact && PSVECMag(&p->move_delta) >= s->start_speed && (f = vcGetSpeedRatio(p))) {
        if (p->skid_fgm_instance != -1 && p->prev_ground_contact && p->ground_material != p->prev_ground_material) {
            vcStopSFX(&p->skid_fgm_instance);
        }
        if (p->skid_fgm_instance == -1 && (id = vcSoundCommon->rows[grGetMaterialSoundRow(p->ground_material)].ground_loop) != -1) {
            p->skid_fgm_instance = vcPlaySFX(p, id, 1.0f);
        }
        upd_24(&p->skid_fgm_instance, s, f);
    } else {
        vcStopSFX(&p->skid_fgm_instance);
    }
}

void vcSetAudioRadius(VcWork* p, f32 radius) {
    p->radius = radius;
}
