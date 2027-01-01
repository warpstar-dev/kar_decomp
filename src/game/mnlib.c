#include "types.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/archive.h"
#include "game/mnglobal.h"
#include "game/mnlibtypes.h"
#include "game/efrequest.h"
#include "msl/string.h"
#include "game/gmglobal.h"
#include "game/mnmenu.h"
#include "game/lbkdcoll.h"
#include "game/lbdvd.h"
#include "game/efdata.h"
#include "game/effect.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/lbbgflash.h"
#include "game/mnlib.h"
#include "game/ifwork.h"

static MnGlobal mnGlobal; /* returned by mnGetGlobal */

MnGlobal* mnGetGlobal(void) {
    return &mnGlobal;
}

static struct HSD_Archive* mnLoadingArchive;
static struct HSD_Archive* mnLoadingAirrideArchive;
static struct HSD_Archive* mnLoadingUerideArchive;
static struct HSD_Archive* mnLoadingCityArchive;
static struct HSD_Archive* mnLoadingStadiumArchive;
static struct HSD_Archive* mnRadarctArchive;
static struct HSD_Archive* mnMainMenuArchive;
static struct HSD_Archive* mnSelmapArchive;
static struct HSD_Archive* mnSelmapm2dArchive;
static struct HSD_Archive* mnSelplyArchive;
static struct HSD_Archive* mnSelplym2dArchive;
static struct HSD_Archive* mnSelplyCtArchive;
static struct HSD_Archive* mnSelstadiumArchive;
static struct HSD_Archive* mnResultArchive;
static struct HSD_Archive* mnResult2Archive;
static struct HSD_Archive* mnResult4Archive;
static struct HSD_Archive* mnResultm2dArchive;
static struct HSD_Archive* mnResultCtArchive;
static struct HSD_Archive* mnSelruleArchive;
static struct HSD_Archive* mnTitleArchive;
static struct HSD_Archive* mnClCheckArchive;
static struct HSD_Archive* mnDialogueArchive;
static struct HSD_Archive* mnProgreArchive;
static struct HSD_Archive* mnLanArchive;
static struct HSD_Archive* mnBestrapArchive;

struct HSD_Archive** mnGetMainMenuArchive(void) {
    return &mnMainMenuArchive;
}

struct HSD_Archive** mnGetSelruleArchive(void) {
    return &mnSelruleArchive;
}

struct HSD_Archive** mnGetSelmapArchive(void) {
    return &mnSelmapArchive;
}

struct HSD_Archive** mnGetSelmapm2dArchive(void) {
    return &mnSelmapm2dArchive;
}

struct HSD_Archive** mnGetSelplyArchive(void) {
    return &mnSelplyArchive;
}

struct HSD_Archive** mnGetSelplym2dArchive(void) {
    return &mnSelplym2dArchive;
}

struct HSD_Archive** mnGetSelplyCtArchive(void) {
    return &mnSelplyCtArchive;
}

struct HSD_Archive** mnGetLoadingArchive(void) {
    return &mnLoadingArchive;
}

struct HSD_Archive** mnGetLoadingAirrideArchive(void) {
    return &mnLoadingAirrideArchive;
}

struct HSD_Archive** mnGetLoadingUerideArchive(void) {
    return &mnLoadingUerideArchive;
}

struct HSD_Archive** mnGetLoadingCityArchive(void) {
    return &mnLoadingCityArchive;
}

struct HSD_Archive** mnGetLoadingStadiumArchive(void) {
    return &mnLoadingStadiumArchive;
}

struct HSD_Archive** mnGetRadarctArchive(void) {
    return &mnRadarctArchive;
}

struct HSD_Archive** mnGetSelstadiumArchive(void) {
    return &mnSelstadiumArchive;
}

struct HSD_Archive** mnGetResultArchive(void) {
    return &mnResultArchive;
}

struct HSD_Archive** mnGetResult2Archive(void) {
    return &mnResult2Archive;
}

struct HSD_Archive** mnGetResult4Archive(void) {
    return &mnResult4Archive;
}

struct HSD_Archive** mnGetResultm2dArchive(void) {
    return &mnResultm2dArchive;
}

struct HSD_Archive** mnGetResultCtArchive(void) {
    return &mnResultCtArchive;
}

struct HSD_Archive** mnGetTitleArchive(void) {
    return &mnTitleArchive;
}

void mnClearPreloadMenuFiles(void) {
    int i;
    for (i = 0; i < 23; i++) {
        mnGlobal.preload[i] = 0;
    }
}

