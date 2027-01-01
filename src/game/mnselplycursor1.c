#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnRaiseSelplyCursor1(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor1.gobj[idx];
    if (g != NULL) {
        ((MnSelplyCursor1Panel*) g->user_data)->var_front = 1;
        HSD_GObjGXLinkChange(g, 2, 0x64);
    }
}

void mnLowerSelplyCursor1(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor1.gobj[idx];
    if (g != NULL) {
        ((MnSelplyCursor1Panel*) g->user_data)->var_front = 0;
        HSD_GObjGXLinkChange(g, 2, 0x14);
    }
}

void mnSetSelplyCursor1Color(s8 idx, s8 val)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor1.gobj[idx];
    MnSelplyCursor1Panel* d;
    if (g != NULL) {
        d = g->user_data;
        d->color = val;
        JObj_SetFrameAndRate(d->background, val, 0.0f);
    }
}

void mnGXLinkSelplyCursor1Before(s8 a, s8 b)
{
    MnGlobal* m = mnGetGlobal();
    MnPlySceneSet* s = &m->selply.cursor1;
    HSD_GObj* ga = s->gobj[a];
    HSD_GObj* gb = s->gobj[b];
    if (ga == NULL || gb == NULL) {
        return;
    }
    if (((MnSelplyCursor1Panel*) ga->user_data)->var_front == ((MnSelplyCursor1Panel*) gb->user_data)->var_front) {
        HSD_GObjGXLinkBefore(ga, gb);
    }
}

void mnGXLinkSelplyCursor1After(s8 a, s8 b)
{
    MnGlobal* m = mnGetGlobal();
    MnPlySceneSet* s = &m->selply.cursor1;
    HSD_GObj* ga = s->gobj[a];
    HSD_GObj* gb = s->gobj[b];
    if (ga == NULL || gb == NULL) {
        return;
    }
    if (((MnSelplyCursor1Panel*) ga->user_data)->var_front == ((MnSelplyCursor1Panel*) gb->user_data)->var_front) {
        HSD_GObjGXLinkAfter(ga, gb);
    }
}

f32 var_mnSelplyCursorIconOffsets[][4] = {
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { -0.75f, 0.75f, 0.0f, 0.0f },
    { -1.5f, 0.0f, 1.5f, 0.0f },
    { -2.25f, -0.75f, 0.75f, 2.25f },
};

void mnShiftSelplyCursor1(s8 idx, s8 unused, s8 a, s8 b)
{
    f32 f;
    HSD_JObj* jobj;
    s8 v;
    HSD_GObj* g;
    MnGlobal* m;
    Vec3 pos;
    Vec3 scale;
    m = mnGetGlobal();
    g = m->selply.cursor1.gobj[idx];
    if (g != NULL) {
        f = var_mnSelplyCursorIconOffsets[a][b];
        jobj = g->hsd_obj;
        v = ((MnSelplyCursor1Panel*) g->user_data)->var_pos_kind;
        if (v >= 5) {
            AirRideSelect_GetIconPos(v - 5, &pos);
            pos.y += 2.5f;
            mnGetSelplyIposScale(&scale);
            pos.x += f * scale.x;
            HSD_JObjSetTranslate(jobj, &pos);
        }
    }
}

void mnSetSelplyCursor1Pos(s8 idx, s8 a, s8 c)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor1.gobj[idx];
    HSD_JObj* jobj;
    MnSelplyCursor1Panel* d;
    s8 kind;
    Vec3 pos;
    if (g != NULL) {
        d = g->user_data;
        jobj = g->hsd_obj;
        d->var_pos_kind = c;
        d->var_pos_idx = a;
        if (c >= 5) {
            AirRideSelect_GetIconPos(c - 5, &pos);
            pos.y += 2.5f;
            kind = 0;
        } else {
            switch (c) {
            case 0:
                AirRideSelect_GetCursorPos(a, idx + 1, &pos);
                kind = 0;
                break;
            case 1:
                AirRideSelect_GetCursorPos(a, idx + 1, &pos);
                if (a < 2) {
                    pos.x -= 6.0f;
                } else {
                    pos.x += 6.0f;
                }
                kind = 0;
                break;
            case 2:
                AirRideSelect_GetCursorPos(a, 5, &pos);
                if (a < 2) {
                    kind = 1;
                } else {
                    kind = 2;
                }
                break;
            case 3:
                AirRideSelect_GetCursorPos(a, 6, &pos);
                if (a < 2) {
                    kind = 1;
                } else {
                    kind = 2;
                }
                break;
            case 4:
                AirRideSelect_GetCursorPos(a, 7, &pos);
                if (a < 2) {
                    kind = 1;
                } else {
                    kind = 2;
                }
                break;
            }
        }
        HSD_JObjSetTranslate(jobj, &pos);
        d->arrow_rot = kind;
        switch (kind) {
        case 0:
            HSD_JObjSetRotationZ(d->arrow, 0.0f);
            break;
        case 1:
            HSD_JObjSetRotationZ(d->arrow, -1.5707964f);
            break;
        case 2:
            HSD_JObjSetRotationZ(d->arrow, 1.5707964f);
            break;
        case 3:
            HSD_JObjSetRotationZ(d->arrow, 3.1415927f);
            break;
        }
    }
}

void mnShowSelplyCursor1(s8 idx)
{
    MnGlobal* sl = mnGetGlobal();
    HSD_GObj* g = sl->selply.cursor1.gobj[idx];
    if (g != NULL) {
        mnShowElement(g);
    }
}

void mnHideSelplyCursor1(s8 idx)
{
    MnGlobal* sl = mnGetGlobal();
    HSD_GObj* g = sl->selply.cursor1.gobj[idx];
    if (g != NULL) {
        mnHideElement(g);
    }
}

static void mnSelplyCursor1Think(HSD_GObj* gobj)
{
}

void mnLoadSelplyCursor1SceneModels(void)
{
    MnGlobal* m = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &m->selply.cursor1, "ScMenSelplyCursor1_scene_models", 0);
}

void mnCreateSelplyCursor1(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    MnPlySceneSet* s = &m->selply.cursor1;
    HSD_GObj* g = mnCreateGObj((*s->scene_models)->joint, 2, 0x14);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyCursor1Panel* d;
    HSD_GObj_SetupProc(g, mnSelplyCursor1Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x47);
    d->port = idx;
    d->var_front = 0;
    d->player_icon = GObj_GetJObjAtIndex(g, 4);
    d->background = GObj_GetJObjAtIndex(g, 3);
    d->arrow = GObj_GetJObjAtIndex(g, 2);
    JObj_SetFrameAndRate(d->player_icon, (s8)idx, 0.0f);
    s->gobj[idx] = g;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selply.cursor1.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyCursor1(void)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
