#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/os/OSError.h"
#include "msl/trig_inline.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/sislib.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/efrequest.h"
#include "game/lbmemcard.h"
#include "game/gmclearchecker.h"
#include "game/gmmain.h"
#include "game/mnmenu.h"
#include "game/gmglobal.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/lbaudio.h"
#include "game/lbfade.h"

f32 mnclearchecker_sin(f32 x);
f32 mnclearchecker_cos(f32 x);

/* per-type music rewards: reward index -> the BGM the preview plays (0xFF ends the list) */
typedef struct MusicEnt {
    u8 reward;
    u8 bgm;
} MusicEnt;

u8 var_clearCheckerMarkRewards[3][5] = {
    {0, 1, 2, 3, 4},
    {0, 1, 2, 3, 4},
    {0, 1, 2, 3, 4},
};
MusicEnt var_clearCheckerMusicAirRide[20] = {{0x05, 0x1D}, {0x06, 0x18}, {0x07, 0x14}, {0x08, 0x16}, {0x09, 0x1F}, {0x0A, 0x23}, {0x0B, 0x1B}, {0x0C, 0x12}, {0x0D, 0x21}, {0x25, 0x1E}, {0x26, 0x19}, {0x27, 0x15}, {0x28, 0x17}, {0x29, 0x20}, {0x2A, 0x24}, {0x2B, 0x1C}, {0x2C, 0x13}, {0x2D, 0x22}, {0x0E, 0x1A}, {0xFF, 0x00}};
MusicEnt var_clearCheckerMusicTopRide[16] = {{0x0D, 0x0C}, {0x0E, 0x03}, {0x0F, 0x0E}, {0x10, 0x05}, {0x11, 0x08}, {0x12, 0x10}, {0x13, 0x0A}, {0x1A, 0x0D}, {0x1F, 0x04}, {0x1B, 0x0F}, {0x1C, 0x06}, {0x20, 0x09}, {0x1D, 0x11}, {0x1E, 0x0B}, {0x14, 0x07}, {0xFF, 0x00}};
MusicEnt var_clearCheckerMusicCity[18] = {{0x05, 0x26}, {0x06, 0x2A}, {0x07, 0x32}, {0x08, 0x35}, {0x09, 0x31}, {0x0A, 0x30}, {0x0B, 0x33}, {0x0C, 0x2E}, {0x0D, 0x36}, {0x0E, 0x34}, {0x0F, 0x2F}, {0x10, 0x2D}, {0x11, 0x3F}, {0x12, 0x40}, {0x13, 0x43}, {0x14, 0x41}, {0x19, 0x28}, {0xFF, 0x00}};
MusicEnt* var_clearCheckerMusicTables[3] = {var_clearCheckerMusicAirRide, var_clearCheckerMusicTopRide, var_clearCheckerMusicCity};

static inline MnClearcheckerPanel* getData(void) {
    HSD_GObj* g;
    MnClearcheckerPanel* d;

    g = mnGetGlobal()->clearchecker.bg.gobj[0];
    if (g != NULL) {
        d = g->user_data;
    } else {
        d = NULL;
    }
    return d;
}

static inline MnClearcheckerPanel* getDataChecked(void) {
    MnClearcheckerPanel* d = getData();

    if (d == NULL) {
        OSReport("Clearchecker isn't operating.\n");
        __assert("mnclearchecker.c", 0xC0, "0");
    }
    return d;
}

u8 mnclearchecker_GetState(void) {
    return getDataChecked()->state;
}

static void mnclearchecker_ProcAnimJobjAll(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

static void mnClearcheckerCompleteThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnGlobal* p;

    jobj = gobj->hsd_obj;
    HSD_JObjAnimAll(jobj);
    if (JObj_IsAnimPlaying(jobj) == 0) {
        p = mnGetGlobal();
        HSD_GObjFree(p->clearchecker.complete.gobj[0]);
        p->clearchecker.complete.gobj[0] = NULL;
    }
}

static void mnClearcheckerWinThink(HSD_GObj* gobj) {
    MnGlobal* p;
    MnClearcheckerPanel* d;
    HSD_JObj* jobj;

    p = mnGetGlobal();
    d = getData();
    jobj = gobj->hsd_obj;
    switch (d->state) {
    case 6:
        if (d->confirm != 0) {
            JObj_SetFrameAndRate(jobj, 1, 0.0f);
        } else {
            JObj_SetFrameAndRate(jobj, 0, 0.0f);
        }
        break;
    case 7:
        JObj_SetFrameAndRate(jobj, 2, 0.0f);
        break;
    case 9:
        HSD_JObjClearFlagsAll(jobj, 0x10);
        if (d->confirm != 0) {
            JObj_SetFrameAndRate(jobj, 4, 0.0f);
        } else {
            JObj_SetFrameAndRate(jobj, 3, 0.0f);
        }
        break;
    case 8:
    default:
        HSD_GObjFree(gobj);
        p->clearchecker.win.gobj[0] = NULL;
        break;
    }
    HSD_JObjAnimAll(jobj);
}

/* Starts a panel element's animation from frame 0 at rate 1 (five callers). A plain static, compiled here, so its 1.0f
 * is pooled ahead of UpdateTarget's 12.4f / 14.0f (as in the DOL); auto-inlined, the copy stripped by
 * mwld. */
static void startAnim(HSD_JObj* jobj, DynamicModelDesc* anim)
{
    mnAddAnim(jobj, anim, 0.0f, 1.0f);
}

/* The cleared-tile count text: a plain static for the same reason, its "%d" takes its .sdata slot here */
static inline s32 countCleared(GmClearcheckerType* p)
{
    s32 n;
    s32 i;
    for (i = 0, n = 0; i < 0x78; i++) {
        if (p->flags[i] & 6) {
            n++;
        }
    }
    return n;
}

static void updateCount(void)
{
    MnClearcheckerPanel* d = getData();
    HSD_SisLib_SetText(d->count_text, 0, "%d", countCleared(gmGetClearcheckerTypeP(d->type)));
}

static inline void* GetUserData(HSD_GObj* gobj)
{
    if (gobj != NULL) {
        return gobj->user_data;
    }
    return NULL;
}

static inline MnClearcheckerPosPanel* getPos(void)
{
    HSD_GObj* g = mnGetGlobal()->clearchecker.pos.gobj[0];
    if (g != NULL) {
        return g->user_data;
    }
    return NULL;
}

static inline u8 FindSlot(GmClearcheckerType* tbl, u8 col, u8 row)
{
    u8 idx;
    s32 i;

    idx = col + row * 12;
    for (i = 0; i < 120; i++) {
        if (tbl->order[i] == idx) {
            break;
        }
    }
    return i;
}

