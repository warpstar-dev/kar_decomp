#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/fog.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/grfog.h"
#include "game/cmglobal.h"
#include "game/grlib.h"
#include "game/grglobal.h"

void grfog_GX(HSD_GObj* gobj) {
    fog_SetCurrent(gobj->hsd_obj);
}

static inline f32 getStart(HSD_Fog* fog) {
    return fog ? fog->start : (-1.0f);
}
static inline void setStart(HSD_Fog* fog, f32 start) {
    if (fog) {
        fog->start = start;
    }
}
static inline f32 getEnd(HSD_Fog* fog) {
    return fog ? fog->end : (-1.0f);
}
static inline void setEnd(HSD_Fog* fog, f32 end) {
    if (fog) {
        fog->end = end;
    }
}

void grfog_Create(GrGlobal* gp) {
    GrFogData* desc = gp->data->fog;
    struct HSD_FogDesc** fogdesc;
    HSD_Fog* fog;
    f32 scale;
    GXColor color;
    if (desc == NULL) {
        gp->fog = NULL;
        return;
    }
    fogdesc = desc->desc;
    gp->fog = GObj_Create(0x1E, 1, 0);
    GObj_InitUserData(gp->fog, 0x1E, grfog_FreeWork, HSD_ObjAlloc(&grfog_work_objalloc_data));
    fog = HSD_FogLoadDesc(*fogdesc);
    GObj_AddObject(gp->fog, HSD_GObj_FogKind, fog);
    GObj_SetupGXLink(gp->fog, (GObj_RenderFunc)grfog_GX, 0, 1);
    scale = grGetStageScale();
    if (HSD_FogGetAdj(fog) != NULL) {
        __assert("grfog.c", 0x1B, "!HSD_FogGetAdj(fog)");
    }
    setStart(fog, scale * getStart(fog));
    setEnd(fog, scale * getEnd(fog));
    color = HSD_FogGetColor(fog);
    cmGlobal.color = color;
    grfog_Init(gp);
}

void grfog_FreeWork(void* obj) {
    HSD_ObjFree(&grfog_work_objalloc_data, obj);
}

void grFreeFog(GrGlobal* gp) {
    HSD_GObjFree(gp->fog);
    gp->fog = NULL;
}

void grfog_Init(struct GrGlobal* gp) {
    grfog_SetDefaultIdx(gp, 0);
    grApplyFogEntry(gp);
}
