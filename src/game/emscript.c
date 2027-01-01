#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/lbcolanim.h"
#include "game/animcmd.h"
#include "game/flagbits.h"
#include "game/emwork.h"
#include "game/hitcmd.h"
#include "game/hitcoll.h"
#include "game/enemy.h"
#include "game/emanim.h"

void EnemyScript_SetSignal(EmWork* p, Script* s) {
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

void EnemyScript_SetHitColl(EmWork* gobj, Script* cmd)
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
    Enemy_UpdateHitSlot(gobj, slot, joint, &desc);
}

void EnemyScript_ClearHitColl(EmWork* p, Script* s) {
    clobject_DisableHitSlot(p->coll, ((AnimCmd*)s->cur)->arg.arg);
    s->cur++;
}

void EnemyScript_ClearAllHitColl(EmWork* p, Script* s) {
    clobject_DisableAllHitSlots(p->coll);
    s->cur++;
}

/* the enemy's ranged effect request: part / which, the effect id, then s16 pairs (pos, f, range, mode).
   mode 1 fires on tier 1 only, mode 2 on tiers 1 and 2, anything else always. */
void EnemyScript_RequestEffect(EmWork* p, Script* s)
{
    u8* c;
    s32 id;
    u8 part;
    s32 which;
    f32 f;
    s16* v;
    s16 mode;
    Vec3 pos;
    Vec3 range;

    c = (u8*)s->cur;
    which = c[0] & 3;
    part = c[1];
    s->cur++;
    id = ((AnimCmd*)s->cur)->w;
    s->cur++;
    v = ((AnimCmd*)s->cur)->s;
    pos.x = 0.004f * v[0];
    pos.y = 0.004f * v[1];
    s->cur++;
    v = ((AnimCmd*)s->cur)->s;
    pos.z = 0.004f * v[0];
    f = 0.004f * v[1];
    s->cur++;
    v = ((AnimCmd*)s->cur)->s;
    range.x = 0.004f * v[0];
    range.y = 0.004f * v[1];
    s->cur++;
    v = ((AnimCmd*)s->cur)->s;
    range.z = 0.004f * v[0];
    mode = v[1];
    s->cur++;
    switch (mode) {
    case 1:
        switch (Enemy_GetPlayerNum(mode)) {
        case 1:
            Enemy_RequestEffect(p, id, part, which, &pos, &range, f);
            break;
        case 3:
            break;
        case 0x7fffffff:
            break;
        }
        break;
    case 2:
        switch (Enemy_GetPlayerNum(mode)) {
        case 1:
        case 2:
            Enemy_RequestEffect(p, id, part, which, &pos, &range, f);
            break;
        case 3:
            break;
        case 0x7fffffff:
            break;
        }
        break;
    case 3:
    case 0x7fffffff:
    default:
        Enemy_RequestEffect(p, id, part, which, &pos, &range, f);
        break;
    }
}

void EnemyScript_StartRumble(EmWork* p, Script* s) {
    if (((AnimCmd*)s->cur)->a12b13.flag) {
        fn_Enemy_RumbleAll(((AnimCmd*)s->cur)->a12b13.a, ((AnimCmd*)s->cur)->a12b13.b);
    } else {
        fn_Enemy_RumbleAll(((AnimCmd*)s->cur)->a12b13.a, ((AnimCmd*)s->cur)->a12b13.b);
    }
    s->cur++;
}

void EnemyScript_SkipOneWord(EmWork* p, Script* s) {
    s->cur++;
}

void EnemyScript_RequestQuakeEffect(EmWork* p, Script* s)
{
    s32 kind;
    u32 val;

    kind = ((AnimCmd*)s->cur)->k3v16.kind;
    val = ((AnimCmd*)s->cur)->k3v16.val;
    s->cur++;
    s->cur++;
    EventActor_SpawnEffect(p, kind, 0.004f * (f32) val);
}

void EnemyScript_SkipThreeWords(EmWork* p, Script* s) {
    s->cur++;
    s->cur++;
    s->cur++;
}

