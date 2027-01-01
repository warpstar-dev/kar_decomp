#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnRaiseSelplyCursor1Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor1.gobj[idx];

    if (g != NULL) {
        ((MnSelplyCtCursor1Panel*) g->user_data)->var_front = 1;
        HSD_GObjGXLinkChange(g, 2, 100);
    }
}

void mnLowerSelplyCursor1Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor1.gobj[idx];

    if (g != NULL) {
        ((MnSelplyCtCursor1Panel*) g->user_data)->var_front = 0;
        HSD_GObjGXLinkChange(g, 2, 20);
    }
}

void mnSetSelplyCursor1CtColor(s8 idx, s8 color) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor1.gobj[idx];
    MnSelplyCtCursor1Panel* mn;

    if (g != NULL) {
        mn = g->user_data;
        mn->color = color;
        JObj_SetFrameAndRate(mn->background, color, 0.0f);
    }
}

void mnGXLinkSelplyCursor1CtBefore(s8 a, s8 b) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.cursor1;
    HSD_GObj* g1 = s->gobj[a];
    HSD_GObj* g2 = s->gobj[b];

    if (g1 == NULL || g2 == NULL) {
        return;
    } else if (((MnSelplyCtCursor1Panel*) g1->user_data)->var_front != ((MnSelplyCtCursor1Panel*) g2->user_data)->var_front) {
        return;
    }
    HSD_GObjGXLinkBefore(g1, g2);
}

void mnGXLinkSelplyCursor1CtAfter(s8 a, s8 b) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.cursor1;
    HSD_GObj* g1 = s->gobj[a];
    HSD_GObj* g2 = s->gobj[b];

    if (g1 == NULL || g2 == NULL) {
        return;
    }
    if (((MnSelplyCtCursor1Panel*) g1->user_data)->var_front == ((MnSelplyCtCursor1Panel*) g2->user_data)->var_front) {
        HSD_GObjGXLinkAfter(g1, g2);
    }
}

f32 var_mnSelplyCursorIconOffsetsCt[][4] = {
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { -0.75f, 0.75f, 0.0f, 0.0f },
    { -1.5f, 0.0f, 1.5f, 0.0f },
    { -2.25f, -0.75f, 0.75f, 2.25f },
};

void mnShiftSelplyCursor1Ct(s8 idx, s8 unused, s8 a, s8 b) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor1.gobj[idx];
    MnSelplyCtCursor1Panel* mn;
    HSD_JObj* jobj;
    f32 val;
    Vec3 pos;
    Vec3 scale;

    if (g != NULL) {
        mn = g->user_data;
        val = var_mnSelplyCursorIconOffsetsCt[a][b];
        jobj = g->hsd_obj;
        if (mn->var_pos_kind >= 5) {
            CitySelect_GetIconPos(mn->var_pos_kind - 5, &pos);
            pos.y += 2.5f;
            mnGetSelplyIposCtScale(&scale);
            pos.x = val * scale.x + pos.x;
            HSD_JObjSetTranslate(jobj, &pos);
        }
    }
}

void mnSetSelplyCursor1CtPos(s8 idx, s8 b, s8 t) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor1.gobj[idx];
    HSD_JObj* jobj;
    MnSelplyCtCursor1Panel* mn;
    s8 rot;
    Vec3 pos;
    Vec3 scale;

    if (g != NULL) {
        mn = g->user_data;
        jobj = g->hsd_obj;
        mn->var_pos_kind = t;
        mn->var_pos_idx = b;
        if (t >= 5) {
            CitySelect_GetIconPos(t - 5, &pos);
            mnGetSelplyIposCtScale(&scale);
            rot = 0;
            pos.y += 2.5f;
        } else {
            switch (t) {
            case 0:
                CitySelect_GetCursorPos(b, idx + 1, &pos);
                rot = 0;
                break;
            case 1:
                CitySelect_GetCursorPos(b, idx + 1, &pos);
                if (b < 2) {
                    pos.x -= 6.0f;
                } else {
                    pos.x += 6.0f;
                }
                rot = 0;
                break;
            case 2:
                CitySelect_GetCursorPos(b, 5, &pos);
                if (b < 2) {
                    rot = 1;
                } else {
                    rot = 2;
                }
                break;
            case 3:
                CitySelect_GetCursorPos(b, 6, &pos);
                if (b < 2) {
                    rot = 1;
                } else {
                    rot = 2;
                }
                break;
            case 4:
                CitySelect_GetCursorPos(b, 7, &pos);
                if (b < 2) {
                    rot = 1;
                } else {
                    rot = 2;
                }
                break;
            }
        }
        HSD_JObjSetTranslate(jobj, &pos);
        mn->arrow_rot = rot;
        switch (rot) {
        case 0:
            HSD_JObjSetRotationZ(mn->arrow, 0.0f);
            break;
        case 1:
            HSD_JObjSetRotationZ(mn->arrow, (-1.5707964f));
            break;
        case 2:
            HSD_JObjSetRotationZ(mn->arrow, 1.5707964f);
            break;
        case 3:
            HSD_JObjSetRotationZ(mn->arrow, 3.1415927f);
            break;
        }
    }
}

void mnShowSelplyCursor1Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor1.gobj[idx];

    if (g != NULL) {
        mnShowElement(g);
    }
}

void mnHideSelplyCursor1Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor1.gobj[idx];

    if (g != NULL) {
        mnHideElement(g);
    }
}

static void mnSelplyCursor1CtThink(HSD_GObj* g) {
}

void mnLoadSelplyCursor1CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.cursor1, "ScMenSelplyCursor1Ct_scene_models", 0);
}

void mnCreateSelplyCursor1Ct(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    MnPlySceneSet* s = &m->selplyct.cursor1;
    HSD_GObj* g = mnCreateGObj((*s->scene_models)->joint, 2, 0x14);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyCtCursor1Panel* d;
    HSD_GObj_SetupProc(g, mnSelplyCursor1CtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x5B);
    d->player = idx;
    d->var_front = 0;
    d->player_icon = GObj_GetJObjAtIndex(g, 4);
    d->background = GObj_GetJObjAtIndex(g, 3);
    d->arrow = GObj_GetJObjAtIndex(g, 2);
    JObj_SetFrameAndRate(d->player_icon, (s8)idx, 0.0f);
    s->gobj[idx] = g;
}

static inline void removeOne(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.cursor1.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyCursor1Ct(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        removeOne(i);
    }
}
