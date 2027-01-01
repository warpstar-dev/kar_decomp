#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/iflib.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"
#include "game/lbarchive.h"

void ifShowLegendaryPieces(s32 idx) {
    s32 i;
    IfData* ud;
    IfWork* w = ifGetWork();
    HSD_GObj* gobj = w->sp.gobj[idx];
    if (gobj != NULL) {
        ud = gobj->user_data;
        ifSetVisible(gobj);
        for (i = 0; i < 3; i++) {
            if (ud->u.sp.hydra_parts[i] != NULL) {
                ifSetVisible(ud->u.sp.hydra_parts[i]);
            }
            if (ud->u.sp.dragoon_parts[i] != NULL) {
                ifSetVisible(ud->u.sp.dragoon_parts[i]);
            }
        }
    }
}

void ifHideLegendaryPieces(s32 idx) {
    s32 i;
    IfData* ud;
    IfWork* w = ifGetWork();
    HSD_GObj* gobj = w->sp.gobj[idx];
    if (gobj != NULL) {
        ud = gobj->user_data;
        ifSetHidden(gobj);
        for (i = 0; i < 3; i++) {
            if (ud->u.sp.hydra_parts[i] != NULL) {
                ifSetHidden(ud->u.sp.hydra_parts[i]);
            }
            if (ud->u.sp.dragoon_parts[i] != NULL) {
                ifSetHidden(ud->u.sp.dragoon_parts[i]);
            }
        }
    }
}

void ifLegendaryPiecesPartThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

static inline void spawn2(IfData* self)
{
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfLegendarySceneSet* base;
    Vec3 pos2;

    base = &ifGetWork()->sp;
    gobj = self->u.sp.efx = ifCreatePlayerElement(self->view_player, (*base->efx_models)->joint);
    jobj = gobj->hsd_obj;
    ifAddData(gobj, 0x3B, self->player, self->view_player);
    HSD_GObjPLinkChange(gobj, 0x1B, 0);
    HSD_GObj_SetupProc(gobj, ifLegendaryPiecesPartThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *base->efx_models, 0.0f, 1.0f);
    JObj_GetWorldPosition(self->u.sp.jobj[0], NULL, &pos2);
    HSD_JObjSetTranslate(jobj, &pos2);
}