void mnPreloadMenuFile(s32 kind)
{
    switch (kind) {
    case 0:
        lbDvd_CreatePreloadEntry(5, "MnLoadingAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 1:
        lbDvd_CreatePreloadEntry(5, "MnLoadingairrideAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 2:
        lbDvd_CreatePreloadEntry(5, "MnLoadinguerideAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 3:
        lbDvd_CreatePreloadEntry(5, "MnLoadingcityAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 4:
        lbDvd_CreatePreloadEntry(5, "MnLoadingstadiumAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 5:
        lbDvd_CreatePreloadEntry(5, "MnRadarctAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 6:
        lbDvd_CreatePreloadEntry(5, "MnAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 7:
        lbDvd_CreatePreloadEntry(5, "MnSelmapAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 8:
        lbDvd_CreatePreloadEntry(5, "MnSelmapm2dAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 9:
        lbDvd_CreatePreloadEntry(5, "MnSelplyAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 10:
        lbDvd_CreatePreloadEntry(5, "MnSelplym2dAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 11:
        lbDvd_CreatePreloadEntry(5, "MnSelplyCtAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 12:
        lbDvd_CreatePreloadEntry(5, "MnSelstadiumAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 13:
        lbDvd_CreatePreloadEntry(5, "MnResultAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 14:
        lbDvd_CreatePreloadEntry(5, "MnResult2All.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 15:
        lbDvd_CreatePreloadEntry(5, "MnResult4All.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 16:
        lbDvd_CreatePreloadEntry(5, "MnResultm2dAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 17:
        lbDvd_CreatePreloadEntry(5, "MnResultCtAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 18:
        lbDvd_CreatePreloadEntry(5, "MnSelruleAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 19:
        lbDvd_CreatePreloadEntry(5, "MnTitleAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 20:
        lbDvd_CreatePreloadEntry(5, "MnClCheckAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 21:
        lbDvd_CreatePreloadEntry(5, "MnLanAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    case 22:
        lbDvd_CreatePreloadEntry(5, "MnBestrapAll.", 6, 6, 0, 1, 100, 32, 0);
        break;
    }
}

void mnPreloadMenuFiles(void) {
    int i;
    MnGlobal* w = &mnGlobal;
    for (i = 0; i < 23; i++) {
        if (w->preload[i] != 0) {
            mnPreloadMenuFile(i);
        }
    }
}

void mnDestroyLoadingCObj(void) {
    MnGlobal* w = &mnGlobal;
    if (w->loading_camera != NULL) {
        HSD_GObjFree(w->loading_camera);
        w->loading_camera = NULL;
    }
}

void mnEnableDraw(void) {
    mnGlobal.draw_enabled = 1;
}

void mnDisableDraw(void) {
    mnGlobal.draw_enabled = 0;
}

s32 mnIsDrawEnabled(void) {
    MnGlobal* w = &mnGlobal;
    return w->draw_enabled;
}

void mnInitGlobal(void) {
    MnGlobal* w = (MnGlobal*)&mnGlobal;
    memset(w, 0, sizeof(MnGlobal));
    mnBestrapArchive = mnLanArchive = mnProgreArchive = mnDialogueArchive = mnClCheckArchive = mnTitleArchive = mnSelruleArchive = mnResultCtArchive = mnResultm2dArchive = mnResult4Archive = mnResult2Archive = mnResultArchive = mnSelstadiumArchive = mnSelplyCtArchive = mnSelplym2dArchive = mnSelplyArchive = mnSelmapm2dArchive = mnSelmapArchive = mnMainMenuArchive = mnRadarctArchive = mnLoadingStadiumArchive = mnLoadingCityArchive = mnLoadingUerideArchive = mnLoadingAirrideArchive = mnLoadingArchive = 0;
    w->effect = -1;
}

#define unload unload_80131928

static inline void unload(HSD_Archive** pp) {
    HSD_Archive** p = pp;
    if (*pp != NULL) {
        lbArchive_FreeArchive(*p);
        *pp = NULL;
    }
}

void mnFreeGlobal(void) {
    MnGlobal* p = &mnGlobal;
    s32 i;

    if (p->camera != NULL) {
        HSD_GObjFree(p->camera);
        p->camera = NULL;
    }
    if (p->light != NULL) {
        HSD_GObjFree(p->light);
        p->light = NULL;
    }
    if (p->title.kirby_camera != NULL) {
        HSD_GObjFree(p->title.kirby_camera);
        p->title.kirby_camera = NULL;
    }
    for (i = 0; i < 4; i++) {
        if (p->radarct.cameras[i] != NULL) {
            HSD_GObjFree(p->radarct.cameras[i]);
            p->radarct.cameras[i] = NULL;
        }
    }
    if (p->radarct.camera != NULL) {
        HSD_GObjFree(p->radarct.camera);
        p->radarct.camera = NULL;
    }
    if (p->radarct.light != NULL) {
        HSD_GObjFree(p->radarct.light);
        p->radarct.light = NULL;
    }
    if (p->resultm2d.camera != NULL) {
        HSD_GObjFree(p->resultm2d.camera);
        p->resultm2d.camera = NULL;
    }
    if (p->resultm2d.plym2d_camera != NULL) {
        HSD_GObjFree(p->resultm2d.plym2d_camera);
        p->resultm2d.plym2d_camera = NULL;
    }
    if (p->resultm2d.plym2d_light != NULL) {
        HSD_GObjFree(p->resultm2d.plym2d_light);
        p->resultm2d.plym2d_light = NULL;
    }
    if (p->camera3 != NULL) {
        HSD_GObjFree(p->camera3);
        p->camera3 = NULL;
    }
    if (p->camera2 != NULL) {
        HSD_GObjFree(p->camera2);
        p->camera2 = NULL;
    }
    if (mnGlobal.loading_camera != NULL) {
        HSD_GObjFree(mnGlobal.loading_camera);
        mnGlobal.loading_camera = NULL;
    }
    unload(&mnMainMenuArchive);
    unload(&mnSelruleArchive);
    unload(&mnSelmapArchive);
    unload(&mnSelmapm2dArchive);
    unload(&mnSelplyArchive);
    unload(&mnSelplym2dArchive);
    unload(&mnSelplyCtArchive);
    unload(&mnLoadingArchive);
    unload(&mnLoadingAirrideArchive);
    unload(&mnLoadingUerideArchive);
    unload(&mnLoadingCityArchive);
    unload(&mnLoadingStadiumArchive);
    unload(&mnRadarctArchive);
    unload(&mnSelstadiumArchive);
    unload(&mnResultArchive);
    unload(&mnResult2Archive);
    unload(&mnResult4Archive);
    unload(&mnResultm2dArchive);
    unload(&mnResultCtArchive);
    unload(&mnTitleArchive);
    mnUnloadClCheckArchive();
    mnUnloadDialogueArchive();
    mnUnloadProgreArchive();
    mnUnloadLanArchive();
    mnUnloadBestrapArchive();
}

HSD_ObjAllocData mnlib_userdata_objalloc_data; 

void MainMenu_Init(void) {
    SceneDesc* scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[6] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnMainMenuArchive, "MnAll.");
    lbArchive_LoadSections(mnMainMenuArchive, &scene_data, "ScMenCommon_scene_data", 0);
    mnGlobal.common_scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateCObj();
    mnCreateLObj();
    mnLoadBgSceneModels();
    mnLoadPanelSceneModels();
    mnLoadMovieSceneModels();
    mnLoadDvdSceneModels();
    mnLoadCursorSceneModels();
    mnLoadCursorposSceneModels();
    mnLoadCursor1SceneModels();
    mnLoadMarkSceneModels();
    mnLoadModeMarkSceneModels();
    mnLoadOpmovcursorSceneModels();
    mnLoadOpdelpanelSceneModels();
    mnLoadOpdelcursorSceneModels();
    mnLoadOpdelwinSceneModels();
    mnLoadOprumpanelSceneModels();
    mnLoadOprumcontSceneModels();
    mnLoadOprumnoconSceneModels();
    mnLoadOprumonoffSceneModels();
    mnLoadOpsndpanelSceneModels();
    mnLoadOpsndframeSceneModels();
    mnLoadOpsndcursor0SceneModels();
    mnLoadOpsndcursor1SceneModels();
    mnLoadOpsndcursor2SceneModels();
    mnLoadOpsndcursor3SceneModels();
    mnLoadLoadingSceneModels();
}

void mnCreateMainMenu(void) {
    s32 i;
    s32 j;

    mnCreateBackground();
    mnCreatePanel();
    mnCreateMark();
    mnCreateMovie();
    mnCreateCursor();
    mnCreateDvd();
    for (i = 0; i < 2; i++) {
        mnCreateCursorpos(i);
        for (j = 0; j < 6; j++) {
            mnCreateCursor1(i, j);
        }
    }
}

void mnInitMainMenuSis(void) {
    mnLoadSisMenuData();
    mnCreateSisCanvas();
}

void MainMenu_InitModeMenu(s8 a, s8 b) {
    mnOpenCursor();
    mnOpenMoviePanel();
    mnAnimateMenuNameInitial(a);
    mnHideMark();
    mnSetBackgroundColor(b);
}

void MainMenu_SetMovieMode(s8 a) {
    mnSetMovieMode(a);
}

void MainMenu_UpdateModeMenu(s8 a, s8 b, s8 c, s8 d) {
    mnSelectCursor(a, d);
    mnSetDvdActive(b);
    mnSetDescription(MainMenu_DescriptionID[c]);
    mnStartMenuDescription();
}

void MainMenu_SelectCursor(s8 a, s8 b, s8 c) {
    mnSelectCursor(a, c);
    mnSetDescription(MainMenu_DescriptionID[b]);
}

void MainMenu_DeselectCursor(s8 a, s8 b) {
    mnDeselectCursor(a, b);
}

void MainMenu_ModeInit(s8 a, s8 b, s8 c) {
    mnAnimateMenuNameAdvance(a);
    mnCloseMoviePanel();
    mnSetDvdActive(0);
    mnClearCursor();
    mnAnimateOptionsEnter(0);
    mnOpenMark(b, c);
    mnFadeBackgroundColor(c);
}

void MainMenu_ReturnToModeMenu(s8 a) {
    mnAnimateMenuNameRegress(a);
    mnReopenCursor();
    mnReopenMoviePanel();
    mnAnimateOptionsLeave(0);
    mnCloseMark();
    mnFadeBackgroundColor(0);
    mnDestroyModeMark();
}

void MainMenu_InitSubmenu(s8 a, s8 b, s8 c, s8 d) {
    mnAnimateMenuNameInitial(b);
    mnOpenMark(c, d);
    mnSetBackgroundColor(d);
    mnAnimateOptionsEnter(a);
}

void MainMenu_InitOptionVisibility(s8 a, s8 b) {
    mnInitOptionVisibility(a, b);
}

void MainMenu_SetOptionNameFrame(s8 a, s8 b, s8 c, s8 e) {
    mnSetOptionNameFrame(a, b, c, e);
}

void MainMenu_SelectOption(s8 a, s8 b, s8 c, s8 d) {
    mnSelectCursor1(a, b);
    mnSetDescription(MainMenu_DescriptionID[c]);
    mnStartMenuDescription();
    mnSetMarkIcon(d);
    switch (d) {
    case 10:
        mnCreateMarkAr();
        break;
    case 20:
        mnCreateMarkUr();
        break;
    case 30:
        mnCreateMarkCt();
        break;
    default:
        mnDestroyModeMark();
        break;
    }
}

void MainMenu_DeselectOption(s8 a, s8 b) {
    mnDeselectCursor1(a, b);
}

void MainMenu_SelectOptionNoMark(s8 a, s8 b, s8 c) {
    mnSelectCursor1(a, b);
    mnSetDescription(MainMenu_DescriptionID[c]);
}

void MainMenu_EnterSubmenu(s8 a, s8 b, s8 c) {
    mnAnimateMenuNameAdvance(b);
    mnAnimateOptionsBack(a - 1);
    mnAnimateOptionsEnter(a);
    mnChangeMarkIcon(c);
}

void MainMenu_LeaveSubmenu(s8 a, s8 b, s8 c) {
    mnAnimateMenuNameRegress(b);
    mnAnimateOptionsLeave(a + 1);
    mnAnimateOptionsReturn(a);
    mnChangeMarkIcon(c);
}

void MainMenu_InitOpmov(s8 a, s8 b, s8 c, s8 d, s8 e, s8 f) {
    mnCreateOpmovcursor(c, b);
    mnSetDescription(MainMenu_DescriptionID[d]);
    mnAnimateMenuNameInitial(a);
    mnOpenMark(f, e);
    mnSetBackgroundColor(e);
}

void MainMenu_EnterOpmov(s8 a, s8 b, s8 c, s8 d, s8 e) {
    mnCreateOpmovcursor(d, c);
    mnSetDescription(MainMenu_DescriptionID[e]);
    mnAnimateMenuNameAdvance(b);
    mnAnimateOptionsBack(a);
}

void MainMenu_UpdateOpmovCursor(s8 a, s8 b) {
    mnSetOpmovcursorSubCursor(a);
    mnSetDescription(MainMenu_DescriptionID[b]);
    mnStartMenuDescription();
}

void MainMenu_LeaveOpmov(s8 a, s8 b) {
    mnCloseOpmovcursor();
    mnAnimateOptionsReturn(a);
    mnAnimateMenuNameRegress(b);
}

void MainMenu_InitOpdel(s8 a, s8 b, s8 c, s8 d, s8 e) {
    mnCreateOpdelcursor(b);
    mnCreateOptionDeleteBackground();
    mnSetDescription(MainMenu_DescriptionID[c]);
    mnAnimateMenuNameInitial(a);
    mnOpenMark(e, d);
    mnSetBackgroundColor(d);
}

void MainMenu_EnterOpdel(s8 a, s8 b, s8 c, s8 d) {
    mnCreateOpdelcursor(c);
    mnCreateOptionDeleteBackground();
    mnSetDescription(MainMenu_DescriptionID[d]);
    mnAnimateOptionsBack(a);
    mnAnimateMenuNameAdvance(b);
}

void MainMenu_UpdateOpdelCursor(s8 a, s8 b) {
    mnSetOpdelcursorSubCursor(a);
    mnSetDescription(MainMenu_DescriptionID[b]);
    mnStartMenuDescription();
}

void MainMenu_CreateOpdelwin(s8 a, s8 b) {
    mnCreateOpdelwin(a, b);
}

void MainMenu_SetOpdelwinChoice(s8 a, s8 b) {
    mnSetOpdelwinChoice(a, b);
}

void MainMenu_DestroyOpdelwin(void) {
    mnDestroyOpdelwin();
}

void MainMenu_LeaveOpdel(s8 a, s8 b) {
    mnCloseOptionDeleteBackground();
    mnAnimateOptionsReturn(a);
    mnAnimateMenuNameRegress(b);
}

void MainMenu_InitOprum(s8 a, s8 b, s8 c, s8 d) {
    s32 i;

    mnCreateOprumpanel();
    mnSetDescription(MainMenu_DescriptionID[b]);
    mnAnimateMenuNameInitial(a);
    for (i = 0; i < 4; i++) {
        mnCreateOprumonoff(i);
    }
    mnOpenMark(d, c);
    mnSetBackgroundColor(c);
}

void MainMenu_EnterOprum(s8 a, s8 b, s8 c) {
    s32 i;

    mnCreateOprumpanel();
    mnSetDescription(MainMenu_DescriptionID[c]);
    mnAnimateOptionsBack(a);
    mnAnimateMenuNameAdvance(b);
    for (i = 0; i < 4; i++) {
        mnCreateOprumonoff(i);
    }
}

void MainMenu_CreateOprumcont(s8 i) {
    mnCreateOprumcont(i);
}

void fn_MainMenu_StartOprumcontRumble(s8 i) {
    mnStartOprumcontRumble(i);
}

void MainMenu_DestroyOprumcont(s8 i) {
    mnDestroyOprumcont(i);
}

void MainMenu_CreateOprumnocon(s8 i) {
    mnCreateOprumnocon(i);
}

void MainMenu_DestroyOprumnocon(s8 i) {
    mnDestroyOprumnocon(i);
}

void MainMenu_SetOprumonoff(s8 i, s8 f) {
    mnSetOprumonoff(i, f);
}

void MainMenu_LeaveOprum(s8 a, s8 b) {
    mnAnimateOptionsReturn(a);
    mnCloseOprumpanel();
    mnAnimateMenuNameRegress(b);
}

void MainMenu_InitOpsnd(s8 a, s8 b, s16 c, s8 d, s8 e) {
    mnCreateSoundCursor(b);
    mnCreateSoundOptionSelection();
    mnCreateOpsndcursor1();
    mnCreateOpsndcursor2();
    mnCreateOpsndcursor3();
    mnCreateOpsndpanel();
    mnSetDescription(MainMenu_DescriptionID[c]);
    mnAnimateMenuNameInitial(a);
    mnOpenMark(e, d);
    mnSetBackgroundColor(d);
}

void MainMenu_EnterOpsnd(s8 a, s8 b, s8 c, s16 d) {
    mnCreateSoundCursor(c);
    mnCreateSoundOptionSelection();
    mnCreateOpsndcursor1();
    mnCreateOpsndcursor2();
    mnCreateOpsndcursor3();
    mnCreateOpsndpanel();
    mnSetDescription(MainMenu_DescriptionID[d]);
    mnAnimateOptionsBack(a);
    mnAnimateMenuNameAdvance(b);
}

void MainMenu_UpdateOpsndCursor(s8 a, s16 b) {
    mnSetOpsndcursor0SubCursor(a);
    mnSetDescription(MainMenu_DescriptionID[b]);
    mnStartMenuDescription();
}

void MainMenu_SelectOpsndRow(s8 a) {
    switch (a) {
    case 0:
        mnSetOpsndcursor1Selected(1);
        break;
    case 1:
        mnSetOpsndcursor2Selected(1);
        break;
    case 2:
        mnSetOpsndcursor3Selected(1);
        break;
    }
}

void MainMenu_DeselectOpsndRow(s8 a) {
    switch (a) {
    case 0:
        mnSetOpsndcursor1Selected(0);
        break;
    case 1:
        mnSetOpsndcursor2Selected(0);
        break;
    case 2:
        mnSetOpsndcursor3Selected(0);
        break;
    }
}

void MainMenu_SetOpsndValues(s8 a, f32 b, s16 c) {
    mnSetOpsndcursor1SoundMode(a);
    mnSetOpsndcursor2Balance(b);
    mnSetOpsndcursor3Value(c);
}

void MainMenu_SetOpsndSoundMode(s8 a, s16 b) {
    mnSetOpsndcursor1SoundMode(a);
    mnSetDescription(MainMenu_DescriptionID[b]);
    mnStartMenuDescription();
}

void MainMenu_SetOpsndcursor2Balance(f32 a) {
    mnSetOpsndcursor2Balance(a);
}

void MainMenu_SetOpsndSong(s16 a, s16 b) {
    mnSetOpsndcursor3Value(a);
    mnSetDescription(MainMenu_DescriptionID[b]);
    mnStartMenuDescription();
}

void MainMenu_LeaveOpsnd(s8 a, s8 b) {
    mnAnimateOptionsReturn(a);
    mnCloseOpsndpanel();
    mnCloseSoundOptionSelection();
    mnAnimateMenuNameRegress(b);
}

void mnExitMainMenu(void) {
    mnFreeGlobal();
    mnDestroyBackground();
    mnDestroyPanel();
    mnDestroyMovie();
    mnDestroyDvd();
    mnDestroyCursor();
    mnDestroyCursorpos();
    mnDestroyCursor1();
    mnDestroyMark();
    mnDestroyModeMark();
    mnDestroyOpmovcursor();
    mnDestroyOptionDeleteBackground();
    mnDestroyOpdelcursor();
    mnDestroyOpdelwin();
    mnDestroyOprumpanel();
    mnDestroyAllOprumcont();
    mnDestroyAllOprumnocon();
    mnDestroyOprumonoff();
    mnDestroyOpsndpanel();
    mnDestroySoundOptionSelection();
    mnDestroySoundCursor();
    mnDestroyOpsndcursor1();
    mnDestroyOpsndcursor2();
    mnDestroyOpsndcursor3();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
}

void mnInitSelrule(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[18] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnSelruleArchive, "MnSelruleAll.");
    lbArchive_LoadSections(mnSelruleArchive, &scene_data, "ScMenSelrule_scene_data", 0);
    mnGlobal.selrule.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    CitySettings_CreateCObj();
    CitySettings_CreateLObj();
    mnLoadSelruleBgSceneModels();
    mnLoadSelrulePanelSceneModels();
    mnLoadSelruleFposSceneModels();
    mnLoadSelruleFrameSceneModels();
    mnLoadSelruleFrame2SceneModels();
    mnLoadSelruleCposSceneModels();
    mnLoadSelruleContentsSceneModels();
    mnLoadSelruleNumSceneModels();
    mnLoadSelruleStadiumSceneModels();
    mnLoadSelruleCursorSceneModels();
    mnLoadLoadingSceneModels();
}

void mnInitTopRideSelrule(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[18] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnSelruleArchive, "MnSelruleAll.");
    lbArchive_LoadSections(mnSelruleArchive, &scene_data, "ScMenSelrule_scene_data", 0);
    mnGlobal.selrule.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    CitySettings_CreateCObj();
    CitySettings_CreateLObj();
    mnLoadSelruleBgm2dSceneModels();
    mnLoadSelrulePanelSceneModels();
    mnLoadSelruleFposSceneModels();
    mnLoadSelruleFrameSceneModels();
    mnLoadSelruleFrame2SceneModels();
    mnLoadSelruleCposSceneModels();
    mnLoadSelruleContentsSceneModels();
    mnLoadSelruleNumSceneModels();
    mnLoadSelruleStadiumSceneModels();
    mnLoadSelruleCursorSceneModels();
    mnLoadLoadingSceneModels();
}

void mnInitSelruleCt(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[18] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnSelruleArchive, "MnSelruleAll.");
    lbArchive_LoadSections(mnSelruleArchive, &scene_data, "ScMenSelrule_scene_data", 0);
    mnGlobal.selrule.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    CitySettings_CreateCObj();
    CitySettings_CreateLObj();
    mnLoadSelruleBgCtSceneModels();
    mnLoadSelrulePanelSceneModels();
    mnLoadSelruleFposSceneModels();
    mnLoadSelruleFrameSceneModels();
    mnLoadSelruleFrame2SceneModels();
    mnLoadSelruleCposSceneModels();
    mnLoadSelruleContentsSceneModels();
    mnLoadSelruleNumSceneModels();
    mnLoadSelruleStadiumSceneModels();
    mnLoadSelruleCursorSceneModels();
    mnLoadLoadingSceneModels();
}

void mnCreateSelrule(void) {
    mnCreateSelruleBg();
    mnCreateSelrulePanel();
}

void mnInitSelruleSis(void) {
    mnLoadSisSelruleData();
    mnCreateSisCanvas();
}

void fn_Settings_CreateSelruleFpos(s8 a, s8 b) {
    mnCreateSelruleFpos(a, b);
}

void mnCreateSelruleItem(s8 a, s8 b, s8 c, s8 d) {
    mnCreateSelruleFrame(a, b, d);
    mnCreateSelruleCpos(a, b, c);
}

void fn_Settings_SelectSelruleFrame(s8 row, s8 col) {
    mnSelectSelruleFrame(row, col);
}

void fn_Settings_DeselectSelruleFrame(s8 row, s8 col) {
    mnDeselectSelruleFrame(row, col);
}

void AirRideSettings_SetSelruleFrameLabel(s8 row, s8 col, s8 label) {
    mnSetSelruleFrameLabel(row, col, label);
}

void fn_Settings_CreateSelruleFrame2(s8 i, s8 a) {
    mnCreateSelruleFrame2(i, a);
}

void fn_Settings_SelectSelruleFrame2(s8 i) {
    mnSelectSelruleFrame2(i);
}

void fn_Settings_DeselectSelruleFrame2(s8 i) {
    mnDeselectSelruleFrame2(i);
}

void fn_Settings_CreateSelruleContents(s8 a, s8 b, s8 c, s8 d) {
    mnCreateSelruleContents(a, b, c, d);
}

void fn_Settings_SetSelruleContentsLabel(s8 row, s8 col, s8 alt, s8 label) {
    mnSetSelruleContentsLabel(row, col, alt, label);
}

void mnShowOption(s8 row, s8 col, s8 alt) {
    mnShowOptionElement(row, col, alt);
}

void fn_Settings_HideSelruleContents(s8 row, s8 col, s8 alt) {
    mnHideSelruleContents(row, col, alt);
}

void fn_Settings_SelectSelruleContents(s8 row, s8 col, s8 alt) {
    mnSelectSelruleContents(row, col, alt);
}

void fn_Settings_DeselectSelruleContents(s8 row, s8 col, s8 alt) {
    mnDeselectSelruleContents(row, col, alt);
}

void fn_Settings_CreateSelruleNum(s8 row, s8 col, s8 value, s8 digit) {
    mnCreateSelruleNum(row, col, value, digit);
}

void fn_Settings_SetSelruleNumValue(s8 value, s8 digit) {
    mnSetSelruleNumValue(value, digit);
}

void fn_Settings_SelectSelruleNum(void) {
    mnSelectSelruleNum();
}

void fn_Settings_DeselectSelruleNum(void) {
    mnDeselectSelruleNum();
}

void CitySettings_CreateSelruleStadium(s8 row, s8 col, s8 index) {
    mnCreateSelruleStadium(row, col, index);
}

void CitySettings_SetSelruleStadiumGroup(s8 arg) {
    mnSetSelruleStadiumGroup(arg);
}

void CitySettings_SelectSelruleStadium(void) {
    mnSelectSelruleStadium();
}

void CitySettings_DeselectSelruleStadium(void) {
    mnDeselectSelruleStadium();
}

void fn_Settings_CreateSelruleCursor(s8 a, s8 b, s8 c, s8 d) {
    mnCreateSelruleCursor(a, b, c, d);
}

void fn_Settings_SetSelruleCursorPos(s8 a, s8 b, s8 c) {
    mnSetSelruleCursorPos(a, b, c);
}

void fn_Settings_SetSelruleCursorFrame(s8 a) {
    mnSetSelruleCursorFrame(a);
}

void mnShowCursor(void) {
    mnSelRuleShowCursor();
}

void mnHideCursor(void) {
    mnSelRuleHideCursor();
}

void fn_Settings_ShowSelruleCursorPrimary(void) {
    mnShowSelruleCursorPrimary();
}

void fn_Settings_HideSelruleCursorPrimary(void) {
    mnHideSelruleCursorPrimary();
}

void fn_Settings_ShowSelruleCursorSecondary(void) {
    mnShowSelruleCursorSecondary();
}

void fn_Settings_HideSelruleCursorSecondary(void) {
    mnHideSelruleCursorSecondary();
}

void AirRideSettings_SetDescription(s8 a, s8 b, s8 c) {
    mnSetSelruleDescription(AirRideSettings_DescriptionID[a][b][c]);
}

void TopRideSettings_SetDescription(s8 a) {
    mnSetSelruleDescription(TopRideSettings_DescriptionID[a]);
}

void CitySettings_SetDescription(s8 a, s8 b, s8 c) {
    mnSetSelruleDescription(CitySettings_DescriptionID[a][b][c]);
}

void fn_mnHideSelruleDescription(void) {
    mnHideSisFirstText();
}

void mnSelruleGoToSecondPage(void) {
    mnStartSelrulePanelSecondPage();
    mnSlideSelruleFposOutLeft(0);
    mnSlideSelruleFposInFromRight(1);
}

void mnSelruleGoToFirstPage(void) {
    mnStartSelrulePanelFirstPage();
    mnSlideSelruleFposInFromLeft(0);
    mnSlideSelruleFposOutRight(1);
}

void mnExitSelrule(void) {
    mnFreeGlobal();
    mnDestroySelruleBg();
    mnDestroySelrulePanel();
    mnDestroySelruleFpos();
    mnDestroySelruleFrame();
    mnDestroySelruleFrame2();
    mnDestroySelruleCpos();
    mnDestroyAllSelruleContents();
    mnDestroySelruleNum();
    mnDestroySelruleStadium();
    mnDestroySelruleCursor();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
}

void mnInitSelmap(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[7] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnSelmapArchive, "MnSelmapAll.");
    lbArchive_LoadSections(mnSelmapArchive, &scene_data, "ScMenSelmap_scene_data", 0);
    mnGlobal.selmap.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateSelmapCObj();
    mnCreateSelmapLObj();
    mnLoadSelmapBgSceneModels();
    mnLoadSelmapFrameSceneModels();
    mnLoadSelmapCursorSceneModels();
    mnLoadSelmapPanoramaSceneModels();
    mnLoadSelmapSelcursorSceneModels();
    mnLoadSelmapPosSceneModels();
    mnLoadSelmapScoreSceneModels();
    mnLoadLoadingSceneModels();
}

void mnCreateSelmap(void) {
    mnCreateSelmapBg();
    mnCreateSelmapFrame();
    mnCreateSelmapPanorama();
    mnCreateSelmapPos();
    mnCreateSelmapSelcursor();
    mnCreateSelmapScore();
}

void mnInitSelmapSis(void) {
    mnLoadSisSelmapData();
    mnCreateSisCanvas();
}

void AirRideSelect_CreateSelmapRuleText(s8 rule, s16 num, s8 flag) {
    mnCreateSelmapRuleText(rule, num, flag);
}

void AirRideSelect_CreateSelmapRaceTimeText(s8 a, s8 b, s8 c, s8 e) {
    mnCreateSelmapRaceTimeText(a, b, c, e);
}

void AirRideSelect_CreateSelmapLapTimeText(s8 a, s8 b, s8 c) {
    mnCreateSelmapLapTimeText(a, b, c);
}

void fn_AirRideSelect_DestroySelmapTexts(void) {
    mnDestroySelmapTexts();
}

void AirRideSelect_CreateSelmapCursor(s8 i, s8 a) {
    mnCreateSelmapCursor(i, a);
}

void AirRideSelect_SetSelmapSelcursorPort(s8 a) {
    mnSetSelmapSelcursorPort(a);
}

void AirRideSelect_InitSelmapSelection(s8 a, s8 b, s8 c) {
    mnSelectSelmapCursor(a);
    mnMoveSelmapSelcursor(a);
    mnInitSelmapPanoramaCourse(b);
    mnSetSelmapScoreMode(c);
}

void AirRideSelect_SelectSelmapCursor(s8 a, s8 b) {
    mnSelectSelmapCursor(a);
    mnMoveSelmapSelcursor(a);
    mnSetSelmapPanoramaCourse(b);
}

void AirRideSelect_DeselectSelmapCursor(s8 i) {
    mnDeselectSelmapCursor(i);
}

void mnExitSelmap(void) {
    mnFreeGlobal();
    mnDestroySelmapBg();
    mnDestroySelmapFrame();
    mnDestroySelmapCursor();
    mnDestroySelmapPanorama();
    mnDestroySelmapSelcursor();
    mnDestroySelmapPos();
    mnDestroySelmapScore();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
}

void mnInitSelmapm2d(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    lbArchive_LoadGameFile(&mnSelmapm2dArchive, "MnSelmapm2dAll.");
    lbArchive_LoadSections(mnSelmapm2dArchive, &scene_data, "ScMenSelmapm2d_scene_data", 0);
    mnGlobal.selmapm2d.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateSelmapm2dCObj();
    mnCreateSelmapm2dLObj();
    mnLoadSelmapBgm2dSceneModels();
    mnLoadSelmapFramem2dSceneModels();
    mnLoadSelmapPanoramam2dSceneModels();
    mnLoadSelmapPosm2dSceneModels();
    mnLoadSelmapCursorm2dSceneModels();
    mnLoadSelmapSelcursorm2dSceneModels();
    mnLoadSelmapScorem2dSceneModels();
    mnLoadLoadingSceneModels();
}

void mnCreateSelmapm2d(void) {
    mnCreateSelmapBgm2d();
    mnCreateSelmapFramem2d();
    mnCreateSelmapPanoramam2d();
    mnCreateSelmapPosm2d();
    mnCreateSelmapSelcursorm2d();
    mnCreateSelmapScorem2d();
}

void mnInitSelmapm2dSis(void) {
    mnLoadSisSelmap2dData();
    mnCreateSisCanvas();
}

void TopRideSelect_CreateSelmap2dRuleText(s16 num, s8 flag) {
    mnCreateSelmap2dRuleText(num, flag);
}

void TopRideSelect_CreateSelmap2dRaceTimeText(s8 a, s8 b, s8 c, s8 e) {
    mnCreateSelmap2dRaceTimeText(a, b, c, e);
}

void TopRideSelect_CreateSelmap2dLapTimeText(s8 a, s8 b, s8 c) {
    mnCreateSelmap2dLapTimeText(a, b, c);
}

void fn_TopRideSelect_DestroySelmap2dTexts(void) {
    mnDestroySelmap2dTexts();
}

void TopRideSelect_CreateSelmapCursorm2d(s8 a, s8 b) {
    mnCreateSelmapCursorm2d(a, b);
}

void TopRideSelect_SetSelmapSelcursorm2dPort(s8 a) {
    mnSetSelmapSelcursorm2dPort(a);
}

void TopRideSelect_InitSelmapSelection(s8 a, s8 b, s8 c) {
    mnSelectSelmapCursorm2d(a);
    mnSetSelmapSelcursorm2dSlot(a);
    mnInitSelmapPanoramam2dCourse(b);
    mnSetSelmapScorem2dMode(c);
}

void TopRideSelect_SelectSelmapCursorm2d(s8 a, s8 b) {
    mnSelectSelmapCursorm2d(a);
    mnSetSelmapSelcursorm2dSlot(a);
    mnSetSelmapPanoramam2dCourse(b);
}

void TopRideSelect_DeselectSelmapCursorm2d(s8 i) {
    mnDeselectSelmapCursorm2d(i);
}

void mnExitSelmapm2d(void) {
    mnFreeGlobal();
    mnDestroySelmapBgm2d();
    mnDestroySelmapFramem2d();
    mnDestroySelmapPanoramam2d();
    mnDestroySelmapPosm2d();
    mnDestroySelmapCursorm2d();
    mnDestroySelmapSelcursorm2d();
    mnDestroySelmapScorem2d();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
    mnDestroyAllLoadingCourse();
}

void mnInitSelply(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[1] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnLoadingAirrideArchive, "MnLoadingairrideAll.");
    mnGlobal.preload[9] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnSelplyArchive, "MnSelplyAll.");
    lbArchive_LoadSections(mnSelplyArchive, &scene_data, "ScMenSelply_scene_data", 0);
    mnGlobal.selply.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateSelplyCObj();
    mnCreateSelplyLObj();
    mnLoadSelplyBgSceneModels();
    mnLoadSelplyPanelSceneModels();
    mnLoadSelplyScoreSceneModels();
    mnLoadSelplyBoardSceneModels();
    mnLoadSelplyCposSceneModels();
    mnLoadSelplyCursor0SceneModels();
    mnLoadSelplyIposSceneModels();
    mnLoadSelplySiconSceneModels();
    mnLoadSelplySicon2SceneModels();
    mnLoadSelplyHandiSceneModels();
    mnLoadSelplyCursor1SceneModels();
    mnLoadSelplyCursor2SceneModels();
    mnLoadSelplyCursor3SceneModels();
    mnLoadSelplyCursor5SceneModels();
    mnLoadSelplyWinSceneModels();
    mnLoadSelplyPstartSceneModels();
    mnLoadSelplyEntrySceneModels();
    mnLoadSelplyCursor6SceneModels();
    mnLoadSelplyHnumSceneModels();
    mnLoadSelplyAbtnSceneModels();
    mnLoadLoadingSceneModels();
    mnLoadLoadingAirrideSceneModels();
    mnLoadLoadingAirrideCourseSceneModels();
}

void AirRideSelect_CreateAllPlayers(void) {
    s32 i;

    mnCreateSelplyBg();
    mnCreateSelplyPanel();
    mnCreateSelplyCpos();
    mnCreateSelplyIpos();
    mnCreateSelplyBoard();
    for (i = 0; i < 4; i++) {
        mnCreateSelplyCursor0(i);
        mnCreateSelplyHandi(i, 0);
        mnCreateSelplyHandi(i, 1);
        mnCreateSelplySicon2(i);
        mnCreateSelplyCursor1(i);
        mnCreateSelplyCursor5(i);
        mnCreateSelplyCursor6(i);
    }
}

void AirRideSelect_CreateFreePlayer(s8 idx) {
    mnCreateSelplyBg();
    mnCreateSelplyPanel();
    mnCreateSelplyCpos();
    mnCreateSelplyIpos();
    mnCreateSelplyBoard();
    mnCreateSelplyCursor0(idx);
    mnCreateSelplyCursor1(idx);
    mnCreateSelplyCursor6(idx);
    mnCreateSelplyCursor5(idx);
    mnCreateSelplySicon2(idx);
}

void mnInitSelplySis(void) {
    mnLoadSisSelplyData();
    mnCreateSisCanvas();
}

void CSS_airRide_SetSelplyMode(s8 mode) {
    mnSetSelplyPanelMode(mode);
    mnSetSelplyBoardMode(mode);
    mnSetSelplyCposMode(mode);
}

void CSS_airRide_CreateSelplyScore(s8 mode, s32 num, s8 flag) {
    mnCreateSelplyScore();
    fn_CSS_airRide_CreateRuleText(mode, num, flag);
}

void fn_CSS_airRide_HideSelplyBoardHandicap(void) {
    fn_mnHideSelplyBoardHandicap();
}

void CSS_airRide_SetSelplyBoardCursors(s8 i, s8* src, s8 n) {
    mnSetSelplyBoardCursors(i, src);
}

void CSS_airRide_SetSelplyBoardKind(s8 i, s8 a, s8 b) {
    mnSetSelplyBoardKind(i, a, b);
}

void CSS_airRide_ActivateSelplyCursor0(s8 idx) {
    mnActivateSelplyCursor0(idx);
}

void CSS_airRide_SetSelplyCursor0Translucent(s8 i, s8 on) {
    fn_mnSetSelplyCursor0Translucent(i, on);
}

void CSS_airRide_GXLinkSelplyCursor0After(s8 i, s8 j) {
    mnGXLinkSelplyCursor0After(i, j);
}

void CSS_airRide_SetSelplyCursor0Pos(s8 idx, s8 val) {
    mnSetSelplyCursor0Pos(idx, val);
}

void CSS_airRide_SetSelplyCursor0Kind(s8 idx, s8 val) {
    mnSetSelplyCursor0Kind(idx, val);
}

void CSS_airRide_SetSelplyCursor0Color(s8 idx, s8 val) {
    mnSetSelplyCursor0Color(idx, val);
}

void CSS_airRide_DeactivateSelplyCursor0(s8 idx) {
    mnDeactivateSelplyCursor0(idx);
}

void CSS_airRide_CreateSelplySicon(s8 a, s8 idx) {
    mnCreateSelplySicon(a, idx);
}

void CSS_airRide_SetSelplyIposIconNum(s8 val) {
    mnSetSelplyIposIconNum(val);
}

void CSS_airRide_SetSelplySiconSlots(s8 idx, s8* order, s8 count) {
    mnSetSelplySiconSlots(idx, order);
}

void CSS_airRide_SetSelplySicon2Kind(s8 idx, s8 a, s8 val) {
    mnSetSelplySicon2Kind(idx, a, val);
}

void CSS_airRide_SetSelplySicon2Color(s8 idx, s8 val) {
    mnSetSelplySicon2Color(idx, val);
}

void CSS_airRide_HideSelplySicon2(s8 idx) {
    mnHideSelplySicon2(idx);
}

void CSS_airRide_SetSelplyHandiLevel(s8 a, s8 b, s8 n) {
    mnSetSelplyHandiLevel(a, b, n);
}

void CSS_airRide_RaiseSelplyHandiLevel(s8 a, s8 b, s8 n) {
    mnRaiseSelplyHandiLevel(a, b, n);
}

void CSS_airRide_HideSelplyHandi(s8 a, s8 b) {
    mnHideSelplyHandi(a, b);
}

void CSS_airRide_CreateSelplyHnum(s8 a, s8 b, s8 c) {
    mnCreateSelplyHnum(a, b, c);
}

void CSS_airRide_DestroySelplyHnum(s8 a, s8 b) {
    mnDestroySelplyHnum(a, b);
}

void CSS_airRide_ShowSelplyCursor1(s8 idx) {
    mnShowSelplyCursor1(idx);
}

void CSS_airRide_SetSelplyCursor1Color(s8 idx, s8 val) {
    mnSetSelplyCursor1Color(idx, val);
}

void CSS_airRide_SetSelplyCursor1PosBar(s8 a, s8 b, s8 c) {
    mnSetSelplyCursor1Pos(a, b, (s8)(c + 3));
}

void CSS_airRide_SetSelplyCursor1PosIcon(s8 a, s8 b, s8 c) {
    mnSetSelplyCursor1Pos(a, b, (s8)(c + 5));
}

void fn_CSS_airRide_ShiftSelplyCursor1(s8 idx, s8 unused, s8 a, s8 b) {
    mnShiftSelplyCursor1(idx, unused, a, b);
}

void CSS_airRide_GXLinkSelplyCursor1Before(s8 a, s8 b) {
    mnGXLinkSelplyCursor1Before(a, b);
}

void CSS_airRide_GXLinkSelplyCursor1After(s8 a, s8 b) {
    mnGXLinkSelplyCursor1After(a, b);
}

void fn_CSS_airRide_RaiseSelplyCursor1(s8 idx) {
    mnRaiseSelplyCursor1(idx);
}

void fn_CSS_airRide_LowerSelplyCursor1(s8 idx) {
    mnLowerSelplyCursor1(idx);
}

void CSS_airRide_HideSelplyCursor1(s8 idx) {
    mnHideSelplyCursor1(idx);
}

void CSS_airRide_CreateSelplyCursor3(s8 a, s8 b, s8 c) {
    mnCreateSelplyCursor3(a, c, b);
}

void CSS_airRide_SetSelplyCursor3Bar(s8 idx, s8 val) {
    mnSetSelplyCursor3Bar(idx, val);
}

void CSS_airRide_ShowSelplyCursor3Prev(s8 idx) {
    mnShowSelplyCursor3Prev(idx);
}

void CSS_airRide_HideSelplyCursor3Prev(s8 idx) {
    mnHideSelplyCursor3Prev(idx);
}

void CSS_airRide_ShowSelplyCursor3Next(s8 idx) {
    mnShowSelplyCursor3Next(idx);
}

void CSS_airRide_HideSelplyCursor3Next(s8 idx) {
    mnHideSelplyCursor3Next(idx);
}

void CSS_airRide_DestroySelplyCursor3(s8 idx) {
    mnDestroySelplyCursor3(idx);
}

void CSS_airRide_ShowSelplyCursor5(s8 a, s8 b, s8 c) {
    mnShowSelplyCursor5(a);
    mnSetSelplyCursor5Icon(a, c);
}

void CSS_airRide_SetSelplyCursor5Color(s8 a, s8 b) {
    mnSetSelplyCursor5Color(a, b);
}

void CSS_airRide_GXLinkSelplyCursor5After(s8 a, s8 b) {
    mnGXLinkSelplyCursor5After(a, b);
}

void CSS_airRide_HideSelplyCursor5(s8 a) {
    mnHideSelplyCursor5(a);
}

void mnOpenSelplyWin(s8 a, s8 b, s8 c) {
    mnCreateSelplyWin(a, b);
    mnSetSelplyWinMachineText(a, c);
    mnSetSelplySicon2WinClosed(a, 0);
}

void mnCloseSelplyWin(s8 a) {
    mnDestroySelplyWin(a);
    mnDestroySelplyWinMachineText(a);
    mnSetSelplySicon2WinClosed(a, 1);
}

void CSS_airRide_CreateSelplyPstart(s8 a) {
    mnCreateSelplyPstart(a);
}

void CSS_airRide_DestroySelplyPstart(void) {
    mnDestroySelplyPstart();
}

void CSS_airRide_CreateSelplyEntryWithIntro(s8 a) {
    mnCreateSelplyEntry(a, 1);
}

void CSS_airRide_CreateSelplyEntryNoIntro(s8 a) {
    mnCreateSelplyEntry(a, 0);
}

void CSS_airRide_DestroySelplyEntry(s8 a) {
    mnDestroySelplyEntry(a);
}

void fn_CSS_airRide_StartSelplyCursor6(s8 a) {
    mnStartSelplyCursor6(a);
}

void CSS_airRide_ShowSelplyCursor6(s8 a) {
    mnShowSelplyCursor6(a);
}

void CSS_airRide_SetSelplyCursor6Color(s8 a, s8 b) {
    mnSetSelplyCursor6Color(a, b);
}

void CSS_airRide_SetSelplyCursor6Pos(s8 a, s8 b, s8 c) {
    mnSetSelplyCursor6Pos(a, b, c);
}

void CSS_airRide_GXLinkSelplyCursor6Before(s8 a, s8 b) {
    mnGXLinkSelplyCursor6Before(a, b);
}

void CSS_airRide_GXLinkSelplyCursor6After(s8 a, s8 b) {
    mnGXLinkSelplyCursor6After(a, b);
}

void CSS_airRide_HideSelplyCursor6(s8 a) {
    mnHideSelplyCursor6(a);
}

void CSS_airRide_CreateSelplyAbtn(s8 a, s8 b) {
    mnCreateSelplyAbtn(a, b);
}

void CSS_airRide_SetSelplyAbtnKind(s8 a, s8 b) {
    mnSetSelplyAbtnKind(a, b);
}

void CSS_airRide_DestroySelplyAbtn(s8 a) {
    mnDestroySelplyAbtn(a);
}

void mnExitSelply(void) {
    mnFreeGlobal();
    mnDestroySelplyBg();
    mnDestroySelplyPanel();
    mnDestroySelplyScore();
    mnDestroySelplyBoard();
    mnDestroySelplyCpos();
    mnDestroySelplyCursor0();
    mnDestroySelplyIpos();
    mnDestroySelplySicon();
    mnDestroySelplySicon2();
    mnDestroySelplyHandi();
    mnDestroySelplyCursor1();
    mnDestroySelplyCursor2();
    mnDestroyAllSelplyCursor3();
    mnDestroySelplyCursor5();
    mnDestroyAllSelplyWin();
    mnDestroySelplyPstart();
    mnDestroyAllSelplyEntry();
    mnDestroySelplyCursor6();
    mnDestroyAllSelplyHnum();
    mnDestroyAllSelplyAbtn();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
    mnDestroyAllLoadingCourse();
}

void mnInitSelplym2d(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[2] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnLoadingUerideArchive, "MnLoadinguerideAll.");
    mnGlobal.preload[10] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnSelplym2dArchive, "MnSelplym2dAll.");
    lbArchive_LoadSections(mnSelplym2dArchive, &scene_data, "ScMenSelplym2d_scene_data", 0);
    mnGlobal.selplym2d.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateSelplym2dCObj();
    mnCreateSelplym2dLObj();
    mnLoadSelplyBgm2dSceneModels();
    mnLoadSelplyPanelm2dSceneModels();
    mnLoadSelplyPstartm2dSceneModels();
    mnLoadSelplyScorem2dSceneModels();
    mnLoadSelplyPosm2dSceneModels();
    mnLoadSelplyCursor0m2dSceneModels();
    mnLoadSelplyBoardm2dSceneModels();
    mnLoadSelplyEntrym2dSceneModels();
    mnLoadSelplyWeightm2dSceneModels();
    mnLoadSelplyCplvm2dSceneModels();
    mnLoadSelplySpecialm2dSceneModels();
    mnLoadSelplyWinm2dSceneModels();
    mnLoadSelplyPmarkm2dSceneModels();
    mnLoadSelplyHandim2dSceneModels();
    mnLoadSelplyCursor1m2dSceneModels();
    mnLoadSelplyStarm2dSceneModels();
    mnLoadSelplyStartypem2dSceneModels();
    mnLoadSelplyWin2m2dSceneModels();
    mnLoadSelplyPmark2m2dSceneModels();
    mnLoadSelplyAbtnm2dSceneModels();
    mnLoadLoadingSceneModels();
    mnLoadLoadingUerideSceneModels();
    mnLoadLoadingUerideCourseSceneModels();
}

void CSS_topRide_CreateSelplyPlayers(void) {
    s32 i;
    mnCreateSelplyBgm2d();
    mnCreateSelplyPanelm2d();
    mnCreateSelplyScorem2d();
    mnCreateSelplyPosm2d();
    mnCreateSelplyBoardm2d();
    for (i = 0; i < 4; i++) {
        mnCreateSelplyCursor0m2d(i);
        mnCreateSelplyWeightm2d(i);
        mnCreateSelplyCplvm2d(i);
        mnCreateSelplyEntrym2d(i);
        mnCreateSelplyStarm2d(i);
        mnCreateSelplyWinm2d(i);
        mnCreateSelplyPmarkm2d(i);
        mnCreateSelplyHandim2d(i);
        mnCreateSelplyStartypem2d(i);
        mnCreateSelplyCursor1m2d(i);
    }
}

void CSS_topRide_CreateSelplySoloPlayer(s8 i) {
    mnCreateSelplyBgm2d();
    mnCreateSelplyPanelm2d();
    mnCreateSelplyPosm2d();
    mnCreateSelplyBoardm2d();
    mnCreateSelplyEntrym2d(i);
    mnCreateSelplyStarm2d(i);
    mnCreateSelplyWin2m2d(i);
    mnCreateSelplyPmark2m2d(i);
    mnCreateSelplyStartypem2d(i);
    mnCreateSelplyCursor1m2d(i);
}

void mnInitSelplym2dSis(void) {
    mnLoadSisSelply2dData();
    mnCreateSisCanvas();
}

void CSS_topRide_SetSelplyScorem2dVisible(s32 a, s8 b, s8 c) {
    mnSetSelplyScorem2dVisible(a, b, c);
}

void CSS_topRide_CreateSelplyPstartm2d(void) {
    mnCreateSelplyPstartm2d();
}

void CSS_topRide_DestroySelplyPstartm2d(void) {
    mnDestroySelplyPstartm2d();
}

void CSS_topRide_ShowSelplyCursor0m2d(s8 a) {
    mnShowSelplyCursor0m2d(a);
}

void CSS_topRide_HideSelplyCursor0m2d(s8 a) {
    mnHideSelplyCursor0m2d(a);
}

void CSS_topRide_GXLinkSelplyCursor0m2dBefore(s8 a, s8 b) {
    mnGXLinkSelplyCursor0m2dBefore(a, b);
}

void CSS_topRide_GXLinkSelplyCursor0m2dAfter(s8 a, s8 b) {
    mnGXLinkSelplyCursor0m2dAfter(a, b);
}

void fn_CSS_topRide_MoveSelplyCursor0m2d(s8 a, s8 b, s8 c) {
    mnMoveSelplyCursor0m2d(a, b, c);
}

void fn_CSS_topRide_SetSelplyCursor0m2dPanel(s8 a, s8 b) {
    fn_mnSetSelplyCursor0m2dPanel(a, b);
}

void CSS_topRide_SetSelplyCursor0m2dColor(s8 a, s8 b) {
    mnSetSelplyCursor0m2dColor(a, b);
}

void CSS_topRide_SetSelplyBoardm2dKind(s8 i, s8 a, s8 b) {
    mnSetSelplyBoardm2dKind(i, a, b);
}

void CSS_topRide_SetSelplyPlayer(s8 i, s8 v, s8 a, s8 b, s8 c, s8 d) {
    mnSetSelplyEntrym2dVisible(i, v);
    mnSetSelplyWeightm2dFrame(i, a);
    mnSetSelplyCplvm2dFrame(i, b);
    mnSetSelplySpecialm2dFrame(i, c);
    mnSetSelplyStarm2dFrame(i, d);
}

void CSS_topRide_SetSelplySoloPlayer(s8 i, s8 v, s8 u2, s8 d) {
    mnSetSelplyEntrym2dVisible(i, v);
    mnSetSelplyStarm2dFrame(i, d);
}

void fn_CSS_topRide_SkipSelplyWinm2dOpening(s8 i) {
    mnSkipSelplyWinm2dOpening(i);
}

void CSS_topRide_OpenSelplyWinm2d(s8 i) {
    mnOpenSelplyWinm2d(i);
}

void CSS_topRide_CloseSelplyWinm2d(s8 i) {
    mnCloseSelplyWinm2d(i);
}

s32 CSS_topRide_IsSelplyWinm2dOpening(s8 i) {
    mnIsSelplyWinm2dOpening(i);
}

void CSS_topRide_OpenSelplyWin2m2d(s8 i) {
    mnOpenSelplyWin2m2d(i);
}

void CSS_topRide_CloseSelplyWin2m2d(s8 i) {
    mnCloseSelplyWin2m2d(i);
}

BOOL CSS_topRide_IsSelplyWin2m2dOpening(s8 i) {
    return mnIsSelplyWin2m2dOpening(i);
}

void CSS_topRide_SetSelplyPmarkm2dKind(s8 i, s8 a, s8 b) {
    mnSetSelplyPmarkm2dKind(i, a, b);
}

void CSS_topRide_SetSelplyPmark2m2dKind(s8 i, s8 a, s8 b) {
    mnSetSelplyPmark2m2dKind(i, a, b);
}

void CSS_topRide_SetSelplyStartypem2dKind(s8 i, s8 v) {
    mnSetSelplyStartypem2dKind(i, v);
}

void fn_CSS_topRide_StartSelplyStartypem2d(s8 i, s8 v) {
    mnStartSelplyStartypem2d(i, v);
}

void fn_CSS_topRide_SkipSelplyStartypem2d(s8 i, s8 v) {
    mnSkipSelplyStartypem2d(i, v);
}

void CSS_topRide_ShowSelplyStartypem2d(s8 i) {
    mnShowSelplyStartypem2d(i);
}

void CSS_topRide_SetSelplyCursor1m2dPanelRow(s8 i, s8 v) {
    mnSetSelplyCursor1m2dPanelRow(i, v);
}

void CSS_topRide_ShowSelplyCursor1m2dPrev(s8 i) {
    mnShowSelplyCursor1m2dPrev(i);
}

void CSS_topRide_HideSelplyCursor1m2dPrev(s8 i) {
    mnHideSelplyCursor1m2dPrev(i);
}

void CSS_topRide_ShowSelplyCursor1m2dNext(s8 i) {
    mnShowSelplyCursor1m2dNext(i);
}

void CSS_topRide_HideSelplyCursor1m2dNext(s8 i) {
    mnHideSelplyCursor1m2dNext(i);
}

void CSS_topRide_ShowSelplyHandim2d(s8 i) {
    mnShowSelplyHandim2d(i);
}

void CSS_topRide_SetSelplyHandim2dLevel(s8 i, s8 a, s8 c) {
    mnSetSelplyHandim2dLevel(i, a, c);
}

void CSS_topRide_RaiseSelplyHandim2dLevel(s8 i, s8 a, s8 c) {
    mnRaiseSelplyHandim2dLevel(i, a, c);
}

void fn_CSS_topRide_StartSelplyEntrym2dIntro(s8 i) {
    mnStartSelplyEntrym2dIntro(i);
}

void CSS_topRide_CreateSelplyAbtnm2d(s8 i, s8 a) {
    mnCreateSelplyAbtnm2d(i, a);
}

void CSS_topRide_DestroySelplyAbtnm2d(s8 i) {
    mnDestroySelplyAbtnm2d(i);
}

void CSS_topRide_ShowSelplyPlayer(s8 i) {
    mnShowSelplyEntrym2d(i);
    mnShowSelplyWeightm2d(i);
    mnShowSelplyCplvm2d(i);
    mnShowSelplySpecialm2d(i);
    mnShowSelplyStarm2d(i);
}

void CSS_topRide_HideSelplyPlayer(s8 i) {
    mnHideSelplyEntrym2d(i);
    mnHideSelplyWeightm2d(i);
    mnHideSelplyCplvm2d(i);
    mnHideSelplySpecialm2d(i);
    mnHideSelplyStarm2d(i);
}

void CSS_topRide_ShowSelplySoloPlayer(s8 i) {
    mnShowSelplyEntrym2d(i);
    mnShowSelplyStarm2d(i);
}

void CSS_topRide_HideSelplySoloPlayer(s8 i) {
    mnHideSelplyEntrym2d(i);
    mnHideSelplyStarm2d(i);
}

void CSS_topRide_ShowSelplyWinItems(s8 i) {
    mnShowSelplyPmarkm2d(i);
    mnShowSelplyCursor1m2d(i);
    mnShowSelplyHandim2d(i);
    mnShowSelplyStartypem2d(i);
}

void CSS_topRide_HideSelplyWinItems(s8 i) {
    mnHideSelplyPmarkm2d(i);
    mnHideSelplyCursor1m2d(i);
    mnHideSelplyHandim2d(i);
    mnHideSelplyStartypem2d(i);
}

void CSS_topRide_ShowSelplySoloWinItems(s8 i) {
    mnShowSelplyPmark2m2d(i);
    mnShowSelplyCursor1m2d(i);
    mnShowSelplyStartypem2d(i);
}

void CSS_topRide_HideSelplySoloWinItems(s8 i) {
    mnHideSelplyPmark2m2d(i);
    mnHideSelplyCursor1m2d(i);
    mnHideSelplyStartypem2d(i);
}

void mnExitSelplym2d(void) {
    mnFreeGlobal();
    mnDestroySelplyBgm2d();
    mnDestroySelplyPanelm2d();
    mnDestroySelplyPstartm2d();
    mnDestroySelplyScorem2d();
    mnDestroySelplyPosm2d();
    mnDestroySelplyCursor0m2d();
    mnDestroySelplyBoardm2d();
    mnDestroySelplyEntrym2d();
    mnDestroySelplyWeightm2d();
    mnDestroySelplyCplvm2d();
    mnDestroySelplySpecialm2d();
    mnDestroySelplyWinm2d();
    mnDestroySelplyPmarkm2d();
    mnDestroySelplyHandim2d();
    mnDestroySelplyCursor1m2d();
    mnDestroySelplyStarm2d();
    mnDestroySelplyStartypem2d();
    mnDestroySelplyWin2m2d();
    mnDestroySelplyPmark2m2d();
    mnDestroyAllSelplyAbtnm2d();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
    mnDestroyAllLoadingCourse();
}

void CitySelect_Init(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[3] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnLoadingCityArchive, "MnLoadingcityAll.");
    mnGlobal.preload[11] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnSelplyCtArchive, "MnSelplyCtAll.");
    lbArchive_LoadSections(mnSelplyCtArchive, &scene_data, "ScMenSelplyCt_scene_data", 0);
    mnGlobal.selplyct.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    CityMenu_CreateCObj();
    mnCreateSelplyCtLObj();
    mnLoadSelplyBgCtSceneModels();
    mnLoadSelplyPanelCtSceneModels();
    mnLoadSelplyScoreCtSceneModels();
    mnLoadSelplyBoard2CtSceneModels();
    mnLoadSelplyCpos2CtSceneModels();
    mnLoadSelplyCursor0CtSceneModels();
    mnLoadSelplyIposCtSceneModels();
    mnLoadSelplySiconCtSceneModels();
    mnLoadSelplySicon2CtSceneModels();
    mnLoadSelplyHandiCtSceneModels();
    mnLoadSelplyCursor1CtSceneModels();
    mnLoadSelplyCursor2CtSceneModels();
    mnLoadSelplyCursor3CtSceneModels();
    mnLoadSelplyCursor5CtSceneModels();
    mnLoadSelplyWinCtSceneModels();
    mnLoadSelplyPstart2CtSceneModels();
    mnLoadSelplyEntryCtSceneModels();
    mnLoadSelplyCursor6CtSceneModels();
    mnLoadSelplyHnumCtSceneModels();
    mnLoadSelplyAbtnCtSceneModels();
    mnLoadLoadingSceneModels();
    mnLoadLoadingCitySceneModels();
}

void mnLoadLoadingCityArchives(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[3] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnLoadingCityArchive, "MnLoadingcityAll.");
    mnGlobal.preload[11] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnSelplyCtArchive, "MnSelplyCtAll.");
    lbArchive_LoadSections(mnSelplyCtArchive, &scene_data, "ScMenSelplyCt_scene_data", 0);
    mnGlobal.selplyct.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    CityMenu_CreateCObj();
    mnCreateSelplyCtLObj();
    mnLoadSelplyBgCtSceneModels();
    mnLoadSelplyPanelCtSceneModels();
    mnLoadSelplyScoreCtSceneModels();
    mnLoadSelplyBoardCtSceneModels();
    mnLoadSelplyCposCtSceneModels();
    mnLoadSelplyCursor0CtSceneModels();
    mnLoadSelplyIposCtSceneModels();
    mnLoadSelplySiconCtSceneModels();
    mnLoadSelplySicon2CtSceneModels();
    mnLoadSelplyHandiCtSceneModels();
    mnLoadSelplyCursor1CtSceneModels();
    mnLoadSelplyCursor2CtSceneModels();
    mnLoadSelplyCursor3CtSceneModels();
    mnLoadSelplyCursor5CtSceneModels();
    mnLoadSelplyWinCtSceneModels();
    mnLoadSelplyPstartCtSceneModels();
    mnLoadSelplyEntryCtSceneModels();
    mnLoadSelplyCursor6CtSceneModels();
    mnLoadSelplyHnumCtSceneModels();
    mnLoadSelplyAbtnCtSceneModels();
    mnLoadLoadingSceneModels();
    mnLoadLoadingCitySceneModels();
}

void CitySelect_CreatePlayers(void) {
    s32 i;

    mnCreateSelplyBgCt();
    mnCreateSelplyPanelCt();
    mnCreateSelplyCpos2Ct();
    mnCreateSelplyIposCt();
    mnCreateSelplyBoard2Ct();
    for (i = 0; i < 4; i++) {
        mnCreateSelplyCursor0Ct(i);
        mnCreateSelplyHandiCt(i, 1);
        mnCreateSelplyCursor1Ct(i);
        mnCreateSelplyCursor6Ct(i);
    }
}

void CitySelect_CreateStadiumPlayers(void) {
    s32 i;

    mnCreateSelplyBgCt();
    mnCreateSelplyPanelCt();
    mnCreateSelplyCposCt();
    mnCreateSelplyIposCt();
    mnCreateSelplyBoardCt();
    for (i = 0; i < 4; i++) {
        mnCreateSelplyCursor0Ct(i);
        mnCreateSelplyHandiCt(i, 0);
        mnCreateSelplyHandiCt(i, 1);
        mnCreateSelplySicon2Ct(i);
        mnCreateSelplyCursor1Ct(i);
        mnCreateSelplyCursor5Ct(i);
        mnCreateSelplyCursor6Ct(i);
    }
}

void CitySelect_CreateFreePlayers(void) {
    s32 i;

    mnCreateSelplyBgCt();
    mnCreateSelplyPanelCt();
    mnCreateSelplyCposCt();
    mnCreateSelplyIposCt();
    mnCreateSelplyBoardCt();
    for (i = 0; i < 4; i++) {
        mnCreateSelplyCursor0Ct(i);
        mnCreateSelplySicon2Ct(i);
        mnCreateSelplyCursor1Ct(i);
        mnCreateSelplyCursor5Ct(i);
    }
}

void mnInitSelplyCtSis(void) {
    mnLoadSisSelplyCtData();
    mnCreateSisCanvas();
}

void fn_CitySelect_HideSelplyPanelCtChildJobj(void) {
    fn_mnHideSelplyPanelCtChildJobj();
}

void CitySelect_CreateSelplyScoreCt(s8 a, s8 b) {
    mnCreateSelplyScoreCt();
    fn_CitySelect_CreateRuleText(a, b);
}

void fn_CitySelect_HideSelplyBoardCtHandicap(void) {
    fn_mnHideSelplyBoardCtHandicap();
}

void CitySelect_SetSelplyBoardCtCursors(s8 idx, s8* src, s8 n) {
    mnSetSelplyBoardCtCursors(idx, src);
}

void CitySelect_SetSelplyBoardCtKind(s8 idx, s8 a, s8 b) {
    mnSetSelplyBoardCtKind(idx, a, b);
}

void CitySelect_ActivateSelplyCursor0Ct(s8 idx) {
    mnActivateSelplyCursor0Ct(idx);
}

void CitySelect_SetSelplyCursor0CtTranslucent(s8 i, s8 on) {
    mnSetSelplyCursor0CtTranslucent(i, on);
}

void CitySelect_GXLinkSelplyCursor0CtAfter(s8 a, s8 b) {
    mnGXLinkSelplyCursor0CtAfter(a, b);
}

void CitySelect_SetSelplyCursor0CtPos(s8 i, s8 mode) {
    mnSetSelplyCursor0CtPos(i, mode);
}

void CitySelect_SetSelplyCursor0CtKind(s8 i, s8 mode) {
    mnSetSelplyCursor0CtKind(i, mode);
}

void CitySelect_SetSelplyCursor0CtColor(s8 idx, s8 val) {
    mnSetSelplyCursor0CtColor(idx, val);
}

void CitySelect_DeactivateSelplyCursor0Ct(s8 idx) {
    mnDeactivateSelplyCursor0Ct(idx);
}

void CitySelect_CreateSelplySiconCt(s8 a, s8 idx) {
    mnCreateSelplySiconCt(a, idx);
}

void CitySelect_SetSelplyIposCtIconNum(s8 v) {
    mnSetSelplyIposCtIconNum(v);
}

void CitySelect_SetSelplySiconCtSlots(s8 idx, s8* c, s8 n) { /* n: the callers pass the count, unused here */
    mnSetSelplySiconCtSlots(idx, c);
}

void CitySelect_SetSelplySicon2CtKind(s8 idx, s8 t, s8 v) {
    mnSetSelplySicon2CtKind(idx, t, v);
}

void CitySelect_SetSelplySicon2CtColor(s8 idx, s8 v) {
    mnSetSelplySicon2CtColor(idx, v);
}

void CitySelect_HideSelplySicon2Ct(s8 idx) {
    mnHideSelplySicon2Ct(idx);
}

void CitySelect_SetSelplyHandiCtLevel(s8 a, s8 b, s8 n) {
    mnSetSelplyHandiCtLevel(a, b, n);
}

void CitySelect_RaiseSelplyHandiCtLevel(s8 a, s8 b, s8 n) {
    mnRaiseSelplyHandiCtLevel(a, b, n);
}

void CitySelect_HideSelplyHandiCt(s8 a, s8 b) {
    mnHideSelplyHandiCt(a, b);
}

void CitySelect_CreateSelplyHnumCt(s8 a, s8 b, s8 c) {
    mnCreateSelplyHnumCt(a, b, c);
}

void CitySelect_DestroySelplyHnumCt(s8 a, s8 b) {
    mnDestroySelplyHnumCt(a, b);
}

void CitySelect_ShowSelplyCursor1Ct(s8 idx) {
    mnShowSelplyCursor1Ct(idx);
}

void CitySelect_SetSelplyCursor1CtColor(s8 idx, s8 v) {
    mnSetSelplyCursor1CtColor(idx, v);
}

void CitySelect_SetSelplyCursor1CtPosBar(s8 a, s8 b, s8 c) {
    mnSetSelplyCursor1CtPos(a, b, c + 3);
}

void CitySelect_SetSelplyCursor1CtPosIcon(s8 a, s8 b, s8 c) {
    mnSetSelplyCursor1CtPos(a, b, c + 5);
}

void fn_CitySelect_ShiftSelplyCursor1Ct(s8 idx, s8 unused, s8 a, s8 b) {
    mnShiftSelplyCursor1Ct(idx, unused, a, b);
}

void CitySelect_GXLinkSelplyCursor1CtBefore(s8 a, s8 b) {
    mnGXLinkSelplyCursor1CtBefore(a, b);
}

void CitySelect_GXLinkSelplyCursor1CtAfter(s8 a, s8 b) {
    mnGXLinkSelplyCursor1CtAfter(a, b);
}

void fn_CitySelect_RaiseSelplyCursor1Ct(s8 idx) {
    mnRaiseSelplyCursor1Ct(idx);
}

void fn_CitySelect_LowerSelplyCursor1Ct(s8 idx) {
    mnLowerSelplyCursor1Ct(idx);
}

void CitySelect_HideSelplyCursor1Ct(s8 idx) {
    mnHideSelplyCursor1Ct(idx);
}

void CitySelect_CreateSelplyCursor3Ct(s8 a, s8 c, s8 b) {
    mnCreateSelplyCursor3Ct(a, b, c);
}

void CitySelect_SetSelplyCursor3CtBar(s8 idx, s8 v) {
    mnSetSelplyCursor3CtBar(idx, v);
}

void CitySelect_ShowSelplyCursor3CtPrev(s8 idx) {
    mnShowSelplyCursor3CtPrev(idx);
}

void CitySelect_HideSelplyCursor3CtPrev(s8 idx) {
    mnHideSelplyCursor3CtPrev(idx);
}

void CitySelect_ShowSelplyCursor3CtNext(s8 idx) {
    mnShowSelplyCursor3CtNext(idx);
}

void CitySelect_HideSelplyCursor3CtNext(s8 idx) {
    mnHideSelplyCursor3CtNext(idx);
}

void CitySelect_DestroySelplyCursor3Ct(s8 i) {
    mnDestroySelplyCursor3Ct(i);
}

void CitySelect_ShowSelplyCursor5Ct(s8 a, s8 b, s8 c) {
    mnShowSelplyCursor5Ct(a);
    mnSetSelplyCursor5CtIcon(a, c);
}

void CitySelect_SetSelplyCursor5CtColor(s8 idx, s8 val) {
    mnSetSelplyCursor5CtColor(idx, val);
}

void CitySelect_GXLinkSelplyCursor5CtAfter(s8 a, s8 b) {
    mnGXLinkSelplyCursor5CtAfter(a, b);
}

void CitySelect_HideSelplyCursor5Ct(s8 idx) {
    mnHideSelplyCursor5Ct(idx);
}

void mnOpenSelplyWinCt(s8 a, s8 b, s8 c) {
    mnCreateSelplyWinCt(a, b);
    mnSetSelplyWinCtMachineText(a, c);
    mnSetSelplySicon2CtWinClosed(a, 0);
}

void mnCloseSelplyWinCt(s8 a) {
    mnDestroySelplyWinCt(a);
    mnDestroySelplyWinCtMachineText(a);
    mnSetSelplySicon2CtWinClosed(a, 1);
}

void CitySelect_CreateSelplyPstartCt(void) {
    mnCreateSelplyPstartCt();
}

void CitySelect_DestroySelplyPstartCt(void) {
    mnDestroySelplyPstartCt();
}

void CitySelect_CreateSelplyEntryCtWithIntro(s8 a) {
    mnCreateSelplyEntryCt(a, 1);
}

void CitySelect_CreateSelplyEntryCtNoIntro(s8 a) {
    mnCreateSelplyEntryCt(a, 0);
}

void CitySelect_DestroySelplyEntryCt(s8 i) {
    mnDestroySelplyEntryCt(i);
}

void fn_CitySelect_StartSelplyCursor6Ct(s8 i) {
    mnStartSelplyCursor6Ct(i);
}

void CitySelect_ShowSelplyCursor6Ct(s8 i) {
    mnShowSelplyCursor6Ct(i);
}

void CitySelect_SetSelplyCursor6CtColor(s8 i, s8 v) {
    mnSetSelplyCursor6CtColor(i, v);
}

void CitySelect_SetSelplyCursor6CtPos(s8 i, s8 side, s8 mode) {
    mnSetSelplyCursor6CtPos(i, side, mode);
}

void CitySelect_GXLinkSelplyCursor6CtBefore(s8 a, s8 b) {
    mnGXLinkSelplyCursor6CtBefore(a, b);
}

void CitySelect_GXLinkSelplyCursor6CtAfter(s8 a, s8 b) {
    mnGXLinkSelplyCursor6CtAfter(a, b);
}

void CitySelect_HideSelplyCursor6Ct(s8 i) {
    mnHideSelplyCursor6Ct(i);
}

void CitySelect_CreateSelplyAbtnCt(s8 idx, s8 v) {
    mnCreateSelplyAbtnCt(idx, v);
}

void CitySelect_SetSelplyAbtnCtKind(s8 idx, s8 v) {
    mnSetSelplyAbtnCtKind(idx, v);
}

void CitySelect_DestroySelplyAbtnCt(s8 i) {
    mnDestroySelplyAbtnCt(i);
}

void mnExitSelplyCt(void) {
    mnFreeGlobal();
    mnDestroySelplyBgCt();
    mnDestroySelplyPanelCt();
    mnDestroySelplyScoreCt();
    mnDestroySelplyBoardCt();
    mnDestroySelplyCposCt();
    mnDestroySelplyCursor0Ct();
    mnDestroySelplyIposCt();
    mnDestroySelplySiconCt();
    mnDestroySelplySicon2Ct();
    mnDestroySelplyHandiCt();
    mnDestroySelplyCursor1Ct();
    mnDestroySelplyCursor2Ct();
    mnDestroyAllSelplyCursor3Ct();
    mnDestroySelplyCursor5Ct();
    mnDestroyAllSelplyWinCt();
    mnDestroySelplyPstartCt();
    mnDestroyAllSelplyEntryCt();
    mnDestroySelplyCursor6Ct();
    mnDestroyAllSelplyHnumCt();
    mnDestroyAllSelplyAbtnCt();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
    mnDestroyAllLoadingCourse();
}

void MnLoading_CreateLeaveAnim(s8 idx, s8 course, s8 mode) {
    MnGlobal* g = &mnGlobal;
    SceneDesc* scene_data;
    HSD_Archive** p;

    if (mnLoadingAirrideArchive != 0) {
        p = &mnLoadingAirrideArchive;
    } else if (mnLoadingUerideArchive != 0) {
        p = &mnLoadingUerideArchive;
    } else if (mnLoadingCityArchive != 0) {
        p = &mnLoadingCityArchive;
    } else if (mnLoadingStadiumArchive != 0) {
        p = &mnLoadingStadiumArchive;
    } else {
        p = &mnLoadingArchive;
    }
    lbArchive_LoadSections(*p, &scene_data, "ScMenLoading_scene_data", 0);
    g->loading.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateLoadingCObj();
    mnCreateLoadingTitle(idx, mode);
    mnCreateLoadingCourse(course, mode);
}

void mnCreateLoadingStadiumInfo(s8 a, s8 b) {
    mnCreateLoadingStadiumName(a, b);
    mnCreateLoadingStadiumCourseModel(a, b);
}

/* dead-stripped pool seed: the radar-ct scene-data strings come after "ScMenLoading_scene_data" */
char* fn_w50r_seedRadarct(s32 k) { return k ? "ScMenRadarct_scene_data" : "ScMenRadarct2_scene_data"; }

void mnInitSelstadium(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[12] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnSelstadiumArchive, "MnSelstadiumAll.");
    lbArchive_LoadSections(mnSelstadiumArchive, &scene_data, "ScMenSelstadium_scene_data", 0);
    mnGlobal.selstadium.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateSelstadiumCObj();
    mnCreateSelstadiumLObj();
    mnLoadSelstadiumBgSceneModels();
    mnLoadSelstadiumWindowSceneModels();
    mnLoadSelstadiumCursorSceneModels();
    mnLoadSelstadiumPosSceneModels();
    mnLoadSelstadiumNewSceneModels();
    mnLoadSelstadiumScrollSceneModels();
    mnLoadSelstadiumSiconSceneModels();
    mnLoadSelstadiumKiconSceneModels();
    mnLoadLoadingSceneModels();
}

void mnCreateSelstadium(void) {
    s32 i;
    mnCreateSelstadiumBg();
    mnCreateSelstadiumWindow();
    mnCreateSelstadiumCursor();
    mnCreateSelstadiumPos();
    for (i = 0; i < 8; i++) {
        mnCreateSelstadiumNew(i);
    }
    mnCreateSelstadiumScroll();
    mnCreateSelstadiumSicon();
    mnCreateSelstadiumKicon();
}

void mnInitSelstadiumSis(void) {
    mnLoadSisSelstadiumData();
    mnCreateSisCanvas();
}

void StadiumSelect_HideSelstadium(void) {
    mnHideSelstadiumCursor();
    mnHideSelstadiumWindow();
    mnHideSelstadiumSicon();
    mnHideSelstadiumKicon();
    mnInitSelstadiumNewMask(0);
    mnInitSelstadiumScrollPos(0.0f);
}

void StadiumSelect_InitSelstadiumRows(s8* a, s8* b, s32 mask, f32 f) {
    mnInitSelstadiumNumbers(a);
    mnInitSelstadiumNames(b);
    mnInitSelstadiumNewMask(mask);
    mnInitSelstadiumScrollPos(f);
}

void StadiumSelect_SetSelstadiumRows(s8* a, s8* b, s32 c, f32 f) {
    fn_mnSetSelstadiumNumbers(a);
    mnSetSelstadiumNames(b);
    mnSetSelstadiumNewMask(c);
    mnSetSelstadiumScrollPos(f);
}

void StadiumSelect_InitSelstadiumWindowKind(s8 idx) {
    mnInitSelstadiumWindowKind(idx);
    mnHideSisSecondText();
    mnHideSisThirdText();
}

void StadiumSelect_SetSelstadiumWindowKind(s8 idx) {
    mnSetSelstadiumWindowKind(idx);
}

void fn_StadiumSelect_InitSelstadiumCursorRow(s8 idx) {
    mnInitSelstadiumCursorRow(idx);
}

void StadiumSelect_SetSelstadiumCursorRow(s8 idx) {
    mnSetSelstadiumCursorRow(idx);
}

void StadiumSelect_InitSelstadiumRecordIcons(s8 a, s8 b, s8 c) {
    mnSetSelstadiumSiconIcon(a);
    mnSetSelstadiumKiconKind(b, c);
    mnHideSelstadiumSicon();
    mnHideSelstadiumKicon();
}

void StadiumSelect_SetSelstadiumRecordIcons(s8 a, s8 b, s8 c) {
    mnSetSelstadiumSiconIcon(a);
    mnSetSelstadiumKiconKind(b, c);
}

/* dead-stripped pool seed: in the target these strings precede StadiumSelect_CreateSelstadiumRecordText's switch table */
void fn_w50r_seedResult(void)
{
    lbArchive_LoadGameFile(0, "ScMenResult_scene_data");
    lbArchive_LoadGameFile(0, "ScMenResult2_scene_data");
    lbArchive_LoadGameFile(0, "ScMenResult4_scene_data");
    lbArchive_LoadGameFile(0, "ScMenResultm2d_scene_data");
    lbArchive_LoadGameFile(0, "ScMenResultPlym2d_scene_data");
    lbArchive_LoadGameFile(0, "ScMenResultCt_scene_data");
    lbArchive_LoadGameFile(0, "ScMenTitle_scene_data");
    lbArchive_LoadGameFile(0, "ScMenTitle_KirbyCamera");
    lbArchive_LoadGameFile(0, "ScMenTitle_KirbyLights");
}

void StadiumSelect_CreateSelstadiumRecordText(s8 kind, f32 f, s32 time, s32 val)
{
    mnDestroySisSecondText();
    mnDestroySisThirdText();
    switch (kind) {
    case 0:
        if (time == -1) {
            mnCreateSelstadiumTimeText(99, 99, 99);
        } else if (time / 3600 > 99) {
            mnCreateSelstadiumTimeText(99, 59, 99);
        } else {
            mnCreateSelstadiumTimeText(time / 3600, (time / 60) % 60,
                        (s8)(s32)(99.0f * (f32)(time % 60) / 59.0f));
        }
        break;
    case 8:
        mnCreateSelstadiumEnemyCountText(val, 3);
        break;
    case 6:
        mnCreateSelstadiumEnemyCountText(val, 3);
        break;
    case 7:
        mnCreateSelstadiumEnemyCountText(val, 3);
        break;
    case 1:
        mnCreateSelstadiumDistText(3, 1, f);
        break;
    case 2:
        mnCreateSelstadiumDistText(4, 1, f);
        break;
    case 3:
        mnCreateSelstadiumDistText(4, 0, f);
        break;
    case 4:
        mnCreateSelstadiumPointsText(val, 3);
        break;
    case 5:
        mnCreateSelstadiumPointsText(val, 4);
        break;
    }
}

void StadiumSelect_GetSelstadiumPosPos(s8 idx, Vec3* out) {
    mnGetSelstadiumPosPos(idx, out);
}

void mnExitSelstadium(void) {
    mnFreeGlobal();
    mnDestroySelstadiumBg();
    mnDestroySelstadiumWindow();
    mnDestroySelstadiumCursor();
    mnDestroySelstadiumPos();
    mnDestroyAllSelstadiumNew();
    mnDestroySelstadiumScroll();
    mnDestroySelstadiumSicon();
    mnDestroySelstadiumKicon();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
}

/* lbBgFlashCreate's argument: lbbgflash.h LbBgFlashDesc */

void mnCreateResultFog(void) {
    MnGlobal* p = &mnGlobal;
    if (p->camera3 != NULL) {
        LbBgFlashDesc d;
        HSD_GObj* v;
        d.cobj = p->camera3->hsd_obj;
        d.rect.top = 0.0f;
        d.rect.left = 0.0f;
        d.rect.right = 640.0f;
        d.rect.bottom = 480.0f;
        d.color_scale = 1.0f;
        d.render_priority = 0x16;
        v = lbBgFlashCreate(&d);
        if (v != NULL) {
            lbBgFlashApply(v, 0xF, 0);
        }
        p->fog = v;
    }
}

/* The three result screens' confetti request: one inline, so its position initialiser is one .rodata image that all three
 * read (the compiler emits a static inline's aggregate image once per file). */
static inline void requestKamifubuki(void) {
    Vec3 v = { 0.0f, 15.0f, 45.0f };
    mnGlobal.effect = efRequest(0, EfKind_P_menu_Kamifubuki, 0, 0x64, &v);
}

void mnRequestResultEffect(void) {
    requestKamifubuki();
}

void mnCreateResultm2dFog(void) {
    MnGlobal* p = &mnGlobal;
    if (p->camera3 != NULL) {
        LbBgFlashDesc d;
        HSD_GObj* v;
        d.cobj = p->camera3->hsd_obj;
        d.rect.top = 0.0f;
        d.rect.left = 0.0f;
        d.rect.right = 640.0f;
        d.rect.bottom = 480.0f;
        d.color_scale = 1.0f;
        d.render_priority = 0x16;
        v = lbBgFlashCreate(&d);
        if (v != NULL) {
            lbBgFlashApply(v, 0x10, 0);
        }
        p->fog = v;
    }
}

void mnRequestResultm2dEffect(void) {
    requestKamifubuki();
}

void mnCreateResultCtFog(void) {
    MnGlobal* p = &mnGlobal;
    if (p->camera3 != NULL) {
        LbBgFlashDesc d;
        HSD_GObj* v;
        d.cobj = p->camera3->hsd_obj;
        d.rect.top = 0.0f;
        d.rect.left = 0.0f;
        d.rect.right = 640.0f;
        d.rect.bottom = 480.0f;
        d.color_scale = 1.0f;
        d.render_priority = 0x16;
        v = lbBgFlashCreate(&d);
        if (v != NULL) {
            lbBgFlashApply(v, 0x11, 0);
        }
        p->fog = v;
    }
}

void mnRequestResultCtEffect(void) {
    requestKamifubuki();
}

void mnInitResult(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[13] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnResultArchive, "MnResultAll.");
    lbArchive_LoadSections(mnResultArchive, &scene_data, "ScMenResult_scene_data", 0);
    mnGlobal.result.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateResultCObj();
    mnCreateResultLObj();
    mnCreateResultFrontCObj();
    mnCreateResultEffectCObj();
    mnLoadResultBgSceneModels();
    mnLoadResultMapSceneModels();
    mnLoadResultBoardSceneModels();
    mnLoadResultPlynumSceneModels();
    mnLoadResultRetireSceneModels();
    mnLoadResultReadySceneModels();
    mnLoadResultRankSceneModels();
    mnLoadResultSiconSceneModels();
    mnLoadResultKiconSceneModels();
    mnLoadResultRposSceneModels();
    mnLoadResultAllrankSceneModels();
    mnLoadResultSiconbigSceneModels();
    mnLoadLoadingSceneModels();
    efInitMenu();
    lbBgFlashInit();
}

void mnCreateResult(void) {
    mnCreateResultBg();
    mnCreateResultMap();
    mnCreateResultRpos();
    mnCreateResultBoard();
    mnCreateResultRank();
}

void mnInitResultSis(void) {
    mnCreateSisCanvas();
}

void AirRideResult_SetResultMapCourse(s8 x) {
    mnSetResultMapCourse(x);
}

void AirRideResult_SkipResultIntro(void) {
    s32 i;

    mnSkipResultBgIntro();
    mnSkipResultMapIntro();
    mnSkipResultBoardIntro();
    for (i = 0; i < 4; i++) {
        mnSkipResultAllrankIntro((s8)i);
    }
}

void AirRideResult_CreateResultPlayer(s8 port, s8 color, s8 rank, s8 ckind, s8 rider_kind) {
    mnSetResultBoardColor(color);
    mnCreateResultPlynum(port, color);
    mnSetResultRankRank(rank);
    mnCreateResultSiconbig(ckind, color);
    mnCreateResultKiconBoard(rider_kind, color);
}

void fn_AirRideResult_StartResultBoardIntro(void) {
    fn_mnStartResultBoardIntro();
}

void fn_AirRideResult_ReopenResultBoard(void) {
    fn_mnReopenResultBoard();
}

void fn_AirRideResult_SkipResultBoardIntro(u8) {
    mnSkipResultBoardIntro();
}

void fn_AirRideResult_CloseResultBoard(void) {
    fn_mnCloseResultBoard();
}

void AirRideResult_SetResultBoardTime(s8 a, s8 b, s8 c, s8 e, s8 f) {
    mnSetResultBoardTime(a, b, c, e, f);
}

void AirRideResult_SetResultBoardDist(f32 v, s8 e, s8 f) {
    mnSetResultBoardDist(e, f, v);
}

void AirRideResult_SetResultBoardRetired(void) {
    mnSetResultBoardRetired();
}

void AirRideResult_CreateResultReady(void) {
    mnCreateResultReady();
}

void AirRideResult_DestroyResultReady(void) {
    mnDestroyResultReady();
}

void AirRideResult_CreateResultAllrankRow(s8 slot, s8 a1, s8 color, s8 ckind, s8 rider_kind, s8 rank) {
    mnCreateResultAllrank(slot, a1, color, rank);
    mnCreateResultSicon(ckind, slot);
    mnCreateResultKiconAllrank(rider_kind, slot, color);
}

void AirRideResult_SetResultAllrankTime(s8 i, s8 a, s8 b, s8 c, s8 e) {
    mnSetResultAllrankTime(i, a, b, c, e);
}

void AirRideResult_SetResultAllrankDist(s8 i, s8 e, f32 f) {
    mnSetResultAllrankDist(i, f, e);
}

void mnExitResult(void) {
    mnFreeGlobal();
    mnDestroyResultBg();
    mnDestroyResultMap();
    mnDestroyResultBoard();
    mnDestroyResultPlynum();
    mnDestroyResultRetire();
    mnDestroyResultReady();
    mnDestroyResultRank();
    mnDestroyResultSicon();
    mnDestroyResultKicon();
    mnDestroyResultRpos();
    mnDestroyResultAllrank();
    mnDestroyResultSiconbig();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
    if (mnGlobal.fog != NULL) {
        fn_lbBgFlashDestroy(mnGlobal.fog);
        mnGlobal.fog = NULL;
    }
    if (mnGlobal.effect != -1) {
        efKillByKey(mnGlobal.effect);
        mnGlobal.effect = -1;
    }
}

void mnInitResult2(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[14] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnResult2Archive, "MnResult2All.");
    lbArchive_LoadSections(mnResult2Archive, &scene_data, "ScMenResult2_scene_data", 0);
    mnGlobal.result.scene_data2 = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateResult2CObj();
    mnCreateResult2LObj();
    mnCreateResult2FrontCObj();
    mnCreateResult2EffectCObj();
    mnLoadResultBg2SceneModels();
    mnLoadResultMap2SceneModels();
    mnLoadResultBoard2SceneModels();
    mnLoadResultPlynum2SceneModels();
    mnLoadResultPos2SceneModels();
    mnLoadResultRetire2SceneModels();
    mnLoadResultReady2SceneModels();
    mnLoadResultRank2SceneModels();
    mnLoadResultSicon2SceneModels();
    mnLoadResultKicon2SceneModels();
    mnLoadResultRpos2SceneModels();
    mnLoadResultAllrank2SceneModels();
    mnLoadResultSiconbig2SceneModels();
    mnLoadLoadingSceneModels();
    lbBgFlashInit();
    efInitMenu();
}

void mnCreateResult2(void) {
    s32 i;

    mnCreateResultBg2();
    mnCreateResultMap2();
    mnCreateResultPos2();
    mnCreateResultRpos2();
    mnCreateResultBoard2();
    for (i = 1; i >= 0; i--) {
        mnCreateResultRank2((s8)i);
    }
}

void mnInitResult2Sis(void) {
    mnCreateSisCanvas();
}

void AirRideResult_SetResultMap2Course(s8 n) {
    mnSetResultMap2Course(n);
}

void AirRideResult_SkipResult2Intro(void) {
    s32 i;

    mnSkipResultBg2Intro();
    mnSkipResultMap2Intro();
    for (i = 0; i < 2; i++) {
        mnSkipResultBoard2Intro((s8)i);
    }
    for (i = 0; i < 4; i++) {
        mnSkipResultAllrank2Intro((s8)i);
    }
}

void AirRideResult_CreateResult2Player(s8 slot, s8 port, s8 color, s8 rank, s8 ckind, s8 rider_kind) {
    mnSetResultBoard2Color(slot, color);
    mnCreateResultPlynum2(slot, port, color);
    mnSetResultRank2Rank(slot, rank);
    mnCreateResultSiconbig2(slot, ckind, color);
    mnCreateResultKicon2Board(slot, rider_kind, color);
}

void fn_AirRideResult_StartResultBoard2Intro(void) {
    fn_mnStartResultBoard2Intro();
}

void fn_AirRideResult_ReopenResultBoard2(s8 i) {
    fn_mnReopenResultBoard2(i);
}

void fn_AirRideResult_SkipResultBoard2Intro(s8 i) {
    mnSkipResultBoard2Intro(i);
}

void fn_AirRideResult_CloseResultBoard2(s8 i) {
    fn_mnCloseResultBoard2(i);
}

void AirRideResult_SetResultBoard2Time(s8 i, s8 a, s8 b, s8 c, s8 e, s8 f) {
    mnSetResultBoard2Time(i, a, b, c, e, f);
}

void AirRideResult_SetResultBoard2Dist(s8 i, f32 g, s8 e, s8 f) {
    mnSetResultBoard2Dist(i, g, e, f);
}

void AirRideResult_SetResultBoard2Retired(s8 i) {
    mnSetResultBoard2Retired(i);
}

void AirRideResult_CreateResultReady2(s8 i) {
    mnCreateResultReady2(i);
}

void AirRideResult_DestroyResultReady2(s8 i) {
    mnDestroyResultReady2(i);
}

void AirRideResult_CreateResultAllrank2Row(s8 slot, s8 a1, s8 color, s8 ckind, s8 rider_kind, s8 rank) {
    mnCreateResultAllrank2(slot, a1, color, rank);
    mnCreateResultSicon2(ckind, slot);
    mnCreateResultKicon2Allrank(rider_kind, slot, color);
}

void AirRideResult_SetResultAllrank2Time(s8 i, s8 a, s8 b, s8 c, s8 e) {
    mnSetResultAllrank2Time(i, a, b, c, e);
}

void AirRideResult_SetResultAllrank2Dist(s8 i, s8 e, f32 f) {
    mnSetResultAllrank2Dist(i, e, f);
}

void mnExitResult2(void) {
    mnFreeGlobal();
    mnDestroyResultBg2();
    mnDestroyResultMap2();
    mnDestroyResultBoard2();
    mnDestroyResultPlynum2();
    mnDestroyResultPos2();
    mnDestroyAllResultRetire2();
    mnDestroyAllResultReady2();
    mnDestroyResultRank2();
    mnDestroyResultSicon2();
    mnDestroyResultKicon2();
    mnDestroyResultRpos2();
    mnDestroyResultAllrank2();
    mnDestroyResultSiconbig2();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
    if (mnGlobal.fog != NULL) {
        fn_lbBgFlashDestroy(mnGlobal.fog);
        mnGlobal.fog = NULL;
    }
    if (mnGlobal.effect != -1) {
        efKillByKey(mnGlobal.effect);
        mnGlobal.effect = -1;
    }
}

void mnInitResult4(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[15] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnResult4Archive, "MnResult4All.");
    lbArchive_LoadSections(mnResult4Archive, &scene_data, "ScMenResult4_scene_data", 0);
    mnGlobal.result.scene_data4 = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateResult4CObj();
    mnCreateResult4LObj();
    mnCreateResult4EffectCObj();
    mnLoadResult4BgSceneModels();
    mnLoadResultMap4SceneModels();
    mnLoadResult4BoardSceneModels();
    mnLoadResultPos4SceneModels();
    mnLoadResultRetire4SceneModels();
    mnLoadResultReady4SceneModels();
    mnLoadResultRank4SceneModels();
    mnLoadResultSicon4SceneModels();
    mnLoadResultKicon4SceneModels();
    mnLoadResultNa4SceneModels();
    mnLoadResultSiconbig4SceneModels();
    mnLoadLoadingSceneModels();
    efInitMenu();
    lbBgFlashInit();
}

void mnCreateResult4(void) {
    s32 i;

    mnCreateResult4Bg();
    mnCreateResultMap4();
    mnCreateResultPos4();
    mnCreateResult4Board();
    for (i = 0; i < 4; i++) {
        mnCreateResultRank4(i);
    }
}

void mnInitResult4Sis(void) {
    mnCreateSisCanvas();
}

void AirRideResult_SetResultMap4Course(s8 v) {
    mnSetResultMap4Course(v);
}

void AirRideResult_SkipResult4Intro(void) {
    s32 i;

    mnSkipResult4BgIntro();
    mnSkipResultMap4Intro();
    for (i = 0; i < 4; i++) {
        mnSkipResult4BoardIntro(i);
    }
}

void AirRideResult_CreateResult4Player(s8 slot, s8 a1, s8 color, s8 rank, s8 ckind, s8 rider_kind) {
    mnSetResult4BoardColor(slot, color);
    mnSetResultRank4Rank(slot, rank);
    mnCreateResultSiconbig4(slot, ckind, color);
    mnCreateResultKicon4(slot, rider_kind, color);
}

void mnCreateResult4Cpu(s8 slot, s8 a1, s8 color, s8 rank, s8 ckind, s8 rider_kind) {
    mnSetResult4BoardColor(slot, 10);
    mnSetResultRank4Rank(slot, rank);
    mnCreateResultSiconbig4(slot, ckind, color);
    mnCreateResultKicon4(slot, rider_kind, color);
}

void fn_AirRideResult_StartResult4BoardIntro(void) {
    fn_mnStartResult4BoardIntro();
}

void fn_AirRideResult_ReopenResult4Board(s8 i) {
    fn_mnReopenResult4Board(i);
}

void fn_AirRideResult_SkipResult4BoardIntro(s8 a) {
    mnSkipResult4BoardIntro(a);
}

void fn_AirRideResult_CloseResult4Board(s8 i) {
    mnCloseResult4Board(i);
}

void AirRideResult_SetResult4BoardTime(s8 i, s8 a, s8 b, s8 c, s8 d, s8 e) {
    mnSetResult4BoardTime(i, a, b, c, d, e);
}

void AirRideResult_SetResult4BoardDist(s8 i, f32 f, s8 d, s8 e) {
    mnSetResult4BoardDist(i, d, e, f);
}

void AirRideResult_SetResult4BoardRetired(s8 i) {
    mnSetResult4BoardRetired(i);
}

void AirRideResult_SetResult4BoardNa(s8 i) {
    mnSetResult4BoardNa(i);
}

void AirRideResult_CreateResultReady4(s8 i) {
    mnCreateResultReady4(i);
}

void AirRideResult_DestroyResultReady4(s8 i) {
    mnDestroyResultReady4(i);
}

void mnExitResult4(void) {
    mnFreeGlobal();
    mnDestroyResult4Bg();
    mnDestroyResultMap4();
    mnDestroyResult4Board();
    mnDestroyResultPos4();
    mnDestroyAllResultRetire4();
    mnDestroyAllResultReady4();
    mnDestroyResultRank4();
    mnDestroyResultSicon4();
    mnDestroyResultKicon4();
    mnDestroyResultNa4();
    mnDestroyResultSiconbig4();
    mnDestroySisTexts();
    if (mnGlobal.fog != NULL) {
        fn_lbBgFlashDestroy(mnGlobal.fog);
        mnGlobal.fog = NULL;
    }
    mnDestroyLoadingTitle();
    if (mnGlobal.effect != -1) {
        efKillByKey(mnGlobal.effect);
        mnGlobal.effect = -1;
    }
}

void mnInitResultm2d(void)
{
    SceneDesc* scene_data;
    MnResultM2dSets* s;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[16] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnResultm2dArchive, "MnResultm2dAll.");
    s = &mnGlobal.resultm2d;
    lbArchive_LoadSections(mnResultm2dArchive, &scene_data, "ScMenResultm2d_scene_data", 0);
    s->scene_data = scene_data;
    lbArchive_LoadSections(mnResultm2dArchive, &scene_data, "ScMenResultPlym2d_scene_data", 0);
    s->plym2d_scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateResultm2dBgCObj();
    mnCreateResultm2dCObj();
    mnCreateResultPlym2dCObj();
    mnCreateResultm2dLObj();
    mnCreateResultPlym2dLObj();
    mnCreateResultm2dEffectCObj();
    mnLoadResultBgm2dSceneModels();
    mnLoadResultMapm2dSceneModels();
    mnLoadResultBoardm2dSceneModels();
    mnLoadResultPosm2dSceneModels();
    mnLoadResultRankbasem2dSceneModels();
    mnLoadResultRankm2dSceneModels();
    mnLoadResultStarm2dSceneModels();
    mnLoadLoadingSceneModels();
    lbBgFlashInit();
}

void mnCreateResultm2d(void) {
    mnCreateResultBgm2d();
    mnCreateResultMapm2d();
    mnCreateResultBoardm2d();
    mnCreateResultPosm2d();
}

void mnInitResultm2dSis(void) {
    mnCreateSisCanvas();
}

void TopRideResult_SetResultMapm2dCourse(s8 i) {
    mnSetResultMapm2dCourse(i);
}

void TopRideResult_SkipResultm2dIntro(void) {
    mnSkipResultBgm2dIntro();
    mnSkipResultMapm2dIntro();
    mnSkipAllResultBoardm2dIntro();
}

void TopRideResult_CreateResultRankm2d(s8 a, s8 b) {
    mnCreateResultRankbasem2d(a);
    mnCreateResultRankm2d(a, b);
    mnCreateResultStarm2d(a);
}

void TopRideResult_SetResultBoardm2dKind(s8 i, s8 kind, s8 n) {
    mnSetResultBoardm2dKind(i, kind, n);
}

void TopRideResult_SetResultBoardm2dTime(s8 i, s8 a, s8 b, s8 c) {
    mnSetResultBoardm2dTime(i, a, b, c);
}

void TopRideResult_SetResultBoardm2dWinCount(s8 i, s8 v) {
    mnSetResultBoardm2dWinCount(i, v);
}

void fn_TopRideResult_StartResultBoardm2dIntro(void) {
    fn_mnStartResultBoardm2dIntro();
}

void fn_TopRideResult_ReopenResultBoardm2d(s8 i) {
    fn_mnReopenResultBoardm2d(i);
}

void fn_TopRideResult_SkipResultBoardm2dIntro(s8 i) {
    mnSkipResultBoardm2dIntro(i);
}

void fn_TopRideResult_CloseResultBoardm2d(s8 i) {
    fn_mnCloseResultBoardm2d(i);
}

void mnExitResultm2d(void) {
    mnFreeGlobal();
    mnDestroyResultBgm2d();
    mnDestroyResultMapm2d();
    mnDestroyResultBoardm2d();
    mnDestroyResultPosm2d();
    mnDestroyResultRankbasem2d();
    mnDestroyResultRankm2d();
    mnDestroyResultStarm2d();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
    if (mnGlobal.fog != NULL) {
        fn_lbBgFlashDestroy(mnGlobal.fog);
        mnGlobal.fog = NULL;
    }
    if (mnGlobal.effect != -1) {
        efKillByKey(mnGlobal.effect);
        mnGlobal.effect = -1;
    }
}

void mnInitResultCt(void)
{
    SceneDesc *scene_data;

    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLoadingArchive, "MnLoadingAll.");
    mnGlobal.preload[17] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnResultCtArchive, "MnResultCtAll.");
    lbArchive_LoadSections(mnResultCtArchive, &scene_data, "ScMenResultCt_scene_data", 0);
    mnGlobal.resultct.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateResultCtCObj();
    mnCreateResultCtLObj();
    mnCreateResultCtFrontCObj();
    mnCreateResultCtEffectCObj();
    mnLoadResultBgCtSceneModels();
    mnLoadResultFrameCtSceneModels();
    mnLoadResultFrame2CtSceneModels();
    mnLoadResultFrame4CtSceneModels();
    mnLoadResultRposCtSceneModels();
    mnLoadResultAllrankCtSceneModels();
    mnLoadResultSiconCtSceneModels();
    mnLoadResultKiconCtSceneModels();
    mnLoadResultTitleCtSceneModels();
    mnLoadResultPosCtSceneModels();
    mnLoadResultWinnerCtSceneModels();
    mnLoadResultBoardCtSceneModels();
    mnLoadResultBoard2CtSceneModels();
    mnLoadResultBoard4CtSceneModels();
    mnLoadResultRankCtSceneModels();
    mnLoadResultReadyCtSceneModels();
    mnLoadResultNaCtSceneModels();
    mnLoadResultRetireCtSceneModels();
    mnLoadResultSiconbigCtSceneModels();
    mnLoadLoadingSceneModels();
    efInitMenu();
    lbBgFlashInit();
}

void ResultScreen_CreateResultBoardCt(void) {
    mnCreateResultBgCt();
    mnCreateResultFrameCt();
    mnCreateResultRposCt();
    mnCreateResultTitleCt();
    mnCreateResultPosCt();
    mnCreateResultBoardCt();
}

void ResultScreen_Create(void) {
    mnCreateResultBgCt();
    mnCreateResultFrameCt();
    mnCreateResultFrame2Ct();
    mnCreateResultRposCt();
    mnCreateResultTitleCt();
    mnCreateResultPosCt();
    ResultScreen_CreateScore();
}

void ResultScreen_CreateResultBoard4Ct(void) {
    mnCreateResultBgCt();
    mnCreateResultFrame4Ct();
    fn_mnCreateResult4TitleCt();
    mnCreateResultPosCt();
    mnCreateResultBoard4Ct();
}

void mnInitResultCtSis(void) {
    mnCreateSisCanvas();
    mnLoadSisResultCtData();
}

void ResultScreen_SetResultTitleCtStadium(s8 i) {
    mnSetResultTitleCtStadium(i);
}

void ResultScreen_CreateResultPlayerCt(s8 a, s8 b, s8 c, s8 d, s8 e, s8 f) {
    mnCreateResultRankCt(a, b, d);
    mnCreateResultSiconbigCt(a, b, e, c);
    mnCreateResultKiconCtBoard(a, b, f, c);
}

void ResultScreen_SkipResultBoardCtIntro(void) {
    s32 i;

    mnSkipResultTitleCtIntro();
    mnSkipResultFrameCtIntro();
    mnSkipResultBoardCtIntro();
    for (i = 0; i < 4; i++) {
        mnSkipResultAllrankCtIntro(i);
    }
}

void ResultScreen_SetResultBoardCtPlayerColor(s8 a, s8 b) {
    mnSetResultBoardCtColor(b);
    mnSetResultBoardCtPlayer(a);
}

void ResultScreen_SetResultBoardCtRetired(void) {
    mnSetResultBoardCtRetired();
    mnCreateResultRetireCt(0, 1);
}

void ResultScreen_SetResultBoardCtKind(s8 x) {
    mnSetResultBoardCtKind(x);
}

void ResultScreen_SetResultBoardCtValue(s32 a, f32 f) {
    mnSetResultBoardCtValue(a, f);
}

void ResultScreen_SetResultBoardCtTime(s8 a, s8 b, s8 c) {
    mnSetResultBoardCtTime(a, b, c);
}

void ResultScreen_SetResultBoardCtWinCount(s8 x) {
    mnSetResultBoardCtWinCount(x);
}

void fn_ResultScreen_StartResultBoardCtIntro(void) {
    fn_mnStartResultBoardCtIntro();
}

void fn_ResultScreen_ReopenResultBoardCt(void) {
    fn_mnReopenResultBoardCt();
}

void fn_ResultScreen_SkipOneResultBoardCtIntro(void) {
    mnSkipResultBoardCtIntro();
}

void fn_ResultScreen_CloseResultBoardCt(void) {
    fn_mnCloseResultBoardCt();
}

void ResultScreen_SkipResultBoard2CtIntro(void) {
    s32 i;

    mnSkipResultTitleCtIntro();
    mnSkipResultFrameCtIntro();
    mnSkipResultFrame2CtIntro();
    mnSkipAllResultBoard2CtIntro();
    for (i = 0; i < 4; i++) {
        mnSkipResultAllrankCtIntro(i);
    }
}

void ResultScreen_SetResultBoard2CtPlayerColor(s8 a, s8 b, s8 c) {
    mnSetResultBoard2CtColor(a, c);
    mnSetResultBoard2CtPlayer(a, b);
}

void ResultScreen_SetResultBoard2CtRetired(s8 a) {
    mnSetResultBoard2CtRetired(a);
    mnCreateResultRetireCt(a, 2);
}

void ResultScreen_SetResultBoard2CtKind(s8 x) {
    mnSetResultBoard2CtKind(x);
}

void ResultScreen_SetResultBoard2CtValue(s8 i, s32 a, f32 f) {
    mnSetResultBoard2CtValue(i, a, f);
}

void ResultScreen_SetResultBoard2CtTime(s8 i, s8 a, s8 b, s8 c) {
    mnSetResultBoard2CtTime(i, a, b, c);
}

void ResultScreen_SetResultBoard2CtWinCount(s8 i, s8 b) {
    mnSetResultBoard2CtWinCount(i, b);
}

void fn_ResultScreen_StartResultBoard2CtIntro(void) {
    mnStartResultBoard2CtIntro();
}

void fn_ResultScreen_ReopenResultBoard2Ct(s8 idx) {
    fn_mnReopenResultBoard2Ct(idx);
}

void fn_ResultScreen_SkipOneResultBoard2CtIntro(s8 idx) {
    mnSkipResultBoard2CtIntro(idx);
}

void fn_ResultScreen_CloseResultBoard2Ct(s8 idx) {
    fn_mnCloseResultBoard2Ct(idx);
}

void ResultScreen_SkipResultBoard4CtIntro(void) {
    mnSkipResultTitleCtIntro();
    mnSkipResultFrame4CtIntro();
    mnSkipAllResultBoard4CtIntro();
}

void ResultScreen_SetResultBoard4CtPlayerColor(s8 a, s8 b, s8 c) {
    mnSetResultBoard4CtColor(a, c);
    mnSetResultBoard4CtPlayer(a, b);
}

void ResultScreen_SetResultBoard4CtCpu(s8 a) {
    mnSetResultBoard4CtColor(a, 10);
    mnSetResultBoard4CtPlayer(a, 4);
}

void ResultScreen_SetResultBoard4CtRetired(s8 a) {
    mnSetResultBoard4CtRetired(a);
    mnCreateResultRetireCt(a, 4);
}

void ResultScreen_SetResultBoard4CtNa(s8 a) {
    mnSetResultBoard4CtNa(a);
    mnCreateResultNaCt(a);
}

void ResultScreen_SetResultBoard4CtKind(s8 x) {
    mnSetResultBoard4CtKind(x);
}

void ResultScreen_SetResultBoard4CtValue(s8 i, s32 a, f32 f) {
    mnSetResultBoard4CtValue(i, a, f);
}

void ResultScreen_SetResultBoard4CtTime(s8 i, s8 a, s8 b, s8 c) {
    mnSetResultBoard4CtTime(i, a, b, c);
}

void ResultScreen_SetResultBoard4CtWinCount(s8 i, s8 b) {
    mnSetResultBoard4CtWinCount(i, b);
}

void fn_ResultScreen_StartResultBoard4CtIntro(void) {
    mnStartResultBoard4CtIntro();
}

void fn_ResultScreen_ReopenResultBoard4Ct(s8 idx) {
    fn_mnReopenResultBoard4Ct(idx);
}

void fn_ResultScreen_SkipOneResultBoard4CtIntro(s8 idx) {
    mnSkipResultBoard4CtIntro(idx);
}

void fn_ResultScreen_CloseResultBoard4Ct(s8 idx) {
    fn_mnCloseResultBoard4Ct(idx);
}

void ResultScreen_CreateResultWinnerCt(s8 i, s8 mode) {
    mnCreateResultWinnerCt(i, mode);
}

void ResultScreen_SkipResultWinnerCtIntro(s8 i) {
    mnSkipResultWinnerCtIntro(i);
}

void ResultScreen_DestroyResultWinnerCt(s8 i) {
    mnDestroyResultWinnerCt(i);
}

void ResultScreen_CreateResultReadyCt(s8 a, s8 b) {
    mnCreateResultReadyCt(a, b);
}

void ResultScreen_DestroyResultReadyCt(s8 i) {
    mnDestroyResultReadyCt(i);
}

void ResultScreen_CreateResultAllrankCtRow(s8 row, s8 a1, s8 color, s8 ckind, s8 rider_kind, s8 rank) {
    mnCreateResultAllrankCt(row, a1, color, rank);
    mnCreateResultSiconCt(ckind, row);
    mnCreateResultKiconCtAllrank(rider_kind, row, color);
}

void ResultScreen_SetResultAllrankCtKind(s8 i, s8 v) {
    mnSetResultAllrankCtKind(i, v);
}

void ResultScreen_SetResultAllrankCtValue(s8 i, s32 p, f32 v) {
    mnSetResultAllrankCtValue(i, p, v);
}

void ResultScreen_SetResultAllrankCtTime(s8 i, s8 a, s8 b, s8 c) {
    mnSetResultAllrankCtTime(i, a, b, c);
}

void ResultScreen_SetResultAllrankCtBlank(s8 i) {
    mnSetResultAllrankCtBlank(i);
}

#define helper1 helper1_p51
#define helper2 helper2_p51

static inline void helper1(void) {
    MnGlobal* p = &mnGlobal;
    if (p->fog != 0) {
        fn_lbBgFlashDestroy(p->fog);
        p->fog = 0;
    }
}

static inline void helper2(void) {
    MnGlobal* p = &mnGlobal;
    if (p->effect != -1) {
        efKillByKey(p->effect);
        p->effect = -1;
    }
}

void mnExitResultCt(void) {
    mnFreeGlobal();
    mnDestroyResultBgCt();
    mnDestroyResultFrameCt();
    mnDestroyResultFrame2Ct();
    mnDestroyResultFrame4Ct();
    mnDestroyResultRposCt();
    mnDestroyResultAllrankCt();
    mnDestroyResultSiconCt();
    mnDestroyResultKiconCt();
    mnDestroyResultTitleCt();
    mnDestroyResultPosCt();
    mnDestroyAllResultWinnerCt();
    mnDestroyResultBoardCt();
    mnDestroyResultBoard2Ct();
    mnDestroyResultBoard4Ct();
    mnDestroyResultRankCt();
    mnDestroyAllResultReadyCt();
    mnDestroyResultNaCt();
    mnDestroyResultRetireCt();
    mnDestroyResultSiconbigCt();
    mnDestroySisTexts();
    mnDestroyLoadingTitle();
    helper1();
    helper2();
}

void mnInitLoadingStadium(void) {
    mnGlobal.draw_enabled = 1;
    mnGlobal.preload[4] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnLoadingStadiumArchive, "MnLoadingstadiumAll.");
    mnLoadLoadingStadiumSceneModels();
    fn_mnLoadLoadingStadiumCourseModels();
    mnLoadLoadingStadiumLoadSceneModels();
}

void mnLoadLoadingScene(s8 idx, s8 mode) {
    MnGlobal* g = &mnGlobal;
    SceneDesc* scene_data;
    HSD_Archive** p;

    if (mnLoadingAirrideArchive != 0) {
        p = &mnLoadingAirrideArchive;
    } else if (mnLoadingUerideArchive != 0) {
        p = &mnLoadingUerideArchive;
    } else if (mnLoadingCityArchive != 0) {
        p = &mnLoadingCityArchive;
    } else if (mnLoadingStadiumArchive != 0) {
        p = &mnLoadingStadiumArchive;
    } else {
        p = &mnLoadingArchive;
    }
    lbArchive_LoadSections(*p, &scene_data, "ScMenLoading_scene_data", 0);
    g->loading.scene_data = scene_data;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateLoadingCObj();
    mnCreateLoadingTitle(idx, mode);
}

void mnCreateLoadingStadiumCourse(s8 kind, s8 mode) {
    mnCreateLoadingStadiumName(kind, mode);
    mnCreateLoadingStadiumCourseModel(kind, mode);
}

void mnSkipLoadingStadiumIntro(void) {
    fn_mnSkipLoadingTitleIntro();
    mnSkipLoadingCourseIntro();
}

void mnInitLoadingStadiumSis(void) {
    fn_mnCreateSisCanvas();
    mnLoadSisStadiumTitleData();
}

void mnSetLoadingStadiumDescription(s8 a) {
    mnSetStadiumTitleDescription(mnStadiumTitleDescriptionTextIds[a]);
}

void mnExitLoadingStadium(void) {
    mnFreeGlobal();
    mnDestroyLoadingTitle();
    mnDestroyAllLoadingCourse();
    mnDestroyLoadingStadiumLoad();
}

void TitleScreen_Init(void) {
    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnTitleArchive, "MnTitleAll.");
    lbArchive_LoadSections(mnTitleArchive, &mnGlobal.title.scene_data, "ScMenTitle_scene_data",
                &mnGlobal.title.kirby_camera_desc, "ScMenTitle_KirbyCamera", &mnGlobal.title.kirby_lights,
                "ScMenTitle_KirbyLights", 0);
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnLoadTitleSceneModels();
}

