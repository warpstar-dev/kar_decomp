#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/particle.h"
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbarchive.h"
#include "game/efdata.h"
#include "game/efglobal.h"
#include "game/effect.h"
#include "game/efanime.h"
#include "game/lbquake.h"
#include "game/efrequest.h"
#include "game/efcontrol.h"

s32 efInstallBankGroup(struct HSD_Archive* ar, s32 kind, char* n1, char* n2, char* n3, char* n4) {
    void* a;
    void* b;
    void* c;
    void* d;
    if (ar != NULL) {
        lbArchive_LoadSections(ar, &a, n1, &b, n2, &c, n3, &d, n4, 0);
        return efInitBankGroup(kind, a, b, c, d);
    }
    return 0;
}

s32 efInstallBankGroupReloc(struct HSD_Archive* ar, s32 kind, char* n1, char* n2, char* n3, char* n4) {
    void* a;
    void* b;
    void* c;
    void* d;
    if (ar != NULL) {
        lbArchive_LoadSections(ar, &a, n1, &b, n2, &c, n3, &d, n4, 0);
        psInitDataBankLocate(a, b, d);
        return efInitBankGroup(kind, a, b, c, d);
    }
    return 0;
}

/* Effect groups: allocation, link numbers, current group, per-owner effect helpers. efAllocGroupWithLink's allocator is
 * efAllocGroup itself, auto-inlined. */

s32 efResolveModelData(struct HSD_Archive* ar, s32 kind) {
    void* a;
    if (ar != NULL) {
        lbArchive_LoadSections(ar, &a, "efModelData", 0);
        return efInstallModelData(kind, a);
    }
    return 0;
}

s32 efIsEffectKeyActive(u64 id) {
    return effect_FindEntryByOwnerKey(id, NULL) != NULL;
}

s32 efIsKeyAlive(u64 id) {
    EfObj* o = effect_FindEntryByOwnerKey(id, NULL);
    if (o != NULL) {
        if (o->is_model) {
            return 1;
        }
        if (o->u.gen.gp == NULL || (0.0f == o->u.gen.gp->random && o->u.gen.gp->genLife <= 1)) {
            return 0;
        }
        return 1;
    }
    return 0;
}

void efDestroyByKey(u64 id) {
    EfObj* prev;
    EfObj* o = effect_FindEntryByOwnerKey(id, &prev);
    if (o != NULL) {
        effect_DestroyEntry(o, prev, 0);
    }
}

void efKillByKey(u64 id) {
    EfObj* prev;
    EfObj* o = effect_FindEntryByOwnerKey(id, &prev);
    s32 i;
    if (o != NULL) {
        effect_DestroyEntry(o, prev, 1);
    }
    for (i = 0; i < 32; i++) {
        efGlobal.cur[i] = NULL;
        o = efGlobal.effect_top[i];
        while (o != NULL) {
            prev = efGlobal.cur[i];
            efGlobal.cur[i] = o;
            if (o->parent == o) {
                effect_DestroyEntry(o, prev, 1);
            }
            if (efGlobal.cur[i] == NULL) {
                o = efGlobal.effect_top[i];
                if (o == NULL) {
                    break;
                }
            } else {
                o = efGlobal.cur[i]->next;
            }
        }
    }
}

void efDestroyGroup(s32 group) {
    EfObj* prev;
    EfObj* o;
    s32 i;
    if (group == -1) {
        __assert("eflib.c", 0xEB, "group!=EfGroup_None");
    }
    for (i = 0; i < 32; i++) {
        efGlobal.cur[i] = NULL;
        o = efGlobal.effect_top[i];
        while (o != NULL) {
            prev = efGlobal.cur[i];
            efGlobal.cur[i] = o;
            if (o->group == group) {
                effect_DestroyEntry(o, prev, 0);
            }
            if (efGlobal.cur[i] == NULL) {
                o = efGlobal.effect_top[i];
                if (o == NULL) {
                    break;
                }
            } else {
                o = efGlobal.cur[i]->next;
            }
        }
    }
}

void efKillGroup(s32 group) {
    EfObj* prev;
    EfObj* o;
    s32 i;
    if (group == -1) {
        __assert("eflib.c", 0x10B, "group!=EfGroup_None");
    }
    for (i = 0; i < 32; i++) {
        efGlobal.cur[i] = NULL;
        o = efGlobal.effect_top[i];
        while (o != NULL) {
            prev = efGlobal.cur[i];
            efGlobal.cur[i] = o;
            if (o->group == group) {
                effect_DestroyEntry(o, prev, 1);
            }
            if (efGlobal.cur[i] == NULL) {
                o = efGlobal.effect_top[i];
                if (o == NULL) {
                    break;
                }
            } else {
                o = efGlobal.cur[i]->next;
            }
        }
    }
}

/* release a particle link number (efFreeGroup). A plain static compiled here, as its assert line (0x140, between
 * efKillGroup's 0x10B and the allocator's 0x15B) places it: its condition text takes its .data slot ahead of
 * "ix!=efGlobal.group_ix". */
static void efLinkFree(s32 link) {
    u32 flag;
    if (link >= 2 && link <= 0x1F) {
        flag = 1 << (link - 2);
        if (!(efGlobal.ps_link_used & flag)) {
            __assert("eflib.c", 0x140, "(efGlobal.ps_link_used & flag)");
        }
        efGlobal.ps_link_used &= ~flag;
    }
}

