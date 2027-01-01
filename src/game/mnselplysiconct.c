#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnSetSelplySiconCtSlots(s8 idx, s8* c) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.sicon.gobj[idx];
    MnSelplyCtSiconPanel* u;

    if (g != NULL) {
        u = g->user_data;
        u->slots[0] = c[0];
        u->slots[1] = c[1];
        u->slots[2] = c[2];
        u->slots[3] = c[3];
        u->cur = 0;
        u->timer = 0x2D;
    }
}

void mnCycleSelplySiconCtSlot(HSD_GObj* g) {
    MnSelplyCtSiconPanel* u = g->user_data;
    s8 cur;
    s8 i;
    s8 j;
    s8 v;

    if (u->timer > 0) {
        cur = u->cur;
        i = cur;
        if (u->port != mnGetSelplyCursor5CtIcon(u->slots[cur])) {
            u->timer = 0;
            while (1) {
                i++;
                if (i > 3) {
                    i = 0;
                }
                v = u->slots[i];
                if (i == u->cur) {
                    return;
                }
                if (v != -1 && u->port == mnGetSelplyCursor5CtIcon(v)) {
                    break;
                }
            }
            u->cur = i;
            u->timer = 0x2D;
        } else {
            if (--u->timer <= 0) {
                while (1) {
                    i++;
                    if (i > 3) {
                        i = 0;
                    }
                    v = u->slots[i];
                    if (i == u->cur) {
                        return;
                    }
                    if (v != -1 && u->port == mnGetSelplyCursor5CtIcon(v)) {
                        break;
                    }
                }
                j = cur;
                while (1) {
                    j--;
                    if (j < 0) {
                        j = 3;
                    }
                    if (j == cur) {
                        return;
                    }
                    if (u->slots[j] != -1 && u->port == mnGetSelplyCursor5CtIcon(u->slots[j])) {
                        break;
                    }
                }
                mnGXLinkSelplyCursor5CtAfter(u->slots[cur], u->slots[j]);
                u->cur = i;
                u->timer = 0x2D;
            }
        }
    }
}

void mnSelplySiconCtThink(HSD_GObj* g) {
    mnCycleSelplySiconCtSlot(g);
}

void mnLoadSelplySiconCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.sicon, "ScMenSelplySiconCt_scene_models", 0);
}

void mnCreateSelplySiconCt(s8 ckind, s8 idx) {
    MnGlobal* d = mnGetGlobal();
    MnSiconSet* s = &d->selplyct.sicon;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnSelplyCtSiconPanel* mn;
    Vec3 pos;
    Vec3 scale;

    g = mnCreateGObj((*s->scene_models)->joint, 1, 0);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelplySiconCtThink, 1);
    mnAddAnim(jobj, *s->scene_models, ckind, 0.0f);
    mn = mnAddElementData(g, 0x58);
    mn->ckind = ckind;
    mn->port = idx;
    mn->slots[0] = -1;
    mn->slots[1] = -1;
    mn->slots[2] = -1;
    mn->slots[3] = -1;
    mn->cur = 0;
    mn->timer = 0;
    CitySelect_GetIconPos(idx, &pos);
    HSD_JObjSetTranslate(g->hsd_obj, &pos);
    mnGetSelplyIposCtScale(&scale);
    HSD_JObjSetScale(jobj, &scale);
    s->gobj[idx] = g;
}

static inline void removeOne(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.sicon.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplySiconCt(void) {
    s32 i;

    for (i = 0; i < 20; i++) {
        removeOne(i);
    }
}