void TitleScreen_Create(void) {
    TitleScreen_CreateCObj();
    TitleScreen_CreateLObj();
    HSD_LObjSetupInit(HSD_CObjGetCurrent());
    mnCreateTitle();
}

void mnExitTitle(void) {
    mnFreeGlobal();
    mnDestroyTitle();
}

void mnInitRadarct(void) {
    SceneDesc* scene_data2;
    SceneDesc* scene_data;
    char* m = "MnLoadingAll.";

    mnGlobal.draw_enabled = 1;
    mnGlobal.preload[5] = 1;
    lbDvd_InvalidatePreload();
    lbDvd_PreloadUpdate();
    lbArchive_LoadGameFile(&mnRadarctArchive, m + 0x68);
    {
        MnGlobal* const g = &mnGlobal;
        lbArchive_LoadSections(mnRadarctArchive, &scene_data, m + 0x29C, 0);
        lbArchive_LoadSections(mnRadarctArchive, &scene_data2, m + 0x2B4, 0);
        g->radarct.scene_data = scene_data;
        g->radarct.scene_data2 = scene_data2;
    }
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateRadarctCObj();
    mnCreateRadarctPlayerCObjs();
    fn_mnCreateRadarCtCamera();
    mnCreateRadarctLObj();
    mnCreateRadarctPlayerLObj();
    mnLoadRadarctBgSceneModels();
    mnLoadRadarctPosSceneModels();
    mnLoadRadarctFrameSceneModels();
    mnLoadRadarctPlynmSceneModels();
    mnLoadRadarctLoadingSceneModels();
    mnLoadRadarctIconSceneModels();
    mnLoadRadarctGaugeSceneModels();
}

