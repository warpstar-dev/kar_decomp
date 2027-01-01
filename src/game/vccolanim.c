/* the machine's colour animation */
#include "types.h"
#include "game/machine.h"
#include "game/animcmd.h"
#include "game/lbcolanim.h"
#include "game/vcwork.h"
#include "game/vcdata.h"
#include "dolphin/mtxtypes.h"
#include "game/gmglobal.h"
#include "game/lbarealight.h"

void vcColAnimScript_RequestEffect(struct VcWork* p, struct Script* s) {
    MachineScript_RequestEffect(p, s);
}

void vcColAnimScript_PlaySFX(struct VcWork* p, struct Script* s) {
    MachineScript_PlaySFX(p, s);
}

/* the machine's colour animation commands from 0x19 */
VcAnimCmdDesc var_vcColAnimCommandTable[] = {
    { vcColAnimScript_RequestEffect, NULL, 1 },
    { vcColAnimScript_PlaySFX, NULL, 1 },
};

void vcColAnimScript_RunCmd(void* a, void* b, s32 id) {
    id -= 0x19;
    var_vcColAnimCommandTable[id].run(a, b);
}

void vcColAnimScript_SkipCmd(void* a, Script* s, s32 id) {
    VcAnimCmdDesc* e = &var_vcColAnimCommandTable[id - 0x19];
    if (e->skip != NULL) {
        e->skip(a, s);
    } else {
        s->cur += e->n;
    }
}

BOOL vcApplyStateColAnim(VcWork* p, s32 a, s32 b) {
    return lbcolanim_Apply(&p->colanim.s[1], stc_vcDataCommon->colanim_scripts, a, b) != 0;
}

BOOL vcApplyActionColAnim(VcWork* p, s32 a, s32 b) {
    return lbcolanim_Apply(&p->colanim.s[2], stc_vcDataCommon->colanim_scripts, a, b) != 0;
}

BOOL vcApplyColAnim(VcWork* p, s32 a, s32 b) {
    return lbcolanim_Apply(&p->colanim.s[0], stc_vcDataCommon->colanim_scripts, a, b) != 0;
}

inline s32 vcGetColAnimId(Script2* s)
{
    return s->id;
}

void vcUpdateColAnim(VcWork* p) {
    lbcolanim_Reset(&p->colanim.s[0]);
    if (p->trail_force) {
        lbcolanim_Apply(&p->colanim.s[0], stc_vcDataCommon->colanim_scripts, 0x19, 0);
    }
    vcRefreshStatColAnim(p);
    vcApplyTempEffectColAnims(p);
    if (p->heal_frames != 0) {
        lbcolanim_Apply(&p->colanim.s[0], stc_vcDataCommon->colanim_scripts, 5, 0);
    }
    if (vcIsHPLow(p) != 0) {
        lbcolanim_Apply(&p->colanim.s[0], stc_vcDataCommon->colanim_scripts, 0x30, 0);
    }
    if (p->candy) {
        lbcolanim_Apply(&p->colanim.s[0], stc_vcDataCommon->colanim_scripts, 6, 0);
    }
    if (clobject_GetEffectiveState(p->coll) == 1) {
        lbcolanim_Apply(&p->colanim.s[0], stc_vcDataCommon->colanim_scripts, 3, 0);
    }
    if (clobject_GetEffectiveState(p->coll) == 2) {
        lbcolanim_Apply(&p->colanim.s[0], stc_vcDataCommon->colanim_scripts, 2, 0);
    }
    if (vcKindDescTable[p->kind]->restore_colanim != NULL) {
        vcKindDescTable[p->kind]->restore_colanim(p);
    }
}

void vcEndColAnim(VcWork* p, s32 st) {
    if (st == p->colanim.s[0].id) {
        vcUpdateColAnim(p);
    }
}

void vcResetStateColAnim(VcWork* d) {
    lbcolanim_Reset(&d->colanim.s[1]);
}

void vcResetActionColAnim(VcWork* d) {
    lbcolanim_Reset(&d->colanim.s[2]);
}

