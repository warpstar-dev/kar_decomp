#include "types.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "game/emwork.h"
#include "game/enemy.h"
#include "game/lbcolanim.h"

void Enemy_AllocModelLists(EmWork* p) {
    p->joints = HSD_ObjAlloc(&enemy_parts_alloc_data);
    p->dobjs.list = HSD_ObjAlloc(&enemy_dobj_list_alloc_data);
    p->tobjs = HSD_ObjAlloc(&enemy_tobj_list_alloc_data);
}

/* Ported from the recovered C in refs/kar_wj (identical DOL); attribution: that project's authors. */

static char String__enemy_parts_model_dobj_num_over_d[0x28] = "enemy parts model dobj num over!(%d)\n";
static char String__emparts_c[] = "emparts.c";
static char String__enemy_parts_model_tobj_num_over_d[0x28] = "enemy parts model tobj num over!(%d)\n";
static char String__enemy_dobj_num_over_d[0x1C] = "enemy dobj num over!(%d)\n";

static inline HSD_DObj* DObjGetNext(HSD_DObj* d) {
    HSD_DObj* n;
    if (d) {
        n = d->next;
    } else {
        n = NULL;
    }
    return n;
}

/* Appends one joint's DObjs to the enemy's DObj list and their TObjs to its TObj list (the rider's twin is
 * Rider_SetupPart). */
static inline void emCacheDObjs(EmWork* anim, HSD_JObj** joints, u32 idx, HSD_JObj* jobj, s32* ndobj, s32* ntobj) {
    HSD_DObj* dobj;
    HSD_MObj* mobj;
    s32 n;
    HSD_TObj* tobj;

    dobj = HSD_JObjGetDObj(jobj);
    HSD_JObjGetFlags(jobj);
    joints[idx] = jobj;
    n = 0;
    while (dobj != NULL) {
        if (*ndobj >= 0x40) {
            OSReport(String__enemy_parts_model_dobj_num_over_d, anim->kind);
            __assert(String__emparts_c, 0x2A, "0");
        }
        anim->dobjs.list[*ndobj] = dobj;
        if (dobj != NULL) {
            mobj = dobj->mobj;
        } else {
            mobj = NULL;
        }
        if (mobj != NULL) {
            tobj = HSD_MObjGetTObj(mobj);
            hsdChangeClass(mobj, &caMObj);
            while (tobj != NULL) {
                if (*ntobj >= 0x3C) {
                    OSReport(String__enemy_parts_model_tobj_num_over_d, anim->kind);
                    __assert(String__emparts_c, 0x3A, "0");
                }
                anim->tobjs[*ntobj] = tobj;
                tobj = HSD_TObjGetNext(tobj);
                *ntobj += 1;
            }
        }
        dobj = DObjGetNext(dobj);
        *ndobj += 1;
        n++;
    }
    if (n >= 0x80) {
        OSReport(String__enemy_dobj_num_over_d, anim->kind);
        __assert(String__emparts_c, 0x4A, "0");
    }
}

/* Walks the enemy model's joint tree (depth first) into EmWork.joints and, for a model with display groups, caches
 * every joint's DObjs / TObjs; then clears the two saved joint aims. */
void Enemy_CacheParts(EmWork* anim)
{
    HSD_JObj* jobj;
    u32 jobj_count;
    s32 dobj_count;
    s32 tobj_count;

    jobj_count = 0;
    dobj_count = 0;
    jobj = anim->gobj->hsd_obj;
    tobj_count = 0;
    if (anim->data->model->count >= 0x20) {
        OSReport("enemy parts num over! %d\n", anim->kind);
        __assert(String__emparts_c, 0x58, "0");
    }
    while (jobj != NULL) {
        anim->joints[jobj_count] = jobj;
        if (&anim->data->model->parts != NULL) {
            emCacheDObjs(anim, anim->joints, jobj_count, jobj, &dobj_count, &tobj_count);
        }
        jobj_count++;
        if (!(HSD_JObjGetFlags(jobj) & 0x1000) && HSD_JObjGetChild(jobj) != NULL) {
            jobj = HSD_JObjGetChild(jobj);
        } else if (HSD_JObjGetNext(jobj) != NULL) {
            jobj = HSD_JObjGetNext(jobj);
        } else {
            HSD_JObj* par;
            while ((par = HSD_JObjGetParent(jobj), jobj = par) != NULL) {
                if (HSD_JObjGetNext(par) != NULL) {
                    jobj = HSD_JObjGetNext(par);
                    break;
                }
            }
        }
    }
    if (jobj_count != anim->data->model->count) {
        OSReport("enemy parts num not match!    kind:%d   parts_no:%d   parts_num:%d\n", anim->kind, jobj_count, anim->data->model->count);
        __assert(String__emparts_c, 0x7C, "0");
    }
    anim->aim[0].jobj = NULL;
    anim->aim[0].dir = anim->dir;
    anim->aim[0].up = anim->up;
    anim->aim[1].jobj = NULL;
    anim->aim[1].dir = anim->dir;
    anim->aim[1].up = anim->up;
}

static inline void initParts(EmWork* anim, EmPartsConfig* config) {
    s32 i;
    for (i = 0; i < 3; i++) {
        if (config->count[i] > 0xB) {
            OSReport("enemy parts model num over!\n");
            __assert(String__emparts_c, 0x96, "0");
        }
        anim->groups.vis[i] = TRUE;
        Enemy_HideDisplayGroupChannel(&anim->groups, i, &anim->dobjs);
    }
}

