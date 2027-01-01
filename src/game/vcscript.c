#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/random.h"
#include "game/lbcolanim.h"
#include "game/animcmd.h"
#include "game/flagbits.h"
#include "game/vcwork.h"
#include "game/hitcmd.h"
#include "game/hitcoll.h"
#include "game/machine.h"

static VcMotion* var_vcCurrentMotion;

void MachineScript_SetSignal(VcWork* p, Script* s) {
    switch (((AnimCmd*)s->cur)->arg.arg) {
    case 0:
        p->script_signals.frame_signal = 1;
        p->script_timer = s->timer;
        break;
    case 1:
        p->script_signals.b20 = 1;
        break;
    }
    s->cur = (u32*)((u8*)s->cur + 4);
}

void MachineScript_SetFireSignal(VcWork* p, Script* s) {
    p->script_signals.fire_signal = 1;
    s->cur++;
}

void MachineScript_SetHitColl(VcWork* gobj, Script* cmd)
{
    HitInit desc;
    u16 slot;
    u16 group;
    u16 joint;
    u16 hits_air;
    u16 hits_ground;

    slot = ((HitCmd*)cmd->cur)->h0.slot;
    group = ((HitCmd*)cmd->cur)->h0.group;
    desc.group = group;
    joint = ((HitCmd*)cmd->cur)->h0.joint;
    desc.damage = ((HitCmd*)cmd->cur)->h0.damage;
    hits_air = ((HitCmd*)cmd->cur)->h0.hits_air;
    desc.hits_air = hits_air;
    hits_ground = ((HitCmd*)cmd->cur)->h0.hits_ground;
    desc.hits_ground = hits_ground;
    ++cmd->cur;

    desc.scale = 0.004f * ((HitCmd*)cmd->cur)->h1.scale;
    desc.offset.x = 0.004f * ((HitCmd*)cmd->cur)->h1.x;
    ++cmd->cur;

    desc.offset.y = 0.004f * ((HitCmd*)cmd->cur)->h2.y;
    desc.offset.z = 0.004f * ((HitCmd*)cmd->cur)->h2.z;
    ++cmd->cur;

    desc.push_out = 0.004f * ((HitCmd*)cmd->cur)->h3.push_out;
    desc.weight = 0.004f * ((HitCmd*)cmd->cur)->h3.weight;
    desc.amount = 0.004f * ((HitCmd*)cmd->cur)->h3.amount;
    ++cmd->cur;

    desc.damage_scale = 24.685715f * (0.004f * ((HitCmd*)cmd->cur)->h4.damage_scale);
    desc.amount_scale = 24.685715f * (0.004f * ((HitCmd*)cmd->cur)->h4.amount_scale);
    ++cmd->cur;

    desc.attack_kind = ((HitCmd*)cmd->cur)->h5.attack_kind;
    desc.ignore_scale = ((HitCmd*)cmd->cur)->h5.ignore_scale;
    desc.var_can_clash = ((HitCmd*)cmd->cur)->h5.var_can_clash;
    desc.always_hit = ((HitCmd*)cmd->cur)->h5.always_hit;
    desc.rehit_frames = ((HitCmd*)cmd->cur)->h5.rehit_frames;
    desc.sfx_severity = ((HitCmd*)cmd->cur)->h5.sfx_severity;
    desc.sfx = ((HitCmd*)cmd->cur)->h5.sfx;
    desc.target_kinds = ((HitCmd*)cmd->cur)->h5.target_kinds;
    desc.var_hits_camera_eye = ((HitCmd*)cmd->cur)->h5.var_hits_camera_eye;
    desc.bone_capsule = ((HitCmd*)cmd->cur)->h5.bone_capsule;
    ++cmd->cur;

    desc.min_rel_speed = -1.0f;
    /* desc is the hit slot desc vcUpdateHitSlot hands on to clobject_UpdateHitSlot (spelled with the word
     * bitfields this producer stores) */
    vcUpdateHitSlot(gobj, slot, joint, &desc);
}

void MachineScript_ClearHitColl(VcWork* p, Script* s) {
    clobject_DisableHitSlot(p->coll, ((AnimCmd*)s->cur)->arg.arg);
    s->cur++;
}

void MachineScript_ClearAllHitColl(VcWork* p, Script* s) {
    clobject_DisableAllHitSlots(p->coll);
    s->cur++;
}

void MachineScript_SetHurtState(VcWork* p, Script* s) {
    vcSetHurtState(p, ((AnimCmd*)s->cur)->arg.arg);
    s->cur++;
}

