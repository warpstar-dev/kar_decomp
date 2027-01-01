#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/sislib.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbcamera.h"
#include "game/mnscene.h"

void mnLoadingCameraGX(HSD_GObj* gobj, u32 pass) {
    HSD_CObj* cobj = gobj->hsd_obj;
    if (mnIsDrawEnabled() != 0 && (s32)HSD_CObjSetCurrent(cobj) != 0) {
        HSD_CObjEraseScreen(cobj, 0, 0, 1);
        GObj_RenderGXLinks(gobj, 7);
        HSD_CObjEndCurrent();
    }
}

void mnCreateLoadingCObj(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = GObj_Create(0x28, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(d->loading.scene_data->cameras->desc));
    GObj_SetupGXLinkMax(g, mnLoadingCameraGX, 0x14);
    g->gxlink_prios = 0x20000001;
    d->loading_camera = g;
}

void mnCObjThink(HSD_GObj* gobj, u32 pass) {
    HSD_CObj* cobj = gobj->hsd_obj;
    if (mnIsDrawEnabled() != 0 && (s32)HSD_CObjSetCurrent(cobj) != 0) {
        GObj_RenderGXLinks(gobj, 7);
        HSD_CObjEndCurrent();
    }
}

void mnCreateCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->common_scene_data, 0x28, 4, 7);
}

void CitySettings_CreateCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->selrule.scene_data, 0x28, 4, 7);
}

void mnCreateSelmapCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->selmap.scene_data, 0x28, 4, 7);
}

void mnCreateSelmapm2dCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->selmapm2d.scene_data, 0x28, 4, 7);
}

void mnCreateSelplyCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->selply.scene_data, 0x28, 4, 0x17);
}

void mnCreateSelplym2dCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->selplym2d.scene_data, 0x28, 4, 0x17);
}

void CityMenu_CreateCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->selplyct.scene_data, 0x28, 4, 0x17);
}

void mnCreateResultCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->result.scene_data, 0x28, 4, 7);
}

void mnCreateResultFrontCObj(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    union HSD_CObjDesc* v = d->result.scene_data->cameras->desc;
    g = GObj_Create(0x28, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(v));
    GObj_SetupGXLinkMax(g, mnCObjThink, 6);
    g->gxlink_prios = 0x11;
    d->camera2 = g;
}

void mnCreateResult2CObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->result.scene_data2, 0x28, 4, 7);
}

void mnCreateResult2FrontCObj(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    union HSD_CObjDesc* v = d->result.scene_data2->cameras->desc;
    g = GObj_Create(0x28, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(v));
    GObj_SetupGXLinkMax(g, mnCObjThink, 6);
    g->gxlink_prios = 0x11;
    d->camera2 = g;
}

void mnCreateResult4CObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->result.scene_data4, 0x28, 4, 0x17);
}

void mnCreateResultCtCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->resultct.scene_data, 0x28, 4, 7);
}

void mnCreateResultCtFrontCObj(void) {
    MnGlobal* d;
    union HSD_CObjDesc* v;
    HSD_GObj* g;

    d = mnGetGlobal();
    v = d->resultct.scene_data->cameras->desc;
    g = GObj_Create(0x28, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(v));
    GObj_SetupGXLinkMax(g, mnCObjThink, 6);
    g->gxlink_prios = 0x11;
    d->camera2 = g;
}

void mnCreateResultm2dCObj(void) {
    MnGlobal* d;
    union HSD_CObjDesc* v;
    HSD_GObj* g;

    d = mnGetGlobal();
    v = d->resultm2d.scene_data->cameras->desc;
    g = GObj_Create(0x28, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(v));
    GObj_SetupGXLinkMax(g, mnCObjThink, 4);
    g->gxlink_prios = 0x15;
    d->camera = g;
}

