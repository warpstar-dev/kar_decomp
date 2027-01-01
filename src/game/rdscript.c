#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/lbcolanim.h"
#include "game/animcmd.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/hitcmd.h"
#include "game/hitcoll.h"
#include "game/rider.h"
#include "game/mpcoll.h"

void RiderScript_SetSignal(RdWork* p, Script* s) {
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

void RiderScript_SetFireSignal(RdWork* p, Script* s) {
    p->script_signals.fire_signal = 1;
    s->cur++;
}

void RiderScript_SetHitColl(RdWork* gobj, Script* cmd)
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
    Rider_UpdateHitSlot(gobj, slot, joint, &desc);
}

void RiderScript_ClearHitColl(RdWork* p, Script* s) {
    clobject_DisableHitSlot(p->coll, ((AnimCmd*)s->cur)->arg.arg);
    s->cur++;
}

void RiderScript_ClearAllHitColl(RdWork* p, Script* s) {
    clobject_DisableAllHitSlots(p->coll);
    s->cur++;
}

void RiderScript_SetHurtState(RdWork* p, Script* s) {
    Rider_SetHurtState(p, ((AnimCmd*)s->cur)->arg.arg);
    s->cur++;
}

void RiderScript_SetDisplayGroup(RdWork* p, Script* s) {
    Rider_SetDisplayGroupState(p, ((AnimCmd*)s->cur)->dispgroup.a, ((AnimCmd*)s->cur)->dispgroup.b);
    s->cur++;
}

void RiderScript_ApplyDisplayGroups(RdWork* p, Script* s) {
    Rider_ApplyDirtyDisplayGroups(p);
    s->cur++;
}

void RiderScript_ResetDisplayGroups(RdWork* p, Script* s) {
    Rider_ResetDisplayGroupStates(p);
    s->cur++;
}

void RiderScript_RequestEffect(RdWork* p, Script* s) {
    Vec3 v0;
    Vec3 v1;
    AnimCmd* cmd;
    f32 c;
    u8 a;
    u8 b;
    s32 d;
    u32 w;

    cmd = (AnimCmd*)s->cur;
    a = cmd->effect.a;
    b = cmd->effect.b;
    c = cmd->effect.c;
    d = (f32)cmd->effect.d;
    s->cur++;
    w = *s->cur;
    s->cur++;
    v0.x = 0.004f * ((AnimCmd*)s->cur)->s[0];
    v0.y = 0.004f * ((AnimCmd*)s->cur)->s[1];
    s->cur++;
    v0.z = 0.004f * ((AnimCmd*)s->cur)->s[0];
    v1.x = 0.004f * ((AnimCmd*)s->cur)->u[1];
    s->cur++;
    v1.y = 0.004f * ((AnimCmd*)s->cur)->u[0];
    v1.z = 0.004f * ((AnimCmd*)s->cur)->u[1];
    s->cur++;
    Rider_RequestAnimlistEffect(p, w, a, d, b, &v0, &v1, c);
}

void RiderScript_ApplyColAnim(RdWork* p, Script* s) {
    u32 a = ((AnimCmd*)s->cur)->colanim.a;
    u32 b = ((AnimCmd*)s->cur)->colanim.b;
    if (((AnimCmd*)s->cur)->colanim.flag) {
        Rider_ApplyStateColAnim(p, a, b);
    } else {
        Rider_ApplyColAnim(p, a, b);
    }
    s->cur++;
}

void RiderScript_ResetColAnim(RdWork* p, Script* s) {
    if (((AnimCmd*)s->cur)->flaglo.flag) {
        Rider_ResetStateColAnim(p);
    } else {
        Rider_RestoreColAnim(p);
    }
    s->cur++;
}

