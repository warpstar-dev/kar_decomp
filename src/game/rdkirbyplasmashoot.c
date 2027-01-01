#include "types.h"
#include "game/rider.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"
#include "game/rdsignal.h"

s32 rdKirbyPlasmaShoot_CheckEnter(RdWork* p) {
    if ((p->trigger & 0x100) && p->state != 0x60 && p->ability.plasma.firing == 0) {
        if (0.0f == p->ability.plasma.level) {
            p->ability.plasma.shot_kind = 5;
            p->ability.plasma.shot_offset = p->attr.kirby->plasma_shot1_offset;
        } else if (1.0f == p->ability.plasma.level) {
            p->ability.plasma.shot_kind = 6;
            p->ability.plasma.shot_offset = p->attr.kirby->plasma_shot2_offset;
        } else if (2.0f == p->ability.plasma.level) {
            p->ability.plasma.shot_kind = 7;
            p->ability.plasma.shot_offset = p->attr.kirby->plasma_shot3_offset;
        } else if (3.0f == p->ability.plasma.level) {
            p->ability.plasma.shot_kind = 9;
            p->ability.plasma.shot_offset = p->attr.kirby->plasma_shot4_offset;
        } else {
            p->ability.plasma.shot_kind = 10;
            p->ability.plasma.shot_offset = p->attr.kirby->plasma_shot5_offset;
        }
        Rider_StartMash(p, 0, 0, 4.0f);
        p->ability.plasma.firing = 1;
        p->show_keylever = 0;
        if (p->ability.plasma.shot_kind == 6) {
            p->ability.plasma.shots_left = p->attr.kirby->plasma_shot2_shots;
            p->ability.plasma.fire_timer = p->attr.kirby->plasma_shot2_fire_frames;
        } else if (p->ability.plasma.shot_kind == 5) {
            p->ability.plasma.shots_left = p->attr.kirby->plasma_shot1_shots;
            p->ability.plasma.fire_timer = p->attr.kirby->plasma_shot1_fire_frames;
        } else {
            p->ability.plasma.shots_left = 1;
            p->ability.plasma.fire_timer = 1;
        }
        p->ability.plasma.shot_side = 0;
        p->ability.plasma.level = 0;
        Rider_ResetColAnim(p, 0x25);
        rdKirbyPlasmaShoot_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyPlasmaShoot_Enter(RdWork* p) {
    s32 anim;
    f32 speed;
    if (p->ability.plasma.shot_kind == 10) {
        speed = 1.0f;
        anim = RDKIRBYMOTION_PLASMASHOOT2;
    } else if (p->ability.plasma.shot_kind == 7 || p->ability.plasma.shot_kind == 9) {
        speed = 1.0f;
        anim = RDKIRBYMOTION_PLASMASHOOT1;
    } else {
        anim = RDKIRBYMOTION_PLASMASHOOT;
        speed = Rider_GetMotionFrames(p, anim);
        if (p->ability.plasma.shot_kind == 6) {
            speed = speed / (f32)p->attr.kirby->plasma_shot2_anim_frames;
        } else {
            speed = speed / (f32)p->attr.kirby->plasma_shot1_anim_frames;
        }
    }
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, 0x60, anim, 0x20, 0.0f, speed, 0.0f);
    p->trigger_cb = rdKirbyPlasma_Shoot;
}

void rdKirbyPlasmaShoot_Anim(RdWork* p) {
    s32 anim;
    f32 speed;
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (p->ability.plasma.shots_left == 0) {
            if (rdKirbyPlasmaChargeStart_CheckEnter(p) == 0) {
                rdKirby_EnterDefaultState(p);
            }
        } else {
            if (p->ability.plasma.shot_kind == 10) {
                speed = 1.0f;
                anim = RDKIRBYMOTION_PLASMASHOOT2;
            } else if (p->ability.plasma.shot_kind == 7 || p->ability.plasma.shot_kind == 9) {
                speed = 1.0f;
                anim = RDKIRBYMOTION_PLASMASHOOT1;
            } else {
                f32 len;
                anim = RDKIRBYMOTION_PLASMASHOOT;
                len = Rider_GetMotionFrames(p, RDKIRBYMOTION_PLASMASHOOT);
                if (p->ability.plasma.shot_kind == 6) {
                    speed = len / p->attr.kirby->plasma_shot2_anim_frames;
                } else {
                    speed = len / p->attr.kirby->plasma_shot1_anim_frames;
                }
            }
            Rider_ResetScriptSignals(p);
            Rider_ActionStateChange(p, 0x60, anim, 0x20, 0.0f, speed, 0.0f);
            p->trigger_cb = rdKirbyPlasma_Shoot;
        }
    }
}

void rdKirbyPlasmaShoot_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyGetOff_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyPlasmaShoot_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyPlasmaShoot_Coll(RdWork* p) {
    rdKirbyPlasmaCharge_Coll(p);
}

void rdKirbyPlasmaShoot_PostColl(RdWork* p) {
    rdKirbyPlasmaCharge_PostColl(p);
}

void rdKirbyPlasma_Shoot(RdWork* p) {
    if (rdTestClearFireSignal(p)) {
        Rider_StopAudioTrack(p);
        if (p->ability.plasma.shot_kind == 7) {
            Rider_CreatePlasmaShot3(p, 0, &p->ability.plasma.shot_offset);
            Rider_CreatePlasmaShot3(p, 1, &p->ability.plasma.shot_offset);
            Rider_CreatePlasmaShot3(p, 2, &p->ability.plasma.shot_offset);
        } else {
            Rider_CreatePlasmaShot(p, p->ability.plasma.shot_kind, &p->ability.plasma.shot_offset);
        }
        if (p->ability.plasma.shots_left != 0) {
            (p->ability.plasma.shots_left)--;
            if (p->ability.plasma.shots_left == 0) {
                if (p->ability.plasma.shot_kind == 5) {
                    p->kv.kirby.copy_timer -= p->attr.kirby->plasma_shot1_cost;
                } else if (p->ability.plasma.shot_kind == 6) {
                    p->kv.kirby.copy_timer -= p->attr.kirby->plasma_shot2_cost;
                } else if (p->ability.plasma.shot_kind == 7) {
                    p->kv.kirby.copy_timer -= p->attr.kirby->plasma_shot3_cost;
                } else if (p->ability.plasma.shot_kind == 9) {
                    p->kv.kirby.copy_timer -= p->attr.kirby->plasma_shot4_cost;
                } else if (p->ability.plasma.shot_kind == 10) {
                    p->kv.kirby.copy_timer -= p->attr.kirby->plasma_shot5_cost;
                }
            }
        }
    }
}

void rdKirbyPlasmaShoot_Cam(RdWork* p) {
    rdKirbyPlasmaCharge_Cam(p);
}