static inline s32 Chk(HSD_Text* t, s16 s) { return HSD_SisLib_CountNewlines(t, s); }
static inline void UpdateTarget(u8 kind, s32 col, s32 row)
{
    HSD_Text* tgt;
    GmClearcheckerType* tbl;
    u8 slot;

    tgt = ((MnClearcheckerPanel*)GetUserData(mnGetGlobal()->clearchecker.bg.gobj[0]))->text;
    tbl = gmGetClearcheckerTypeP(kind);
    slot = FindSlot(tbl, col, row);
    if (ClearChecker_GetClearKindFlags(kind, slot) & 6) {
        tgt->text_color.a = 0xC0;
    } else if (ClearChecker_GetClearKindFlags(kind, slot) & 0x10) {
        tgt->text_color.a = 0x50;
    } else {
        tgt->text_color.a = 0;
    }
    HSD_SisLib_SetSisText(tgt, (u8)(slot += 4));

    if (Chk(tgt, slot) != 0) {
        tgt->pos_y = 12.4f;
    } else {
        tgt->pos_y = 14.0f;
    }
}

static void mnClearcheckerCursolThink(HSD_GObj* gobj)
{
    MnGlobal* gm;
    MnClearcheckerPosPanel* b;
    MnClearcheckerPanel* a;
    MnClearcheckerCursorPanel* data;
    HSD_JObj* jobj;
    s32 changed;

    gm = mnGetGlobal();
    a = getData();
    b = getPos();
    data = gobj->user_data;
    changed = 0;
    jobj = gobj->hsd_obj;
    if (data->col != a->col) {
        if (data->col != -0x7F) {
            lbaudio_PlayCursorSFX();
        }
        data->col = a->col;
        HSD_JObjSetTranslateX(jobj, (f32)data->col * b->pitch_x + b->origin_x);
        changed = 1;
    }
    if (data->row != a->row) {
        if (data->row != -0x7F) {
            lbaudio_PlayCursorSFX();
        }
        data->row = a->row;
        HSD_JObjSetTranslateY(jobj, (f32)data->row * b->pitch_y + b->origin_y);
        changed++;
    }
    if (changed != 0) {
        UpdateTarget(a->type, (u8)data->col, (u8)data->row);
    }
    HSD_JObjAnimAll(gobj->hsd_obj);
    if (JObj_IsAnimPlaying(jobj) == 0) {
        HSD_JObjReqAnimAll(jobj, 0.0f);
    }
    if (a->state < 6) {
        HSD_GObjFree(gobj);
        gm->clearchecker.cursor.gobj[0] = NULL;
    }
}

static void mnclearchecker_ProcShakeCamera(HSD_GObj* gobj) {
    Vec3 eye;
    Vec3 interest;
    MnGlobal* gm;
    HSD_CObj* cobj;
    MnClearcheckerCtrlPanel* data;
    f32 scale;
    f32 x;
    f32 y;
    f32 t;

    gm = mnGetGlobal();
    data = gobj->user_data;
    cobj = gm->camera->hsd_obj;
    HSD_CObjGetEyePosition(cobj, &eye);
    HSD_CObjGetInterest(cobj, &interest);
    if (++data->frame > 0x16) {
        HSD_GObjFree(gm->clearchecker.ctrl);
        y = 0.0f;
        gm->clearchecker.ctrl = NULL;
        x = y;
    } else {
        t = (f32)(0x2D - data->frame) / (45.0f);
        scale = (0.2) * t;
        x = scale * mnclearchecker_sin((2.0f) * (f32)data->frame);
        y = scale * mnclearchecker_cos((2.2f) * (f32)data->frame);
    }
    interest.x = x;
    eye.x = x;
    interest.y = y;
    eye.y = y;
    HSD_CObjSetEyePosition(cobj, &eye);
    HSD_CObjSetInterest(cobj, &interest);
}

f32 mnclearchecker_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}
f32 mnclearchecker_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

static inline u8 findSlotOf(GmClearcheckerType* tbl, u8 idx)
{
    s32 i;

    for (i = 0; i < 120; i++) {
        if (tbl->order[i] == idx) {
            break;
        }
    }
    return i;
}

static void mnclearchecker_RefreshGridTileModels(void)
{
    MnClearcheckerPosPanel* b;
    s32 i;
    s32 j;
    u8 flags;
    MnClearcheckerCellPanel* cd;
    HSD_GObj* o2;
    GmClearcheckerType* tbl;
    s32 kind;
    HSD_GObj* obj;
    MnGlobal* gm;
    s32 off;
    MnClearcheckerPanel* a;
    HSD_JObj* jobj;

    gm = mnGetGlobal();
    a = getData();
    b = getPos();
    tbl = gmGetClearcheckerTypeP(a->type);
    j = 120;
    while (j--) {
    }
    for (i = 0; i < ClearChecker_GetRewardNum(a->type); i++) {
        off = ClearChecker_GetClearKindFromRewardKind(a->type, i);
        flags = tbl->flags[off];
        if ((flags & 6) && !(flags & 8)) {
            tbl->flags[off] = flags | 8;
            for (j = 0; j < 5; j++) {
                if (i == var_clearCheckerMarkRewards[a->type][j]) {
                    if (tbl->mark_num < 5) {
                        tbl->mark_num++;
                    }
                    if (tbl->cursor_num < 5) {
                        tbl->cursor_num++;
                    }
                }
            }
        }
    }
    if (tbl->complete != 0) {
        if (gm->clearchecker.gold.gobj[0] == NULL) {
            o2 = gm->clearchecker.gold.gobj[0] = mnCreateElementGObj((*gm->clearchecker.gold.scene_models)->joint);
            HSD_GObjGXLinkChange(o2, 1, 0);
            HSD_GObj_SetupProc(o2, mnclearchecker_ProcAnimJobjAll, 1);
            startAnim(o2->hsd_obj, *gm->clearchecker.gold.scene_models);
            mnAddElementData(o2, 0xB9);
        }
        for (i = 0; i < 120; i++) {
            if (gm->clearchecker.cell[i] != NULL) {
                HSD_GObjFree(gm->clearchecker.cell[i]);
                gm->clearchecker.cell[i] = NULL;
            }
        }
    }
    for (i = 0; i < 120; i++) {
        flags = tbl->flags[findSlotOf(gmGetClearcheckerTypeP(a->type), i)];
        if (tbl->complete != 0) {
            if (flags & 2) {
                kind = 3;
            } else {
                kind = -1;
            }
        } else if (flags & 2) {
            kind = 3;
        } else if (flags & 8) {
            kind = 1;
        } else if (flags & 4) {
            kind = 2;
        } else if (flags & 0x10) {
            kind = 0;
        } else {
            kind = -1;
        }
        if (gm->clearchecker.cell[i] != NULL) {
            if (((MnClearcheckerCellPanel*)gm->clearchecker.cell[i]->user_data)->tile_kind == kind + 1) {
                continue;
            }
            HSD_GObjFree(gm->clearchecker.cell[i]);
            gm->clearchecker.cell[i] = NULL;
        }
        if (kind != -1) {
            obj = gm->clearchecker.cell[i] = mnCreateElementGObj((*gm->clearchecker.cell_scene_models[kind])->joint);
            HSD_GObjGXLinkChange(obj, 1, 0);
            jobj = obj->hsd_obj;
            HSD_JObjSetTranslateX(jobj, (f32)(i % 12) * b->pitch_x + b->origin_x);
            HSD_JObjSetTranslateY(jobj, (f32)(i / 12) * b->pitch_y + b->origin_y);
            cd = mnAddElementData(obj, 0xB9);
            cd->tile_kind = kind + 1;
        }
    }
}