void RiderScript_ChangeFace(RdWork* p, Script* s) {
    RiderKirby_SetFaceTexture(p, ((AnimCmd*)s->cur)->face.a, ((AnimCmd*)s->cur)->face.b);
    if (((AnimCmd*)s->cur)->face.flag) {
        RiderKirby_SetFaceTexture(p, ((AnimCmd*)s->cur)->face.c, ((AnimCmd*)s->cur)->face.b);
    }
    s->cur++;
}

void RiderScript_StartRumble(RdWork* p, Script* s) {
    if (((AnimCmd*)s->cur)->a12b13.flag) {
        Rider_StartRumbleAll(((AnimCmd*)s->cur)->a12b13.a, ((AnimCmd*)s->cur)->a12b13.b);
    } else {
        Rider_StartRumble(p, ((AnimCmd*)s->cur)->a12b13.a, ((AnimCmd*)s->cur)->a12b13.b);
    }
    s->cur++;
}

void RiderScript_StopRumble(RdWork* p, Script* s) {
    Rider_StopRumble(p, ((AnimCmd*)s->cur)->arg.arg);
    s->cur++;
}

void RiderScript_PlaySFX(RdWork* p, Script* s)
{
    s32 w;
    s32 fa;
    s32 fb;
    AnimCmd* cmd;
    f32 t;
    s32 rnd;
    s32 rn;

    cmd = (AnimCmd*)s->cur;
    fa = cmd->sfx.fa;
    t = 0.004f * cmd->sfx.c;
    rnd = cmd->sfx.rnd;
    rn = cmd->sfx.rn;
    fb = cmd->sfx.fb;
    s->cur++;
    w = *(s32*)s->cur;
    s->cur++;
    if (rnd && rn > 0) {
        w += HSD_Randi(rn);
    }
    if (fa) {
        if (fb) {
            Rider_StartStateSingleSFX(p, w, t);
        } else {
            Rider_StartStateSFX(p, w, t);
        }
    } else {
        Rider_PlaySFX(p, w, t);
    }
}

void RiderScript_SetVariable(RdWork* p, Script* s) {
    switch (((AnimCmd*)s->cur)->var.idx) {
    case 0:
        p->cmd_vars[0] = ((AnimCmd*)s->cur)->var.val;
        break;
    case 1:
        p->cmd_vars[1] = ((AnimCmd*)s->cur)->var.val;
        break;
    case 2:
        p->cmd_vars[2] = ((AnimCmd*)s->cur)->var.val;
        break;
    case 3:
        p->cmd_vars[3] = ((AnimCmd*)s->cur)->var.val;
        break;
    }
    s->cur++;
}

void RiderScript_ApplyCamFlash(RdWork* p, Script* s) {
    Rider_ApplyCamFlash(p, ((AnimCmd*)s->cur)->a8c17.a, ((AnimCmd*)s->cur)->a8c17.c, ((AnimCmd*)s->cur)->a8c17.flag);
    s->cur++;
}

void RiderScript_ResetCamFlash(RdWork* p, Script* s) {
    Rider_ResetCamFlash(p, ((AnimCmd*)s->cur)->flag.flag);
    s->cur++;
}

