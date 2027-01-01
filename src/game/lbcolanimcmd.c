#include "types.h"
#include "game/lbcolanim.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "msl/trig_inline.h"

static s32 lbcolanim_CmdEnd(Script2* s) {
    return 1;
}

static s32 lbcolanim_CmdWait(Script2* s) {
    s->timer += *(u32*)s->cur & 0x03FFFFFF;
    s->cur += 4;
    return 0;
}

static s32 lbcolanim_CmdReset(Script2* s) {
    s->color_on = s->light_on = 0;
    s->alpha = 0xFF;
    s->cur += 4;
    return 0;
}

void lbcolanim_SetLightDir(Script2* s, f32 a, f32 b) {
    Vec3 v;
    v.x = 0.0f;
    v.y = lbcolanim_sin(b);
    v.z = lbcolanim_cos(b);
    lbVector_Rotate(&v, 2, a);
    s->vec = v;
}

f32 lbcolanim_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

f32 lbcolanim_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

/* one Script2 opcode word as the handlers lbcolanim_CmdSetLight / lbcolanim_CmdSetLightDir read it: the opcode, a flag (copied to Script2.alpha_light) and two angles in degrees that lbcolanim_SetLightDir turns into Script2.vec */
typedef struct Script2Cmd {
    u32 op : 6;
    u32 alpha_light : 1;
    s32 pad : 5;
    s32 x : 10;
    s32 y : 10;
} Script2Cmd;

static s32 lbcolanim_CmdSetLight(Script2* s) {
    Script2Cmd* c;
    s->alpha_light = ((Script2Cmd*)s->cur)->alpha_light;
    c = (Script2Cmd*)s->cur;
    lbcolanim_SetLightDir(s, 0.017453292f * c->x, 0.017453292f * c->y);
    s->cur += 4;
    s->col1f[0] = s->cur[0];
    s->col1f[1] = s->cur[1];
    s->col1f[2] = s->cur[2];
    s->col1f[3] = s->cur[3];
    s->col1.r = s->col1f[0] * s->col1s[0];
    s->col1.g = s->col1f[1] * s->col1s[1];
    s->col1.b = s->col1f[2] * s->col1s[2];
    s->col1.a = s->col1f[3] * s->col1s[3];
    s->col1d[0] = s->col1d[1] = s->col1d[2] = s->col1d[3] = 0.0f;
    s->cur += 4;
    s->var_light_color_changed = 1;
    s->light_on = 1;
    return 0;
}

static s32 lbcolanim_CmdSetLightColor(Script2* s) {
    s->cur += 4;
    s->col1f[0] = s->cur[0];
    s->col1f[1] = s->cur[1];
    s->col1f[2] = s->cur[2];
    s->col1f[3] = s->cur[3];
    s->col1.r = s->col1f[0] * s->col1s[0];
    s->col1.g = s->col1f[1] * s->col1s[1];
    s->col1.b = s->col1f[2] * s->col1s[2];
    s->col1.a = s->col1f[3] * s->col1s[3];
    s->col1d[0] = s->col1d[1] = s->col1d[2] = s->col1d[3] = 0.0f;
    s->cur += 4;
    s->var_light_color_changed = 1;
    return 0;
}

static s32 lbcolanim_CmdFadeLightColor(Script2* s) {
    u8* c = s->cur;
    f32 n;
    s->cur = c + 4;
    n = *(u32*)c & 0x03FFFFFF;
    s->col1d[0] = ((0.5f + s->cur[0]) - s->col1f[0]) / n;
    s->col1d[1] = ((0.5f + s->cur[1]) - s->col1f[1]) / n;
    s->col1d[2] = ((0.5f + s->cur[2]) - s->col1f[2]) / n;
    s->col1d[3] = ((0.5f + s->cur[3]) - s->col1f[3]) / n;
    s->cur += 4;
    s->var_light_fading = 1;
    return 0;
}