void vcStateColAnimThink(VcWork* p) {
    void* f;
    if (&p->colanim.s[1] == vcGetTopColAnimSlot(p)) {
        f = vcColAnimScript_RunCmd;
    } else {
        f = vcColAnimScript_SkipCmd;
    }
    while (lbcolanim_Think(p, &p->colanim.s[1], f) != 0) {
        lbcolanim_Reset(&p->colanim.s[1]);
    }
}

void vcActionColAnimThink(VcWork* p) {
    void* f;
    if (&p->colanim.s[2] == vcGetTopColAnimSlot(p)) {
        f = vcColAnimScript_RunCmd;
    } else {
        f = vcColAnimScript_SkipCmd;
    }
    while (lbcolanim_Think(p, &p->colanim.s[2], f) != 0) {
        lbcolanim_Reset(&p->colanim.s[2]);
    }
}

static inline void loopA(VcWork* p) {
    void* f;

    if (&p->colanim.s[0] == vcGetTopColAnimSlot(p)) {
        f = vcColAnimScript_RunCmd;
    } else {
        f = vcColAnimScript_SkipCmd;
    }
    while (lbcolanim_Think(p, &p->colanim.s[0], f) != 0) {
        vcUpdateColAnim(p);
    }
}

void vcColAnimThink(VcWork* p) {
    loopA(p);
    vcStateColAnimThink(p);
    vcActionColAnimThink(p);
}

Script2* vcGetTopColAnimSlot(VcWork* d) {
    return lbcolanim_GetTopSlot(&d->colanim);
}

void vcResetAllColAnim(VcWork* d) {
    lbcolanim_ResetAll(&d->colanim);
}

s32 vcGetColAnimPrio(VcWork* p) {
    Script2* e = lbcolanim_GetTopSlot(&p->colanim);
    if (e != NULL) {
        return e->prio;
    }
    return 0;
}

void vcFreeColAnim(VcWork* d) {
    lbcolanim_Free(&d->colanim);
}

void vcResolveColAnim(VcWork* p, s32 arg) {
    Script2 info;
    Mtx buf;
    Vec3 v;
    GXColor a;
    u8 c;
    Script2* ip;

    vcGetBaseMtx(p, buf);
    if (lbarealight_GetUserDifA(p->light_user, &a, &v, &c) != 0) {
        info.color_on = 0;
        info.col1 = a;
        info.vec = v;
        info.light_on = 1;
        info.alpha_light = 1;
        info.var_light_color_changed = 1;
        ip = &info;
    } else {
        ip = NULL;
    }
    lbcolanim_Resolve(&p->colanim, buf, ip, arg);
}

void vcClearCurrentColAnim(VcWork* d) {
    lbcolanim_ClearCurrent(&d->colanim);
}

void vcSetSkidColAnim(VcWork* p, f32 f) {
    if (f) {
        if (!p->skid_colanim_on) {
            lbcolanim_Apply(&p->colanim.s[0], stc_vcDataCommon->colanim_scripts, 0x18, 0);
            p->skid_colanim_on = 1;
        }
    } else if (p->skid_colanim_on) {
        if (p->colanim.s[0].id == 0x18) {
            vcUpdateColAnim(p);
        }
        p->skid_colanim_on = 0;
    }
}

void vcRefreshStatColAnim(VcWork* p) {
    f32 best = 0.0f;
    s32 i;
    s32 prev;
    s32 idx;
    u8* row;
    Col4f c;

    for (i = 0; i < 9; i++) {
        if (p->stats.a[i] > best) {
            best = p->stats.a[i];
            idx = i;
        }
    }
    if (best > 0.0f) {
        prev = p->last_patch_stat;
        if (prev != -1 && prev != idx && p->stats.a[prev] == best) {
            idx = prev;
        }
        row = stc_vcDataCommon->stat_rows[idx].color;
        c.v[0] = row[0] / 255.0f;
        c.v[1] = row[1] / 255.0f;
        c.v[2] = row[2] / 255.0f;
        c.v[3] = row[3] / 255.0f * (best / gmGetPatchMax());
        lbcolanim_Start(&p->colanim.s[0], stc_vcDataCommon->colanim_scripts, 0x25, 0, &c, NULL);
    } else if (vcGetColAnimId(&p->colanim.s[0]) == 0x25) {
        vcUpdateColAnim(p);
    }
}
