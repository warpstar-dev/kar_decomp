#ifndef _GAME_GRYAKUWHISPYWOODS_H_
#define _GAME_GRYAKUWHISPYWOODS_H_

/*
 * gryakuwhispywoods (0x8010DB9C-0x8010DC98; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
void grYakuWhispyWoods_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);

struct HSD_GObj;
struct Vec3;
s32 Lighthouse_FindNearestLightPos(struct Vec3* pos, struct Vec3* out);
void grYakuWhispyWoods_Create(struct HSD_GObj* ground, s32 data_kind);
void grYakuWhispyWoodsIdle_Enter(struct HSD_GObj* gobj);
void grYakuWhispyWoodsIdle_Anim(struct HSD_GObj* gobj);
void grYakuWhispyWoodsWaitEx_Anim(struct HSD_GObj* gobj);
void grYakuWhispyWoodsDamage_Anim(struct HSD_GObj* gobj);
struct MpColl;
struct GrColl;
s32 grYakuWhispyWoods_CollFunc(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, struct Vec3* pos); /* GroundYakuFuncs.coll_func */

struct HSD_GObj;
struct Vec3;
struct EvState;
void CityLighthouse_Begin(struct HSD_GObj* gobj, struct EvState* event); /* the lighthouse event (grEventLighthouse_Start) */
void Lighthouse_RequestEnd(struct HSD_GObj* gobj);
s32 Lighthouse_GetHealAtPos(struct Vec3* pos, f32* out, f32 val);
struct HSD_GObj;
struct Vec3;
void Lighthouse_Init(struct HSD_GObj *gobj, void* ground);
void LighthouseIdle_Enter(struct HSD_GObj* gobj);
void LighthouseReady_Anim(struct HSD_GObj* gobj);
void LighthouseStart_Anim(struct HSD_GObj* gobj);
void LighthouseActive_Anim(struct HSD_GObj* gobj);
void LighthouseStop_Anim(struct HSD_GObj* gobj);
s32 grIsPointInSegmentCone(struct Vec3* pos, struct Vec3* a, struct Vec3* b, f32 scale, f32 offset);

#endif