static s32 lbcolanim_CmdSetLightDir(Script2* s) {
    Script2Cmd* c = (Script2Cmd*)s->cur;
    lbcolanim_SetLightDir(s, 0.017453292f * c->x, 0.017453292f * c->y);
    s->cur += 4;
    return 0;
}

static s32 lbcolanim_CmdLightOff(Script2* s) {
    s->light_on = 0;
    s->cur += 4;
    return 0;
}

static s32 lbcolanim_CmdSetColor(Script2* s) {
    s->color_on = 1;
    s->cur += 4;
    s->col0f[0] = s->cur[0];
    s->col0f[1] = s->cur[1];
    s->col0f[2] = s->cur[2];
    s->col0f[3] = s->cur[3];
    s->col0.r = s->col0f[0] * s->col0s[0];
    s->col0.g = s->col0f[1] * s->col0s[1];
    s->col0.b = s->col0f[2] * s->col0s[2];
    s->col0.a = s->col0f[3] * s->col0s[3];
    s->col0d[0] = s->col0d[1] = s->col0d[2] = s->col0d[3] = 0.0f;
    s->cur += 4;
    return 0;
}

static s32 lbcolanim_CmdFadeColor(Script2* s) {
    u8* c = s->cur;
    f32 n;
    s->cur = c + 4;
    n = *(u32*)c & 0x03FFFFFF;
    s->col0d[0] = ((0.5f + s->cur[0]) - s->col0f[0]) / n;
    s->col0d[1] = ((0.5f + s->cur[1]) - s->col0f[1]) / n;
    s->col0d[2] = ((0.5f + s->cur[2]) - s->col0f[2]) / n;
    s->col0d[3] = ((0.5f + s->cur[3]) - s->col0f[3]) / n;
    s->cur += 4;
    return 0;
}

static s32 lbcolanim_CmdColorOff(Script2* s) {
    s->color_on = 0;
    s->cur += 4;
    return 0;
}

static s32 lbcolanim_CmdSetAlpha(Script2* s) {
    s->alpha = s->cur[3];
    s->alphaf = s->alpha;
    s->alphad = 0.0f;
    s->cur += 4;
    return 0;
}

static s32 lbcolanim_CmdFadeAlpha(Script2* s) {
    u8* c = s->cur;
    s->alphad = ((0.5f + c[3]) - s->alphaf) / (f32)((*(u32*)c >> 8) & 0x3FFFF);
    s->cur += 4;
    s->var_alpha_fading = 1;
    return 0;
}

static s32 lbcolanim_CmdResetAlpha(Script2* s) {
    s->alpha = 0xFF;
    s->cur += 4;
    return 0;
}

/* the Script2 opcode handlers, opcodes 11..24 (lbcolanim_Think; 0..10 are the common Script ops, Command_Execute) */
s32 (*lbcolanim_CmdFuncTable[26])(Script2*) = {
    lbcolanim_CmdEnd, lbcolanim_CmdWait, lbcolanim_CmdReset, lbcolanim_CmdSetLight, lbcolanim_CmdSetLightColor, lbcolanim_CmdFadeLightColor, lbcolanim_CmdSetLightDir,
    lbcolanim_CmdLightOff, lbcolanim_CmdSetColor, lbcolanim_CmdFadeColor, lbcolanim_CmdColorOff, lbcolanim_CmdSetAlpha, lbcolanim_CmdFadeAlpha, lbcolanim_CmdResetAlpha,
};

