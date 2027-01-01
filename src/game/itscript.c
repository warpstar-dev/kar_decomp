#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbcolanim.h"
#include "game/animcmd.h"
#include "game/flagbits.h"
#include "game/itwork.h"
#include "game/hitcmd.h"
#include "game/hitcoll.h"
#include "game/itdata.h"

/* the item frame command (cf. the enemy's EnemyScript_SetSignal) */
void ItemScript_SetSignal(HSD_GObj* gobj, Script* s) {
    ItWork* p = gobj->user_data;
    switch (((AnimCmd*)s->cur)->arg.arg) {
    case 0:
        p->script_signals.frame_signal = 1;
        p->script_timer = s->timer;
        break;
    case 1:
        p->script_signals.b20 = 1;
        break;
    }
    s->cur++;
}

#pragma push

void ItemScript_SetHitColl(HSD_GObj* gobj, Script* cmd)
{
    ItWork* data;
    HitInit desc;
    u16 slot;
    u16 group;
    u16 joint;
    u16 hits_air;
    u16 hits_ground;

    data = gobj->user_data;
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

    desc.damage_scale = ((HitCmd*)cmd->cur)->h4.damage_scale;
    desc.amount_scale = ((HitCmd*)cmd->cur)->h4.amount_scale;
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
    Item_UpdateHitSlot(data, slot, joint, &desc);
}

void ItemScript_ClearHitColl(HSD_GObj* gobj, Script* s) { clobject_DisableHitSlot(((ItWork*)gobj->user_data)->coll, ((AnimCmd*)s->cur)->arg.arg); s->cur++; }

void ItemScript_ClearAllHitColl(HSD_GObj* gobj, Script* s) { clobject_DisableAllHitSlots(((ItWork*)gobj->user_data)->coll); s->cur++; }

void ItemScript_RequestEffect(HSD_GObj* gobj, Script* s) {
    AnimCmdEffect* h;
    u32 fa, fb;
    f32 fc;
    u32 w;
    s16* v;
    Vec3 vec;

    h = (AnimCmdEffect*)s->cur;
    fa = h->a;
    fb = h->b;
    fc = h->c;
    s->cur++;
    w = *s->cur;
    s->cur++;
    v = ((AnimCmd*)s->cur)->s;
    vec.x = 0.004f * v[0];
    vec.y = 0.004f * v[1];
    Item_RequestEffect(gobj, w, fa, fb, &vec, fc);
    s->cur++;
}

/* the item script commands from 0xB */
ItAnimCmdDesc itFrameCommandTable[] = {
    { ItemScript_SetSignal, ItemScript_SetSignal, 1 },
    { ItemScript_SetHitColl, NULL, 6 },
    { ItemScript_ClearHitColl, NULL, 1 },
    { ItemScript_ClearAllHitColl, NULL, 1 },
    { ItemScript_RequestEffect, NULL, 1 },
};

void Item_RunFrameCommands(HSD_GObj* gobj) {
    ItWork* d = gobj->user_data;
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
                itFrameCommandTable[(u32)(op - 0xB)].run(gobj, ctx);
            }
        } while (3.4028235e38f != ctx->timer);
    }
}

void Item_SetFrameCommandStream(ItWork* p, u32* cmds) {
    p->script.cur = cmds;
    p->script.sp = 0;
    p->script.timer = 0.0f;
}

void Item_ResetFrameCommandCursor(ItWork* p) {
    Command_Clear(&p->script);
}
