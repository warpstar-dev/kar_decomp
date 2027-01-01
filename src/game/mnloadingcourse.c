#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/gmglobal.h"

void mnLoadingCourseThink(HSD_GObj* gobj) {
    MnLoadingCoursePanel* d = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;

    if (d->timer > 0) {
        d->timer--;
        return;
    }
    HSD_JObjAnimAll(jobj);
    if (d->state == 2 && JObj_IsMatAnimPlaying(jobj) == 0) {
        mnDestroyAllLoadingCourse();
    }
}

/* The loading screens' scene-model section names, in data order: Air Ride, Top Ride, City Trial stadiums.  All
 * three loaders address them from one base, so they are this file's own data, defined ahead of the code. */
char String__ScMenLoadingAirridePlt_scene_models[] = "ScMenLoadingAirridePlt_scene_models";
char String__ScMenLoadingAirrideMag_scene_models[] = "ScMenLoadingAirrideMag_scene_models";
char String__ScMenLoadingAirrideSnd_scene_models[] = "ScMenLoadingAirrideSnd_scene_models";
char String__ScMenLoadingAirrideCld_scene_models[] = "ScMenLoadingAirrideCld_scene_models";
char String__ScMenLoadingAirrideAir_scene_models[] = "ScMenLoadingAirrideAir_scene_models";
char String__ScMenLoadingAirrideVal_scene_models[] = "ScMenLoadingAirrideVal_scene_models";
char String__ScMenLoadingAirrideStl_scene_models[] = "ScMenLoadingAirrideStl_scene_models";
char String__ScMenLoadingAirrideChk_scene_models[] = "ScMenLoadingAirrideChk_scene_models";
char String__ScMenLoadingAirrideGax_scene_models[] = "ScMenLoadingAirrideGax_scene_models";
char String__ScMenLoadingUerideGrs_scene_models[] = "ScMenLoadingUerideGrs_scene_models";
char String__ScMenLoadingUerideSnd_scene_models[] = "ScMenLoadingUerideSnd_scene_models";
char String__ScMenLoadingUerideSky_scene_models[] = "ScMenLoadingUerideSky_scene_models";
char String__ScMenLoadingUerideFir_scene_models[] = "ScMenLoadingUerideFir_scene_models";
char String__ScMenLoadingUerideRck_scene_models[] = "ScMenLoadingUerideRck_scene_models";
char String__ScMenLoadingUerideWtr_scene_models[] = "ScMenLoadingUerideWtr_scene_models";
char String__ScMenLoadingUerideIrn_scene_models[] = "ScMenLoadingUerideIrn_scene_models";

void fn_mnLoadLoadingStadiumCourseSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    struct HSD_Archive** arch = mnGetLoadingStadiumArchive();

    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[16], "ScMenLoadingStadiumZero_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[17], "ScMenLoadingStadiumPoint_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[18], "ScMenLoadingStadiumAir_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[19], "ScMenLoadingStadiumDeath_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[20], "ScMenLoadingStadiumJust_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[21], "ScMenLoadingStadiumHigh_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[22], "ScMenLoadingStadiumChicken_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[23], "ScMenLoadingStadiumBattle_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[25], "ScMenLoadingStadiumSingle_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[26], "ScMenLoadingStadiumContainer_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[24], "ScMenLoadingStadiumCoin_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[27], "ScMenLoadingStadiumDedede_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[28], "ScMenLoadingStadiumSub1_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[29], "ScMenLoadingStadiumSub2_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[30], "ScMenLoadingStadiumSub3_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[31], "ScMenLoadingStadiumSub4_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[32], "ScMenLoadingStadiumSub5_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[33], "ScMenLoadingStadiumSub6_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[34], "ScMenLoadingStadiumSub7_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[35], "ScMenLoadingStadiumSub8_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[36], "ScMenLoadingStadiumSub9_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[37], "ScMenLoadingStadiumSubPlt_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[38], "ScMenLoadingStadiumSubMag_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[39], "ScMenLoadingStadiumSubSnd_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[40], "ScMenLoadingStadiumSubCld_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[41], "ScMenLoadingStadiumSubAir_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[42], "ScMenLoadingStadiumSubVal_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[43], "ScMenLoadingStadiumSubStl_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[44], "ScMenLoadingStadiumSubChk_scene_models", 0);
    lbArchive_LoadSections(*arch, &p->loading.course.scene_models[45], "ScMenLoadingStadiumSubGax_scene_models", 0);
}