s32 efAllocGroup(void) {
    EfGlobal* m = &efGlobal;
    s16 last = m->group_ix;
    s32 ix;
    s32 idx;
    for (ix = last + 1; ix < 0x200; ix++) {
        idx = ix + 5;
        if (!efGlobal.tbl[idx].used) {
            break;
        }
    }
    if (ix == 0x200) {
        for (ix = 0; ix < last; ix++) {
            idx = ix + 5;
            if (!efGlobal.tbl[idx].used) {
                break;
            }
        }
    }
    if (ix == last) {
        __assert("eflib.c", 0x15B, "ix!=efGlobal.group_ix");
    }
    m->tbl[idx].used = 1;
    m->tbl[idx].linkNo = 0;
    m->tbl[idx].only = 0;
    m->group_ix = ix;
    efGlobal.group_count++;
    efShowGroupLink(idx);
    return idx;
}

static inline s32 efBitAlloc(void) {
    u32 mask = efGlobal.ps_link_used;
    s32 j;
    u32 bit;
    for (j = 0; j < 29; j++) {
        bit = 1 << j;
        if (!(mask & bit)) {
            efGlobal.ps_link_used |= bit;
            return j + 2;
        }
    }
    return 0;
}

s32 efAllocGroupWithLink(void) {
    s32 idx = efAllocGroup();
    efGlobal.tbl[(s32)idx].linkNo = efBitAlloc();
    efShowGroupLink(idx);
    return idx;
}

static inline s32 efEntValid(s32 i) {
    s32 r = 0;
    if (i >= 0 && i < Ef_Group_Auto_Num) {
        r = 1;
    }
    return r;
}

void efFreeGroup(s32 idx) {
    EfGlobal* m;
    if (!efEntValid(idx - 5)) {
        OSReport("can t free group = %d\n", idx);
        __assert("eflib.c", 0x182, "ix>=0&&ix<Ef_Group_Auto_Num");
    }
    m = &efGlobal;
    m->tbl[idx].used = 0;
    efLinkFree(m->tbl[idx].linkNo);
    efGlobal.group_count--;
}

void efSetQuakeScale(u64 id, f32 a, f32 b) {
    EfObj* o = effect_FindEntryByOwnerKey(id, NULL);
    if (o != NULL) {
        lbQuakeSetSrcScale(o->quake_src, a, b);
    }
}

void efSetQuakePos(u64 id, Vec3* v) {
    EfObj* o = effect_FindEntryByOwnerKey(id, NULL);
    if (o != NULL) {
        lbQuakeSetSrcPos(o->quake_src, v);
    }
}

s32 efGetAnimEndFrameByKey(u64 id) {
    EfObj* o = effect_FindEntryByOwnerKey(id, NULL);
    if (o != NULL && o->is_model) {
        return efModelGetAnimEndFrame(o->u.gobj);
    }
    return 0;
}

void efHoldAnimByKey(u64 id) {
    EfObj* p = effect_FindEntryByOwnerKey(id, NULL);
    if (p != NULL) {
        p->var_anim_held = 1;
    }
}

void efReleaseAnimByKey(u64 id) {
    EfObj* p = effect_FindEntryByOwnerKey(id, NULL);
    if (p != NULL) {
        p->var_anim_held = 0;
    }
}

void efSetCurrentGroup(s32 group) {
    efGlobal.cur_group = group;
}

void efClearCurrentGroup(void)
{
    efGlobal.cur_group = 0;
}

void efShowGroupLink(s32 group) {
    s32 ok = 0;
    s16 t;
    if (group > EfGroup_None && group < EfGroup_Max) {
        ok = 1;
    }
    if (ok == 0) {
        __assert("eflib.c", 0x213, "group>EfGroup_None&&group<EfGroup_Max");
    }
    if (group != 0) {
        efGlobal.tbl[group].var_hidden = 0;
        t = efGlobal.tbl[group].linkNo;
        if (t != 0) {
            efGlobal.dispLinkMask |= 1 << t;
        }
    }
}

void efSetGroupOnlyCObj(s32 group, struct HSD_CObj* x) {
    s32 ok = 0;
    if (group > EfGroup_None && group < EfGroup_Max) {
        ok = 1;
    }
    if (ok == 0) {
        __assert("eflib.c", 0x235, "group>EfGroup_None&&group<EfGroup_Max");
    }
    if (group != 0) {
        efGlobal.tbl[group].only = x;
    }
}

void efSetCopybombCamAlpha(u64 id, f32 alpha) {
    EfObj* p = effect_FindEntryByOwnerKey(id, NULL);
    EfUser* q;
    if (p != NULL && p->kind == EfKind_CopybombCam) {
        q = p->u.gobj->user_data;
        if (q != NULL) {
            q->fade.alpha = alpha;
            efCopybombCam_SetFadeAlpha(p->u.gobj);
        }
    }
}

void efSetOnpucamAlpha(u64 id, f32 alpha) {
    EfObj* p = effect_FindEntryByOwnerKey(id, NULL);
    EfUser* q;
    if (p != NULL && p->kind == EfKind_Onpucam) {
        q = p->u.gobj->user_data;
        if (q != NULL) {
            q->fade.alpha = alpha;
            efOnpucam_SetFadeAlpha(p->u.gobj);
        }
    }
}

void efSetPtclHidden(s32 ptclHidden) {
    efGlobal.ptclHidden = ptclHidden;
}

void efSetModelHidden(s32 modelHidden) {
    efGlobal.modelHidden = modelHidden;
}

s32 efIsPtclHidden(void) {
    return efGlobal.ptclHidden;
}

s32 efIsModelHidden(void) {
    return efGlobal.modelHidden;
}
