#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnpanel.h"
#include "game/gmglobal.h"
#include "game/lbairride.h"
#include "game/mnlib.h"

void mnRadarctPosThink(HSD_GObj* gobj) {
}

void mnLoadRadarctPosSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetRadarctArchive(), &d->radarct.pos, "ScMenRadarctPos_scene_models", 0);
}

void mnInitRadarctPosPlayers(HSD_GObj* gobj) {
    s32 i;
    s32 m;
    MnRadarctPosPanel* mn;
    s32 n;
    s32 j;
    s32 k;

    n = 0;
    mn = gobj->user_data;

    for (i = 0; i < 4; i++) {
        if (gmGetPlyPKind(i) == 0 || gmGetPlyPKind(i) == 1) {
            n++;
        }
    }
    if (n <= 1) {
        n = 2;
    }
    if (n >= 3) {
        n = 4;
    }
    mn->view_num = n;
    if (mn->view_num <= 2) {
        mn->players[0] = -1;
        mn->players[1] = -1;
        mn->players[2] = -1;
        mn->players[3] = -1;
        j = 0;
        for (k = 0; k < 4; k++) {
            if (gmGetPlyPKind(k) == 0 || gmGetPlyPKind(k) == 1) {
                mn->players[j] = k;
                j++;
            }
        }
    } else {
        for (m = 0; m < 4; m++) {
            if (gmGetPlyPKind(m) == 0 || gmGetPlyPKind(m) == 1) {
                mn->players[m] = m;
            } else {
                mn->players[m] = -1;
            }
        }
    }
}

s32 mnGetRadarctPosViewNum(void) {
    return ((MnRadarctPosPanel*)mnGetGlobal()->radarct.pos.gobj[0]->user_data)->view_num;
}

s32 mnGetRadarctPosPlayers(s32 i) {
    MnRadarctPosPanel* mn = mnGetGlobal()->radarct.pos.gobj[0]->user_data;
    return mn->players[i];
}

void mnGetRadarctPosPos(s32 i, Vec3* out, f32* f) {
    MnRadarctPosPanel* mn = mnGetGlobal()->radarct.pos.gobj[0]->user_data;
    *out = mn->pos[i];
    if (f != NULL) {
        *f = mn->rate;
    }
}

void mnCreateRadarctPos(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnRadarctPosPanel* mn;

    d = mnGetGlobal();
    gobj = mnCreateElementGObj((*d->radarct.pos.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnRadarctPosThink, 1);
    mnAddAnim(jobj, *d->radarct.pos.scene_models, 0.0f, 1.0f);
    mn = mnAddElementData(gobj, 0xAE);
    mn->rate = 1.0f;
    mnInitRadarctPosPlayers(gobj);
    mn->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    mn->jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
    mn->jobjs[2] = GObj_GetJObjAtIndex(gobj, 3);
    mn->jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
    HSD_JObjGetTranslation(mn->jobjs[0], &mn->pos[0]);
    HSD_JObjGetTranslation(mn->jobjs[1], &mn->pos[1]);
    HSD_JObjGetTranslation(mn->jobjs[2], &mn->pos[2]);
    HSD_JObjGetTranslation(mn->jobjs[3], &mn->pos[3]);
    d->radarct.pos.gobj[0] = gobj;
}

void mnSkipRadarctPosIntro(void) {
    HSD_GObj* g = mnGetGlobal()->radarct.pos.gobj[0];
    HSD_JObj* jobj;
    if (g != NULL) {
        jobj = g->hsd_obj;
        ((MnRadarctPosPanel*) g->user_data)->rate = 50.0f;
        JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 50.0f);
    }
}

void mnDestroyRadarctPos(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->radarct.pos.gobj[0] != NULL) {
        HSD_GObjFree(d->radarct.pos.gobj[0]);
        d->radarct.pos.gobj[0] = NULL;
    }
}