static inline u8 getOrder(u8 type, u8 i)
{
    GmClearcheckerType* p = gmGetClearcheckerTypeP(type);
    return p->order[i];
}

static inline u8 findOrder(u8 type, u8 val)
{
    GmClearcheckerType* c = gmGetClearcheckerTypeP(type);
    s32 i;
    for (i = 0; i < 0x78; i++) {
        if (c->order[i] == val) {
            break;
        }
    }
    return i;
}

static inline void markNeighbors(u8 type, u8 i)
{
    GmClearcheckerType* p;
    u8 v;
    s32 col;
    s32 row;

    p = gmGetClearcheckerTypeP(type);
    v = getOrder(type, i);
    col = v % 12;
    row = v / 12;
    if (col != 0) {
        p->flags[findOrder(type, v - 1)] |= 0x10;
    }
    if (col < 11) {
        p->flags[findOrder(type, v + 1)] |= 0x10;
    }
    if (row != 0) {
        p->flags[findOrder(type, v - 12)] |= 0x10;
    }
    if (row < 9) {
        p->flags[findOrder(type, v + 12)] |= 0x10;
    }
}

static inline HSD_GObj* createElement(HSD_Joint* a) { HSD_GObj* r = mnCreateElementGObj(a); return r; }
static inline void setupIcons(void)
{
    MnGlobal* w = mnGetGlobal();
    s32 k;
    MnClearcheckerPanel* d2 = getData();
    MnClearcheckerPosPanel* d3 = getPos();
    GmClearcheckerType* cc = gmGetClearcheckerTypeP(d2->type);
    s32 n = cc->mark_num;
    MnGlobal* w2 = mnGetGlobal();
    s32 j;
    HSD_GObj* g;
    HSD_JObj* jobj;

    for (j = 0; j < 5; j++) {
        if (w2->clearchecker.purple[j] != NULL) {
            HSD_GObjFree(w2->clearchecker.purple[j]);
            w2->clearchecker.purple[j] = NULL;
        }
    }
    if (n > 5) {
        n = 5;
    }
    for (k = 0; k < n; k++) {
        if (k < cc->cursor_num) {
            g = createElement((*w->clearchecker.purple_scene_models[0])->joint);
        } else {
            g = createElement((*w->clearchecker.purple_scene_models[1])->joint);
        }
        w->clearchecker.purple[k] = g;
        HSD_GObjGXLinkChange(g, 1, 0);
        jobj = g->hsd_obj;
        HSD_JObjSetTranslateX(jobj, d3->mark_x);
        HSD_JObjSetTranslateY(jobj, d3->mark_pitch * k + d3->mark_y);
        mnAddElementData(g, 0xB9);
    }
}

static inline void createCursor(void)
{
    MnGlobal* w = mnGetGlobal();
    HSD_GObj* g;
    MnClearcheckerCtrlPanel* r;
    if (w->clearchecker.ctrl != NULL) {
        HSD_GObjFree(w->clearchecker.ctrl);
    }
    g = w->clearchecker.ctrl = GObj_Create(0x26, 0x1E, 0);
    HSD_GObj_SetupProc(g, mnclearchecker_ProcShakeCamera, 1);
    r = mnAddElementData(g, 0xB9);
    r->frame = 0;
}

static s32 mnclearchecker_RevealNextEligibleTileAndRefreshGrid(MnClearcheckerPanel* arg)
{
    GmClearcheckerType* p;
    s32 i;
    u8 f;
    MnClearcheckerPosPanel* d;
    Vec3 pos;
    MnGlobal* w;
    HSD_GObj* g;
    s32 n;
    u8 type;

    gmGetStadiumSel();
    p = gmGetClearcheckerTypeP(arg->type);
    for (i = 0; i < 0x78; i++) {
        f = p->flags[i];
        if (!(f & 4) && (f & 1) && ClearChecker_GetClearKindFromRewardKind(arg->type, i) != 0) {
            goto found;
        }
    }
    for (i = 0; i < 0x78; i++) {
        f = p->flags[i];
        if (!(f & 4) && (f & 1)) {
            break;
        }
    }
found:
    if (i != 0x78) {
        d = getPos();
        p->flags[i] = 4;
        markNeighbors(arg->type, i);
        arg->col = p->order[i] % 12;
        arg->row = p->order[i] / 12;
        pos.x = (f32)arg->col * d->pitch_x + d->origin_x;
        pos.y = (f32)arg->row * d->pitch_y + d->origin_y;
        pos.z = 0.0f;
        efRequest(0, EfKind_P_menu_CheckerBreakAll, 0, 100, &pos);
        lbaudio_PlaySFXFullVolume(SFX_info_cck_bomb);
        updateCount();
        mnclearchecker_RefreshGridTileModels();
        setupIcons();
        createCursor();
        arg->timer++;
        return 1;
    }

    for (i = 0, n = 0; i < 0x78; i++) {
        if (p->flags[i] & 6) {
            n++;
        }
    }
    type = arg->type;
    if (type == 0) {
        if (n >= 100 && !(p->flags[0x18] & 4)) {
            p->flags[0x18] = 1;
            p->ending_unlocked = 1;
            return 1;
        }
    } else if (type == 1) {
        if (n >= 100 && !(p->flags[0x77] & 4)) {
            p->flags[0x77] = 1;
            p->ending_unlocked = 1;
            return 1;
        }
    } else if (type == 2) {
        if (n >= 100 && !(p->flags[0x37] & 4)) {
            p->flags[0x37] = 1;
            p->ending_unlocked = 1;
            return 1;
        }
        if ((p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x1B)] & p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x1C)] &
             p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x1D)] & 8) &&
            !(p->flags[0x6D] & 4)) {
            p->flags[0x6D] = 1;
            return 1;
        }
        if ((p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x1F)] & p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x20)] &
             p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x21)] & 8) &&
            !(p->flags[0x6E] & 4)) {
            p->flags[0x6E] = 1;
            return 1;
        }
        if ((p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x25)] & 8) && gmIsStadiumOpen(3) == 0) {
            gmSetStadiumOpen(3, 1);
            gmSetStadiumNew(3, 1);
        }
        if ((p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x26)] & 8) && gmIsStadiumOpen(8) == 0) {
            gmSetStadiumOpen(8, 1);
            gmSetStadiumNew(8, 1);
        }
        if ((p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x27)] & 8) && gmIsStadiumOpen(0xB) == 0) {
            gmSetStadiumOpen(0xB, 1);
            gmSetStadiumNew(0xB, 1);
        }
        if ((p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x28)] & 8) && gmIsStadiumOpen(0xC) == 0) {
            gmSetStadiumOpen(0xC, 1);
            gmSetStadiumNew(0xC, 1);
        }
        if ((p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x29)] & 8) && gmIsStadiumOpen(0xD) == 0) {
            gmSetStadiumOpen(0xD, 1);
            gmSetStadiumNew(0xD, 1);
        }
        if ((p->flags[ClearChecker_GetClearKindFromRewardKind(arg->type, 0x2A)] & 8) && gmIsStadiumOpen(0x16) == 0) {
            gmSetStadiumOpen(0x16, 1);
            gmSetStadiumNew(0x16, 1);
        }
        if (CityTrial_CheckStadiumUnlockObjectives() != 0) {
            return 1;
        }
    }
    if (n >= 0x78 && p->complete == 0) {
        p->complete = 1;
        mnclearchecker_RefreshGridTileModels();
        w = mnGetGlobal();
        g = mnCreateElementGObj((*w->clearchecker.complete.scene_models)->joint);
        w->clearchecker.complete.gobj[0] = g;
        HSD_GObjGXLinkChange(g, 4, 0);
        HSD_GObj_SetupProc(g, mnClearcheckerCompleteThink, 1);
        startAnim(g->hsd_obj, *w->clearchecker.complete.scene_models);
        mnAddElementData(g, 0xB9);
        lbaudio_PlaySFXFullVolume(SFX_info_cck_compfanf);
        arg->timer = -0x87;
        return 1;
    }
    lbMemCardReqSave();
    return 0;
}

