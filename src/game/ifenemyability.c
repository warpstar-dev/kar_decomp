#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/lbvector.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/gmglobal.h"
#include "game/plclearchecker.h"
#include "game/cmlib.h"
#include "game/vecinline.h"
#include "game/plwork.h"
#include "game/iflib.h"
#include "game/emwork.h"
#include "game/lbcamera.h"

void ifShowEnemyAbility(s32 a, s32 b) {
    IfWork* w = ifGetWork();
    if (w->enemyability.gobj[a][b] != NULL) {
        ifSetVisible(w->enemyability.gobj[a][b]);
    }
}

void ifHideEnemyAbility(s32 a, s32 b) {
    IfWork* w = ifGetWork();
    if (w->enemyability.gobj[a][b] != NULL) {
        ifSetHidden(w->enemyability.gobj[a][b]);
    }
}

void ifEnemyAbilityThink(HSD_GObj* gobj) {
}

void ifLoadEnemyAbilitySceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->enemyability, "ScInfEnemyAbility_scene_models", 0);
}

/* iflib.c */

/* the ScInfEnemyAbility element's draw callback (ifCreateEnemyAbility creates it) */
static void ifEnemyAbilityGX(HSD_GObj* gobj, u32 pass) {
    Vec3 v20;
    Vec3 v14;
    Vec3 v8;
    IfWork* w = ifGetWork();
    IfData* u = gobj->user_data;
    HSD_JObj* j = gobj->hsd_obj;
    s32 kind;

    if (!u->shown) {
        return;
    }
    if (u->u.enemyability.hidden != 0) {
        return;
    }
    if (pass == 0) {
        u->u.enemyability.placed = 0;
    } else if (u->u.enemyability.placed != 0) {
        goto tail;
    } else {
        return;
    }
    Enemy_GetCenter(u->u.enemyability.enemy, &v20);
    plGetPosition(u->player, &v8);
    if (PSVECSquareDistance(&v20, &v8) >= 40000.0f) {
        return;
    }
    kind = u->view_player;
    Enemy_GetMarkerPos(u->u.enemyability.enemy, &v20);
    if (!lbcamera_ProjectWorldToScreenChecked(camGetCObj(kind), &v20, &v14, 1)) {
        return;
    }
    if (!ifIndicatorIsInView(w->screen_split, kind, &v14, 0.0f, 20.0f, 0.0f, 0.0f)) {
        return;
    }
    v14.x *= 0.1f;
    v14.y *= 0.1f;
    HSD_JObjSetTranslateX(j, v14.x);
    HSD_JObjSetTranslateY(j, -v14.y);
    HSD_JObjSetTranslateZ(j, 0.0f);
    ifIndicatorUpdateScale(gobj, j);
    u->u.enemyability.placed = 1;
tail:
    ifRender(gobj, pass);
}

/* ifCreateGObjCustomGX / iflib.c */

static inline IfPlySceneSet32* getAbilityMarkers(void) {
    return &ifGetWork()->enemyability;
}

static inline HSD_GObj* createMarker(IfPlySceneSet32* set, s32 player) {
    HSD_GObj* gobj = ifCreateGObjCustomGX(player, (*set->scene_models)->joint, ifEnemyAbilityGX);
    return gobj;
}

/* ScInfEnemyAbility: one marker over the enemy GObj per player that sees it, in the first free slot of
 * IfWork.enemyability.gobj[player] */