void mnCreateRadarct(void) {
    s32 r;
    s32 i;

    mnCreateRadarctBg();
    mnCreateRadarctPos();
    mnCreateRadarctFrame();
    for (i = 0; i < 4; i++) {
        r = mnGetRadarctPosPlayers(i);
        if (r != -1) {
            MnRadar_CreatePlyNum(r, i);
            mnCreateRadarctIcon(r, i);
        }
    }
}

void MnRadar_CreateRadarctLoading(void) {
    mnCreateRadarctLoading();
}

void MnRadar_StartLeave(void) {
    mnStartRadarctLoadingLeave();
    mnSkipRadarctPosIntro();
}

void mnExitRadarct(void) {
    mnFreeGlobal();
    mnDestroyRadarctBg();
    mnDestroyRadarctPos();
    mnDestroyRadarctFrame();
    mnDestroyRadarctPlynm();
    mnDestroyRadarctLoading();
    mnDestroyRadarctIcon();
    mnDestroyRadarctGauge();
}

void mnInitLoading(void) {
    char* m = "MnLoadingAll.";

    mnGlobal.draw_enabled = 1;
    if (gmIsInCity()) {
        mnGlobal.preload[3] = 1;
        lbDvd_InvalidatePreload();
        lbDvd_PreloadUpdate();
        lbArchive_LoadGameFile(&mnLoadingCityArchive, m + 0x3C);
        mnLoadLoadingCitySceneModels();
    } else if (gmIsInStadium()) {
        mnGlobal.preload[4] = 1;
        lbDvd_InvalidatePreload();
        lbDvd_PreloadUpdate();
        lbArchive_LoadGameFile(&mnLoadingStadiumArchive, m + 0x50);
        mnLoadLoadingStadiumSceneModels();
        fn_mnLoadLoadingStadiumCourseModels();
    } else {
        mnGlobal.preload[1] = 1;
        lbDvd_InvalidatePreload();
        lbDvd_PreloadUpdate();
        lbArchive_LoadGameFile(&mnLoadingAirrideArchive, m + 0x10);
        mnLoadLoadingAirrideSceneModels();
        mnLoadLoadingAirrideCourseSceneModels();
    }
}

