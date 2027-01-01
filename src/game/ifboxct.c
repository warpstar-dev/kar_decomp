#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/iflib.h"
#include "game/lbarchive.h"
#include "game/lbcamera.h"
#include "game/plclearchecker.h"
#include "game/cmlib.h"
#include "game/itdata.h"

void ifShowBoxCt(s32 a, s32 b) {
    IfWork* w = ifGetWork();
    if (w->boxct.gobj[a][b] != NULL) {
        ifSetVisible(w->boxct.gobj[a][b]);
    }
}

void ifHideBoxCt(s32 a, s32 b) {
    IfWork* w = ifGetWork();
    if (w->boxct.gobj[a][b] != NULL) {
        ifSetHidden(w->boxct.gobj[a][b]);
    }
}

/* the box indicator's proc (ifCreateBoxIndicator): plays its jobj's animation while shown is set */
void ifBoxIndicatorThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    if (((IfData*)gobj->user_data)->shown) {
        HSD_JObjAnimAll(jobj);
    }
}

void ifLoadBoxCtSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCityCommonArchive(), &w->boxct, "ScInfBoxct_scene_models", 0);
}

static inline BOOL check(HSD_GObj* id, s32 player, s32 port, Vec3* scr) {
    Vec3 pos;
    Vec3 tgt;
    Vec3 base;
    IfWork* w = ifGetWork();

    if (Item_GetState(id) == 0) {
        return FALSE;
    }
    if (Item_IsModelVisible(id) == 0) {
        return FALSE;
    }
    fn_Item_GetPrimaryJobjPosition(id, &pos);
    plGetPosition(player, &tgt);
    if (PSVECSquareDistance(&pos, &tgt) >= 40000.0f) {
        return FALSE;
    }
    if (PSVECSquareDistance(&pos, &tgt) <= 100.0f) {
        return FALSE;
    }
    Item_GetWorldPosition(id, &base);
    pos.y = 2.0f * (pos.y - base.y) + base.y;
    if (lbcamera_ProjectWorldToScreenChecked(camGetCObj(port), &pos, scr, 1) == 0) {
        return FALSE;
    }
    if (ifIndicatorIsInView(w->screen_split, port, scr, 0.0f, 20.0f, 0.0f, 0.0f) == 0) {
        return FALSE;
    }
    return TRUE;
}

BOOL ifIsBoxIndicatorVisible(HSD_GObj* id, s32 player, s32 port) {
    Vec3 scr;

    if (ItemGObj_GetKindGroup(id) != 0) {
        return FALSE;
    }
    return check(id, player, port, &scr) != 0;
}

static void ifBoxIndicatorGX(HSD_GObj* gobj, u32 pass)
{
    Vec3 scr;
    IfData* data;
    HSD_JObj* jobj;
    HSD_GObj* id;
    s32 player;
    s32 port;

    ifGetWork();
    data = gobj->user_data;
    jobj = gobj->hsd_obj;
    if (!data->shown) {
        return;
    }
    if (pass == 0) {
        data->u.boxindicator.placed = 0;
    } else {
        if (data->u.boxindicator.placed != 0) {
            goto call;
        }
        return;
    }
    id = data->u.boxindicator.item;
    player = data->player;
    port = data->view_player;
    if (!check(id, player, port, &scr)) {
        data->u.boxindicator.placed = 0;
        return;
    }
    scr.x *= 0.1f;
    scr.y *= 0.1f;
    HSD_JObjSetTranslateX(jobj, scr.x);
    HSD_JObjSetTranslateY(jobj, -scr.y);
    HSD_JObjSetTranslateZ(jobj, 0.0f);
    ifIndicatorUpdateScale(gobj, jobj);
    data->u.boxindicator.placed = 1;
call:
    ifRender(gobj, pass);
}