void Enemy_InitDisplayGroups(EmWork* anim)
{
    s32 i;
    s32 j;
    EmPartsConfig* config;
    s16 inactive;
    s16 invalid;

    EmModelDesc* desc = anim->data->model;
    anim->groups.cfg = &desc->parts;
    config = &desc->parts;
    initParts(anim, config);

    if (anim->groups.cfg != NULL) {
        inactive = -2;
        invalid = -1;
        for (j = 0; j < 3; j++) {
            for (i = 0; i < anim->groups.cfg->count[j]; i++) {
                anim->disp_group[i].cur = inactive;
                anim->disp_group[i].req = invalid;
            }
        }
        Enemy_ResetDisplayGroupStates(anim);
    }
}

void Enemy_ResetDisplayGroupStates(EmWork* p) {
    s32 i;
    s32 j;
    if (p->groups.cfg != NULL) {
        for (i = 0; i < 3; i++) {
            for (j = 0; j < p->groups.cfg->count[i]; j++) {
                Enemy_SetDisplayGroupState(p, j, -1);
            }
        }
    }
}

void Enemy_SetDisplayGroupState(EmWork* p, s32 group, s32 state) {
    s32 i;
    if (state != p->disp_group[group].cur) {
        p->disp_group[group].cur = state;
        for (i = 0; i < 3; i++) {
            Enemy_HideDisplayGroupChannel(&p->groups, i, &p->dobjs);
        }
    }
}

void Enemy_HideDisplayGroupChannel(EmModelGroups* groups, s32 ch, EmModelDObjs* model_dobjs)
{
    EmPartsIndexList* part;
    s32 i;
    s32 j;
    u8* dobjs;
    EmPartsGroup* entries;
    s32 k;

    entries = groups->cfg->groups[ch];
    if (entries != NULL) {
            for (i = 0; i < groups->cfg->count[ch]; i++) {
                for (j = 0; j < entries[i].count; j++) {
                    part = &entries[i].lists[j];
                    dobjs = part->indices;
                    for (k = 0; k < part->count; k++) {
                        HSD_DObjSetFlags(model_dobjs->list[dobjs[k]], 1);
                    }
                }
            }
            groups->vis[ch] = 0;
    }
}

/* clear / set HSD_DObj flag 1 on every DObj of display group ch (cf. Enemy_HideDisplayGroupChannel, the rider's
 * Rider_ShowDisplayGroupChannel / HideDisplayGroupChannel) and record it in groups.vis */
static inline void emPartsShow(EmWork* em, s32 ch)
{
    u8* indices;
    EmPartsIndexList* list;
    s32 outer;
    s32 middle;
    s32 inner;
    EmPartsGroup* group;

    if (em->groups.cfg != NULL && (group = em->groups.cfg->groups[ch]) != NULL) {
        for (outer = 0; outer < em->groups.cfg->count[ch]; outer++) {
            for (middle = 0; middle < group[outer].count; middle++) {
                list = &group[outer].lists[middle];
                indices = list->indices;
                for (inner = 0; inner < list->count; inner++, indices++) {
                    HSD_DObjClearFlags(em->dobjs.list[*indices], 1);
                }
            }
        }
        em->groups.vis[ch] = 1;
    }
}

static inline void emPartsHide(EmWork* em, s32 ch)
{
    u8* indices;
    EmPartsIndexList* list;
    s32 outer;
    s32 middle;
    s32 inner;
    EmPartsGroup* group;

    if (em->groups.cfg != NULL && (group = em->groups.cfg->groups[ch]) != NULL) {
        for (outer = 0; outer < em->groups.cfg->count[ch]; outer++) {
            for (middle = 0; middle < group[outer].count; middle++) {
                list = &group[outer].lists[middle];
                indices = list->indices;
                for (inner = 0; inner < list->count; inner++, indices++) {
                    HSD_DObjSetFlags(em->dobjs.list[*indices], 1);
                }
            }
        }
        em->groups.vis[ch] = 0;
    }
}

/* emPartsShow with list declared first: case 0's copy (its block is coloured first, so the declaration order shows) */
static inline void emPartsShow0(EmWork* em, s32 ch)
{
    EmPartsIndexList* list;
    u8* indices;
    s32 outer;
    s32 middle;
    s32 inner;
    EmPartsGroup* group;

    if (em->groups.cfg != NULL && (group = em->groups.cfg->groups[ch]) != NULL) {
        for (outer = 0; outer < em->groups.cfg->count[ch]; outer++) {
            for (middle = 0; middle < group[outer].count; middle++) {
                list = &group[outer].lists[middle];
                indices = list->indices;
                for (inner = 0; inner < list->count; inner++, indices++) {
                    HSD_DObjClearFlags(em->dobjs.list[*indices], 1);
                }
            }
        }
        em->groups.vis[ch] = 1;
    }
}

/* show display group `mode` (0..2) and hide the other two */
void Enemy_ShowLodParts(EmWork* em, s32 mode)
{
    switch (mode) {
    case 0:
        emPartsShow0(em, 0);
        emPartsHide(em, 1);
        emPartsHide(em, 2);
        break;
    case 1:
        emPartsHide(em, 0);
        emPartsShow(em, 1);
        emPartsHide(em, 2);
        break;
    case 2:
        emPartsHide(em, 0);
        emPartsHide(em, 1);
        emPartsShow(em, 2);
        break;
    }
}