void ifCreateLegendaryPiecesHydraPart(IfData* self, s32 kind)
{
    DynamicModelDesc** desc;
    s32 n;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* data;
    IfLegendarySceneSet* base;
    Vec3 pos;

    base = &ifGetWork()->sp;
    if (kind == 0) {
        desc = base->hydra_models[0];
    } else if (kind == 1) {
        desc = base->hydra_models[1];
    } else {
        desc = base->hydra_models[2];
    }
    n = 0;
    if (self->u.sp.hydra_parts[0] != NULL) {
        n = 1;
        if (self->u.sp.hydra_parts[1] != NULL) {
            n = 2;
            if (self->u.sp.hydra_parts[2] != NULL) {
                n = 3;
            }
        }
    }
    if (n >= 3) {
        return;
    }
    gobj = self->u.sp.hydra_parts[n] = ifCreatePlayerElement(self->view_player, (*desc)->joint);
    jobj = gobj->hsd_obj;
    data = ifAddData(gobj, 0x3B, self->player, self->view_player);
    HSD_GObjPLinkChange(gobj, 0x1B, 0);
    HSD_GObj_SetupProc(gobj, ifLegendaryPiecesPartThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    JObj_GetWorldPosition(self->u.sp.jobj[n], NULL, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    data->u.sppart.kind = kind;
    data->u.sppart.x15 = 0;
    data->u.sppart.x16 = 0;
    if (n < 2) {
        return;
    }
    spawn2(self);
}

/* spawn2 for the Dragoon parts: the marker sits on joint 3 (the Hydra uses joint 0). */
static inline void spawn2Dragoon(IfData* self)
{
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfLegendarySceneSet* base;
    Vec3 pos2;

    base = &ifGetWork()->sp;
    gobj = self->u.sp.efx = ifCreatePlayerElement(self->view_player, (*base->efx_models)->joint);
    jobj = gobj->hsd_obj;
    ifAddData(gobj, 0x3B, self->player, self->view_player);
    HSD_GObjPLinkChange(gobj, 0x1B, 0);
    HSD_GObj_SetupProc(gobj, ifLegendaryPiecesPartThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *base->efx_models, 0.0f, 1.0f);
    JObj_GetWorldPosition(self->u.sp.jobj[3], NULL, &pos2);
    HSD_JObjSetTranslate(jobj, &pos2);
}

/* The (u32) round trip generates no code; it is there for the callers' register use. */
static inline void GetWorldPosition(HSD_JObj* j, Vec3* pos)
{
    j = (HSD_JObj*)(u32)j;
    JObj_GetWorldPosition(j, NULL, pos);
}

void ifCreateLegendaryPiecesDragoonPart(IfData* self, s32 kind)
{
    IfData* data;
    s32 n;
    DynamicModelDesc** desc;
    HSD_JObj* jobj;
    HSD_GObj* gobj;
    IfLegendarySceneSet* base;
    Vec3 pos;

    base = &ifGetWork()->sp;
    if (kind == 0) {
        desc = base->dragoon_models[0];
    } else if (kind == 1) {
        desc = base->dragoon_models[1];
    } else {
        desc = base->dragoon_models[2];
    }
    n = 0;
    if (self->u.sp.dragoon_parts[0] != NULL) {
        n = 1;
        if (self->u.sp.dragoon_parts[1] != NULL) {
            n = 2;
            if (self->u.sp.dragoon_parts[2] != NULL) {
                n = 3;
            }
        }
    }
    if (n >= 3) {
        return;
    }
    gobj = self->u.sp.dragoon_parts[n] = ifCreatePlayerElement(self->view_player, (*desc)->joint);
    jobj = gobj->hsd_obj;
    data = ifAddData(gobj, 0x3B, self->player, self->view_player);
    HSD_GObjPLinkChange(gobj, 0x1B, 0);
    HSD_GObj_SetupProc(gobj, ifLegendaryPiecesPartThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    GetWorldPosition(self->u.sp.jobj[n + 3], &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    data->u.sppart.kind = kind + 10;
    data->u.sppart.x15 = 0;
    data->u.sppart.x16 = 0;
    if (n < 2) {
        return;
    }
    spawn2Dragoon(self);
}

static inline void removeA(IfData* ud, s32 n) {
    s32 i;
    ifGetWork();
    for (i = 0; i < 3; i++) {
        if (ud->u.sp.hydra_parts[i] != NULL && ((IfData*) ud->u.sp.hydra_parts[i]->user_data)->u.sppart.kind == n) {
            ifDestroyGObj(ud->u.sp.hydra_parts[i]);
            ud->u.sp.hydra_parts[i] = NULL;
        }
    }
    if (ud->u.sp.efx != NULL) {
        ifDestroyGObj(ud->u.sp.efx);
        ud->u.sp.efx = NULL;
    }
}

static inline void removeB(IfData* ud, s32 n) {
    s32 i;
    ifGetWork();
    for (i = 0; i < 3; i++) {
        if (ud->u.sp.dragoon_parts[i] != NULL && ((IfData*) ud->u.sp.dragoon_parts[i]->user_data)->u.sppart.kind == n + 10) {
            ifDestroyGObj(ud->u.sp.dragoon_parts[i]);
            ud->u.sp.dragoon_parts[i] = NULL;
        }
    }
    if (ud->u.sp.efx != NULL) {
        ifDestroyGObj(ud->u.sp.efx);
        ud->u.sp.efx = NULL;
    }
}

void ifLegendaryPiecesThink(HSD_GObj* gobj) {
    IfData* ud = gobj->user_data;
    u8 a = plGetHydraBits(ud->player);
    u8 b = plGetDragoonBits(ud->player);
    s32 i;
    if (a != ud->u.sp.hydra_bits) {
        for (i = 0; i < 3; i++) {
            if (!((1 << i) & ud->u.sp.hydra_bits)) {
                if ((1 << i) & a) {
                    ifCreateLegendaryPiecesHydraPart(ud, i);
                }
            } else if (!((1 << i) & a)) {
                removeA(ud, i);
            }
        }
        ud->u.sp.hydra_bits = a;
    }
    if (b != ud->u.sp.dragoon_bits) {
        for (i = 0; i < 3; i++) {
            if (!((1 << i) & ud->u.sp.dragoon_bits)) {
                if ((1 << i) & b) {
                    ifCreateLegendaryPiecesDragoonPart(ud, i);
                }
            } else if (!((1 << i) & b)) {
                removeB(ud, i);
            }
        }
        ud->u.sp.dragoon_bits = b;
    }
}

void ifIndexLegendaryPiecesSymbols(void) {
    IfLegendarySceneSet* base1 = &ifGetWork()->sp;
    struct HSD_Archive** obj = ifGetCityScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections((struct HSD_Archive*)(*obj), &base1->pos_models, "ScInfSpPos1_scene_models", &base1->efx_models, "ScInfSpEfx1_scene_models", &base1->hydra_models[0], "ScInfSpHydraA1_scene_models", &base1->hydra_models[1], "ScInfSpHydraB1_scene_models", &base1->hydra_models[2], "ScInfSpHydraC1_scene_models", &base1->dragoon_models[0], "ScInfSpDragoonA1_scene_models", &base1->dragoon_models[1], "ScInfSpDragoonB1_scene_models", &base1->dragoon_models[2], "ScInfSpDragoonC1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections((struct HSD_Archive*)(*obj), &base1->pos_models, "ScInfSpPos2_scene_models", &base1->efx_models, "ScInfSpEfx2_scene_models", &base1->hydra_models[0], "ScInfSpHydraA2_scene_models", &base1->hydra_models[1], "ScInfSpHydraB2_scene_models", &base1->hydra_models[2], "ScInfSpHydraC2_scene_models", &base1->dragoon_models[0], "ScInfSpDragoonA2_scene_models", &base1->dragoon_models[1], "ScInfSpDragoonB2_scene_models", &base1->dragoon_models[2], "ScInfSpDragoonC2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections((struct HSD_Archive*)(*obj), &base1->pos_models, "ScInfSpPos4_scene_models", &base1->efx_models, "ScInfSpEfx4_scene_models", &base1->hydra_models[0], "ScInfSpHydraA4_scene_models", &base1->hydra_models[1], "ScInfSpHydraB4_scene_models", &base1->hydra_models[2], "ScInfSpHydraC4_scene_models", &base1->dragoon_models[0], "ScInfSpDragoonA4_scene_models", &base1->dragoon_models[1], "ScInfSpDragoonB4_scene_models", &base1->dragoon_models[2], "ScInfSpDragoonC4_scene_models", 0);
        break;
    }
}

void ifCreateLegendaryPiecesPositionModel(s32 a, s32 b) {
    IfLegendarySceneSet* s = &ifGetWork()->sp;
    s32 j;
    HSD_GObj* obj;
    IfData* ud;

    if (a >= 4 || b >= 4) {
        return;
    }
    obj = (s->gobj[b] = ifCreatePlayerElement(b, (*s->pos_models)->joint));
    HSD_GObjPLinkChange(obj, 0x1B, 0);
    HSD_GObj_SetupProc(obj, ifLegendaryPiecesThink, 0x14);
    ud = ifAddData(obj, 0x3B, a, b);
    for (j = 0; j < 3; j++) {
        ud->u.sp.hydra_parts[j] = NULL;
        ud->u.sp.dragoon_parts[j] = NULL;
    }
    ud->u.sp.efx = NULL;
    ud->u.sp.hydra_bits = 0;
    ud->u.sp.jobj[0] = GObj_GetJObjAtIndex(obj, 1);
    ud->u.sp.jobj[1] = GObj_GetJObjAtIndex(obj, 2);
    ud->u.sp.jobj[2] = GObj_GetJObjAtIndex(obj, 3);
    ud->u.sp.dragoon_bits = 0;
    ud->u.sp.jobj[3] = GObj_GetJObjAtIndex(obj, 4);
    ud->u.sp.jobj[4] = GObj_GetJObjAtIndex(obj, 5);
    ud->u.sp.jobj[5] = GObj_GetJObjAtIndex(obj, 6);
}

void ifDestroyAllLegendaryPieces(void) {
    IfLegendarySceneSet* s;
    s32 i;
    IfWork* w;
    s32 j;
    IfData* ud;
    w = ifGetWork();
    for (i = 0, s = &w->sp; i < 4; i++) {
        if (s->gobj[0] != NULL) {
            ud = s->gobj[0]->user_data;
            if (ud->u.sp.efx != NULL) {
                ifDestroyGObj(ud->u.sp.efx);
                ud->u.sp.efx = NULL;
            }
            for (j = 0; j < 3; j++) {
                if (ud->u.sp.hydra_parts[j] != NULL) {
                    ifDestroyGObj(ud->u.sp.hydra_parts[j]);
                    ud->u.sp.hydra_parts[j] = NULL;
                }
                if (ud->u.sp.dragoon_parts[j] != NULL) {
                    ifDestroyGObj(ud->u.sp.dragoon_parts[j]);
                    ud->u.sp.dragoon_parts[j] = NULL;
                }
            }
            ud->u.sp.hydra_bits = 0;
            ud->u.sp.dragoon_bits = 0;
            ifDestroyGObj(s->gobj[0]);
            s->gobj[0] = NULL;
        }
        s = (IfLegendarySceneSet*)((HSD_GObj**)s + 1);
    }
}
