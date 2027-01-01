#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/animcmd.h"
#include "game/hitcmd.h"
#include "game/hitcoll.h"
#include "game/lbcolanim.h"
#include "game/grwork.h"
#include "game/gryakulib.h"
#include "game/gryakueffect.h"

void fn_gryakucommon_OpcodeNoopPrimary(struct GroundYaku* p, Script* s) {
}

void fn_gryakucommon_OpcodeNoopSecondary(struct GroundYaku* p, Script* s) {
}

/* the gr opcode handlers (grYakuRunFrameCommands calls them with the yaku and its script) */

#pragma push
void gryakucommon_CmdSetHitColl(GroundYaku* yaku, Script* cmd)
{
    HitInit desc;
    u16 slot;
    u16 group;
    u16 joint;
    u16 hits_air;
    u16 hits_ground;
    s32 flag;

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

    flag = ((HitCmd*)cmd->cur)->h6.flag;
    ++cmd->cur;

    desc.min_rel_speed = -1.0f;
    fn_gryakulib_UpdateHitSlot(yaku, slot, joint, &desc, !flag);
}

void gryakucommon_FlushClobjectSlotsOpcode(GroundYaku* gyp, Script* s) {
    clobject_DisableAllHitSlots(gyp->hit_coll);
    s->cur++;
}

void gryakucommon_DecodeAnimlistEffectOpcode(GroundYaku* yaku, Script* ctx) {
    Vec3 pos;
    Vec3 vel;
    s32 a;
    s32 b;
    f32 c;
    s32 d;
    u32 w;

    a = ((AnimCmd*)ctx->cur)->effect.a;
    b = ((AnimCmd*)ctx->cur)->effect.b;
    c = ((AnimCmd*)ctx->cur)->effect.c;
    d = ((AnimCmd*)ctx->cur)->effect.d;
    ctx->cur++;
    w = *ctx->cur;
    ctx->cur++;
    pos.x = 0.004f * ((AnimCmd*)ctx->cur)->s[0];
    pos.y = 0.004f * ((AnimCmd*)ctx->cur)->s[1];
    ctx->cur++;
    pos.z = 0.004f * ((AnimCmd*)ctx->cur)->s[0];
    vel.x = 0.004f * ((AnimCmd*)ctx->cur)->u[1];
    ctx->cur++;
    vel.y = 0.004f * ((AnimCmd*)ctx->cur)->u[0];
    vel.z = 0.004f * ((AnimCmd*)ctx->cur)->u[1];
    ctx->cur++;
    if (d) {
        gryakueffect_RequestAnimlistEffect(yaku->gobj, w, a, b, &pos, &vel, 0, c);
    } else {
        gryakueffect_RequestAnimlistEffect(yaku->gobj, w, a, b, &pos, &vel, 1, c);
    }
}

void fn_gryakucommon_OpcodeNoopTerminator(struct GroundYaku* p, Script* s) {
}

/* the yakumono script commands from 0xB */
GrYakuAnimCmdDesc grYakuFrameCommandTable[] = {
    { fn_gryakucommon_OpcodeNoopPrimary, fn_gryakucommon_OpcodeNoopPrimary, 1 },
    { fn_gryakucommon_OpcodeNoopSecondary, fn_gryakucommon_OpcodeNoopSecondary, 1 },
    { gryakucommon_CmdSetHitColl, NULL, 7 },
    { gryakucommon_FlushClobjectSlotsOpcode, NULL, 1 },
    { gryakucommon_DecodeAnimlistEffectOpcode, NULL, 5 },
    { fn_gryakucommon_OpcodeNoopTerminator, NULL, 2 },
};
void grYakuRunFrameCommands(GroundYaku* d) {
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
                grYakuFrameCommandTable[(u32)(op - 0xB)].run(d, ctx);
            }
        } while (3.4028235e38f != ctx->timer);
    }
}

void grYakuSetFrameCommandStream(GroundYaku* gyp, s32 stream) {
    gyp->script.cur = (u32*)stream;
    gyp->script.sp = 0;
    gyp->script.timer = 0.0f;
}

void grYakuClearScript(GroundYaku* d) {
    Command_Clear(&d->script);
}
