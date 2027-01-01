#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/lbarchive.h"
#include "game/stage.h"
#include "game/lbkdtree.h"
#include "game/grcity1.h"
#include "game/ground.h"
#include "game/lbdvd.h"
#include "game/efdata.h"
#include "game/grlib.h"

void grInitDataLookup(void) {
    stc_grDataLookup[0] = NULL;
    stc_grDataLookup[1] = NULL;
    stc_grDataLookup[2] = NULL;
    stc_grDataLookup[3] = NULL;
    stc_grDataLookup[4] = NULL;
    stc_grDataLookup[5] = NULL;
    stc_grDataLookup[6] = NULL;
    stc_grDataLookup[7] = NULL;
    stc_grDataLookup[8] = NULL;
    stc_grDataLookup[9] = NULL;
    stc_grDataLookup[10] = NULL;
    stc_grDataLookup[11] = NULL;
    stc_grDataLookup[12] = NULL;
    stc_grDataLookup[13] = NULL;
    stc_grDataLookup[14] = NULL;
    stc_grDataLookup[15] = NULL;
    stc_grDataLookup[16] = NULL;
    stc_grDataLookup[17] = NULL;
    stc_grDataLookup[18] = NULL;
    stc_grDataLookup[19] = NULL;
    stc_grDataLookup[20] = NULL;
    stc_grDataLookup[21] = NULL;
    stc_grDataLookup[22] = NULL;
    stc_grDataLookup[23] = NULL;
    stc_grDataLookup[24] = NULL;
    stc_grDataLookup[25] = NULL;
    stc_grDataLookup[26] = NULL;
    stc_grDataLookup[27] = NULL;
}

/* Ground archive loading. The archive and symbol names are defined below in the order of the original's data. */
GrData* stc_grDataLookup[28];

extern char String__GrCommon_dat[];
extern char String__grDataCommon[];

/* loads "GrCommon.dat" (String__GrCommon_dat) and takes its "grDataCommon" symbol (String__grDataCommon) */
void grLoadCommon(void) {
    GrDataCommon** data;
    lbLoadArchive(0, (char*)String__GrCommon_dat, &data, String__grDataCommon, 0);
    grDataCommon = *data;
}

static inline void grSetup(GrData* d) {
    if (d->scaled == 0) {
        f32 scale;
        GrData1C* spline;
        struct LbKdtree** kdtree;
        GrData4* p = d->stage_node;
        d->scaled = 1;
        if (p != NULL) {
            scale = p->scale;
        } else {
            scale = 1.0f;
        }
        kdtree = d->kdtree;
        spline = d->spline_data;
        if (d->root_model != NULL) {
            grdispbbox_ScaleBoundingBoxes(d->root_model->disp->dispBBoxData, scale);
        }
        lbKdtreeScale(*kdtree, scale);
        grScaleSplines(spline, scale);
    }
}

