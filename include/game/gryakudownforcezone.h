#ifndef _GAME_GRYAKUDOWNFORCEZONE_H_
#define _GAME_GRYAKUDOWNFORCEZONE_H_

/*
 * gryakudownforcezone (0x800F9F30-0x800FA1A4; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_GObj;
void grYakuDownForceZone_Enter(struct HSD_GObj* gobj);
f32 fn_gryakudownforcezone_QueryForceVector(s32 idx, Vec3* pos, s32* out);
struct MpColl;
void gryakudownforcezone_CheckContactFgm(struct MpColl* report, s32 idx);

void grYakuCatchZone_Enter(struct HSD_GObj* gobj);

struct GroundYaku;
struct HSD_GObj;
struct MpColl;
void grYakuDownForceZone_Create(struct HSD_GObj* ground, s32 data_kind);
void grYakuDownForceZone_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);
void grYakuDownForceZone_InitContactFgm(struct GroundYaku* u);
void grYakuDownForceZone_Free(struct HSD_GObj* gobj);
void gryakudownforcezone_PlayContactFgmAtReport(struct GroundYaku* u, struct MpColl* arg);

#endif
