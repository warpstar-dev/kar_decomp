#ifndef GAME_LBANIM_H
#define GAME_LBANIM_H

/* the figatree joint animation (lbanim.c = Melee lb/lbanim.c; refs/melee lb/lbanim.h's FigaTree / FigaTrack).
 * lbAnim_AddTracks is lbAnim_8001E6D8 (one joint's AObj from `frames` tracks: AObj flags from flags, end frame from frames,
 * JOBJ_CLASSICAL_SCALE from type bit 0), lbAnim_GetFrames lbAnim_8001E8F8 (the frame count, 0 for NULL); lbAnim_AddFigaTree walks
 * a whole joint tree, nodes[i] tracks per joint up to -1.  Its users: the machine animations (VcAnimDesc / VcKindAnim),
 * the rider motions (RdMotionDesc.figatree) and the joint-tree animation tables (LegendaryMachine_BindAssemblyAnims). */

#include "types.h"
#include "sysdolphin/baselib/jobj.h"

typedef struct FigaTrack {
    u16 length;                         /* 0x0 */
    s16 startframe;                     /* 0x2 */
    u8 obj_type;                        /* 0x4 */
    u8 frac_value;                      /* 0x5 */
    u8 frac_slope;                      /* 0x6 */
    u8 dummy0;                          /* 0x7 */
    u8* ad_head;                        /* 0x8 */
} FigaTrack; /* size 0xC */

typedef struct FigaTree {
    u32 type;                           /* 0x00: bit 0: JOBJ_CLASSICAL_SCALE */
    u32 flags;                          /* 0x04: the AObj flags */
    f32 frames;                         /* 0x08: the AObj end frame */
    s8* nodes;                          /* 0x0C: tracks per joint, up to -1 */
    FigaTrack* tracks;                  /* 0x10: as many as the sum of nodes */
} FigaTree;

struct HSD_JObj;
/* gryakuanim.c asserts "lbJObjGetAObj(jobj)"; that it stands in this header is a guess from its prefix */
static inline HSD_AObj* lbJObjGetAObj(HSD_JObj* jobj) { return jobj->aobj; }

void lbAnim_AddTracks(struct HSD_JObj* jobj, FigaTree* tree, FigaTrack* track, s8 count);
void lbAnim_AddFigaTree(struct HSD_JObj* jobj, FigaTree* tree);
f32 lbAnim_GetFrames(FigaTree* tree);

#endif
