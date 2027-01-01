#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/animcmd.h"
#include "game/lbcolanim.h"
#include "game/rddata.h"
#include "game/rdwork.h"
#include "game/lbarealight.h"

struct Script;

void RiderColAnimScript_RequestEffect(RdWork* p, struct Script* s) {
    RiderScript_RequestEffect(p, s);
}

void RiderColAnimScript_PlaySFX(RdWork* p, struct Script* s) {
    RiderScript_PlaySFX(p, s);
}

/* the rider's colour animation commands from 0x19 */
RdAnimCmdDesc var_rdColAnimCommandTable[] = {
    { RiderColAnimScript_RequestEffect, NULL, 1 },
    { RiderColAnimScript_PlaySFX, NULL, 1 },
};

void Rider_RunStateColAnimCommand(void* a, void* b, s32 id) {
    id -= 0x19;
    var_rdColAnimCommandTable[id].run(a, b);
}

void Rider_SkipStateColAnimCommand(void* a, Script* s, s32 id) {
    RdAnimCmdDesc* e = &var_rdColAnimCommandTable[id - 0x19];
    if (e->skip != NULL) {
        e->skip(a, s);
    } else {
        s->cur += e->n;
    }
}

BOOL Rider_ApplyStateColAnim(RdWork* p, s32 a, s32 b) {
    return lbcolanim_Apply(&p->colanim.s[1], stc_rdDataCommon->colanim_scripts, a, b) != 0;
}

BOOL Rider_ApplyColAnim(RdWork* p, s32 a, s32 b) {
    return lbcolanim_Apply(&p->colanim.s[0], stc_rdDataCommon->colanim_scripts, a, b) != 0;
}

void Rider_RestoreColAnim(RdWork* p) {
    lbcolanim_Reset(&p->colanim.s[0]);
    if (clobject_GetLinkedEffectiveState(p->coll) == 2) {
        lbcolanim_Apply(&p->colanim.s[0], stc_rdDataCommon->colanim_scripts, 2, 0);
    }
    if (clobject_GetLinkedEffectiveState(p->coll) == 1) {
        lbcolanim_Apply(&p->colanim.s[0], stc_rdDataCommon->colanim_scripts, 3, 0);
    }
    if (rdKindDescTable[p->kind]->restore_colanim != NULL) {
        rdKindDescTable[p->kind]->restore_colanim(p);
    }
}

void Rider_ResetColAnim(RdWork* p, s32 id) {
    if (id == p->colanim.s[0].id) {
        Rider_RestoreColAnim(p);
    }
}

void Rider_ResetStateColAnim(RdWork* p) {
    lbcolanim_ResetState(&p->colanim);
    if (rdKindDescTable[p->kind]->restore_colanim != NULL) {
        rdKindDescTable[p->kind]->restore_colanim(p);
    }
}

void Rider_StateColAnimThink(RdWork* p) {
    void* f;
    if (&p->colanim.s[1] == Rider_GetTopColAnimSlot(p)) {
        f = Rider_RunStateColAnimCommand;
    } else {
        f = Rider_SkipStateColAnimCommand;
    }
    while (lbcolanim_Think(p, &p->colanim.s[1], f) != 0) {
        Rider_ResetStateColAnim(p);
    }
}

static inline void loopA(RdWork* p) {
    void* f;
    if (&p->colanim.s[0] == Rider_GetTopColAnimSlot(p)) {
        f = Rider_RunStateColAnimCommand;
    } else {
        f = Rider_SkipStateColAnimCommand;
    }
    while (lbcolanim_Think(p, &p->colanim.s[0], f) != 0) {
        Rider_RestoreColAnim(p);
    }
}
void Rider_ColAnimThink(RdWork* p) {
    loopA(p);
    Rider_StateColAnimThink(p);
}

Script2* Rider_GetTopColAnimSlot(RdWork* d) {
    return lbcolanim_GetTopSlot(&d->colanim);
}

s32 Rider_GetColAnimId(RdWork* p) {
    Script2* e = lbcolanim_GetTopSlot(&p->colanim);
    if (e != NULL) {
        return e->id;
    }
    return 0;
}

void Rider_ResetAllColAnim(RdWork* d) {
    lbcolanim_ResetAll(&d->colanim);
}

s32 Rider_GetColAnimPrio(RdWork* p) {
    Script2* e = lbcolanim_GetTopSlot(&p->colanim);
    if (e != NULL) {
        return e->prio;
    }
    return 0;
}

void Rider_FreeColAnim(RdWork* d) {
    lbcolanim_Free(&d->colanim);
}

void Rider_ResolveColAnim(RdWork* p, s32 arg) {
    Script2 info;
    Mtx buf;
    Vec3 v;
    GXColor a;
    u8 c;
    Script2* ip;

    Rider_GetOrientationMtx(p, buf);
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

void Rider_ClearCurrentColAnim(RdWork* d) {
    lbcolanim_ClearCurrent(&d->colanim);
}