void mnExitLoading(void) {
    mnFreeGlobal();
    mnDestroyLoadingTitle();
    mnDestroyAllLoadingCourse();
}

HSD_GObj* mnCreateElementGObj(HSD_Joint* desc) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    gobj = GObj_Create(0x26, 0x1E, 0);
    jobj = HSD_JObjLoadJoint(desc);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, mnElementGX, 2, 0);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    return gobj;
}

HSD_GObj* mnCreateGObj(HSD_Joint* desc, u8 gx_link, u8 gx_prio) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    gobj = GObj_Create(0x26, 0x1E, 0);
    jobj = HSD_JObjLoadJoint(desc);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, mnElementGX, gx_link, gx_prio);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    return gobj;
}

void mnAddAnim(HSD_JObj* jobj, DynamicModelDesc* anim, f32 frame, f32 rate) {
    JObj_AddAnimSetFrameAndRate(jobj, 0, anim, frame, rate);
}

void* mnAddElementData(HSD_GObj* gobj, s32 kind) {
    MnObjHead* p;

    p = HSD_ObjAlloc(&mnlib_userdata_objalloc_data);
    if (p == NULL) {
        OSReport("menu userdata error!\n");
        __assert("mnlib.c", 0x1AD3, "0");
    }
    memset(p, 0, 0x1F0);
    GObj_InitUserData(gobj, 0x26, mnFreeUserData, p);
    p->kind = kind;
    p->visible = 1;
    return p;
}

