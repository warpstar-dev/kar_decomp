#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/lbaudio.h"
#include "game/gmglobal.h"

void MnLoading_Think(HSD_GObj* gobj) {
    MnLoadingTitlePanel* d = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;

    if (d->timer > 0) {
        d->timer--;
        return;
    }
    HSD_JObjAnimAll(jobj);
    if (d->state == 2 && JObj_IsAnimPlaying(jobj) == 0) {
        mnDestroyLoadingTitle();
    }
}

void mnLoadLoadingSceneModels(void) {
    DynamicModelDesc*** p = mnGetGlobal()->loading.title.scene_models;
    struct HSD_Archive** arch = mnGetLoadingArchive();

    lbArchive_LoadSections(*arch, &p[0], "ScMenLoadingSelrule_scene_models", 0);
    lbArchive_LoadSections(*arch, &p[1], "ScMenLoadingSelmap_scene_models", 0);
    lbArchive_LoadSections(*arch, &p[2], "ScMenLoadingSelmapm2d_scene_models", 0);
    lbArchive_LoadSections(*arch, &p[3], "ScMenLoadingSelply_scene_models", 0);
    lbArchive_LoadSections(*arch, &p[4], "ScMenLoadingSelplym2d_scene_models", 0);
    lbArchive_LoadSections(*arch, &p[5], "ScMenLoadingSelplyct_scene_models", 0);
    lbArchive_LoadSections(*arch, &p[6], "ScMenLoadingSelstadium_scene_models", 0);
}

void mnLoadLoadingAirrideSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLoadingAirrideArchive(), &p->loading.title.scene_models[7], "ScMenLoadingAirride_scene_models", 0);
}

void mnLoadLoadingUerideSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLoadingUerideArchive(), &p->loading.title.scene_models[8], "ScMenLoadingUeride_scene_models", 0);
}

void mnLoadLoadingCitySceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLoadingCityArchive(), &p->loading.title.scene_models[9], "ScMenLoadingCity_scene_models", 0);
}

void mnLoadLoadingStadiumSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLoadingStadiumArchive(), &p->loading.title.scene_models[10], "ScMenLoadingStadium_scene_models", 0);
}

static inline void setTimer(MnLoadingTitlePanel* d, s8 mode) {
    if (mode == 2) {
        d->timer = 1;
    } else {
        d->timer = 0;
    }
}

void mnCreateLoadingTitle(s8 idx, s8 mode) {
    MnLoadingTitleSet* s = &mnGetGlobal()->loading.title;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnLoadingTitlePanel* d;
    s32 m;

    if (s->gobj != NULL) {
        mnDestroyLoadingTitle();
    }
    if (s->scene_models[idx] != NULL) {
        gobj = GObj_Create(0x26, 0x1E, 0);
        jobj = HSD_JObjLoadJoint((*s->scene_models[idx])->joint);
        GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
        GObj_SetupGXLink(gobj, mnElementGX, 0x1D, 0);
        HSD_GObj_SetupProc(gobj, MnLoading_Think, 1);
        m = mode;
        JObj_AddAnimSetFrameAndRate(jobj, m, *s->scene_models[idx], 0.0f, 1.0f);
        d = mnAddElementData(gobj, 0x17);
        d->state = mode;
        setTimer(d, mode);
        switch (m) {
        case 1:
            break;
        case 0:
            lbaudio_PlaySFXFullVolume(SFX_cs_door_close);
            break;
        case 2:
            lbaudio_PlaySFXFullVolume(SFX_cs_door_open);
            break;
        }
        if (gmGetCurrentMajor() == 6 && gmGetCityMode() == 2 && idx == 9) {
            HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 5), 0x10);
        }
        s->gobj = gobj;
    }
}

void fn_mnSkipLoadingTitleIntro(void) {
    HSD_GObj* g = mnGetGlobal()->loading.title.gobj;
    if (g != NULL) {
        JObj_SetAllAOBJRateByFlags(g->hsd_obj, 0xFFFF, 50.0f);
    }
}

void mnDestroyLoadingTitle(void) {
    MnGlobal* p = mnGetGlobal();
    if (p->loading.title.gobj != NULL) {
        HSD_GObjFree(p->loading.title.gobj);
        p->loading.title.gobj = NULL;
    }
}