void mnLoadLoadingAirrideCourseSceneModels(void) {
    DynamicModelDesc*** models = mnGetGlobal()->loading.course.scene_models;
    struct HSD_Archive** p = mnGetLoadingAirrideArchive();

    lbArchive_LoadSections(*p, &models[0], String__ScMenLoadingAirridePlt_scene_models, 0);
    lbArchive_LoadSections(*p, &models[1], String__ScMenLoadingAirrideMag_scene_models, 0);
    lbArchive_LoadSections(*p, &models[2], String__ScMenLoadingAirrideSnd_scene_models, 0);
    lbArchive_LoadSections(*p, &models[3], String__ScMenLoadingAirrideCld_scene_models, 0);
    lbArchive_LoadSections(*p, &models[4], String__ScMenLoadingAirrideAir_scene_models, 0);
    lbArchive_LoadSections(*p, &models[5], String__ScMenLoadingAirrideVal_scene_models, 0);
    lbArchive_LoadSections(*p, &models[6], String__ScMenLoadingAirrideStl_scene_models, 0);
    lbArchive_LoadSections(*p, &models[7], String__ScMenLoadingAirrideChk_scene_models, 0);
    lbArchive_LoadSections(*p, &models[8], String__ScMenLoadingAirrideGax_scene_models, 0);
}

void mnLoadLoadingUerideCourseSceneModels(void) {
    DynamicModelDesc*** models = mnGetGlobal()->loading.course.scene_models;
    struct HSD_Archive** p = mnGetLoadingUerideArchive();

    lbArchive_LoadSections(*p, &models[9], String__ScMenLoadingUerideGrs_scene_models, 0);
    lbArchive_LoadSections(*p, &models[10], String__ScMenLoadingUerideSnd_scene_models, 0);
    lbArchive_LoadSections(*p, &models[11], String__ScMenLoadingUerideSky_scene_models, 0);
    lbArchive_LoadSections(*p, &models[12], String__ScMenLoadingUerideFir_scene_models, 0);
    lbArchive_LoadSections(*p, &models[13], String__ScMenLoadingUerideRck_scene_models, 0);
    lbArchive_LoadSections(*p, &models[14], String__ScMenLoadingUerideWtr_scene_models, 0);
    lbArchive_LoadSections(*p, &models[15], String__ScMenLoadingUerideIrn_scene_models, 0);
}

void fn_mnLoadLoadingStadiumCourseModels(void) {
    fn_mnLoadLoadingStadiumCourseSceneModels();
}

s8 mnGetLoadingStadiumCourseIndex(s8 x) {
    s8 r = -1;

    switch (x) {
    case 0:
    case 1:
    case 2:
    case 3:
        return x + 0x1C;
    case 4:
    case 5:
    case 6:
    case 23:
        break;
    case 7:
    case 8:
        return x + 0x15;
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        return x + 0x13;
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
        return x + 0x17;
    case -1:
    default:
        r = -1;
        break;
    }
    return r;
}

s8 mnGetLoadingStadiumNameIndex(s8 x) {
    switch (x) {
    case 0:
    case 1:
    case 2:
    case 3:
        return 0x10;
    case 4:
        return 0x12;
    case 5:
        return 0x11;
    case 6:
        return 0x15;
    case 7:
    case 8:
        return 0x17;
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        return 0x13;
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
        return 0x19;
    case 23:
        return 0x1B;
    case -1:
    default:
        return -1;
    }
}

static s8 mnGetLoadingCourseModelKind(s8 x) {
    s8 res;
    s8 r;
    if (gmGetCurrentMajor() == 5) {
        switch (x) {
        case 0:
            res = 9;
            break;
        case 1:
            res = 10;
            break;
        case 2:
            res = 11;
            break;
        case 3:
            res = 12;
            break;
        case 4:
            res = 13;
            break;
        case 5:
            res = 14;
            break;
        case 6:
            res = 15;
            break;
        case -1:
        default:
            res = -1;
            break;
        }
        goto out;
    }
    if (gmIsInStadium()) {
        switch (x) {
        case 0:
        case 1:
        case 2:
        case 3:
            r = 16;
            break;
        case 4:
            r = 18;
            break;
        case 5:
            r = 17;
            break;
        case 6:
            r = 21;
            break;
        case 7:
        case 8:
            r = 23;
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            r = 19;
            break;
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
            r = 25;
            break;
        case 23:
            r = 27;
            break;
        case -1:
        default:
            r = -1;
            break;
        }
        res = r;
        goto out;
    }
    switch (x) {
    case 0:
        res = 0;
        break;
    case 1:
        res = 1;
        break;
    case 2:
        res = 2;
        break;
    case 7:
        res = 7;
        break;
    case 5:
        res = 5;
        break;
    case 3:
        res = 3;
        break;
    case 6:
        res = 6;
        break;
    case 8:
        res = 8;
        break;
    case 4:
        res = 4;
        break;
    case -1:
    default:
        res = -1;
        break;
    }
out:
    return res;
}

