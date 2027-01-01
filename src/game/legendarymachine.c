#include "types.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/gmglobal.h"
#include "game/legendarymachine.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbaudio.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/grlib.h"
#include "game/effect.h"
#include "game/plclearchecker.h"
#include "game/cpdata.h"
#include "game/cmlib.h"

HSD_ObjAllocData LegendaryMachine_AssemblyStateAllocData; 

void LegendaryMachine_InitAssemblyAlloc(void) {
    if (gmIsInCity()) {
        HSD_ObjAllocInit(&LegendaryMachine_AssemblyStateAllocData, 0x54, 4);
    }
}

void LegendaryMachine_FreeAssemblyState(void* s)
{
    HSD_ObjFree(&LegendaryMachine_AssemblyStateAllocData, s);
}

void LegendaryMachine_CreateAssembly(LegendaryMachineAssemblyArg* arg)
{
    HSD_GObj* g;
    LegendaryMachineAssemblyState* d;
    g = (void*)GObj_Create(0x21, 0x1F, 0);
    GObj_InitUserData(g, 0x21, LegendaryMachine_FreeAssemblyState, HSD_ObjAlloc(&LegendaryMachine_AssemblyStateAllocData));
    d = g->user_data;
    d->gobj = g;
    d->player = arg->player;
    d->machine = arg->machine;
    d->vsData = LegendaryMachine_LoadAssemblyArchive(arg->machine);
    d->pos = arg->pos;
    d->forward = arg->forward;
    d->up = arg->up;
    d->timer = 0x1C;
    d->state = 1;
    gmStepFreezeAndHideUi(0);
    lbaudio_PauseBGM();
    HSD_GObj_SetupProc(g, LegendaryMachine_AssemblyThink, 1);
    gmSetLegendaryAssemblyGObj(g);
}

static void placeModel(LegendaryMachineAssemblyState* s, HSD_GObj* model)
{
    JObj_SetOrientationMtx(model->hsd_obj, &s->forward, &s->up, &s->pos, 1.0f);
}

static inline HSD_GObj* makeModel(LegendaryMachineAssemblyState* s, LegendaryMachineModelDesc* desc)
{
    HSD_GObj* g = GObj_Create(0x21, 0x20, 0);
    HSD_JObj* j;

    if (g != NULL) {
        GObj_SetupGXLink(g, LegendaryMachine_RenderAssemblyModel, 0x1A, 1);
        j = HSD_JObjLoadJoint(desc->joint);
        GObj_AddObject(g, HSD_GObj_JObjKind, j);
        LegendaryMachine_BindAssemblyAnims(s, j, desc);
    }
    return g;
}

/* the per-site wrappers make makeModel's temps second-level (created after tail3's k @temp), so k colours first (r30). */
static inline HSD_GObj* mmA(LegendaryMachineAssemblyState* s) { return makeModel(s, s->vsData->parts); }

static inline HSD_GObj* mmB(LegendaryMachineAssemblyState* s) { return makeModel(s, s->vsData->glow); }

static inline void tail3(LegendaryMachineAssemblyState* s, s32 k)
{
            gmStepFreezeAndHideUi(2);
            efFreeAssemblyDisp();
            lbaudio_ResumeGroupSFX();
            lbaudio_ResumeBGM();
            lbaudio_PlayLegendaryMachineBGM();
            if (s->machine == 0) {
                grSetDragoonFog();
            } else {
                grSetHydraFog();
            }
            cpCheerLegendaryMachine(s->player, 4);
            HSD_GObjFree(s->gobj);
            LegendaryMachine_FreeAssemblyArchive(k);
            s->state = 2;
}

void LegendaryMachine_AssemblyThink(HSD_GObj* gobj)
{
    LegendaryMachineAssemblyState* s = gobj->user_data;
    s32 k;

    switch (s->state) {
    case 4:
        break;
    case 1:
        if (s->timer <= 0) {
            s->parts_model = mmA(s);
            s->glow_model = mmB(s);
            s->frame = -1.0f;
            s->rate = 1.0f;
            s->end_frame = LegendaryMachine_GetAssemblyEndFrame(s, s->vsData->glow);
            LegendaryMachine_AdvanceAssemblyAnims(s);
            placeModel(s, s->parts_model);
            placeModel(s, s->glow_model);
            gmStepFreezeAndHideUi(1);
            s->camera = camCreateAnimCamera(s->player, s->glow_model->hsd_obj, *s->vsData->camera, 0x10, 0x10);
            efCreateAssemblyDisp();
            plEnterLegendaryAssembly(s->player, s->machine);
            lbaudio_PauseGroupSFX();
            if (s->machine == 0) {
                lbaudio_PlaySFXFullVolume(SFX_city_visual_drg);
            } else if (s->machine == 1) {
                lbaudio_PlaySFXFullVolume(SFX_city_visual_hyd);
            }
            s->state = 2;
        } else {
            s->timer--;
        }
        break;
    case 2:
        LegendaryMachine_AdvanceAssemblyAnims(s);
        if ((f32)(s32)s->frame >= s->end_frame) {
            s->timer = 3;
            fn_camDestroyAnimCamera(s->camera);
            plExitLegendaryAssembly(s->player);
            HSD_GObjFree(s->parts_model);
            HSD_GObjFree(s->glow_model);
            gmSetLegendaryAssemblyGObj(0);
            s->state = 3;
        }
        break;
    case 3:
        if (s->timer <= 0) {
            tail3(s, s->machine);
        } else {
            s->timer--;
        }
        break;
    }
}