static inline void clearIcons(void)
{
    MnGlobal* m = mnGetGlobal();
    s32 i;
    for (i = 0; i < 5; i++) {
        if (m->clearchecker.purple[i] != NULL) {
            HSD_GObjFree(m->clearchecker.purple[i]);
            m->clearchecker.purple[i] = NULL;
        }
    }
}

static inline void rebuildIcons(void)
{
    MnClearcheckerPosPanel* pos;
    MnGlobal* m;
    s32 i;
    MnClearcheckerPanel* s;
    GmClearcheckerType* cc;
    s32 n;
    HSD_GObj* g;
    HSD_JObj* jobj;

    m = mnGetGlobal();
    s = GetUserData(mnGetGlobal()->clearchecker.bg.gobj[0]);
    pos = GetUserData(mnGetGlobal()->clearchecker.pos.gobj[0]);
    cc = gmGetClearcheckerTypeP(s->type);
    n = cc->mark_num;

    clearIcons();
    if (n > 5) {
        n = 5;
    }
    for (i = 0; i < n; i++) {
        if (i < cc->cursor_num) {
            g = mnCreateElementGObj((*m->clearchecker.purple_scene_models[0])->joint);
        } else {
            g = mnCreateElementGObj((*m->clearchecker.purple_scene_models[1])->joint);
        }
        m->clearchecker.purple[i] = g;
        HSD_GObjGXLinkChange(g, 1, 0);
        jobj = g->hsd_obj;
        HSD_JObjSetTranslateX(jobj, pos->mark_x);
        HSD_JObjSetTranslateY(jobj, pos->mark_pitch * i + pos->mark_y);
        mnAddElementData(g, 0xB9);
    }
}

static inline void rebuildIcons2(void)
{
    GmClearcheckerType* cc;
    MnGlobal* m;
    s32 n;
    s32 i;
    MnClearcheckerPosPanel* pos;
    MnClearcheckerPanel* s;
    HSD_GObj* g;
    HSD_JObj* jobj;

    m = mnGetGlobal();
    s = GetUserData(mnGetGlobal()->clearchecker.bg.gobj[0]);
    pos = GetUserData(mnGetGlobal()->clearchecker.pos.gobj[0]);
    cc = gmGetClearcheckerTypeP(s->type);
    n = cc->mark_num;

    clearIcons();
    if (n > 5) {
        n = 5;
    }
    for (i = 0; i < n; i++) {
        if (i < cc->cursor_num) {
            g = mnCreateElementGObj((*m->clearchecker.purple_scene_models[0])->joint);
        } else {
            g = mnCreateElementGObj((*m->clearchecker.purple_scene_models[1])->joint);
        }
        m->clearchecker.purple[i] = g;
        HSD_GObjGXLinkChange(g, 1, 0);
        jobj = g->hsd_obj;
        HSD_JObjSetTranslateX(jobj, pos->mark_x);
        HSD_JObjSetTranslateY(jobj, pos->mark_pitch * i + pos->mark_y);
        mnAddElementData(g, 0xB9);
    }
}

static inline void openConfirm(void)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g;
    if (m->clearchecker.win.gobj[0] != NULL) {
        HSD_GObjFree(m->clearchecker.win.gobj[0]);
    }
    g = m->clearchecker.win.gobj[0] = mnCreateElementGObj((*m->clearchecker.win.scene_models)->joint);
    HSD_GObjGXLinkChange(g, 4, 0);
    HSD_GObj_SetupProc(g, mnClearcheckerWinThink, 1);
    mnAddAnim(g->hsd_obj, *m->clearchecker.win.scene_models, 0.0f, 0.0f);
    mnAddElementData(g, 0xB9);
}

static inline s32 countTypeCleared(u8 type)
{
    GmClearcheckerType* cc = gmGetClearcheckerTypeP(type);
    s32 n;
    s32 i;
    i = 0;
    n = i;
    for (; i < 0x78; i++) {
        if (cc->flags[i] & 6) {
            n++;
        }
    }
    return n;
}

