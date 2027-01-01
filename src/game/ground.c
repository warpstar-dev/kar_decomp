#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/grboxgenerator.h"
#include "game/gryaku.h"
#include "game/grkdtree.h"
#include "game/grlib.h"
#include "game/ground.h"
#include "game/grzgene.h"
#include "game/grglobal.h"
#include "game/gmglobal.h"
#include "game/granim.h"
#include "game/grswitch.h"
#include "game/itdata.h"
#include "game/grairflow.h"
#include "game/grglobaldead.h"
#include "game/grzonecover.h"
#include "game/grfog.h"
#include "game/grcoll.h"
#include "game/grairglider.h"
#include "game/greventgenerator.h"
#include "game/stage.h"
#include "game/grnullpos.h"
#include "game/grrail.h"
#include "game/graudio.h"
#include "game/grdispbbox.h"
#include "game/grparts.h"
#include "game/dbmap.h"

HSD_ObjAllocData ground_global_objalloc_data;
HSD_ObjAllocData gryaku_userdata_objalloc_data;
HSD_ObjAllocData grfog_work_objalloc_data;
HSD_ObjAllocData grrangespline_connection_objalloc_data;
HSD_ObjAllocData grairflow_external_objalloc_data; 

void grInit(void) {
    grGlobalP = NULL;
    HSD_ObjAllocInit(&ground_global_objalloc_data, 0x870, 4);
    HSD_ObjAllocInit(&gryaku_userdata_objalloc_data, 0x190, 4);
    HSD_ObjAllocInit(&grfog_work_objalloc_data, 0x4C, 4);
    HSD_ObjAllocInit(&grrangespline_connection_objalloc_data, 0x10, 4);
    HSD_ObjAllocInit(&grairflow_external_objalloc_data, 0x40, 4);
    grInitDataLookup();
    grLoadCommon();
    grZGeneResetGlobals();
    CityItemSpawn_AllocItemFall();
    grkdtree_Init();
    gryaku_ResetGlobalTables();
}

/* .sbss is laid out from the last definition to the first */
GrGlobal* grGlobalP;
GrDataCommon* grDataCommon;
struct GroundYakuData** ykDataAll;
void* ykDataCommon;

void grLoadStage(s32 kind) {
    HSD_GObj* gobj;
    GrGlobal* g;
    GrGlobal* gp;
    GrStageFuncs* ops;

    if (grGlobalP != NULL) {
        __assert("ground.c", 0xB4, "grGlobalP == NULL");
    }
    if (stGetYakumono(stGetCurrentStageKind()) != 0) {
        grLoadYakumono();
    }
    gobj = GObj_Create(0xE, 7, 0);
    GObj_SetupGXLink(gobj, grGX, 1, 1);
    g = HSD_ObjAlloc(&ground_global_objalloc_data);
    GObj_InitUserData(gobj, 0xE, grFreeStage, g);
    grGlobalP = g;
    grLoadGroundArchive(kind);
    gp = gobj->user_data;
    gp->kind = kind;
    gp->data = stc_grDataLookup[kind];
    gp->main = gobj;
    gp->disp_preset = 0;
    gp->disp_cycle = 0;
    gp->dbg_disp_flags = 0;
    gp->disp_model = gp->disp_anim = 1;
    gp->dispbbox_dirty = 1;
    gp->var_anim_hidden = 0;
    gp->yaku_num = 0;
    memset(gp->bit_counters, 0, sizeof(gp->bit_counters));
    memset(gp->var_rail_bit_counters, 0, sizeof(gp->var_rail_bit_counters));
    fn_Item_LoadItemAssets();
    grLoadStageEnemies(g);
    grInitStageEffects(gobj);
    grCreateStageModel(gobj);
    granim_StartRoot(gobj, 0);
    granim_StartAnimModel(gobj, 0);
    grInitLights(g);
    grInitFade(g);
    grfog_Create(g);
    grInitGroundParts(g);
    grcoll_Init(g);
    graudio_InitMapZoneFgm(g);
    grairflow_InitStageZones(g);
    grInitSwitchZone(g);
    grInitSplines(g);
    grInitRails(g);
    grSetupNullpos(g);
    grInitYakumono(g);
    grkdtree_InitStaticCollisionTree(g);
    grnullpos_InitStartVehiclePositions(g);
    grglobaldead_Init(g);
    grdispbbox_InitGroundState(g);
    grzonecover_AllocCoverRecords(g);
    grkdtree_InsertRailsAndSplines(g);
    HSD_GObj_SetupProc(gobj, fn_grMarkDispBBoxDirty, 0);
    HSD_GObj_SetupProc(gobj, grThink, 1);
    HSD_GObj_SetupProc(gobj, fn_grMoveProc, 4);
    HSD_GObj_SetupProc(gobj, fn_800CE6D4, 0x15);
    ops = grStageFuncsTable[g->kind];
    if (ops->init != NULL) {
        ops->init(gobj);
    }
    grZGeneInit(g);
    if (gmGetItemReq() != 0) {
        CityItemSpawn_InitGrBoxGeneInfo(g);
    }
    CityEvent_Init(g);
}

void grFreeStage(void* gp) {
    grFreeRails(gp);
    graudio_StopMapZoneFgm(gp);
    grzonecover_DestroyCoverRecords(gp);
    grdispbbox_DestroyGroundState(gp);
    grglobaldead_Destroy(gp);
    grnullpos_Destroy(gp);
    grDestroySplines(gp);
    grkdtree_DestroyStaticCollisionTree(gp);
    gryaku_DestroyAllYaku(gp);
    grcoll_Free(gp);
    grFreeGroundParts(gp);
    fn_grFreeLights(gp);
    grFreeFog(gp);
    grDestroyFade(gp);
    HSD_ObjFree(&ground_global_objalloc_data, gp);
    grGlobalP = NULL;
}

void fn_grMarkDispBBoxDirty(HSD_GObj* gobj) {
    GrGlobal* gp = gobj->user_data;
    gp->dispbbox_dirty = 1;
    fn_dbMapDispBBoxOnDirty(gp);
}

void grThink(HSD_GObj* gobj) {
    GrGlobal* gp = gobj->user_data;
    void (*cb)(HSD_GObj*);
    granim_StepRoot(gobj);
    HSD_JObjAnimAll(gp->anim_jobj);
    grfog_Update(gp);
    cb = grStageFuncsTable[gp->kind]->update;
    if (cb != NULL) {
        cb(gobj);
    }
}

void fn_grMoveProc(HSD_GObj* gobj) {
    GrGlobal* p = gobj->user_data;
    grcoll_Update(p);
    grairflow_StepZoneAnimation(p);
    grUpdateSwitchZones(p);
    grUpdateRails(p);
}

void fn_800CE6D4(struct HSD_GObj* gobj) {
}
