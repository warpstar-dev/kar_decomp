#ifndef _GAME_GRAIRGLIDER_H_
#define _GAME_GRAIRGLIDER_H_

/*
 * grairglider (0x800EEE70-0x800EEF04; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct GrGlobal;
struct Vec3;
void fn_grAirGlider_CreateMarker(struct GrGlobal* g, struct Vec3* pos);

void grDestroyFade(struct GrGlobal* g);

void fn_grAreaLight_Free(void);

/* grfog.c's fade step blends the fog entry's area-light setting through GrGlobal.area_light (fn_lbarealight_LerpGlobal). */
struct LbAreaLightGlobalDesc;
void grAreaLight_LerpGlobal(struct GrGlobal* gp, struct LbAreaLightGlobalDesc* a, struct LbAreaLightGlobalDesc* b, f32 t);

struct GrGlobal;
struct Vec3;
void grInitFade(struct GrGlobal* g);

struct GrGlobal;
struct Vec3;
struct GXColor;
void grStartFade(struct GrGlobal* g, struct GXColor* to, s32 frames);
void grAreaLight_Init(struct GrGlobal* obj);

/* the area-light root callback grAreaLight_Init installs (lbarealight_SetCallback) */
struct LbAreaLightUser;
void grAreaLight_UserCallback(struct LbAreaLightUser* self);

/* the light-zone kind's callbacks in grzone.c's grZoneKindFuncTable (build / update) */
struct GrColl;
void grAreaLight_CreateZone(struct GrColl* obj, s32 i);
void grAreaLight_UpdateZone(struct GrColl* obj, s32 i);

/* blends light zone i's area light between two descriptions (lbarealight_LerpZone); gryakulighttunnel.c passes &GrGlobal.coll */
struct LbAreaLightDesc;
void grAreaLight_LerpZone(struct GrColl* coll, s32 i, struct LbAreaLightDesc* a, struct LbAreaLightDesc* b, f32 t);

#endif
