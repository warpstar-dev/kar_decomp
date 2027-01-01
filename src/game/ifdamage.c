#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifShowDamage(s32 idx) {
    IfWork* w;
    s32 i;
    IfDamageSceneSet* s;
    w = ifGetWork();
    s = &w->damage;
    for (i = 0; i < 8; i++) {
        if (s->gobj[idx][i] != NULL) {
            ifSetVisible(s->gobj[idx][i]);
        }
    }
}

void ifHideDamage(s32 idx) {
    IfWork* w;
    s32 i;
    IfDamageSceneSet* s;
    w = ifGetWork();
    s = &w->damage;
    for (i = 0; i < 8; i++) {
        if (s->gobj[idx][i] != NULL) {
            ifSetHidden(s->gobj[idx][i]);
        }
    }
}

void ifDamageThink(HSD_GObj* gobj) {
    IfDamageSceneSet* s = &ifGetWork()->damage;
    HSD_JObj* jobj = gobj->hsd_obj;
    IfData* ud = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    ud->u.damage.frame++;
    if (ud->u.damage.frame == 0x12) {
        JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 0.0f);
    }
    if (ud->u.damage.frame == 0x72) {
        JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 1.0f);
        JObj_SetAllAOBJRateByFlags(jobj, 0x400, 0.0f);
    }
    if (ud->u.damage.frame >= 0x78) {
        ifDestroyGObj(gobj);
        if (s->gobj[ud->player][ud->u.damage.slot] != NULL) {
            s->gobj[ud->player][ud->u.damage.slot] = NULL;
        }
    }
}

void ifLoadDamageSceneModels(void) {
    IfDamageSceneSet* s;
    struct HSD_Archive** arch;

    s = &ifGetWork()->damage;
    arch = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &s->p_models, "ScInfDamageP_scene_models", &s->e_models, "ScInfDamageE_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &s->p_models, "ScInfDamageP2_scene_models", &s->e_models, "ScInfDamageE2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &s->p_models, "ScInfDamageP4_scene_models", &s->e_models, "ScInfDamageE4_scene_models", 0);
        break;
    }
}

static inline void removeSlot(IfDamageSceneSet* s, s32 a, s32 n)
{
    ifDestroyGObj((struct HSD_GObj*)s->gobj[a][n]);
    s->gobj[a][n] = NULL;
}
u8 ifHitIconRiderFrameTable[] = {
    0, 1, 2, 7, 3, 5, 6, 4, 8, 9, 10, 11, 12, 17, 13, 15, 16, 14, 18, 19, 20, 21, 22, 27, 23, 25, 26, 24, 28, 29, 0, 0,
};
u8 ifHitIconEnemyFrameTable[] = { 17, 17, 14, 14, 16, 4, 13, 13, 12, 11, 5, 6, 3, 8, 18, 0, 15, 15, 10, 10, 2, 9, 7, 1 };

void ifCreateHitIconElement(s32 a, s32 b, s32 c, s32 d) {
    IfDamageSceneSet* s = &ifGetWork()->damage;
    DynamicModelDesc** desc;
    s32 v;
    s32 i;
    f32 x;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    s32 max;
    IfData* data;
    s32 n;

    if (a >= 4 || b >= 4) {
        return;
    }
    if (c != 0) {
        desc = s->e_models;
        if (d == 0x4D) {
            d = 0x13;
        } else if (d == 0x4C) {
            d = 0x14;
        } else if (d > 0x47) {
            return;
        } else {
            d = ifHitIconEnemyFrameTable[d % 24];
        }
        if (d < 0x13) {
            goto find_free;
        }
    } else {
        desc = s->p_models;
        d = ifHitIconRiderFrameTable[d];
    }
    for (n = 0; n < 8; n++) {
        if (s->gobj[a][n] != NULL &&
            ((IfData*) s->gobj[a][n]->user_data)->u.damage.var_icon_kind == d) {
            removeSlot(s, a, n);
            goto create;
        }
    }
find_free:
    for (n = 0; n < 8; n++) {
        if (s->gobj[a][n] == NULL) {
            break;
        }
    }
    if (n == 8) {
        max = 0;
        n = 0;
        for (i = 0; i < 8; i++) {
            v = ((IfData*) s->gobj[a][n]->user_data)->u.damage.frame;
            if (max < v) {
                n = i;
                max = v;
            }
        }
        removeSlot(s, a, n);
    }
create:
    gobj = s->gobj[a][n] = ifCreatePlayerElement(b, (*desc)->joint);
    HSD_GObjGXLinkChange(gobj, 0x15, 0);
    HSD_GObj_SetupProc((HSD_GObj*)gobj, ifDamageThink, 0x14);
    data = ifAddData((struct HSD_GObj*)gobj, 0x3A, a, b);
    data->u.damage.slot = n;
    data->u.damage.var_icon_kind = d;
    data->u.damage.frame = 0;
    jobj = gobj->hsd_obj;
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    x = HSD_JObjGetTranslationX(jobj);
    switch (gmGetPlyViewNum()) {
    case 1:
        x = 5.0f * (f32)n + x;
        break;
    case 2:
        x = 4.0f * (f32)n + x;
        break;
    default:
        x = 3.0f * (f32)n + x;
        break;
    }
    HSD_JObjSetTranslateX(jobj, x);
    JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex((HSD_GObj*)gobj, 2), d);
}

void ifDestroyAllDamage(void) {
    IfDamageSceneSet* q;
    u8* p;
    s32 i;
    s32 j;
    p = (u8*)&ifGetWork()->damage;
    for (i = 0; i < 4; i++) {
        for (j = 0, q = (IfDamageSceneSet*)p; j < 8; j++) {
            if (q->gobj[0][0] != NULL) {
                ifDestroyGObj(q->gobj[0][0]);
                q->gobj[0][0] = NULL;
            }
            q = (IfDamageSceneSet*)((u8*)q + 4);
        }
        p += 0x20;
    }
}
