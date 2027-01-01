#include "types.h"
#include "game/emwork.h"
#include "sysdolphin/baselib/memory.h"
#include "game/enemy.h"

void Enemy_RestoreWork(EmWork* p) {
    EmWork* b = p->saved;
    if (b != NULL) {
        b->accel = p->accel;
        p->saved->vel = p->vel;
        p->saved->pos = p->pos;
        p->saved->prev_pos = p->prev_pos;
        p->saved->x31C = p->x31C;
        p->saved->dir = p->dir;
        p->saved->up = p->up;
        p->saved->var_frame_damage = 0;
        *p = *p->saved;
        Enemy_SetAnimAndScript(p, p->anim, p->var_restore_anim_frame, p->var_restore_anim_rate);
        HSD_Free(b);
    }
    p->saved = NULL;
    p->var_restore_anim_frame = 0.0f;
    p->var_restore_anim_rate = 0.0f;
}

void Enemy_AddDamage(EmWork* p, f32 d) {
    p->damage = p->damage + d;
    if (p->damage > 9999) {
        p->damage = 9999;
    }
    p->damage_total = p->damage_total + d;
    if (p->damage_total > 9999) {
        p->damage_total = 9999;
    }
}

s32 Enemy_ScaleDamage(f32 x) {
    return x * emCommonData->damage_scale;
}

s32 Enemy_ClassifyDamageTier(f32 f) {
    EmCommonData* d = emCommonData;
    s32 r = 3;
    if (f < d->tier_threshold[0]) r = 0;
    else if (f < d->tier_threshold[1]) r = 1;
    else if (f < d->tier_threshold[2]) r = 2;
    return r;
}