void MachineScript_RequestEffect(VcWork* p, Script* s)
{
    AnimCmdVcEffect* c;
    s32 attach;
    s32 part;
    s32 which;
    f32 f;
    s32 alt;
    s32 id;
    Vec3 pos;
    Vec3 range;

    c = (AnimCmdVcEffect*)s->cur;
    part = c->part;
    which = c->which;
    f = c->f;
    attach = (f32)c->attach;
    alt = c->alt;

    s->cur++;
    id = *(s32*)s->cur;
    s->cur++;
    pos.x = 0.004f * ((AnimCmd*)s->cur)->s[0];
    pos.y = 0.004f * ((AnimCmd*)s->cur)->s[1];
    s->cur++;
    pos.z = 0.004f * ((AnimCmd*)s->cur)->s[0];
    range.x = 0.004f * ((AnimCmd*)s->cur)->u[1];
    s->cur++;
    range.y = 0.004f * ((AnimCmd*)s->cur)->u[0];
    range.z = 0.004f * ((AnimCmd*)s->cur)->u[1];
    s->cur++;
    if (which) {
        if (&p->motion2 == var_vcCurrentMotion) {
            which = 2;
        } else {
            which = 1;
        }
    }
    vcRequestScriptEffect(p, id, part, attach, which, alt, &pos, &range, f);
}

void MachineScript_ApplyColAnim(VcWork* p, Script* s) {
    u32 a = ((AnimCmd*)s->cur)->colanim.a;
    u32 b = ((AnimCmd*)s->cur)->colanim.b;
    if (((AnimCmd*)s->cur)->colanim.flag) {
        if (&p->motion2 == var_vcCurrentMotion) {
            vcApplyActionColAnim(p, a, b);
        } else {
            vcApplyStateColAnim(p, a, b);
        }
    } else {
        vcApplyColAnim(p, a, b);
    }
    s->cur++;
}

void MachineScript_ResetColAnim(VcWork* p, Script* s) {
    if (((AnimCmd*)s->cur)->flaglo.flag) {
        if (&p->motion2 == var_vcCurrentMotion) {
            vcResetActionColAnim(p);
        } else {
            vcResetStateColAnim(p);
        }
    } else {
        vcUpdateColAnim(p);
    }
    s->cur++;
}

void MachineScript_PlaySFX(struct VcWork* p, Script* s)
{
    AnimCmdSfx* c = (AnimCmdSfx*)s->cur;
    f32 v = 0.004f * c->c;
    s32 rnd = c->rnd;
    s32 m = c->rn;
    s32 n;
    s32 f = c->fb;
    s->cur++;
    n = *(s32*)s->cur;
    s->cur++;
    if (rnd && m > 0) {
        n += HSD_Randi(m);
    }
    if (f) {
        fn_vcPlayStateSFX(p, n, v);
    } else {
        vcPlaySFX(p, n, v);
    }
}

void MachineScript_ApplyCamFlash(VcWork* p, Script* s) {
    AnimCmdA8C17* c = (AnimCmdA8C17*)s->cur;
    vcApplyCamFlash(p, c->a, c->c, c->flag, vcGetRiderPly(p));
    s->cur++;
}

void MachineScript_ResetCamFlash(VcWork* p, Script* s) {
    vcResetCamFlash(p, ((AnimCmd*)s->cur)->flag.flag, vcGetRiderPly(p));
    s->cur++;
}

/* the machine script commands from 0xB */
VcAnimCmdDesc vcFrameCommandTable[] = {
    { MachineScript_SetSignal, MachineScript_SetSignal, 1 },
    { MachineScript_SetFireSignal, MachineScript_SetFireSignal, 1 },
    { MachineScript_SetHitColl, NULL, 6 },
    { MachineScript_ClearHitColl, NULL, 1 },
    { MachineScript_ClearAllHitColl, NULL, 1 },
    { MachineScript_SetHurtState, MachineScript_SetHurtState, 1 },
    { MachineScript_RequestEffect, NULL, 5 },
    { MachineScript_ApplyColAnim, NULL, 1 },
    { MachineScript_ResetColAnim, NULL, 1 },
    { MachineScript_PlaySFX, NULL, 2 },
    { MachineScript_ApplyCamFlash, NULL, 1 },
    { MachineScript_ResetCamFlash, NULL, 1 },
};

void vcRunFrameCommands(VcWork* p, VcMotion* d) {
    Script* ctx = &d->script;
    s32 op;
    ctx->frame = d->frame + d->wrap_frames;
    if (ctx->cur != NULL) {
        var_vcCurrentMotion = d;
        if (3.4028235e38f != ctx->timer) {
            ctx->timer -= d->rate;
        }
        do {
            if (ctx->cur == NULL) {
                return;
            }
            if (3.4028235e38f == ctx->timer) {
                if (ctx->frame >= d->rate) {
                    return;
                }
                ctx->timer = -ctx->frame;
            } else if (ctx->timer > 0.0f) {
                return;
            }
            op = ((AnimCmdOp*)ctx->cur)->op;
            if (Command_Execute(ctx, op) == 0) {
                vcFrameCommandTable[(u32)(op - 0xB)].run(p, ctx);
            }
        } while (3.4028235e38f != ctx->timer);
    }
}

void vcSetFrameCommandStream(VcWork* p, VcMotion* m) {
    m->script.cur = m->anim->cmds;
    m->script.sp = 0;
    m->script.timer = 0.0f;
}

void vcResetScript(VcWork* p, VcMotion* m) {
    Command_Clear(&m->script);
}
