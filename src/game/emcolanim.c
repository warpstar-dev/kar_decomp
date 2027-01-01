#include "types.h"
#include "game/emwork.h"
#include "game/animcmd.h"
#include "game/lbcolanim.h"
#include "game/enemy.h"

void EnemyColAnimScript_RequestEffect(EmWork* p, Script* s) {
    EnemyScript_RequestEffect(p, s);
}

void EnemyColAnimScript_PlaySFX(struct EmWork* p, struct Script* s) {
    EnemyScript_PlaySFX(p, s);
}

/* the enemy's colour animation commands from 0x19 */
EmAnimCmdDesc var_emColAnimCommandTable[] = {
    { EnemyColAnimScript_RequestEffect, NULL, 1 },
    { EnemyColAnimScript_PlaySFX, NULL, 1 },
};

void EnemyColAnimScript_RunCmd(void* a, void* b, s32 id) {
    id -= 0x19;
    var_emColAnimCommandTable[id].run(a, b);
}

void EnemyColAnimScript_SkipCmd(void* a, Script* s, s32 id) {
    EmAnimCmdDesc* e = &var_emColAnimCommandTable[id - 0x19];
    if (e->skip != NULL) {
        e->skip(a, s);
    } else {
        s->cur += e->n;
    }
}

void Enemy_ApplyColAnim(EmWork* p, s32 a, s32 b) {
    lbcolanim_Apply(&p->colanim.s[0], stc_emDataAll->colanims, a, b);
}

void Enemy_ResetColAnim(EmWork* d) {
    lbcolanim_Reset(&d->colanim.s[0]);
}

void Enemy_ColAnimThink(EmWork* p) {
    void* f;

    f = (&p->colanim.s[0] == Enemy_GetTopColAnimSlot(p)) ? (void*)EnemyColAnimScript_RunCmd : (void*)EnemyColAnimScript_SkipCmd;
    while (lbcolanim_Think(p, &p->colanim.s[0], f) != 0) {
        lbcolanim_Reset(&p->colanim.s[0]);
    }
}

Script2* Enemy_GetTopColAnimSlot(EmWork* p) {
    return lbcolanim_GetTopSlot(&p->colanim);
}

void Enemy_ResetAllColAnim(EmWork* d) {
    lbcolanim_ResetAll(&d->colanim);
}

void Enemy_FreeColAnim(EmWork* d) {
    lbcolanim_Free(&d->colanim);
}

void Enemy_ResolveColAnim(EmWork* p, u32 pass) {
    lbcolanim_Resolve(&p->colanim, 0, 0, pass);
}