static void mnClearcheckerBgThink(HSD_GObj* gobj)
{
    MnClearcheckerPanel* s = gobj->user_data;
    GmClearcheckerType* cc = gmGetClearcheckerTypeP(s->type);
    u32 held = 0;
    u32 pressed = 0;
    u32 repeat = 0;
    s32 k;

    for (k = 0; k < 4; k++) {
        held |= HSD_PadCopyStatus[k].button;
        pressed |= HSD_PadCopyStatus[k].trigger;
        repeat |= HSD_PadCopyStatus[k].repeat;
    }

    switch (s->state) {
    case 0:
        if (++s->timer > 0x18) {
            s->state = 1;
            s->timer = 0;
        }
        break;
    case 1:
        if (s->timer != 0) {
            if (++s->timer > 0x2D) {
                s->timer = 0;
            }
        } else if (mnclearchecker_RevealNextEligibleTileAndRefreshGrid(s) == 0) {
            s->state = 2;
            s->timer = 0;
        }
        break;
    case 2:
        if (++s->timer >= 0x3C) {
            lbfade_FadeOutToBlack(1, 0x1E);
            s->state = 3;
            s->timer = 0;
        } else if (pressed & 0x1F60) {
            s->state = 0xB;
            lbaudio_PlayKetteiSFX();
        }
        break;
    case 3:
        if (lbfade_IsFinished(1) != 0) {
            s->state = 0xB;
        }
        break;
    case 4:
        if (DbLevel >= 3 && (held & 0x10)) {
            if (pressed & 2) {
                s32 v;
                u8 idx;
                MnClearcheckerCrossPanel* d1;
                MnClearcheckerPrize1Panel* d2;
                MnGlobal* m;

                m = mnGetGlobal();
                d1 = m->clearchecker.cross.gobj[0]->user_data;
                d2 = m->clearchecker.prize1.gobj[0]->user_data;
                v = s->col + s->row * 12;
                idx = findOrder(s->type, v);
                if (s->col >= 0 || s->col < 12) {
                    if (cc->flags[idx] & 6) {
                        cc->flags[idx] &= 0x10;
                        if (s->col != 0) {
                            cc->flags[findOrder(s->type, v - 1)] &= ~0x10;
                        }
                        if (s->col < 11) {
                            cc->flags[findOrder(s->type, v + 1)] &= ~0x10;
                        }
                        if (s->row != 0) {
                            cc->flags[findOrder(s->type, v - 12)] &= ~0x10;
                        }
                        if (s->row < 9) {
                            cc->flags[findOrder(s->type, v + 12)] &= ~0x10;
                        }
                    } else {
                        ClearChecker_SetNewUnlock(s->type, idx);
                        markNeighbors(s->type, idx);
                        cc->flags[idx] |= 4;
                    }
                    d1->col = d1->row = d1->cursor = -0x7F;
                    d2->box = 0xFF;
                    mnclearchecker_RefreshGridTileModels();
                    rebuildIcons();
                }
            }
            if (pressed & 1) {
                if (cc->mark_num < 5) {
                    cc->mark_num++;
                }
                if (cc->cursor_num < 5) {
                    cc->cursor_num++;
                }
                rebuildIcons2();
            }
        }
        if (pressed & 0x100) {
            MusicEnt* tbl = var_clearCheckerMusicTables[s->type];
            u8 v = s->col + s->row * 12;
            u8 a;
            u8 b;
            ClearChecker_FindRewardByClearKind(s->type, findOrder(s->type, v), &a, &b);
            if (a != 0xFF) {
                switch (b) {
                case 1: {
                    s32 i;
                    for (i = 0; tbl[i].reward != 0xFF; i++) {
                        if (a == tbl[i].reward) {
                            lbaudio_PlayPrimaryBGM(tbl[i].bgm);
                            gmSetSoundTestSong(tbl[i].bgm);
                            break;
                        }
                    }
                    break;
                }
                case 2:
                    s->state = 0xE;
                    lbaudio_PlayKetteiSFX();
                    break;
                }
            }
        }
        if (pressed & 0x420) {
            s->state = 0xC;
        } else if (pressed & 0x840) {
            s->state = 0xD;
        } else if (pressed & 0x200) {
            lbaudio_PlayCancelSFX();
            s->state = 0xB;
        } else {
            if (repeat & 0x80002) {
                if (++s->col >= 12) {
                    if (cc->complete == 0 && cc->cursor_num != 0) {
                        s->state = 5;
                        if (s->cursor >= cc->cursor_num) {
                            s->cursor = cc->cursor_num - 1;
                        }
                        break;
                    }
                    s->col = 0;
                }
            } else if (repeat & 0x40001) {
                if (--s->col < 0) {
                    if (cc->complete == 0 && cc->cursor_num != 0) {
                        s->state = 5;
                        if (s->cursor >= cc->cursor_num) {
                            s->cursor = cc->cursor_num - 1;
                        }
                        break;
                    }
                    s->col = 11;
                }
            }
            if (repeat & 0x10008) {
                if (--s->row < 0) {
                    s->row = 9;
                }
            } else if (repeat & 0x20004) {
                if (++s->row >= 10) {
                    s->row = 0;
                }
            }
        }
        break;
    case 5:
        if (pressed & 0x100) {
            openConfirm();
            s->state = 6;
            s->confirm = 0;
            lbaudio_PlaySFXFullVolume(SFX_cs_kettei_pre);
        } else if (pressed & 0x200) {
            lbaudio_PlayCancelSFX();
            s->state = 0xB;
        } else {
            if (repeat & 0x10008) {
                if (++s->cursor >= cc->cursor_num) {
                    s->cursor = cc->cursor_num - 1;
                }
            } else if (repeat & 0x20004) {
                if (--s->cursor < 0) {
                    s->cursor = 0;
                }
            }
            if (repeat & 0x80002) {
                s->col = 0;
                s->state = 4;
                lbaudio_PlayCursorSFX();
            } else if (repeat & 0x40001) {
                s->col = 11;
                s->state = 4;
                lbaudio_PlayCursorSFX();
            }
        }
        break;
    case 6:
        if (pressed & 0x80002) {
            if (s->confirm == 0) {
                s->confirm = 1;
                lbaudio_PlayCursorSFX();
            }
        } else if ((pressed & 0x40001) && s->confirm == 1) {
            s->confirm = 0;
            lbaudio_PlayCursorSFX();
        }
        if (pressed & 0x200) {
            lbaudio_PlayCancelSFX();
            s->state = 5;
        } else if (pressed & 0x100) {
            if (s->confirm != 0) {
                lbaudio_PlayCancelSFX();
                s->state = 5;
            } else {
                MnGlobal* m;
                HSD_GObj* g;
                MnClearcheckerCursorPanel* o;
                lbaudio_PlayKetteiSFX();
                s->state = 7;
                s->col = s->row = 0;
                m = mnGetGlobal();
                if (m->clearchecker.cursor.gobj[0] != NULL) {
                    HSD_GObjFree(m->clearchecker.cursor.gobj[0]);
                }
                g = m->clearchecker.cursor.gobj[0] = mnCreateElementGObj((*m->clearchecker.cursor.scene_models)->joint);
                HSD_GObj_SetupProc(g, mnClearcheckerCursolThink, 1);
                startAnim(g->hsd_obj, *m->clearchecker.cursor.scene_models);
                o = mnAddElementData(g, 0xB9);
                o->col = o->row = -0x7F;
            }
        }
        break;
    case 7:
        if (repeat & 0xF000F) {
            s->state = 8;
        }
    case 8:
        if (repeat & 0x80002) {
            if (++s->col >= 12) {
                s->col = 0;
            }
        } else if (repeat & 0x40001) {
            if (--s->col < 0) {
                s->col = 11;
            }
        }
        if (repeat & 0x10008) {
            if (--s->row < 0) {
                s->row = 9;
            }
        } else if (repeat & 0x20004) {
            if (++s->row >= 10) {
                s->row = 0;
            }
        }
        if (pressed & 0x200) {
            lbaudio_PlayCancelSFX();
            s->state = 4;
        } else if (pressed & 0x100) {
            s32 v = s->col + s->row * 12;
            if ((s->type != 2 || (v != 0 && v != 11)) && v != 0x77 &&
                !(ClearChecker_GetClearKindFlags(s->type, findOrder(s->type, v)) & 7)) {
                s->state = 9;
                s->confirm = 1;
                openConfirm();
                lbaudio_PlaySFXFullVolume(SFX_cs_kettei_pre);
            } else {
                lbaudio_PlayBeepSFX();
            }
        }
        break;
    case 9:
        if (pressed & 0x80002) {
            if (s->confirm == 0) {
                lbaudio_PlayCursorSFX();
                s->confirm = 1;
            }
        } else if ((pressed & 0x40001) && s->confirm == 1) {
            lbaudio_PlayCursorSFX();
            s->confirm = 0;
        }
        if (pressed & 0x200) {
            lbaudio_PlayCancelSFX();
            s->state = 4;
        } else if (pressed & 0x100) {
            if (s->confirm == 0) {
                MnClearcheckerPrize1Panel* d2 = mnGetGlobal()->clearchecker.prize1.gobj[0]->user_data;
                s32 idx = findOrder(s->type, (u8)(s->col + s->row * 12));
                MnClearcheckerPanel* s2;
                lbaudio_PlayKetteiSFX();
                cc->flags[idx] |= 2;
                cc->cursor_num--;
                s2 = GetUserData(mnGetGlobal()->clearchecker.bg.gobj[0]);
                HSD_SisLib_SetText(s2->count_text, 0, "%d", countTypeCleared(s2->type));
                markNeighbors(s->type, idx);
                mnclearchecker_RefreshGridTileModels();
                rebuildIcons();
                s->timer = 1;
                s->state = 0xA;
                d2->box = 0xFF;
                lbMemCardReqSave();
            } else {
                lbaudio_PlayCancelSFX();
                s->state = 4;
            }
        }
        break;
    case 10:
        if (s->timer != 0) {
            if (++s->timer > 0x2D) {
                s->timer = 0;
            }
        } else if (mnclearchecker_RevealNextEligibleTileAndRefreshGrid(s) == 0) {
            if (gmIsEndingPending(s->type) != 0) {
                gmSetEndingShown(s->type);
                s->state = 0xE;
            } else {
                s->state = 4;
            }
        }
        break;
    }
    HSD_JObjAnimAll(gobj->hsd_obj);
}

