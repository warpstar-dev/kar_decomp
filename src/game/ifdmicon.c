#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/iflib.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"

void ifShowDmIcon(s32 i) {
    IfWork* w = ifGetWork();
    if (w->dmicon.gobj[i] != NULL) {
        ifSetVisible(w->dmicon.gobj[i]);
    }
}

void ifHideDmIcon(s32 i) {
    IfWork* w = ifGetWork();
    if (w->dmicon.gobj[i] != NULL) {
        ifSetHidden(w->dmicon.gobj[i]);
    }
}

void ifFreeDmIconData(void* obj) {
    HSD_ObjFree(&ifDmIcon_alloc_data, obj);
}

void ifDmIconAnimProc(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void ifDmIconGX(HSD_GObj* gobj, u32 pass) {
    if (((IfDmIconNode*)gobj->user_data)->data->shown) {
        HSD_GObj_JObjCallback(gobj, pass);
    }
}

void ifDmIconThink(HSD_GObj* gobj) {
    HSD_GObj* child;
    IfData* data;
    IfDmIconNode* link;
    HSD_JObj* jobj;
    GmGlobal* g;
    IfWork* w;
    HSD_GObj* cur;
    IfDmIconNode* obj;

    g = gmGetGlobalP();
    data = gobj->user_data;
    if (data->u.dmicon.icon_num < g->race.score[data->player]) {
        w = ifGetWork();
        cur = data->u.dmicon.icons;
        if (cur != NULL) {
            do {
                link = cur->user_data;
                cur = link->next;
            } while (cur != NULL);
            child = link->next = ifCreateGObj((*w->dmicon.models)->joint);
        } else {
            child = data->u.dmicon.icons = ifCreateGObj((*w->dmicon.models)->joint);
        }
        jobj = child->hsd_obj;
        child->render_cb = ifDmIconGX;
        HSD_GObj_SetupProc((HSD_GObj*)child, ifDmIconAnimProc, 0x14);
        obj = HSD_ObjAlloc(&ifDmIcon_alloc_data);
        obj->data = data;
        obj->next = 0;
        GObj_InitUserData((HSD_GObj*)child, 0x1B, ifFreeDmIconData, obj);
        HSD_JObjSetTranslateX(jobj, (f32)(data->u.dmicon.icon_num % 10) * data->u.dmicon.step_x + data->u.dmicon.base_x);
        HSD_JObjSetTranslateY(jobj, data->u.dmicon.base_y - (f32)(data->u.dmicon.icon_num / 10) * data->u.dmicon.step_y);
        data->u.dmicon.icon_num++;
    }
}

HSD_ObjAllocData ifDmIcon_alloc_data; 

void ifLoadDmIconSceneModels(void) {
    IfDmIconSceneSet* s;
    struct HSD_Archive** arch;
    IfWork* w;
    w = ifGetWork();
    s = &w->dmicon;
    arch = ifGetStadiumScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &s->pos_models, "ScInfDmIconPos1_scene_models", &s->models, "ScInfDmIcon1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &s->pos_models, "ScInfDmIconPos2_scene_models", &s->models, "ScInfDmIcon2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &s->pos_models, "ScInfDmIconPos4_scene_models", &s->models, "ScInfDmIcon4_scene_models", 0);
        break;
    }
    HSD_ObjAllocInit(&ifDmIcon_alloc_data, 8, 4);
}

void ifCreateDmIcon(s32 player, s32 idx) {
    IfDmIconSceneSet* s;
    HSD_GObj* gobj;
    IfData* data;
    Vec3 pos;
    f32 scale;
    IfWork* w = ifGetWork();
    s = &w->dmicon;

    if (player >= 4 || idx >= 4) {
        return;
    }
    gobj = ifCreatePlayerElement(idx, (*s->pos_models)->joint);
    HSD_GObj_SetupProc(gobj, ifDmIconThink, 0x14);
    data = ifAddData(gobj, 0x3D, player, idx);
    s->gobj[idx] = gobj;
    data->u.dmicon.icons = 0;
    data->u.dmicon.icon_num = 0;
    JObj_GetWorldPosition(GObj_GetJObjAtIndex(gobj, 1), NULL, &pos);
    data->u.dmicon.base_x = pos.x;
    data->u.dmicon.base_y = pos.y;
    if (gmGetPlyViewNum() <= 2) {
        scale = 2.0f;
    } else {
        scale = 1.5f;
    }
    data->u.dmicon.step_y = scale;
    data->u.dmicon.step_x = scale;
}

inline IfDmIconNode* ifGetDmIconNode(HSD_GObj* gobj)
{
    return gobj->user_data;
}

void ifDestroyDmIconTree(HSD_GObj* g)
{
    IfDmIconNode* d = ifGetDmIconNode(g);
    if (d->next != NULL) {
        ifDestroyDmIconTree(d->next);
    }
    ifDestroyGObj(g);
}

void ifDestroyAllDmIcon(void) {
    s32 i;
    IfDmIconSceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->dmicon;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            if (((IfData*) s->gobj[i]->user_data)->u.dmicon.icons != NULL) {
                ifDestroyDmIconTree(((IfData*) s->gobj[i]->user_data)->u.dmicon.icons);
            }
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