void mnShowElement(HSD_GObj* gobj) {
    ((MnObjHead*)gobj->user_data)->visible = 1;
}

void mnHideElement(HSD_GObj* gobj) {
    ((MnObjHead*)gobj->user_data)->visible = 0;
}

void mnElementGX(HSD_GObj* gobj, u32 pass) {
    MnObjHead* p = gobj->user_data;
    if (p->visible) {
        HSD_GObj_JObjCallback(gobj, pass);
    }
}

void JObj_AddAnimSetFrameAndRate(HSD_JObj* jobj, s32 a, DynamicModelDesc* anim, f32 frame, f32 rate) {
    HSD_JObjRemoveAnimAll(jobj);
    JObj_AddAnimSet(jobj, a, anim);
    HSD_JObjReqAnimAll(jobj, frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, rate);
    HSD_JObjAnimAll(jobj);
}

void JObj_SetFrameAndRate(HSD_JObj* jobj, int frame, f32 rate) {
    HSD_JObjReqAnimAll(jobj, (f32) frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, rate);
    HSD_JObjAnimAll(jobj);
}

void JObj_SetFrameAndRateTOBJ(HSD_JObj* jobj, int frame, f32 rate) {
    JObj_ReqAnimAllTOBJ(jobj, (f32) frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0x400, rate);
    HSD_JObjAnimAll(jobj);
}

