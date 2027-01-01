#ifndef _GAME_GRFOG_H_
#define _GAME_GRFOG_H_

/*
 * grfog (0x800DBF84-0x800DC7E4; the DOL file string "grfog.c"): the stage fog.  grfog_Create creates GrGlobal.fog (a GObj
 * whose hsd_obj is the HSD_Fog loaded from GrData.fog->desc and whose user_data is a GrFogWork from the pool grfog_work_objalloc_data);
 * grfog_StartFade / grfog_StartDefaultFade start a fade to GrData.fog->entry[idx] and grfog_Update steps it (colour, start / end, the
 * area-light blend) every frame.
 */

#include "types.h"
#include "dolphin/gxcolor.h"
#include "game/lbarealight.h"

struct GrGlobal;
struct HSD_FogDesc;

/* One fog setting (GrData.fog->entry[idx], 0x48). */
typedef struct GrFogEntry {
    /* 0x00 */ s32 frames;     /* the fade length; also the screen fade's (grStartFade) */
    /* 0x04 */ GXColor color;  /* -> HSD_Fog.color */
    /* 0x08 */ f32 start;      /* -> HSD_Fog.start */
    /* 0x0C */ f32 end;        /* -> HSD_Fog.end */
    /* 0x10 */ GXColor fade;   /* the screen fade colour handed to grStartFade */
    /* 0x14 */ GXColor sky_color;       /* hoshi stage.h GrFogDesc.sky_color; blended into GrFogWork.sky_color */
    /* 0x18 */ LbAreaLightGlobalDesc light; /* the area-light setting blended in (grAreaLight_LerpGlobal) */
    /* 0x44 */ u8 area_light_on;         /* lbarealight_SetTypeEnabled(3, area_light_on) when the fade starts */
} GrFogEntry;

/* GrData.fog->entry: the fog settings and their count (hoshi stage.h: colors {desc_arr, num}; grlib's fog getter returns num) */
typedef struct GrFogEntryTbl {
    /* 0x00 */ GrFogEntry* data; /* [num] */
    /* 0x04 */ s32 num;
} GrFogEntryTbl;

/* GrData.fog (0x34) */
typedef struct GrFogData {
    /* 0x00 */ struct HSD_FogDesc** desc; /* grfog_Create loads *desc */
    /* 0x04 */ GrFogEntryTbl* entry;      /* entry->data[idx] */
} GrFogData;

/* GrGlobal.fog's user_data: the running fade. */
typedef struct GrFogWork {
    /* 0x00 */ GrFogEntry* ent;   /* the target (NULL: no fade) */
    /* 0x04 */ s32 frame;         /* frames done (grfog_Update: frame / ent->frames) */
    /* 0x08 */ GXColor color;     /* the start values */
    /* 0x0C */ f32 start;
    /* 0x10 */ f32 end;
    /* 0x14 */ GXColor sky_color_from;  /* the sky colour the fade starts from */
    /* 0x18 */ GXColor sky_color;       /* the current one: sky_color_from blended to ent->sky_color */
    /* 0x1C */ s32 idx;           /* the stage's default entry (grfog_SetDefaultIdx: 0 at init, per stage kind in grcity1,
                                   * 13 / 14 after a legendary machine); grfog_StartDefaultFade fades back to it */
    /* 0x20 */ LbAreaLightGlobalDesc light; /* the start values: copied whole when a fade starts */
} GrFogWork;

struct HSD_GObj;
void grfog_GX(struct HSD_GObj* gobj);
void grfog_Create(struct GrGlobal* gp);
void grfog_FreeWork(void* obj);
void grFreeFog(struct GrGlobal* gp);
void grfog_Init(struct GrGlobal* gp);
void grApplyFogEntry(struct GrGlobal* gp);
void grfog_StartFade(struct GrGlobal* gp, s32 idx);
void grfog_StartDefaultFade(struct GrGlobal* gp);
void grfog_SetDefaultIdx(struct GrGlobal* gp, s32 idx);
void grfog_Update(struct GrGlobal* gp);
void grfog_GetSkyColor(struct GrGlobal* gp, GXColor* out);

struct HSD_JObj;
struct GrDataCEnt;
struct HSD_JObj* grLoadModelJObj(struct HSD_GObj* gobj, struct GrDataCEnt* desc, f32 s);
void grCreateStageModel(struct HSD_GObj* gobj);

extern struct HSD_ObjAllocData grfog_work_objalloc_data;

#endif