void ifCreateBoxIndicator(struct HSD_GObj* item, s32 c, s32 i) {
    HSD_GObj* o;
    IfData* e;
    IfWork* d;
    IfPlySceneSet32* p;
    IfPlySceneSet32* ps;
    HSD_JObj* r21;
    s32 j;

    d = ifGetWork();
    /* the row pointer as the target forms it: &boxct advanced by i rows, read through gobj[0] */
    ps = (IfPlySceneSet32*)((u8*)&d->boxct + i * sizeof(d->boxct.gobj[0]));
    for (j = 0; j < 32; j++) {
        if (ps->gobj[0][j] == NULL) {
            p = &ifGetWork()->boxct;
            if (item == NULL) {
                break;
            }
            if (ItemGObj_GetKindGroup(item) != 0) {
                break;
            }
            if (plIsViewOn(i) == 0) {
                break;
            }
            o = ifCreateGObjCustomGX(i, (*p->scene_models)->joint, ifBoxIndicatorGX);
            r21 = o->hsd_obj;
            HSD_GObj_SetupProc(o, ifBoxIndicatorThink, 0x14);
            JObj_ReplaceMatAnimAll(r21, *p->scene_models, 0.0f, 1.0f);
            e = ifAddData((struct HSD_GObj*)o, 0x19, c, i);
            ifIndicatorInitScale(o);
            e->u.boxindicator.slot = j;
            e->u.boxindicator.placed = 0;
            e->u.boxindicator.item = item;
            p->gobj[i][j] = o;
            break;
        }
    }
}

/*
 * Destroy player `p`'s ScInfBoxct indicator GObjs whose IfData (ifCreateBoxIndicator, kind 0x19) points at
 * `id` (boxindicator.item).  The rows are addressed as (work + row offset) + slot offset, as the target does.
 */
static inline s32 ifPlayerSlotOffset(s32 p) { return p << 7; }

static inline void removeSlot(s32 i, s32 j) {
    u8* b = (u8*)ifGetWork() + i;
    IfWork* w = (IfWork*)(b + j * 4);
    if (w->boxct.gobj[0][0] != NULL) {
        ifDestroyGObj(w->boxct.gobj[0][0]);
        w->boxct.gobj[0][0] = NULL;
    }
}

void ifRemoveBoxIndicator(struct HSD_GObj* item, s32 unused, s32 p) {
    IfPlySceneSet32* ps;
    IfWork* d;
    s32 off;
    s32 j;
    d = ifGetWork();
    off = ifPlayerSlotOffset(p);
    ps = (IfPlySceneSet32*)((u8*)&d->boxct + off);
    for (j = 0; j < 32; j++) {
        if (ps->gobj[0][j] != NULL && item == ((IfData*)ps->gobj[0][j]->user_data)->u.boxindicator.item) {
            removeSlot(off, j);
        }
    }
}

/* Destroy every ScInfBoxct icon GObj whose user data points back at the item `gobj`, for each player that has a HUD. */
static inline void destroyIcon(s32 player, s32 slot)
{
    IfWork* w = ifGetWork();
    IfPlySceneSet32* s = &w->boxct;

    if (s->gobj[player][slot] != NULL) {
        ifDestroyGObj(s->gobj[player][slot]);
        s->gobj[player][slot] = NULL;
    }
}

static inline void destroyIconsForItem(HSD_GObj* gobj, int player)
{
    IfWork* w = ifGetWork();
    IfPlySceneSet32* s = &w->boxct;
    s32 slot;

    for (slot = 0; slot < 32; slot++) {
        HSD_GObj* icon = s->gobj[player][slot];
        if (icon != NULL) {
            IfData* ud = icon->user_data;
            if (gobj == ud->u.boxindicator.item) {
                destroyIcon(player, slot);
            }
        }
    }
}

void ifDestroyBoxCtForItem(HSD_GObj* gobj)
{
    IfWork* w = ifGetWork();
    s32 player;

    for (player = 0; player < 4; player++) {
        if (w->player[player] != -1) {
            destroyIconsForItem(gobj, player);
        }
    }
}

void ifDestroyAllBoxCt(void) {
    s32 i;
    s32 j;

    (u8*)ifGetWork();
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 32; j++) {
            removeSlot(i * 0x80, j);
        }
    }
}