static void mnClearcheckerCrossThink(HSD_GObj* obj) {
    MnClearcheckerPanel* other;
    MnClearcheckerPosPanel* layout;
    HSD_JObj* jobj;
    MnClearcheckerCrossPanel* data;
    HSD_GObj* o;
    u8 y;
    u8 x;
    u8 type;
    HSD_Text* icon;
    GmClearcheckerType* tbl;
    u8 key;
    s32 i;
    u8 idx;

    jobj = obj->hsd_obj;
    other = getData();
    o = mnGetGlobal()->clearchecker.pos.gobj[0];
    if (o != NULL) {
        layout = o->user_data;
    } else {
        layout = NULL;
    }
    data = obj->user_data;
    if (other->col == -0x7F || other->row == -0x7F) {
        HSD_JObjSetFlagsAll(jobj, 0x10);
        return;
    }
    if (other->state <= 4) {
        if (data->col != other->col || data->row != other->row) {
            HSD_JObjClearFlagsAll(jobj, 0x10);
            if (other->state >= 4 && data->col != -0x7F && data->row != -0x7F) {
                lbaudio_PlayCursorSFX();
            }
            data->col = other->col;
            data->row = other->row;
            HSD_JObjSetTranslateX(data->jobj[0], data->col * layout->pitch_x);
            HSD_JObjSetTranslateY(data->jobj[0], data->row * layout->pitch_y);
            HSD_JObjSetTranslateX(data->jobj[1], data->col * layout->pitch_x);
            HSD_JObjSetTranslateY(data->jobj[2], data->row * layout->pitch_y);
            HSD_JObjReqAnimAll(jobj, 0.0f);
            y = data->row;
            x = data->col;
            type = other->type;
            icon = getData()->text;
            tbl = gmGetClearcheckerTypeP(type);
            key = (u8)x + (u8)y * 12;
            for (i = 0; i < 120; i++) {
                if (tbl->order[i] == key) {
                    break;
                }
            }
            idx = i;
            if (ClearChecker_GetClearKindFlags(type, idx) & 6) {
                icon->text_color.a = 0xC0;
            } else if (ClearChecker_GetClearKindFlags(type, idx) & 0x10) {
                icon->text_color.a = 0x50;
            } else {
                icon->text_color.a = 0;
            }
            idx += 4;
            HSD_SisLib_SetSisText(icon, idx);
            if (HSD_SisLib_CountNewlines(icon, (u8)idx)) {
                icon->pos_y = 12.4f;
            } else {
                icon->pos_y = 14.0f;
            }
            data->timer = 20;
        }
        data->cursor = -0x7F;
    } else if (other->state < 11) {
        if (data->cursor != other->cursor) {
            lbaudio_PlayCursorSFX();
            data->cursor = other->cursor;
            HSD_JObjSetTranslateX(data->jobj[0], layout->mark_x - layout->origin_x);
            HSD_JObjSetTranslateY(data->jobj[0], other->cursor * layout->mark_pitch + (layout->mark_y - layout->origin_y));
            other->text->text_color.a = 0xC0;
            HSD_SisLib_SetSisText(other->text, 3);
            if (HSD_SisLib_CountNewlines(other->text, 3)) {
                other->text->pos_y = 12.4f;
            } else {
                other->text->pos_y = 14.0f;
            }
        }
        HSD_JObjReqAnimAll(jobj, 20.0f);
        data->row = -0x7F;
        data->col = -0x7F;
    }
    if (data->timer != 0) {
        if (--data->timer == 0) {
            HSD_JObjReqAnimAll(jobj, 0.0f);
        }
        HSD_JObjAnimAll(jobj);
    }
}

static void mnClearcheckerPrize1Think(HSD_GObj* obj) {
    MnGlobal* mgr;
    MnClearcheckerPanel* other;
    MnClearcheckerPrize1Panel* data;
    HSD_JObj* jobj;
    s32 cur;
    u8 key;
    GmClearcheckerType* tbl;
    s32 i;
    s32 idx;
    s32 j;
    s32 ok;
    HSD_GObj* o;

    mgr = mnGetGlobal();
    o = mnGetGlobal()->clearchecker.bg.gobj[0];
    if (o != NULL) {
        other = o->user_data;
    } else {
        other = NULL;
    }
    data = obj->user_data;
    gmGetClearcheckerTypeP(other->type);
    jobj = obj->hsd_obj;
    cur = data->prize;
    HSD_JObjAnimAll(jobj);
    if (other->col >= 0 && other->col < 12) {
        key = other->col + other->row * 12;
        tbl = gmGetClearcheckerTypeP(other->type);
        for (i = 0; i < 120; i++) {
            if (tbl->order[i] == key) {
                break;
            }
        }
        idx = (u8)i;
        if (data->box != idx) {
            for (j = 0; j < ClearChecker_GetRewardNum(other->type); j++) {
                if (idx == ClearChecker_GetClearKindFromRewardKind(other->type, j)) {
                    break;
                }
            }
            ok = 0;
            if (j != ClearChecker_GetRewardNum(other->type) && ClearChecker_CheckUnlocked(other->type, j)) {
                ok = 1;
            }
            cur = ok ? j : -1;
            data->box = idx;
        }
    } else {
        cur = -1;
        data->box = 0xFF;
    }
    if (data->prize != cur) {
        if (cur < 0) {
            HSD_SisLib_SetSisText(data->text, 0x7C);
            JObj_AddAnimSetFrameAndRate(jobj, other->type * 2 + 1, *mgr->clearchecker.prize1.scene_models, 0.0f, 1.0f);
        } else if (data->prize == -1) {
            JObj_AddAnimSetFrameAndRate(jobj, other->type * 2, *mgr->clearchecker.prize1.scene_models, 0.0f, 1.0f);
            data->frame = 0;
        } else {
            data->frame = 5;
        }
        data->prize = cur;
    }
    if (cur != -1 && data->frame < 6) {
        if (data->frame == 5) {
            HSD_SisLib_SetSisText(data->text, cur + 0x7D);
        }
        data->frame++;
    }
    if (JObj_IsAnimPlaying(jobj) == 0) {
        if (data->prize == -1) {
            JObj_AddAnimSetFrameAndRate(jobj, other->type * 2, *mgr->clearchecker.prize1.scene_models, 0.0f, 0.0f);
        } else {
            JObj_AddAnimSetFrameAndRate(jobj, other->type * 2 + 1, *mgr->clearchecker.prize1.scene_models, 0.0f, 0.0f);
        }
    }
}