/* the rider script commands from 0xB */
RdAnimCmdDesc rdFrameCommandTable[] = {
    { RiderScript_SetSignal, RiderScript_SetSignal, 1 },
    { RiderScript_SetFireSignal, RiderScript_SetFireSignal, 1 },
    { RiderScript_SetHitColl, NULL, 6 },
    { RiderScript_ClearHitColl, NULL, 1 },
    { RiderScript_ClearAllHitColl, NULL, 1 },
    { RiderScript_SetHurtState, RiderScript_SetHurtState, 1 },
    { RiderScript_SetDisplayGroup, RiderScript_SetDisplayGroup, 1 },
    { RiderScript_ApplyDisplayGroups, RiderScript_ApplyDisplayGroups, 1 },
    { RiderScript_ResetDisplayGroups, RiderScript_ResetDisplayGroups, 1 },
    { RiderScript_RequestEffect, NULL, 5 },
    { RiderScript_ApplyColAnim, NULL, 1 },
    { RiderScript_ResetColAnim, NULL, 1 },
    { RiderScript_ChangeFace, RiderScript_ChangeFace, 1 },
    { RiderScript_StartRumble, NULL, 1 },
    { RiderScript_StopRumble, NULL, 1 },
    { RiderScript_PlaySFX, NULL, 2 },
    { RiderScript_SetVariable, RiderScript_SetVariable, 1 },
    { RiderScript_ApplyCamFlash, NULL, 1 },
    { RiderScript_ResetCamFlash, NULL, 1 },
};
void Rider_RunFrameCommands(RdWork* d) {
    Script* ctx = &d->script;
    s32 op;
    ctx->frame = d->anim_frame + d->anim_frame_ofs;
    if (ctx->cur != NULL) {
        if (3.4028235e38f != ctx->timer) {
            ctx->timer -= d->anim_rate;
        }
        do {
            if (ctx->cur == NULL) {
                return;
            }
            if (3.4028235e38f == ctx->timer) {
                if (ctx->frame >= d->anim_rate) {
                    return;
                }
                ctx->timer = -ctx->frame;
            } else if (ctx->timer > 0.0f) {
                return;
            }
            op = ((AnimCmdOp*)ctx->cur)->op;
            if (Command_Execute(ctx, op) == 0) {
                rdFrameCommandTable[(u32)(op - 0xB)].run(d, ctx);
            }
        } while (3.4028235e38f != ctx->timer);
    }
}

void Rider_AdvanceScript(RdWork* d) {
    Script* ctx = &d->script;
    s32 op;
    f32 t;
    RdAnimCmdDesc* c;
    ctx->frame = d->anim_frame + d->anim_frame_ofs;
    d->script_signals.word = 0;
    if (ctx->cur != NULL) {
        if (3.4028235e38f != ctx->timer) {
            ctx->timer -= d->anim_rate;
        }
        do {
            if (ctx->cur == NULL) {
                return;
            }
            if (3.4028235e38f == ctx->timer) {
                if (ctx->frame >= d->anim_rate) {
                    return;
                }
                ctx->timer = -ctx->frame;
            } else if (ctx->timer > 0.0f) {
                return;
            }
            t = ctx->timer;
            op = ((AnimCmdOp*)ctx->cur)->op;
            if (Command_Execute(ctx, op) == 0) {
                c = &rdFrameCommandTable[(u32)(op - 0xB)];
                if (c->skip != NULL) {
                    c->skip(d, ctx);
                } else {
                    ctx->cur = ctx->cur + c->n;
                }
            }
            if (ctx->timer != t && ctx->timer <= 0.0f) {
                d->script_signals.word = 0;
            }
        } while (3.4028235e38f != ctx->timer);
    }
}

void Rider_SkipScript(RdWork* d) {
    Script* ctx = &d->script;
    s32 op;
    ctx->frame = d->anim_frame + d->anim_frame_ofs;
    if (ctx->cur != NULL) {
        if (3.4028235e38f != ctx->timer) {
            ctx->timer -= d->anim_rate;
        }
        do {
            if (ctx->cur == NULL) {
                return;
            }
            if (3.4028235e38f == ctx->timer) {
                if (ctx->frame >= d->anim_rate) {
                    return;
                }
                ctx->timer = -ctx->frame;
            } else if (ctx->timer > 0.0f) {
                return;
            }
            op = ((AnimCmdOp*)ctx->cur)->op;
            if (Command_Execute(ctx, op) == 0) {
                ctx->cur = (u32*)(ctx->cur + rdFrameCommandTable[(u32)(op - 0xB)].n);
            }
        } while (3.4028235e38f != ctx->timer);
    }
}

void Rider_SetFrameCommandStream(RdWork* p, u32* script) {
    p->script.cur = script;
    p->script.sp = 0;
    p->script.timer = 0.0f;
}

void Rider_ResetScript(RdWork* d) {
    Command_Clear(&d->script);
}