void JObj_SetFrameAndRateMOBJ(HSD_JObj* jobj, int frame, f32 rate) {
    JObj_ReqAnimAllMOBJ(jobj, (f32) frame);
    JObj_SetAllAOBJRateByFlags(jobj, 0x80, rate);
    HSD_JObjAnimAll(jobj);
}

void mnFreeUserData(void* obj) {
    HSD_ObjFree(&mnlib_userdata_objalloc_data, obj);
}

HSD_Archive** mnGetClCheckArchive(void) {
    return &mnClCheckArchive;
}

void mnUnloadClCheckArchive(void) {
    HSD_Archive** p = &mnClCheckArchive;
    if (mnClCheckArchive != 0) {
        lbArchive_FreeArchive(*p);
        mnClCheckArchive = 0;
    }
}

void mnInitClearchecker(void) {
    SceneDesc* out;
    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnClCheckArchive, "MnClCheckAll.");
    lbArchive_LoadSections(mnClCheckArchive, &out, "ScMenClearchecker_scene_data", 0);
    mnGlobal.clearchecker.scene_data = out;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateClearcheckerCObj();
    mnCreateClearcheckerLObj();
    mnclearchecker_LoadSceneModelSet();
    efInitMenu();
}

void mnExitClearchecker(void) {
    mnFreeGlobal();
    mnclearchecker_DestroyScreenAndSisResources();
}