extern GrStageFuncs grPlants1_StageFuncs;
extern GrStageFuncs grHeat2_StageFuncs;
extern GrStageFuncs grDesert1_StageFuncs;
extern GrStageFuncs grCheck2_StageFuncs;
extern GrStageFuncs grValley2_StageFuncs;
extern GrStageFuncs grMachine2_StageFuncs;
extern GrStageFuncs grSpace2_StageFuncs;
extern GrStageFuncs grSky2_StageFuncs;
extern GrStageFuncs grIce1_StageFuncs;
extern GrStageFuncs grCity1_StageFuncs;
extern GrStageFuncs grZeroyon1_StageFuncs;
extern GrStageFuncs grZeroyon3_StageFuncs;
extern GrStageFuncs grZeroyon4_StageFuncs;
extern GrStageFuncs grZeroyon5_StageFuncs;
extern GrStageFuncs grPasture1_StageFuncs;
extern GrStageFuncs grColosseum1_StageFuncs;
extern GrStageFuncs grColosseum3_StageFuncs;
extern GrStageFuncs grColosseum5_StageFuncs;
extern GrStageFuncs grJump1_StageFuncs;
extern GrStageFuncs grJump2_StageFuncs;
extern GrStageFuncs grJump3_StageFuncs;
extern GrStageFuncs grDedede1_StageFuncs;
extern GrStageFuncs grDummy_StageFuncs;
extern GrStageFuncs grTest_StageFuncs;
extern GrStageFuncs grTest6_StageFuncs;
extern GrStageFuncs grTest7_StageFuncs;
extern GrStageFuncs grSimple_StageFuncs;
extern GrStageFuncs grSimple2_StageFuncs;
/* the k-d tree of ground kind 0x16: one node over the floor, whose two static object ids are the floor's faces */
LbKdNode var_grDummyKdNode = {
    { { -1000.03f, -0.03f, -1000.03f }, { 1000.03f, 0.03f, 1000.03f } }, { 0xFFFF, 0xFFFF }, { { 0, 2 } },
};
LbKdNode* var_grDummyKdNodes = &var_grDummyKdNode;
LbKdNum var_grDummyKdIds[2] = { 0, 1 };
u8 var_grDummyKdCounter[1] = { 0 };
LbKdtree var_grDummyKdtreeData = {
    &var_grDummyKdNodes, 1, { 0 }, { { LbKdtree_Flags_Type_Static | 4, { 0 }, { var_grDummyKdIds, 2 } } }, 3, var_grDummyKdCounter, 2,
};
LbKdtree* var_grDummyKdtree = &var_grDummyKdtreeData;
Vec3 var_grDummyCollVerts[4] = {
    { -1000.0f, 0.0f, -1000.0f },
    { -1000.0f, 0.0f, 1000.0f },
    { 1000.0f, 0.0f, -1000.0f },
    { 1000.0f, 0.0f, 1000.0f },
};
GrCollDescFace var_grDummyCollFaces[2] = {
    { { 0, 3, 1 }, 0x51, 0 },
    { { 0, 2, 3 }, 0x51, 0 },
};
GrCollDescJoint var_grDummyCollJoints[1] = {
    { 0, 0, 4, 0, 2, 0, NULL },
};
GrCollDesc var_grDummyCollDesc = { var_grDummyCollVerts, 4, var_grDummyCollFaces, 2, var_grDummyCollJoints, 1 };
GrData1C var_grDummySplineData = { 0 };
GrPos var_grDummyStartPos[4] = {
    { { -10.0f, 1.0f, -20.0f }, { 0.0f, 0.0f, 1.0f }, { -0.0f, 1.0f, -0.0f } },
    { { -20.0f, 1.0f, -20.0f }, { 0.0f, 0.0f, 1.0f }, { -0.0f, 1.0f, -0.0f } },
    { { -30.0f, 1.0f, -20.0f }, { 0.0f, 0.0f, 1.0f }, { -0.0f, 1.0f, -0.0f } },
    { { -40.0f, 1.0f, -20.0f }, { 0.0f, 0.0f, 1.0f }, { -0.0f, 1.0f, -0.0f } },
};
GrPosHdr var_grDummyStartPosHdr = { NULL, var_grDummyStartPos, 4 };
GrPosTable var_grDummyPosTable = { NULL, &var_grDummyStartPosHdr };
GrData40 var_grDummyYakuData = { 0 };
/* the data of ground kind 0x16, which has no archive: a 2000 x 2000 floor, four start positions */
GrData var_grDummyData = {
    0, { 0 }, NULL, NULL, NULL, NULL, NULL, &var_grDummyCollDesc, &var_grDummySplineData, &var_grDummyPosTable,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, &var_grDummyYakuData, NULL, &var_grDummyKdtree,
};
typedef struct GrModelDesc {
    char* file;
    char* sym;
    char* motion_sym;
} GrModelDesc;
typedef struct GrArchiveDesc {
    char* data_file;
    char* data_sym;
    GrModelDesc model;
} GrArchiveDesc;
GrArchiveDesc grArchiveDescTable[28] = {
    { "GrPlants1.dat", "grDataPlants1", "GrPlants1Model.dat", "grModelPlants1", "grModelMotionPlants1" },
    { "GrHeat2.dat", "grDataHeat2", "GrHeat2Model.dat", "grModelHeat2", "grModelMotionHeat2" },
    { "GrDesert1.dat", "grDataDesert1", "GrDesert1Model.dat", "grModelDesert1", "grModelMotionDesert1" },
    { "GrCheck2.dat", "grDataCheck2", "GrCheck2Model.dat", "grModelCheck2", "grModelMotionCheck2" },
    { "GrValley2.dat", "grDataValley2", "GrValley2Model.dat", "grModelValley2", "grModelMotionValley2" },
    { "GrMachine2.dat", "grDataMachine2", "GrMachine2Model.dat", "grModelMachine2", "grModelMotionMachine2" },
    { "GrSpace2.dat", "grDataSpace2", "GrSpace2Model.dat", "grModelSpace2", "grModelMotionSpace2" },
    { "GrSky2.dat", "grDataSky2", "GrSky2Model.dat", "grModelSky2", "grModelMotionSky2" },
    { "GrIce1.dat", "grDataIce1", "GrIce1Model.dat", "grModelIce1", "grModelMotionIce1" },
    { "GrCity1.dat", "grDataCity1", "GrCity1Model.dat", "grModelCity1", "grModelMotionCity1" },
    { "GrZeroyon1.dat", "grDataZeroyon1", "GrZeroyon1Model.dat", "grModelZeroyon1", "grModelMotionZeroyon1" },
    { "GrZeroyon3.dat", "grDataZeroyon3", "GrZeroyon3Model.dat", "grModelZeroyon3", "grModelMotionZeroyon3" },
    { "GrZeroyon4.dat", "grDataZeroyon4", "GrZeroyon4Model.dat", "grModelZeroyon4", "grModelMotionZeroyon4" },
    { "GrZeroyon5.dat", "grDataZeroyon5", "GrZeroyon5Model.dat", "grModelZeroyon5", "grModelMotionZeroyon5" },
    { "GrPasture1.dat", "grDataPasture1", "GrPasture1Model.dat", "grModelPasture1", "grModelMotionPasture1" },
    { "GrColosseum1.dat", "grDataColosseum1", "GrColosseum1Model.dat", "grModelColosseum1", "grModelMotionColosseum1" },
    { "GrColosseum3.dat", "grDataColosseum3", "GrColosseum3Model.dat", "grModelColosseum3", "grModelMotionColosseum3" },
    { "GrColosseum5.dat", "grDataColosseum5", "GrColosseum5Model.dat", "grModelColosseum5", "grModelMotionColosseum5" },
    { "GrJump1.dat", "grDataJump1", "GrJump1Model.dat", "grModelJump1", "grModelMotionJump1" },
    { "GrJump2.dat", "grDataJump2", "GrJump2Model.dat", "grModelJump2", "grModelMotionJump2" },
    { "GrJump3.dat", "grDataJump3", "GrJump3Model.dat", "grModelJump3", "grModelMotionJump3" },
    { "GrDedede1.dat", "grDataDedede1", "GrDedede1Model.dat", "grModelDedede1", "grModelMotionDedede1" },
    { NULL, NULL, NULL, NULL, NULL },
    { "GrTest.dat", "grDataTest", "GrTestModel.dat", "grModelTest", "grModelMotionTest" },
    { "GrTest6.dat", "grDataTest6", "GrTest6Model.dat", "grModelTest6", "grModelMotionTest6" },
    { "GrTest7.dat", "grDataTest7", "GrTest7Model.dat", "grModelTest7", "grModelMotionTest7" },
    { "GrSimple.dat", "grDataSimple", "GrSimpleModel.dat", "grModelSimple", "grModelMotionSimple" },
    { "GrSimple2.dat", "grDataSimple2", "GrSimple2Model.dat", "grModelSimple2", "grModelMotionSimple2" },
};
GrStageFuncs* grStageFuncsTable[28] = {&grPlants1_StageFuncs, &grHeat2_StageFuncs, &grDesert1_StageFuncs, &grCheck2_StageFuncs, &grValley2_StageFuncs, &grMachine2_StageFuncs, &grSpace2_StageFuncs, &grSky2_StageFuncs, &grIce1_StageFuncs, &grCity1_StageFuncs, &grZeroyon1_StageFuncs, &grZeroyon3_StageFuncs, &grZeroyon4_StageFuncs, &grZeroyon5_StageFuncs, &grPasture1_StageFuncs, &grColosseum1_StageFuncs, &grColosseum3_StageFuncs, &grColosseum5_StageFuncs, &grJump1_StageFuncs, &grJump2_StageFuncs, &grJump3_StageFuncs, &grDedede1_StageFuncs, &grDummy_StageFuncs, &grTest_StageFuncs, &grTest6_StageFuncs, &grTest7_StageFuncs, &grSimple_StageFuncs, &grSimple2_StageFuncs};
char String__GrCity1Event_dat[0x14] = "GrCity1Event.dat";
char String__GrCommon_dat[0x10] = "GrCommon.dat";
char String__grDataCommon[] = "grDataCommon";