void mnCreateLoadingCourse(s8 x, s8 mode) {
    MnLoadingCoursePanel* d;
    MnGlobal* base;
    HSD_JObj* jobj;
    HSD_GObj* gobj;
    DynamicModelDesc** desc;
    MnLoadingCourseSet* set;
    s8 i;

    i = mnGetLoadingCourseModelKind(x);
    if (i != -1) {
        base = mnGetGlobal();
        set = &base->loading.course;
        if (set->gobj[0] != NULL) {
            mnDestroyLoadingCourse(0);
        }
        desc = set->scene_models[i];
        gobj = GObj_Create(0x26, 0x1E, 0);
        jobj = HSD_JObjLoadJoint((*desc)->joint);
        GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
        GObj_SetupGXLink(gobj, mnElementGX, 0x1D, 0);
        HSD_GObj_SetupProc(gobj, mnLoadingCourseThink, 1);
        JObj_AddAnimSetFrameAndRate(jobj, mode, *desc, 0.0f, 1.0f);
        d = mnAddElementData(gobj, 0x18);
        d->state = mode;
        if (mode == 2) {
            d->timer = 1;
        } else {
            d->timer = 0;
        }
        set->gobj[0] = gobj;
    }
}

void mnCreateLoadingStadiumName(s8 x, s8 mode) {
    MnLoadingCoursePanel* d;
    MnGlobal* base;
    HSD_JObj* jobj;
    HSD_GObj* gobj;
    DynamicModelDesc** desc;
    MnLoadingCourseSet* set;
    s8 i;

    i = mnGetLoadingStadiumNameIndex(x);
    if (i != -1) {
        base = mnGetGlobal();
        set = &base->loading.course;
        if (set->gobj[0] != NULL) {
            mnDestroyLoadingCourse(0);
        }
        desc = set->scene_models[i];
        gobj = GObj_Create(0x26, 0x1E, 0);
        jobj = HSD_JObjLoadJoint((*desc)->joint);
        GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
        GObj_SetupGXLink(gobj, mnElementGX, 0x1D, 0);
        HSD_GObj_SetupProc(gobj, mnLoadingCourseThink, 1);
        JObj_AddAnimSetFrameAndRate(jobj, mode, *desc, 0.0f, 1.0f);
        d = mnAddElementData(gobj, 0x18);
        d->state = mode;
        if (mode == 2) {
            d->timer = 1;
        } else {
            d->timer = 0;
        }
        set->gobj[0] = gobj;
    }
}

void mnCreateLoadingStadiumCourseModel(s8 x, s8 mode) {
    MnLoadingCoursePanel* d;
    MnGlobal* base;
    HSD_JObj* jobj;
    HSD_GObj* gobj;
    DynamicModelDesc** desc;
    MnLoadingCourseSet* set;
    s8 i;

    i = mnGetLoadingStadiumCourseIndex(x);
    if (i != -1) {
        base = mnGetGlobal();
        set = &base->loading.course;
        if (set->gobj[1] != NULL) {
            mnDestroyLoadingCourse(1);
        }
        desc = set->scene_models[i];
        gobj = GObj_Create(0x26, 0x1E, 0);
        jobj = HSD_JObjLoadJoint((*desc)->joint);
        GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
        GObj_SetupGXLink(gobj, mnElementGX, 0x1D, 0);
        HSD_GObj_SetupProc(gobj, mnLoadingCourseThink, 1);
        JObj_AddAnimSetFrameAndRate(jobj, mode, *desc, 0.0f, 1.0f);
        d = mnAddElementData(gobj, 0x18);
        d->state = mode;
        if (mode == 2) {
            d->timer = 1;
        } else {
            d->timer = 0;
        }
        set->gobj[1] = gobj;
    }
}

void mnDestroyLoadingCourse(s8 i) {
    MnGlobal* p = mnGetGlobal();
    HSD_GObj** g = p->loading.course.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnSkipLoadingCourseIntro(void) {
    MnGlobal* d = mnGetGlobal();
    MnLoadingCourseSet* s = &d->loading.course;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (s->gobj[i] != NULL) {
            JObj_SetAllAOBJRateByFlags(s->gobj[i]->hsd_obj, 0xFFFF, 50.0f);
        }
    }
}

void mnDestroyAllLoadingCourse(void) {
    s32 i;

    (u8*)mnGetGlobal();
    for (i = 0; i < 2; i++) {
        mnDestroyLoadingCourse(i);
    }
}