HSD_Archive** mnGetDialogueArchive(void) {
    return &mnDialogueArchive;
}

void mnUnloadDialogueArchive(void) {
    HSD_Archive** p = &mnDialogueArchive;
    if (mnDialogueArchive != NULL) {
        lbArchive_FreeArchive(*p);
        mnDialogueArchive = NULL;
    }
}

void mnInitDialogue(void) {
    SceneDesc* out;
    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnDialogueArchive, "MnDialogueAll.");
    lbArchive_LoadSections(mnDialogueArchive, &out, "ScMenDialogue_scene_data", 0);
    mnGlobal.dialogue.scene_data = out;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateDialogueCObj();
    mnCreateDialogueLObj();
    mnLoadDialogueBgSceneModels();
    mnLoadDialogueCursorSceneModels();
}

void mnCreateDialogue(void) {
    mnCreateDialogueBg();
    mnCreateDialogueCursor();
    mnAlignDialogueCursorsToBg();
}

void mnInitDialogueSis(void) {
    mnLoadSisDialogue();
    mnCreateSisDialogueCanvas();
    mnCreateSisDialogueTextWindows();
}

void mnExitDialogue(void) {
    mnFreeGlobal();
    mnDestroyDialogueBg();
    mnDestroyDialogueCursor();
    mnDestroyAllSisTextWindows();
}

void mnUnloadProgreArchive(void) {
    HSD_Archive** p = &mnProgreArchive;
    if (mnProgreArchive != NULL) {
        lbArchive_FreeArchive(*p);
        mnProgreArchive = NULL;
    }
}

void mnInitProgressive(void) {
    SceneDesc* out;
    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnProgreArchive, "MnProgreAll.");
    lbArchive_LoadSections(mnProgreArchive, &out, "ScMenProgressive_scene_data", 0);
    mnGlobal.progressive.scene_data = out;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateProgressiveCObj();
    mnCreateProgressiveLObj();
    fn_mnNoop();
}

void mnInitProgressiveSis(void) {
    fn_mnCreateSisCanvas();
    mnLoadSisProgressiveData();
}

void mnCreateProgressive(void) {
    mnCreateProgressiveCompletePanel();
}

void mnExitProgressive(void) {
    mnFreeGlobal();
    mnDestroyProgressiveCompletePanel();
}

HSD_Archive** mnGetLanArchive(void) {
    return &mnLanArchive;
}

void mnUnloadLanArchive(void) {
    HSD_Archive** p = &mnLanArchive;
    if (mnLanArchive != NULL) {
        lbArchive_FreeArchive(*p);
        mnLanArchive = NULL;
    }
}

void mnInitLan(void) {
    SceneDesc* out;
    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnLanArchive, "MnLanAll.");
    lbArchive_LoadSections(mnLanArchive, &out, "ScMenLan_scene_data", 0);
    mnGlobal.lan.scene_data = out;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateLanCObj();
    mnCreateLanLObj();
    mnLoadLanBgSceneModels();
    mnLoadLanNumberSceneModels();
    mnLoadLanDialogueSceneModels();
    mnLoadLanConnectSceneModels();
    mnLoadLanWaitSceneModels();
    mnLoadLanSelectSceneModels();
    mnLoadLanAirrideSceneModels();
    mnLoadLanCitySceneModels();
    mnLoadLanTimeSceneModels();
}

void mnCreateLan(void) {
    mnCreateLanBg();
    mnCreateLanNumber();
    mnCreateLanDialogue();
    mnCreateLanConnect();
    mnCreateLanWait();
    mnCreateLanSelect();
    mnCreateLanAirride();
    mnCreateLanCity();
    mnCreateLanTime();
}

void mnInitLanSis(void) {
    mnLoadSisLan();
    mnCreateSisLanCanvas();
    mnCreateSisLanTextWindows();
}

void mnExitLan(void) {
    mnFreeGlobal();
    mnDestroyLanBg();
    mnDestroyLanNumber();
    mnDestroyLanDialogue();
    mnDestroyLanConnect();
    mnDestroyLanWait();
    mnDestroyLanSelect();
    mnDestroyLanAirride();
    mnDestroyLanCity();
    mnDestroyLanTime();
    fn_mnDestroySisLanTextWindows();
}

HSD_Archive** mnGetBestrapArchive(void) {
    return &mnBestrapArchive;
}

void mnUnloadBestrapArchive(void) {
    HSD_Archive** p = &mnBestrapArchive;
    if (mnBestrapArchive != NULL) {
        lbArchive_FreeArchive(*p);
        mnBestrapArchive = NULL;
    }
}

void mnInitSboard(void) {
    SceneDesc* out;
    mnGlobal.draw_enabled = 1;
    lbArchive_LoadGameFile(&mnBestrapArchive, "MnBestrapAll.");
    lbArchive_LoadSections(mnBestrapArchive, &out, "ScMenSboard_scene_data", 0);
    mnGlobal.sboard.scene_data = out;
    HSD_ObjAllocInit(&mnlib_userdata_objalloc_data, 0x1F0, 4);
    mnCreateSboardCObj();
    mnCreateSboardLObj();
    mnBestrapBgLoadSceneModels();
    mnBestrapPosLoadSceneModels();
    mnBestrapNumLoadSceneModels();
    mnBestrapSiconLoadSceneModels();
    mnBestrapKiconLoadSceneModels();
}