void EnemyScript_PlaySFX(struct EmWork* p, Script* s) {
    u32 a;
    s32 w;

    a = ((AnimCmd*)s->cur)->a8.a;
    s->cur++;
    w = *(s32*)s->cur;
    s->cur++;
    Enemy_PlaySFXWithVolume(p, w, a, 1);
}

void EnemyScript_PlayRandomSFX(EmWork* p, Script* s) {
    u32 a;
    u32 r;

    a = ((AnimCmd*)s->cur)->a8.a;
    r = ((AnimCmd*)s->cur)->a8.r;
    s->cur++;
    switch (HSD_Randi(r)) {
    case 0:
    default:
        Enemy_PlaySFXWithVolume(p, *(s32*)s->cur, a, 1);
        s->cur++;
        s->cur++;
        s->cur++;
        break;
    case 1:
        s->cur++;
        Enemy_PlaySFXWithVolume(p, *(s32*)s->cur, a, 1);
        s->cur++;
        s->cur++;
        break;
    case 2:
        s->cur++;
        s->cur++;
        Enemy_PlaySFXWithVolume(p, *(s32*)s->cur, a, 1);
        s->cur++;
        break;
    }
}

void EnemyScript_SetVariable(EmWork* p, Script* s) {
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

void EnemyScript_RequestRemove(EmWork* p, Script* s) {
    p->remove_request = 1;
    s->cur++;
}

void EnemyScript_ApplyColAnim(EmWork* p, Script* s) {
    ScriptCmd* c = (ScriptCmd*)s->cur;
    Enemy_ApplyColAnim(p, c->a, c->b);
    s->cur++;
}

void EnemyScript_ResetColAnim(EmWork* p, Script* s) {
    Enemy_ResetColAnim(p);
    s->cur++;
}

/* the enemy script commands from 0xB */
EmFrameCmdDesc emFrameCommandTable[] = {
    { EnemyScript_SetSignal, EnemyScript_SetSignal, 1 },
    { EnemyScript_SetHitColl, NULL, 6 },
    { EnemyScript_ClearHitColl, NULL, 1 },
    { EnemyScript_ClearAllHitColl, NULL, 1 },
    { EnemyScript_RequestEffect, NULL, 6 },
    { EnemyScript_StartRumble, NULL, 1 },
    { EnemyScript_SkipOneWord, NULL, 1 },
    { EnemyScript_RequestQuakeEffect, NULL, 2 },
    { EnemyScript_SkipThreeWords, NULL, 3 },
    { EnemyScript_PlaySFX, NULL, 2 },
    { EnemyScript_PlayRandomSFX, NULL, 4 },
    { EnemyScript_SetVariable, EnemyScript_SetVariable, 1 },
    { EnemyScript_RequestRemove, EnemyScript_RequestRemove, 1 },
    { EnemyScript_ApplyColAnim, NULL, 1 },
    { EnemyScript_ResetColAnim, NULL, 1 },
};

void Enemy_RunFrameCommands(EmWork* p) {
    Script* ctx = &p->script;
    s32 op;
    ctx->frame = p->frame + p->frame_ofs;
    if (ctx->cur != NULL) {
        if (3.4028235e38f != ctx->timer) {
            ctx->timer -= p->frame_rate;
        }
        do {
            if (ctx->cur == NULL) {
                return;
            }
            if (3.4028235e38f == ctx->timer) {
                if (ctx->frame >= p->frame_rate) {
                    return;
                }
                ctx->timer = -ctx->frame;
            } else if (ctx->timer > 0.0f) {
                return;
            }
            op = ((AnimCmdOp*)ctx->cur)->op;
            if (Command_Execute(ctx, op) == 0) {
                emFrameCommandTable[(u32)(op - 0xB)].run(p, ctx);
            }
        } while (3.4028235e38f != ctx->timer);
    }
}

void Enemy_SetFrameCommandStream(EmWork* p, u32* cmds) {
    p->script.cur = cmds;
    p->script.sp = 0;
    p->script.timer = 0.0f;
}

void Enemy_ResetScript(EmWork* d) {
    Command_Clear(&d->script);
}
