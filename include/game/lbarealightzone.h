#ifndef _GAME_LBAREALIGHTZONE_H_
#define _GAME_LBAREALIGHTZONE_H_

/*
 * lbarealightzone (0x8007AC30-0x8007ACC8; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct LbAreaLightDesc;
struct LbAreaLight;
struct LbAreaLight* lbarealight_CreateZone(struct LbAreaLightDesc* zone_desc);

struct LbAreaLight;
struct Vec3;
void lbarealight_SetZonePos(struct LbAreaLight* p, struct Vec3* v);

struct LbAreaLight;
struct LbAreaLightDesc;
struct Vec3;
void lbarealight_GetLinePos(struct LbAreaLight* it, struct Vec3* a, struct Vec3* b);
void lbarealight_SetLinePos(struct LbAreaLight* it, struct Vec3* a, struct Vec3* b);
f32 lbarealight_GetLineRadius(struct LbAreaLight* it);
void lbarealight_SetLineRadius(struct LbAreaLight* it, f32 radius);
void lbarealight_LerpZone(struct LbAreaLightDesc* a, struct LbAreaLightDesc* desc, struct LbAreaLight* c, f32 t);

#endif
