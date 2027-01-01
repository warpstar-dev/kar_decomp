#ifndef _GAME_GREVENTROCK_H_
#define _GAME_GREVENTROCK_H_

/*
 * greventrock (0x8011120C-0x80111574; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

/* GrEventRock_PosNum from greventrock.c's assert ("eventPosNum == GrEventRock_PosNum"; the count is 10). The rock event
 * is the pillar kind (3): grEventRock_Start is the only caller of the eventpos chooser. */
enum { GrEventRock_PosNum = 10 };
typedef struct GrEventRockParam {
    /* 0x00 */ s32 data_kind;           /* the yaku's data_kind (the index of its data entry; HAL's name) */
    /* 0x04 */ u32 fall_frames;   /* frames before the end at which the prefall starts; the fall itself comes at 0 (grEventRock_Active) */
    /* 0x08 */ f32 clearance;   /* the players' clearance (greventrock_IsPositionClearOfActivePlayers) */
    /* 0x0C */ f32 break_radius;
} GrEventRockParam;
struct HSD_GObj;

struct EvState;
s32 greventrock_ChooseEventpos(struct EvState* ev, Vec3* a, Vec3* b, Vec3* c);

s32 greventrock_IsPositionClearOfActivePlayers(Vec3* pos, f32 dist);

#endif