void grLoadGroundArchive(s32 kind)
{
    GrData* data;
    GrData** slot = &stc_grDataLookup[kind];

    if (*slot == NULL) {
        if (kind == 0x16) {
            *slot = &var_grDummyData;
        } else {
            GrModelDesc* model;
            GrArchiveDesc* desc = &grArchiveDescTable[kind];
            lbLoadArchive(0, desc->data_file, slot, grArchiveDescTable[kind].data_sym, 0);
            model = &desc->model;
            lbLoadArchive(0, model->file, &(*slot)->root_model, model->sym, &(*slot)->anims, model->motion_sym, 0);
        }
        data = *slot;
        if (stGetCity(stGetCurrentStageKind()) != 0) {
            if (kind != Gr_Kind_City1) {
                __assert("grdata.c", 0xAC, "kind == Gr_Kind_City1");
            }
            grSetupCityEventData(data);
        }
        grSetup(*slot);
    }
}

void grLoadCityEventArchive(GrEventDataAllCity1** out) {
    lbLoadArchive(0, (char*)String__GrCity1Event_dat, out, "grEventDataAllCity1", 0);
}

void grPreloadStageFiles(s32 kind) {
    s32 id = stGetGroundId(kind);
    lbDvd_CreatePreloadEntry(2, grArchiveDescTable[id].data_file, 4, 4, 0, 1, 8, 0x10, 0);
    lbDvd_CreatePreloadEntry(2, grArchiveDescTable[id].model.file, 4, 4, 0, 1, 8, 0x10, 0);
    efPreloadStage(id);
    if (stGetCity(kind) != 0) {
        lbDvd_CreatePreloadEntry(2, String__GrCity1Event_dat, 4, 4, 0, 1, 8, 0x10, 0);
    }
}