s32 lbcolanim_Think(void* owner, Script2* s, void (*cb)(void*, Script2*, u32)) {
    u32 op;

    if (s->cur != NULL && s->timer != 0) {
        s->timer--;
    }
    while (s->cur != NULL && s->timer == 0) {
        op = (s->cur[0] >> 2) & 0x3F;
        if (Command_Execute((Script*)s, op) == 0) {
            if (op < 0x19) {
                if (lbcolanim_CmdFuncTable[(u32)(op - 11)](s) != 0) {
                    return 1;
                }
            } else {
                cb(owner, s, op);
            }
        }
    }
    if (s->color_on) {
        s->col0f[0] += s->col0d[0];
        s->col0f[1] += s->col0d[1];
        s->col0f[2] += s->col0d[2];
        s->col0f[3] += s->col0d[3];
        s->col0.r = s->col0f[0] * s->col0s[0];
        s->col0.g = s->col0f[1] * s->col0s[1];
        s->col0.b = s->col0f[2] * s->col0s[2];
        s->col0.a = s->col0f[3] * s->col0s[3];
    }
    if (s->var_alpha_fading) {
        s->alphaf += s->alphad;
        s->alpha = s->alphaf;
    }
    if (s->light_on && s->var_light_fading) {
        s->col1f[0] += s->col1d[0];
        s->col1f[1] += s->col1d[1];
        s->col1f[2] += s->col1d[2];
        s->col1f[3] += s->col1d[3];
        s->col1.r = s->col1f[0] * s->col1s[0];
        s->col1.g = s->col1f[1] * s->col1s[1];
        s->col1.b = s->col1f[2] * s->col1s[2];
        s->col1.a = s->col1f[3] * s->col1s[3];
        s->var_light_color_changed = 1;
    }
    if (s->life != 0) {
        s->life--;
        if (s->life == 0) {
            return 1;
        }
    }
    return 0;
}

void lbcolanim_Reset(Script2* s) {
    s->cur = NULL;
    s->life = 0;
    s->id = 0;
    s->color_on = s->light_on = 0;
    s->alpha = 0xFF;
    s->var_light_color_changed = s->var_light_fading = 0;
    s->var_alpha_fading = 0;
    s->prio = 0;
    s->col0s[0] = s->col0s[1] = s->col0s[2] = s->col0s[3] = 1.0f;
    s->col1s[0] = s->col1s[1] = s->col1s[2] = s->col1s[3] = 1.0f;
}

s32 lbcolanim_Start(Script2* s, ScriptEntry* tbl, s32 idx, s32 life, Col4f* c0, Col4f* c1) {
    if (s->prio <= tbl[idx].prio) {
        s->id = idx;
        s->life = life;
        s->cur = tbl[idx].script;
        s->timer = 0;
        s->sp = 0;
        s->color_on = s->light_on = 0;
        s->alpha = 0xFF;
        s->var_light_color_changed = s->var_light_fading = 0;
        s->var_alpha_fading = 0;
        s->prio = tbl[idx].prio;
        if (c0 != NULL) {
            *(Col4f*)s->col0s = *c0;
        } else {
            s->col0s[0] = s->col0s[1] = s->col0s[2] = s->col0s[3] = 1.0f;
        }
        if (c1 != NULL) {
            *(Col4f*)s->col1s = *c1;
        } else {
            s->col1s[0] = s->col1s[1] = s->col1s[2] = s->col1s[3] = 1.0f;
        }
        return 1;
    }
    return 0;
}

s32 lbcolanim_Apply(Script2* s, ScriptEntry* tbl, s32 idx, s32 life) {
    s32 ret;
    if (s->prio <= tbl[idx].prio) {
        s->id = idx;
        s->life = life;
        ret = 1;
        s->cur = tbl[idx].script;
        s->timer = 0;
        s->sp = 0;
        s->color_on = s->light_on = 0;
        s->alpha = 0xFF;
        s->var_light_color_changed = s->var_light_fading = 0;
        s->var_alpha_fading = 0;
        s->prio = tbl[idx].prio;
        s->col0s[0] = s->col0s[1] = s->col0s[2] = s->col0s[3] = 1.0f;
        s->col1s[0] = s->col1s[1] = s->col1s[2] = s->col1s[3] = 1.0f;
    } else {
        ret = 0;
    }
    return ret;
}