void mnCreateResultm2dBgCObj(void) {
    MnGlobal* d;
    union HSD_CObjDesc* v;
    HSD_GObj* g;

    d = mnGetGlobal();
    v = d->resultm2d.scene_data->cameras->desc;
    g = GObj_Create(0x28, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(v));
    GObj_SetupGXLinkMax(g, mnCObjThink, 2);
    g->gxlink_prios = 3;
    d->resultm2d.camera = g;
}

void mnCreateResultPlym2dCObj(void) {
    MnGlobal* d;
    union HSD_CObjDesc* v;
    HSD_GObj* g;

    d = mnGetGlobal();
    v = d->resultm2d.plym2d_scene_data->cameras->desc;
    g = GObj_Create(3, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(v));
    GObj_SetupGXLinkMax(g, mnCObjThink, 3);
    g->gxlink_prios = 0x61;
    d->resultm2d.plym2d_camera = g;
}

void mnCreateRadarctCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->radarct.scene_data, 0x28, 4, 5);
}

void mnCreateRadarctPlayerCObjs(void) {
    MnGlobal* d = mnGetGlobal();
    s32 i;
    HSD_CObj* cobj;
    Vec3 pos;
    f32 scale = 100.0f;
    f32 off;

    for (i = 0; i < 4; i++) {
        d->radarct.cameras[i] = mnMakeCamera(d->radarct.scene_data2, 0x28, 3, 0x61);
        cobj = d->radarct.cameras[i]->hsd_obj;
        lbcamera_SetRadarQuarterScreenView(cobj, i);
        HSD_CObjGetEyePosition(cobj, &pos);
        pos.x = pos.x + (off = scale * i);
        HSD_CObjSetEyePosition(cobj, &pos);
        HSD_CObjGetInterest(cobj, &pos);
        pos.x += off;
        HSD_CObjSetInterest(cobj, &pos);
    }
}

void fn_mnCreateRadarCtCamera(void) {
    MnGlobal* d = mnGetGlobal();
    d->radarct.camera = mnMakeCamera(d->radarct.scene_data, 0x28, 2, 3);
}

void mnCreateSelstadiumCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->selstadium.scene_data, 0x28, 4, 7);
}

static inline HSD_GObj* makeCamV(union HSD_CObjDesc* desc, s32 cls, s32 prio, u64 mask) {
    HSD_GObj* g = GObj_Create(cls, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(desc));
    GObj_SetupGXLinkMax(g, mnCObjThink, prio);
    g->gxlink_prios = mask;
    return g;
}

void TitleScreen_CreateCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = makeCamV(d->title.scene_data->cameras->desc, 0x28, 4, 4);
    d->title.kirby_camera = makeCamV(d->title.kirby_camera_desc, 0x28, 4, 0x61);
}

void mnCreateDialogueCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->dialogue.scene_data, 0x28, 4, 5);
}

void mnCreateProgressiveCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->progressive.scene_data, 0x28, 4, 5);
}

void mnCreateClearcheckerCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->clearchecker.scene_data, 0x28, 4, 0x301F);
    HSD_SisLib_CreateTextCanvas(0, d->camera, 0x28, 0x11, 0, 3, 1, 0);
}

void mnCreateLanCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->lan.scene_data, 0x28, 4, 5);
}

void mnCreateSboardCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera = mnMakeCamera(d->sboard.scene_data, 0x28, 4, 5);
}

void mnCreateResultEffectCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera3 = mnMakeCamera(d->result.scene_data, 0x28, 0x16, 0xB001);
}

void mnCreateResult2EffectCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera3 = mnMakeCamera(d->result.scene_data2, 0x28, 0x16, 0xB001);
}

void mnCreateResult4EffectCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera3 = mnMakeCamera(d->result.scene_data4, 0x28, 0x16, 0xB001);
}

void mnCreateResultm2dEffectCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera3 = mnMakeCamera(d->resultm2d.scene_data, 0x28, 0x16, 0xB001);
}

void mnCreateResultCtEffectCObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->camera3 = mnMakeCamera(d->resultct.scene_data, 0x28, 0x16, 0xB001);
}
