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

void mnSetSelplySiconSlots(s8 idx, s8* order)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.sicon.gobj[idx];
    MnSelplySiconPanel* d;
    if (g != NULL) {
        d = g->user_data;
        d->slots[0] = order[0];
        d->slots[1] = order[1];
        d->slots[2] = order[2];
        d->slots[3] = order[3];
        d->cur = 0;
        d->timer = 0x2D;
    }
}

void mnCycleSelplySiconSlot(HSD_GObj* g)
{
    s8 j;
    MnSelplySiconPanel* d;
    s8 cur;
    s8 i;
    s8 v;

    d = g->user_data;
    if (d->timer > 0) {
        cur = d->cur;
        i = cur;
        if (d->icon != mnGetSelplyCursor5Icon(d->slots[cur])) {
            d->timer = 0;
            while (TRUE) {
                i++;
                if (i > 3) {
                    i = 0;
                }
                v = d->slots[i];
                if (i == d->cur) {
                    return;
                }
                if (v != -1 && d->icon == mnGetSelplyCursor5Icon(v)) {
                    d->cur = i;
                    d->timer = 0x2D;
                    return;
                }
            }
        } else {
            if (--d->timer <= 0) {
                while (TRUE) {
                    i++;
                    if (i > 3) {
                        i = 0;
                    }
                    v = d->slots[i];
                    if (i == d->cur) {
                        return;
                    }
                    if (v != -1 && d->icon == mnGetSelplyCursor5Icon(v)) {
                        break;
                    }
                }
                j = cur;
                while (TRUE) {
                    j--;
                    if (j < 0) {
                        j = 3;
                    }
                    if (j == cur) {
                        return;
                    }
                    if (d->slots[j] != -1 && d->icon == mnGetSelplyCursor5Icon(d->slots[j])) {
                        mnGXLinkSelplyCursor5After(d->slots[cur], d->slots[j]);
                        d->cur = i;
                        d->timer = 0x2D;
                        return;
                    }
                }
            }
        }
    }
}

void mnSelplySiconThink(HSD_GObj* gobj)
{
    mnCycleSelplySiconSlot(gobj);
}

void mnLoadSelplySiconSceneModels(void)
{
    MnGlobal* m = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &m->selply.sicon, "ScMenSelplySicon_scene_models", 0);
}

extern char String__jobj_flags_JOBJ_USE_QUATERNION__24[];

void mnCreateSelplySicon(s8 ckind, s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    MnSiconSet* s = &m->selply.sicon;
    HSD_GObj* g = mnCreateGObj((*s->scene_models)->joint, 1, 0);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplySiconPanel* d;
    Vec3 pos;
    Vec3 scale;
    HSD_GObj_SetupProc(g, mnSelplySiconThink, 1);
    mnAddAnim(jobj, *s->scene_models, ckind, 0.0f);
    d = mnAddElementData(g, 0x44);
    d->ckind = ckind;
    d->icon = idx;
    d->slots[0] = -1;
    d->slots[1] = -1;
    d->slots[2] = -1;
    d->slots[3] = -1;
    d->cur = 0;
    d->timer = 0;
    AirRideSelect_GetIconPos(idx, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetSelplyIposScale(&scale);
    HSD_JObjSetScale(jobj, &scale);
    s->gobj[idx] = g;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selply.sicon.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplySicon(void)
{
    s32 i;
    for (i = 0; i < 20; i++) {
        destroy(i);
    }
}
