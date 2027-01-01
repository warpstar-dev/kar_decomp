#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"

void mnLanShowConnectOne(void)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->lan.connect.gobj[0];
    if (g != NULL) {
        MnLanConnectPanel* u = g->user_data;
        HSD_JObj* j;
        u->state = 0;
        j = g->hsd_obj;
        JObj_AddAnimSetFrameAndRate(j, u->state, *d->lan.connect.scene_models, 0.0f, 1.0f);
        u->timer = 0;
        HSD_JObjReqAnimAll(j, 0.0f);
    }
}

void mnLanShowConnectTwo(void)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->lan.connect.gobj[0];
    if (g != NULL) {
        MnLanConnectPanel* u = g->user_data;
        HSD_JObj* j;
        u->state = 1;
        j = g->hsd_obj;
        JObj_AddAnimSetFrameAndRate(j, u->state, *d->lan.connect.scene_models, 0.0f, 1.0f);
        u->timer = 0;
        HSD_JObjReqAnimAll(j, 0.0f);
    }
}

void mnLanShowConnectThree(void)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->lan.connect.gobj[0];
    if (g != NULL) {
        MnLanConnectPanel* u = g->user_data;
        HSD_JObj* j;
        u->state = 3;
        j = g->hsd_obj;
        JObj_AddAnimSetFrameAndRate(j, u->state, *d->lan.connect.scene_models, 0.0f, 1.0f);
        u->timer = 0;
        HSD_JObjReqAnimAll(j, 0.0f);
    }
}

void mnLanShowConnectFour(void)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->lan.connect.gobj[0];
    if (g != NULL) {
        MnLanConnectPanel* u = g->user_data;
        HSD_JObj* j;
        u->state = 5;
        j = g->hsd_obj;
        JObj_AddAnimSetFrameAndRate(j, u->state, *d->lan.connect.scene_models, 0.0f, 1.0f);
        u->timer = 0;
        HSD_JObjReqAnimAll(j, 0.0f);
    }
}

void mnLanSetConnectIndicatorNum(s32 n)
{
    HSD_GObj* g = mnGetGlobal()->lan.connect.gobj[0];
    if (g != NULL) {
        MnLanConnectPanel* u = g->user_data;
        HSD_JObjSetFlagsAll(u->indicators[0], 0x10);
        HSD_JObjSetFlagsAll(u->indicators[1], 0x10);
        HSD_JObjSetFlagsAll(u->indicators[2], 0x10);
        HSD_JObjSetFlagsAll(u->indicators[3], 0x10);
        switch (n) {
        case 4:
            HSD_JObjClearFlagsAll(u->indicators[3], 0x10);
        case 3:
            HSD_JObjClearFlagsAll(u->indicators[2], 0x10);
        case 2:
            HSD_JObjClearFlagsAll(u->indicators[1], 0x10);
        case 1:
            HSD_JObjClearFlagsAll(u->indicators[0], 0x10);
            break;
        default:
            HSD_JObjClearFlagsAll(u->indicators[0], 0x10);
            break;
        }
    }
}

void mnShowLanConnect(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.connect.gobj[0] != NULL) {
        mnShowElement(d->lan.connect.gobj[0]);
    }
}

void mnHideLanConnect(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.connect.gobj[0] != NULL) {
        mnHideElement(d->lan.connect.gobj[0]);
    }
}

static inline s32 countHidden(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.connect.gobj[0];
    s32 n = 0;
    s32 i;
    MnLanConnectPanel* u;
    if (g == NULL) {
        return 1;
    }
    u = g->user_data;
    for (i = 0; i < 4; i++) {
        if (!(HSD_JObjGetFlags(u->indicators[i]) & 0x10)) {
            n++;
        }
    }
    return n;
}

static inline void setState(s32 state)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->lan.connect.gobj[0];
    if (g != NULL) {
        MnLanConnectPanel* u = g->user_data;
        HSD_JObj* j;
        j = g->hsd_obj;
        u->state = state;
        JObj_AddAnimSetFrameAndRate(j, u->state, *d->lan.connect.scene_models, 0.0f, 1.0f);
        HSD_JObjReqAnimAll(j, 0.0f);
    }
}

static void mnLanConnectThink(HSD_GObj* gobj)
{
    HSD_JObj* jobj;
    MnLanConnectPanel* u;
    mnGetGlobal();
    jobj = gobj->hsd_obj;
    u = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    u->timer++;
    switch (u->state) {
    case 1:
        if (countHidden() > 2 && u->timer >= 9) {
            u->timer = 0;
            setState(2);
        }
    case 3:
        if (countHidden() > 3 && u->timer >= 9) {
            u->timer = 0;
            setState(4);
        }
        break;
    case 5:
        u->timer = 0;
        break;
    default:
        if (u->timer == 0x59) {
            u->timer = 0;
            HSD_JObjReqAnimAll(jobj, 0.0f);
        }
        break;
    }
}

void mnLoadLanConnectSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLanArchive(), &d->lan.connect, "ScMenLanConnect_scene_models", 0);
}

void mnCreateLanConnect(void) {
    MnGlobal* p;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnLanConnectPanel* d;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->lan.connect.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnLanConnectThink, 1);
    mnAddAnim(jobj, *p->lan.connect.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(gobj, 0xBA);
    d->indicators[0] = GObj_GetJObjAtIndex(gobj, 1);
    d->indicators[1] = GObj_GetJObjAtIndex(gobj, 2);
    d->indicators[2] = GObj_GetJObjAtIndex(gobj, 3);
    d->indicators[3] = GObj_GetJObjAtIndex(gobj, 4);
    d->state = 0;
    d->timer = 0;
    p->lan.connect.gobj[0] = gobj;
}

void mnDestroyLanConnect(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.connect.gobj[0] != NULL) {
        HSD_GObjFree(d->lan.connect.gobj[0]);
        d->lan.connect.gobj[0] = NULL;
    }
}
