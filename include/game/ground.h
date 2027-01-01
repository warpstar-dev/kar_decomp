#ifndef _GAME_GROUND_H_
#define _GAME_GROUND_H_

/*
 * ground (0x800CE270-0x800CE538; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/grglobal.h"

/* the ground kinds (GrGlobal.kind, grLoadStage / grLoadGroundArchive's kind, the 28 rows of the ground archive table
 * grArchiveDescTable / grStageFuncsTable). The Gr_Kind_ prefix is grdata.c's own (its assert "kind == Gr_Kind_City1"
 * for kind 9); the words are the debug ground names in DbCommon.dat (root "dbLoadCommonData" R17, dbPositionGetFileName
 * builds "position/gr" + name from them), and match the archive rows Gr<Name>.dat one by one; Gr_Kind_Dummy (0x16) is
 * the row with no archive. */
typedef enum GrKind {
    Gr_Kind_Plants1 = 0x00, /* 0x00 */
    Gr_Kind_Heat2,
    Gr_Kind_Desert1,
    Gr_Kind_Check2,
    Gr_Kind_Valley2, /* 0x04 */
    Gr_Kind_Machine2,
    Gr_Kind_Space2,
    Gr_Kind_Sky2,
    Gr_Kind_Ice1, /* 0x08 */
    Gr_Kind_City1,
    Gr_Kind_Zeroyon1,
    Gr_Kind_Zeroyon3,
    Gr_Kind_Zeroyon4, /* 0x0C */
    Gr_Kind_Zeroyon5,
    Gr_Kind_Pasture1,
    Gr_Kind_Colosseum1,
    Gr_Kind_Colosseum3, /* 0x10 */
    Gr_Kind_Colosseum5,
    Gr_Kind_Jump1,
    Gr_Kind_Jump2,
    Gr_Kind_Jump3, /* 0x14 */
    Gr_Kind_Dedede1,
    Gr_Kind_Dummy,
    Gr_Kind_Test,
    Gr_Kind_Test6, /* 0x18 */
    Gr_Kind_Test7,
    Gr_Kind_Simple,
    Gr_Kind_Simple2 /* 0x1B */
} GrKind;

void grLoadStage(s32 kind);

void grInit(void);
void grFreeStage(void* gp);

struct HSD_GObj;
void grThink(struct HSD_GObj* gobj);
void fn_800CE6D4(struct HSD_GObj* gobj); /* the stage GObj's empty second proc */

/* grLoadStage's local prototypes */
void fn_grMarkDispBBoxDirty(struct HSD_GObj* gobj);
void grLoadGroundArchive(s32 kind);

extern struct HSD_ObjAllocData ground_global_objalloc_data;

/* the stage's yaku data lists (GrData.yaku): count and entry of each, named by the asserts' count accessors */
static inline s32 grGetYakuDataNum(GrGlobal* gp) { return gp->data->yaku->yaku_data_num; }

static inline void* grGetYakuData(GrGlobal* gp, s32 data_kind)
{
    s32 ok = 0;
    if (0 <= data_kind && data_kind < grGetYakuDataNum(gp)) {
        ok = 1;
    }
    if (!ok) {
        __assert("ground.h", 0x827, "0 <= data_kind && data_kind < grGetYakuDataNum(gp)");
    }
    return gp->data->yaku->yaku_data[data_kind];
}

static inline s32 grGetYakuStaticDataNum(GrGlobal* gp) { return gp->data->yaku->yaku_static_data_num; }

static inline void* grGetYakuStaticData(GrGlobal* gp, s32 data_kind)
{
    s32 ok = 0;
    if (0 <= data_kind && data_kind < grGetYakuStaticDataNum(gp)) {
        ok = 1;
    }
    if (!ok) {
        __assert("ground.h", 0x846, "0 <= data_kind && data_kind < grGetYakuStaticDataNum(gp)");
    }
    return gp->data->yaku->yaku_static_data[data_kind];
}

static inline s32 grGetYakuCommonDataNum(GrGlobal* gp) { return gp->data->yaku->yaku_common_data_num; }

static inline GrYakuCommonData* grGetYakuCommonData(GrGlobal* gp, s32 num)
{
    s32 ok = 0;
    if (0 <= num && num < grGetYakuCommonDataNum(gp)) {
        ok = 1;
    }
    if (!ok) {
        __assert("ground.h", 0x865, "0 <= num && num < grGetYakuCommonDataNum(gp)");
    }
    return &gp->data->yaku->yaku_common_data[num];
}

/* the yaku in the stage; dbmapdispbbox.c asserts "0 <= id && id < grGetYakuNum(gp)" ahead of the lookup below */
static inline s32 grGetYakuNum(GrGlobal* gp) { return gp->yaku_num; }

/* ground.h:0x96C: the yaku GObj number idx (their p_link is 8) */
static inline HSD_GObj* grGetYakuGObj(s32 idx)
{
    HSD_GObj* gobj;
    s32 i = 0;
    for (gobj = HSD_GObjPLinkHead[8]; gobj != NULL; gobj = gobj->next) {
        if (idx == i) {
            return gobj;
        }
        i++;
    }
    __assert("ground.h", 0x96C, "0");
    return NULL;
}

#endif