static void mnClearcheckerPrize2Think(HSD_GObj* obj) {
    MnClearcheckerPanel* other;
    MnClearcheckerPrize1Panel* src;
    MnClearcheckerPrize2Panel* data;
    HSD_GObj* o;

    o = mnGetGlobal()->clearchecker.prize1.gobj[0];
    data = obj->user_data;
    src = o->user_data;
    o = mnGetGlobal()->clearchecker.bg.gobj[0];
    if (o != NULL) {
        other = o->user_data;
    } else {
        other = NULL;
    }
    if (data->prize != src->prize) {
        data->prize = src->prize;
        if (data->prize < 0) {
            HSD_JObjSetFlagsAll(obj->hsd_obj, 0x10);
            return;
        }
        if (ClearChecker_GetRewardValueFromRewardKind(other->type, data->prize)) {
            HSD_JObjClearFlags(data->jobj[1], 0x10);
        } else {
            HSD_JObjSetFlagsAll(obj->hsd_obj, 0x10);
        }
        HSD_JObjClearFlags(data->jobj[0], 0x10);
        JObj_SetFrameAndRateTOBJ(data->jobj[0], ClearChecker_GetRewardTypeFromRewardKind(other->type, data->prize & 0xFF), 0.0f);
    }
}
void mnclearchecker_LoadSceneModelSet(void) {
    MnGlobal* o;
    struct HSD_Archive** arch;
    o = mnGetGlobal();
    arch = mnGetClCheckArchive();
    lbArchive_LoadSections(*arch, &o->clearchecker.bg.scene_models, "ScMenClearcheckerBg_scene_models", &o->clearchecker.frame_scene_models[0], "ScMenClearcheckerFrame1_scene_models", &o->clearchecker.frame_scene_models[1], "ScMenClearcheckerFrame2_scene_models", &o->clearchecker.frame_scene_models[2],
                "ScMenClearcheckerFrame3_scene_models", &o->clearchecker.pos.scene_models, "ScMenClearcheckerPos_scene_models", &o->clearchecker.cell_scene_models[0], "ScMenClearcheckerGray_scene_models", &o->clearchecker.cell_scene_models[1], "ScMenClearcheckerRed_scene_models", &o->clearchecker.cell_scene_models[2],
                "ScMenClearcheckerGreen_scene_models", &o->clearchecker.purple_scene_models[0], "ScMenClearcheckerPurple1_scene_models", &o->clearchecker.purple_scene_models[1], "ScMenClearcheckerPurple2_scene_models", &o->clearchecker.gold.scene_models, "ScMenClearcheckerGold_scene_models", &o->clearchecker.cross.scene_models,
                "ScMenClearcheckerCross_scene_models", &o->clearchecker.prize1.scene_models, "ScMenClearcheckerPrize1_scene_models", &o->clearchecker.prize2.scene_models, "ScMenClearcheckerPrize2_scene_models", &o->clearchecker.complete.scene_models, "ScMenClearcheckerComplete_scene_models", &o->clearchecker.cursor.scene_models,
                "ScMenClearcheckerCursol_scene_models", &o->clearchecker.win.scene_models, "ScMenClearcheckerWin_scene_models", 0);
}
static inline void Text_SetScale(HSD_Text* t, f32 sx, f32 sy)
{
    t->font_size.x = sx;
    t->font_size.y = sy;
}

static inline void loadTitle(u8 type)
{
    mnGetGlobal();
    switch (type) {
    case 0:
        HSD_SisLib_LoadSisFile(0, "SisClrChk3D.dat", "SIS_Clearchecker");
        break;
    case 1:
        HSD_SisLib_LoadSisFile(0, "SisClrChk2D.dat", "SIS_Clearchecker");
        break;
    case 2:
        HSD_SisLib_LoadSisFile(0, "SisClrChkCT.dat", "SIS_Clearchecker");
        break;
    default:
        OSReport("Clearchecker Mode Error %d\n", type);
        __assert("mnclearchecker.c", 0x54D, "0");
        break;
    }

}

