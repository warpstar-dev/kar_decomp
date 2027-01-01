#include "types.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/lblight.h"
#include "game/mnscene.h"
#include "game/mnmenu.h"

void mnCreateLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->common_scene_data);
}

void CitySettings_CreateLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->selrule.scene_data);
}

void mnCreateSelmapLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->selmap.scene_data);
}

void mnCreateSelmapm2dLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->selmapm2d.scene_data);
}

void mnCreateSelplyLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->selply.scene_data);
}

void mnCreateSelplym2dLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->selplym2d.scene_data);
}

void mnCreateSelplyCtLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->selplyct.scene_data);
}

void mnCreateRadarctLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->radarct.scene_data);
}

void mnCreateRadarctPlayerLObj(void) {
    MnGlobal* d;
    HSD_GObj* g;

    d = mnGetGlobal();
    g = GObj_Create(1, 1, 0);
    GObj_AddObject(g, HSD_GObj_LightKind, LObj_CreateAll(d->radarct.scene_data2->lights));
    GObj_SetupGXLink(g, HSD_GObj_LObjCallback, 0, 0);
    d->radarct.light = g;
}

void mnCreateSelstadiumLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->selstadium.scene_data);
}

void mnCreateResultLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->result.scene_data);
}

void mnCreateResult2LObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->result.scene_data2);
}

void mnCreateResult4LObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->result.scene_data4);
}

void mnCreateResultm2dLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->resultm2d.scene_data);
}

void mnCreateResultCtLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->resultct.scene_data);
}

void mnCreateResultPlym2dLObj(void) {
    MnGlobal* d;
    HSD_GObj* g;

    d = mnGetGlobal();
    g = GObj_Create(1, 1, 0);
    GObj_AddObject(g, HSD_GObj_LightKind, LObj_CreateAll(d->resultm2d.plym2d_scene_data->lights));
    GObj_SetupGXLink(g, HSD_GObj_LObjCallback, 0, 0);
    d->resultm2d.plym2d_light = g;
}

void TitleScreen_CreateLObj(void) {
    MnGlobal* d;
    HSD_GObj* g;

    d = mnGetGlobal();
    g = GObj_Create(1, 1, 0);
    GObj_AddObject(g, HSD_GObj_LightKind, LObj_CreateAll(d->title.kirby_lights));
    GObj_SetupGXLink(g, HSD_GObj_LObjCallback, 0, 0);
    d->light = g;
}

void mnCreateClearcheckerLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->clearchecker.scene_data);
}

void mnCreateDialogueLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->dialogue.scene_data);
}

void mnCreateProgressiveLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->progressive.scene_data);
}

void mnCreateLanLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->lan.scene_data);
}

void mnCreateSboardLObj(void) {
    MnGlobal* d = mnGetGlobal();
    d->light = mnMakeLight(d->sboard.scene_data);
}