void ifCreateEnemyAbility(struct HSD_GObj* enemy) {
    HSD_GObj* o;
    s32 k;
    IfData* e;
    IfWork* d;
    IfPlySceneSet32* p;
    IfPlySceneSet32* q;
    s32 c;
    s32 i;
    HSD_JObj* jobj;
    s32 j;

    d = ifGetWork();
    q = &d->enemyability;
    for (i = 0; i < 4; i++) {
        if (d->player[i] != -1) {
            c = d->player[i];
            for (j = 0; j < 32; j++) {
                if (q->gobj[i][j] == NULL) {
                    p = getAbilityMarkers();
                    if (enemy == NULL) {
                        break;
                    }
                    k = Enemy_GetCopyKind(enemy);
                    if (k == -1) {
                        break;
                    }
                    if (plIsViewOn(i) == 0) {
                        break;
                    }
                    o = createMarker(p, i);
                    jobj = o->hsd_obj;
                    HSD_GObj_SetupProc(o, ifEnemyAbilityThink, 0x14);
                    k = ifGetEnemyAbilityAnimIndex(k);
                    JObj_ReplaceMatAnimAll(jobj, *p->scene_models, k, 0.0f);
                    e = ifAddData(o, 0x17, c, i);
                    ifIndicatorInitScale(o);
                    e->u.enemyability.slot = j;
                    e->u.enemyability.placed = 0;
                    e->u.enemyability.hidden = 0;
                    e->u.enemyability.enemy = enemy;
                    p->gobj[i][j] = o;
                    break;
                }
            }
        }
    }
}

void ifHideEnemyAbilityForEnemy(HSD_GObj* enemy) {
    IfWork* w = ifGetWork();
    IfPlySceneSet32* s = &w->enemyability;
    HSD_GObj* o;
    s32 i;
    s32 j;
    IfData* d;

    for (i = 0; i < 4; i++) {
        if (w->player[i] != -1) {
            for (j = 0; j < 32; j++) {
                o = s->gobj[i][j];
                if (o != NULL) {
                    d = o->user_data;
                    if (enemy == d->u.enemyability.enemy) {
                        d->u.enemyability.hidden = 1;
                    }
                }
            }
        }
    }
}

void ifShowEnemyAbilityForEnemy(HSD_GObj* enemy) {
    IfWork* w = ifGetWork();
    IfPlySceneSet32* s = &w->enemyability;
    HSD_GObj* o;
    s32 i;
    s32 j;
    IfData* d;

    for (i = 0; i < 4; i++) {
        if (w->player[i] != -1) {
            for (j = 0; j < 32; j++) {
                o = s->gobj[i][j];
                if (o != NULL) {
                    d = o->user_data;
                    if (enemy == d->u.enemyability.enemy) {
                        d->u.enemyability.hidden = 0;
                    }
                }
            }
        }
    }
}

/* Destroy every ScInfEnemyAbility icon GObj whose user data points back at the enemy `gobj`, for each player that has a HUD. */
static inline void destroyIcon(s32 player, s32 slot)
{
    IfWork* w = ifGetWork();
    IfPlySceneSet32* s = &w->enemyability;

    if (s->gobj[player][slot] != NULL) {
        ifDestroyGObj(s->gobj[player][slot]);
        s->gobj[player][slot] = NULL;
    }
}

void ifDestroyEnemyAbilityForEnemy(HSD_GObj* gobj)
{
    IfWork* w = ifGetWork();
    IfPlySceneSet32* s = &w->enemyability;
    s32 player;
    s32 slot;

    for (player = 0; player < 4; player++) {
        if (w->player[player] != -1) {
            for (slot = 0; slot < 32; slot++) {
                HSD_GObj* icon = s->gobj[player][slot];
                if (icon != NULL) {
                    IfData* ud = icon->user_data;
                    if (gobj == ud->u.enemyability.enemy) {
                        destroyIcon(player, slot);
                    }
                }
            }
        }
    }
}

static inline void removeSlot(s32 i, s32 j) {
    u8* b = (u8*)ifGetWork() + i * 0x80;
    IfWork* w = (IfWork*)(b + j * 4);
    if (w->enemyability.gobj[0][0] != NULL) {
        ifDestroyGObj(w->enemyability.gobj[0][0]);
        w->enemyability.gobj[0][0] = NULL;
    }
}

void ifDestroyAllEnemyAbility(void) {
    s32 i;
    s32 j;

    (u8*)ifGetWork();
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 32; j++) {
            removeSlot(i, j);
        }
    }
}