void mnclearchecker_CreateScreenAndSisResources(u8 type, u8 flag)
{
    MnGlobal* w = mnGetGlobal();
    GXColor colA = {255, 255, 255, 255};
    GXColor colB = {0, 0, 0, 255};
    HSD_GObj* g;
    MnClearcheckerPanel* d;
    MnClearcheckerPosPanel* lay;
    HSD_JObj* jobj;
    MnClearcheckerCrossPanel* d4;
    MnClearcheckerPrize1Panel* d5;
    MnClearcheckerPrize2Panel* d6;

    loadTitle(type);

    g = w->clearchecker.bg.gobj[0] = mnCreateElementGObj((*w->clearchecker.bg.scene_models)->joint);
    HSD_GObjGXLinkChange(g, 1, 0);
    HSD_GObj_SetupProc(g, mnClearcheckerBgThink, 0);
    d = mnAddElementData(g, 0xB9);
    d->text = NULL;
    d->type = type;
    d->timer = 0;
    d->cursor = 0;
    if (flag) {
        d->state = 0;
        d->row = -0x7F;
        d->col = -0x7F;
        lbfade_FadeInFromBlack(1, 0x10);
        HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(g, 0xF), 0x10);
    } else {
        d->state = 4;
        d->row = 0;
        d->col = 0;
    }
    JObj_AddAnimSetFrameAndRate(g->hsd_obj, d->type, *w->clearchecker.bg.scene_models, 0.0f, 1.0f);

    g = w->clearchecker.frame = mnCreateElementGObj((*w->clearchecker.frame_scene_models[d->type])->joint);
    HSD_GObjGXLinkChange(g, 1, 0);
    HSD_GObj_SetupProc(g, mnclearchecker_ProcAnimJobjAll, 1);
    startAnim(g->hsd_obj, *w->clearchecker.frame_scene_models[d->type]);
    mnAddElementData(g, 0xB9);

    g = w->clearchecker.pos.gobj[0] = GObj_Create(0x26, 0x1E, 0);
    GObj_AddObject(g, HSD_GObj_JObjKind, HSD_JObjLoadJoint((*w->clearchecker.pos.scene_models)->joint));
    lay = mnAddElementData(g, 0xB9);
    jobj = GObj_GetJObjAtIndex(g, 1);
    lay->origin_x = HSD_JObjGetTranslationX(jobj);
    lay->origin_y = HSD_JObjGetTranslationY(jobj);
    jobj = GObj_GetJObjAtIndex(g, 2);
    lay->pitch_x = HSD_JObjGetTranslationX(jobj) - lay->origin_x;
    jobj = GObj_GetJObjAtIndex(g, 3);
    lay->pitch_y = HSD_JObjGetTranslationY(jobj) - lay->origin_y;
    jobj = GObj_GetJObjAtIndex(g, 4);
    lay->mark_x = HSD_JObjGetTranslationX(jobj);
    lay->mark_y = HSD_JObjGetTranslationY(jobj);
    jobj = GObj_GetJObjAtIndex(g, 5);
    lay->mark_pitch = HSD_JObjGetTranslationY(jobj) - lay->mark_y;

    mnclearchecker_RefreshGridTileModels();
    setupIcons();

    g = w->clearchecker.cross.gobj[0] = mnCreateElementGObj((*w->clearchecker.cross.scene_models)->joint);
    HSD_GObj_SetupProc(g, mnClearcheckerCrossThink, 1);
    startAnim(g->hsd_obj, *w->clearchecker.cross.scene_models);
    d4 = mnAddElementData(g, 0xB9);
    d4->jobj[0] = GObj_GetJObjAtIndex(g, 2);
    d4->jobj[1] = GObj_GetJObjAtIndex(g, 3);
    d4->jobj[2] = GObj_GetJObjAtIndex(g, 4);
    d4->row = -0x7F;
    d4->col = -0x7F;
    d4->timer = 0;

    g = w->clearchecker.prize1.gobj[0] = mnCreateElementGObj((*w->clearchecker.prize1.scene_models)->joint);
    HSD_GObj_SetupProc(g, mnClearcheckerPrize1Think, 1);
    JObj_AddAnimSetFrameAndRate(g->hsd_obj, d->type * 2, *w->clearchecker.prize1.scene_models, 0.0f, 0.0f);
    d5 = mnAddElementData(g, 0xB9);
    d5->text = NULL;
    d5->box = 0xFF;
    d5->prize = -1;
    d5->frame = 0;

    g = w->clearchecker.prize2.gobj[0] = mnCreateElementGObj((*w->clearchecker.prize2.scene_models)->joint);
    HSD_GObj_SetupProc(g, mnClearcheckerPrize2Think, 1);
    mnAddAnim(g->hsd_obj, *w->clearchecker.prize2.scene_models, 0.0f, 0.0f);
    HSD_JObjSetFlagsAll(g->hsd_obj, 0x10);
    d6 = mnAddElementData(g, 0xB9);
    d6->jobj[0] = GObj_GetJObjAtIndex(g, 1);
    d6->jobj[1] = GObj_GetJObjAtIndex(g, 2);
    d6->var_box = 0xFF;
    d6->prize = -1;

    d->text = HSD_SisLib_CreateGObj(0, 0, -16.0f, 14.0f, 0.0f, 544.0f, 32.0f);
    Text_SetScale(d->text, 0.07f, 0.07f);
    d->text->text_color = colA;
    d->text->default_spacing.y = 4.0f;
    d->text->default_kerning = 1;
    d->text->default_fitting = 1;

    d5->text = HSD_SisLib_CreateGObj(0, 0, -11.0f, 18.5f, 0.0f, 544.0f, 32.0f);
    Text_SetScale(d5->text, 0.06f, 0.06f);
    d5->text->text_color = colB;
    d5->text->default_kerning = 1;
    d5->text->default_fitting = 1;

    d->count_text = HSD_SisLib_Create(0, 0);
    Text_SetScale(d->count_text, 0.065f, 0.065f);
    d->count_text->text_color = colA;
    d->count_text->default_alignment = 1;
    HSD_SisLib_AddSubtext(d->count_text, 360.0f, -100.0f, "120");
    HSD_SisLib_AddSubtext(d->count_text, 368.0f, -85.0f, "\201^");
    HSD_SisLib_AddSubtext(d->count_text, 370.0f, -54.0f, "120");
    HSD_SisLib_SetScale(d->count_text, 1, (2.0f), 0.5f);
    updateCount();
}

void mnclearchecker_DestroyScreenAndSisResources(void)
{
    MnGlobal* d = mnGetGlobal();
    s32 i;
    HSD_SisLib_FreeFontArchive(0);
    if (d->clearchecker.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->clearchecker.bg.gobj[0]);
        d->clearchecker.bg.gobj[0] = NULL;
    }
    if (d->clearchecker.ctrl != NULL) {
        HSD_GObjFree(d->clearchecker.ctrl);
        d->clearchecker.ctrl = NULL;
    }
    if (d->clearchecker.frame != NULL) {
        HSD_GObjFree(d->clearchecker.frame);
        d->clearchecker.frame = NULL;
    }
    if (d->clearchecker.pos.gobj[0] != NULL) {
        HSD_GObjFree(d->clearchecker.pos.gobj[0]);
        d->clearchecker.pos.gobj[0] = NULL;
    }
    for (i = 0; i < 0x78; i++) {
        if (d->clearchecker.cell[i] != NULL) {
            HSD_GObjFree(d->clearchecker.cell[i]);
            d->clearchecker.cell[i] = NULL;
        }
    }
    if (d->clearchecker.gold.gobj[0] != NULL) {
        HSD_GObjFree(d->clearchecker.gold.gobj[0]);
        d->clearchecker.gold.gobj[0] = NULL;
    }
    clearIcons();
    if (d->clearchecker.cross.gobj[0] != NULL) {
        HSD_GObjFree(d->clearchecker.cross.gobj[0]);
        d->clearchecker.cross.gobj[0] = NULL;
    }
    if (d->clearchecker.prize1.gobj[0] != NULL) {
        HSD_GObjFree(d->clearchecker.prize1.gobj[0]);
        d->clearchecker.prize1.gobj[0] = NULL;
    }
    if (d->clearchecker.prize2.gobj[0] != NULL) {
        HSD_GObjFree(d->clearchecker.prize2.gobj[0]);
        d->clearchecker.prize2.gobj[0] = NULL;
    }
    if (d->clearchecker.complete.gobj[0] != NULL) {
        HSD_GObjFree(d->clearchecker.complete.gobj[0]);
        d->clearchecker.complete.gobj[0] = NULL;
    }
    if (d->clearchecker.cursor.gobj[0] != NULL) {
        HSD_GObjFree(d->clearchecker.cursor.gobj[0]);
        d->clearchecker.cursor.gobj[0] = NULL;
    }
    if (d->clearchecker.win.gobj[0] != NULL) {
        HSD_GObjFree(d->clearchecker.win.gobj[0]);
        d->clearchecker.win.gobj[0] = NULL;
    }
}
