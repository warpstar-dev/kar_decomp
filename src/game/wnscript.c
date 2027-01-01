#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/wnwork.h"
#include "game/lbcolanim.h"
#include "game/animcmd.h"
#include "game/flagbits.h"
#include "game/hitcmd.h"
#include "game/wnlib.h"
#include "game/hitcoll.h"
#include "game/wneffect.h"

void WeaponScript_SetSignal(WnWork* p, Script* s) {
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

/* wnUpdateHitSlot passes the hit-slot parameters on to clobject_UpdateHitSlot */

/* the wn hitbox command: decode the six HitCmd words into a hit slot desc and install it */
void WeaponScript_SetHitColl(WnWork* p, Script* cmd)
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
    wnUpdateHitSlot(p, slot, joint, &desc);
}

void WeaponScript_ClearHitColl(WnWork* p, Script* s) {
    clobject_DisableHitSlot(p->coll, ((AnimCmd*)s->cur)->arg.arg);
    s->cur++;
}

void WeaponScript_ClearAllHitColl(WnWork* p, Script* s) {
    clobject_DisableAllHitSlots(p->coll);
    s->cur++;
}

void WeaponScript_PlaySFX(WnWork* p, Script* s) {
    u32 a;
    s32 w;

    a = ((AnimCmd*)s->cur)->a8.a;
    s->cur++;
    w = *(s32*)s->cur;
    s->cur++;
    wnPlaySFX(p, w, a);
}

void WeaponScript_RequestEffect(WnWork* p, Script* s)
{
    Vec3 v1;
    Vec3 v2;
    s32 a;
    s32 b;
    f32 c;
    s32 id;

    a = ((AnimCmd*)s->cur)->effect.a;
    b = ((AnimCmd*)s->cur)->effect.b;
    c = ((AnimCmd*)s->cur)->effect.c;
    s->cur++;
    id = *s->cur;
    s->cur++;
    v1.x = 0.004f * ((AnimCmd*)s->cur)->s[0];
    v1.y = 0.004f * ((AnimCmd*)s->cur)->s[1];
    s->cur++;
    v1.z = 0.004f * ((AnimCmd*)s->cur)->s[0];
    v2.x = 0.004f * ((AnimCmd*)s->cur)->u[1];
    s->cur++;
    v2.y = 0.004f * ((AnimCmd*)s->cur)->u[0];
    v2.z = 0.004f * ((AnimCmd*)s->cur)->u[1];
    s->cur++;
    wnRequestAnimlistEffect(p, id, a, b, &v1, &v2, c);
}

void WeaponScript_SetVariable(WnWork* p, Script* s) {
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

/* the weapon script commands from 0xB */
WnAnimCmdDesc wnFrameCommandTable[] = {
    { WeaponScript_SetSignal, WeaponScript_SetSignal, 1 },
    { WeaponScript_SetHitColl, NULL, 6 },
    { WeaponScript_ClearHitColl, NULL, 1 },
    { WeaponScript_ClearAllHitColl, NULL, 1 },
    { WeaponScript_PlaySFX, NULL, 2 },
    { WeaponScript_RequestEffect, NULL, 5 },
    { WeaponScript_SetVariable, WeaponScript_SetVariable, 1 },
};

void wnRunFrameCommands(WnWork* d) {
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
                wnFrameCommandTable[(u32)(op - 0xB)].run(d, ctx);
            }
        } while (3.4028235e38f != ctx->timer);
    }
}

void wnSetFrameCommandStream(WnWork* p, u32* cmds) {
    p->script.cur = cmds;
    p->script.sp = 0;
    p->script.timer = 0.0f;
}

void wnResetScript(WnWork* p) {
    Command_Clear(&p->script);
}
