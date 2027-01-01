#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/legendarymachine.h"
#include "game/gmglobal.h"
#include "game/lbdvd.h"
#include "game/lbarchive.h"
#include "game/lbanim.h"
#include "game/lbairride.h"

void fn_LegendaryMachine_Init(void) {
    LegendaryMachine_InitAssemblyAlloc();
}

void LegendaryMachine_StartAssembly(LegendaryMachineAssemblyArg* arg) {
    if (gmIsLegendaryHitstopActive()) {
        LegendaryMachine_CancelPieceHitstop();
    }
    LegendaryMachine_CreateAssembly(arg);
}

void fn_LegendaryPiece_Init(void) {
    LegendaryPiece_InitHitstopAlloc();
}

/* vcOnKO's hitstop request passed on unchanged */
void fn_LegendaryPiece_StartHitstop(LegendaryPieceHitstopArg* arg) {
    LegendaryPiece_CreateHitstop(arg);
}

/* kill a running piece-pickup hitstop */
void LegendaryMachine_CancelPieceHitstop(void) { LegendaryPiece_DestroyHitstop(gmGetLegendaryHitstopGObj()->user_data); }

/* the legendary assembly archives (VsDragoon.dat / VsHydra.dat) and their vsData publics (karchipelago docs) */
struct HSD_Archive* LegendaryMachine_DragoonArchive;
struct HSD_Archive* LegendaryMachine_HydraArchive;
LegendaryMachineVsData* LegendaryMachine_DragoonData;
LegendaryMachineVsData* LegendaryMachine_HydraData;
char* LegendaryMachine_ArchiveNames[2] = {"VsDragoon.dat", "VsHydra.dat"};

void LegendaryMachine_PreloadAssemblyArchives(s32 a)
{
    s32 i;
    if (a == 9) {
        for (i = 0; i < 2; i++) {
            lbDvd_CreatePreloadEntry(5, LegendaryMachine_ArchiveNames[i], 6, 6, 0, 1, 5, 0x20, 0);
        }
    }
}

LegendaryMachineVsData* LegendaryMachine_LoadAssemblyArchive(s32 machine)
{
    if (machine == 0) {
        lbLoadArchive(&LegendaryMachine_DragoonArchive, "VsDragoon.dat", &LegendaryMachine_DragoonData, "vsDataDragoon", 0);
        return LegendaryMachine_DragoonData;
    }
    lbLoadArchive(&LegendaryMachine_HydraArchive, "VsHydra.dat", &LegendaryMachine_HydraData, "vsDataHydra", 0);
    return LegendaryMachine_HydraData;
}

void LegendaryMachine_FreeAssemblyArchive(s32 machine)
{
    if (machine == 0) {
        lbArchive_Free(0, LegendaryMachine_DragoonArchive);
        LegendaryMachine_DragoonArchive = 0;
    } else {
        lbArchive_Free(0, LegendaryMachine_HydraArchive);
        LegendaryMachine_HydraArchive = 0;
    }
}

void LegendaryMachine_RenderAssemblyModel(HSD_GObj* gobj, u32 pass) { if (pass != 3) HSD_GObj_JObjCallback(gobj, pass); }

f32 LegendaryMachine_GetAssemblyEndFrame(LegendaryMachineAssemblyState* s, LegendaryMachineModelDesc* desc) { return lbAnim_GetFrames(desc->tree); }

void LegendaryMachine_AdvanceAssemblyAnims(LegendaryMachineAssemblyState* s)
{
    HSD_JObjAnimAll(s->parts_model->hsd_obj);
    HSD_JObjAnimAll(s->glow_model->hsd_obj);
    s->frame = s->frame + s->rate;
}

void LegendaryMachine_BindAssemblyAnims(LegendaryMachineAssemblyState* s, HSD_JObj* jobj, LegendaryMachineModelDesc* desc)
{
    lbCopyJointSRTAll(HSD_JObjGetChild(jobj), desc->joint);
    lbAnim_AddFigaTree(jobj, desc->tree);
    HSD_JObjAddAnimAll(jobj, NULL, desc->matanim, NULL);
    HSD_JObjReqAnimAllByFlags(jobj, 0x15, 0.0f);
    JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 1.0f);
}
