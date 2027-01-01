#include "types.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/grboxgenerator.h"
#include "game/grglobal.h"
#include "game/grcommon.h"
#include "game/itwork.h"
#include "game/itdata.h"
#include "game/gmglobal.h"
#include "game/grlib.h"
#include "msl/runtime.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "game/greventgenerator.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/gmmain.h"

extern HSD_ObjAllocData grBoxGeneInfo_alloc_data;
extern HSD_ObjAllocData grBoxGeneObj_alloc_data;
extern HSD_ObjAllocData legendaryPieceData_alloc_data;

#define G grBoxGeneInfo

extern __declspec(section ".sdata") s32 var_grBoxGeneSeqKinds[3];

static inline GrBoxGeneLevel* getCurLevel(f32 f)
{
    GrBoxGeneLevelTable* t = G->levels;
    s32 i;
    if (G->filling) {
        return t->levels;
    }
    if (G->flags & 1) {
        return &G->level;
    }
    for (i = 0; t->num != 0; i++) {
        if (f < t->levels[i].time) {
            return &t->levels[i];
        }
    }
    OSReport("*** Error(ItemGene) : Not Found Timing Table!\n");
    __assert("grboxgenerator.c", 0x99, "0");
    return NULL;
}

static inline s32 iabs(s32 x)
{
    s32 r = x;
    if (x < 0) {
        r = -x;
    }
    return r;
}

static inline void setSpawnTimer(GrBoxGeneLevel* e)
{
    s32 r = HSD_Randi(iabs(e->max - e->min));
    s32 v = r + e->min;
    if (v < 4) {
        v = 4;
    }
    G->timer = v;
}

static inline s32 pickSeqKind(void)
{
    s32 idx;
    GrBoxGeneSpecialTable* s = G->specials;
    if (s != NULL) {
        GrBoxGeneRates* base = s->rates;
        s8* p;
        if (G->flags & 4) {
            p = base->seq[1];
        } else if (itIsEventActive(4) != 0) {
            p = base->seq[2];
        } else {
            p = base->seq[0];
        }
        idx = p[G->seq_pos];
        G->seq_pos += 1;
        {
        s32 n = G->seq_pos;
        if (p[n] == -1 || n >= 8) {
            G->seq_pos = 0;
        }
        }
    } else if (G->tableA != NULL) {
        idx = 0;
    } else if (G->tableB != NULL) {
        idx = 0;
    }
    return var_grBoxGeneSeqKinds[idx];
}

s32 CityItemSpawn_UpdateAndCheckToSpawn(void)
{
    f32 f;
    s32 r;
    GrBoxGeneLevel* e;

    if (G->time_left != 0) {
        City_GetMinSecMs(&G->minutes, &G->seconds, &G->centiseconds);
        G->time_left = (s32)(0.6f * (f32)G->centiseconds) + (G->seconds + G->minutes * 60) * 60;
        if (G->time_left <= 0) {
            G->time_left = 0;
            G->progress = 1.0f;
        } else {
            G->progress = 1.0f - (f32)G->time_left / (f32)G->time_total;
        }
    }
    f = G->progress;
    r = CityItemSpawn_CheckToSpawnLegendaryPiece(f);
    if (r != 3) {
        setSpawnTimer(getCurLevel(f));
    } else if (--G->timer <= 0) {
        e = getCurLevel(f);
        setSpawnTimer(e);
        if (G->filling) {
            if (G->spawn_count < e->count) {
                r = pickSeqKind();
            } else {
                r = 3;
                G->filling = 0;
            }
        } else if (G->total_num < e->count) {
            r = pickSeqKind();
        } else {
            r = 3;
        }
    } else {
        r = 3;
    }
    return r;
}

#define INFO grBoxGeneInfo

/* the item-kind row pickSeqKind returns (.sdata 0x805D617C, behind the "0" of the first assert): a 12-byte array that
 * the target keeps in .sdata, so it is placed there by hand, after the function whose inlined assert pools "0" */
__declspec(section ".sdata") s32 var_grBoxGeneSeqKinds[3] = { 0, 1, 0 };

static inline void filterBoxPos(u8* p, GrBoxGenePos* e, s32 mode, s32* tp) {
    if (*p == 0) {
        switch (mode) {
        case 0:
            if (!e->var_item) {
                *p = 1;
            }
            break;
        case 1:
            if (!e->var_box) {
                *p = 1;
            }
            if ((INFO->flags & 4) && !e->var_item) {
                *p = 1;
            }
            break;
        case 2:
            if (!e->var_legendary) {
                *p = 1;
            }
            break;
        }
        if (*p == 0) {
            *tp += e->weight;
        }
    }
}

static void CityItemSpawn_DetermineBoxPos(s32 mode, s32* kind, s32* pos_index, s32* val)
{
    u8 used[256];
    GrBoxGeneLevelTable* tbl;
    GrBoxGenePos* e;
    u8* p;
    int i;
    s32 n;
    s32 total;
    s32 r;
    s32 sum;

    tbl = INFO->levels;
    for (i = 0; i < 256; i++) {
        used[i] = 0;
    }
    for (i = 0; i < 8; i++) {
        if (INFO->slots[i].type != 2) {
            n = INFO->slots[i].idx;
            if (INFO->slots[i].type == 1) {
                n += INFO->position_max;
            }
            used[n] = 1;
        }
    }
    for (i = 0; i < 256; i++) {
        if (INFO->position_exist[i]) {
            used[i] = 1;
        }
    }
    total = 0;
    p = used;
    for (i = 0; i < INFO->position_max; p++, i++) {
        filterBoxPos(p, &tbl->position[i], mode, &total);
    }
    for (i = 0; i < INFO->area_max; p++, i++) {
        filterBoxPos(p, &tbl->area[i], mode, &total);
    }
    if (total != 0) {
        r = HSD_Randi(total);
        sum = 0;
        p = used;
        for (i = 0; i < INFO->position_max; i++) {
            if (*p++ == 0) {
                sum += tbl->position[i].weight;
            }
            if (sum > r) {
                break;
            }
        }
        if (i < INFO->position_max) {
            *kind = 0;
            *pos_index = tbl->position[i].id;
            if (*pos_index >= INFO->position_max) {
                __assert("grboxgenerator.c", 0x185, "*pos_index < grBoxGeneInfo->position_max");
            }
            *val = tbl->position[i].val;
            return;
        }
        for (i = 0; i < INFO->area_max; i++) {
            if (*p++ == 0) {
                sum += tbl->area[i].weight;
            }
            if (sum > r) {
                break;
            }
        }
        if (i < INFO->area_max) {
            *kind = 1;
            *pos_index = tbl->area[i].id;
            if (*pos_index >= INFO->area_max) {
                __assert("grboxgenerator.c", 0x194, "*pos_index < grBoxGeneInfo->area_max");
            }
            *val = tbl->area[i].val;
            return;
        }
        *kind = 2;
        *pos_index = -1;
        *val = -1;
        return;
    }
    *kind = 2;
    *pos_index = -1;
    *val = -1;
}

static inline s32 nextIdx_nFall(s32 x) { return x == 7 ? 0 : x + 1; }

static inline void getLoc_nFall(s32 type, s32 id, Vec3* a, Vec3* b, Vec3* c, s32* extra) {
    switch (type) {
    case 0:
        grGetItempos(id, a, b, c);
        *extra = -1;
        break;
    case 1:
        CityItemSpawn_LoadAreaSpot(id, a, b, c, extra);
        break;
    default:
        __assert("grboxgenerator.c", 0x1C6, "0");
        break;
    }
}

void CityItemSpawn_Think(HSD_GObj* gobj) {
    s32 mode;
    s32 item;
    HSD_GObj* obj;
    Vec3 v38;
    Vec3 v2C;
    Vec3 v20;
    s32 type;
    s32 kind;
    s32 id;
    s32 a;
    s32 b;
    s32 extra;

    if (!grBoxGeneInfo->active) {
        return;
    }
    mode = CityItemSpawn_UpdateAndCheckToSpawn();
    if (mode == 3) {
        return;
    }
    CityItemSpawn_DetermineBoxPos(mode, &type, &id, &kind);
    if (type == 2) {
        return;
    }
    getLoc_nFall(type, id, &v38, &v2C, &v20, &extra);
    switch (mode) {
    case 0:
        a = -1;
        b = -1;
        item = CityItemSpawn_GetRandomItemID(-1, -1, 2);
        break;
    case 1:
        item = CityItemSpawn_DetermineBoxColSize(&a, &b);
        break;
    case 2:
        item = 2;
        a = 2;
        b = 2;
        break;
    default:
        __assert("grboxgenerator.c", 0x200, "0");
        break;
    }
    obj = CityItemSpawn_CreateItem(item, a, b, &v38, &v2C, id, type, kind);
    if (obj != NULL) {
        if (mode == 2) {
            CityItemSpawn_SetLegendaryPieceBox(obj, id, extra);
        }
        CityItemSpawn_IncrementPositionExist(id, type);
        CityItemSpawn_IncrementNum(1);
        grBoxGeneInfo->slots[grBoxGeneInfo->slotIdx].type = type;
        grBoxGeneInfo->slots[grBoxGeneInfo->slotIdx].idx = id;
        grBoxGeneInfo->slotIdx = nextIdx_nFall(grBoxGeneInfo->slotIdx);
    }
}
GrBoxGeneInfo* grBoxGeneInfo;
s32 STRUCT_BYTE4_COUNT_1805DD6EC;
GrBoxGeneObj* stc_grBoxGeneObj;
s32 STRUCT_BYTE4_COUNT_1805DD6E4;
GrBoxGeneLegendData* legendaryPieceData;

HSD_ObjAllocData grBoxGeneInfo_alloc_data;
HSD_ObjAllocData grBoxGeneObj_alloc_data;
HSD_ObjAllocData legendaryPieceData_alloc_data;
HSD_ObjAllocData lbl_8055772C;
void CityItemSpawn_AllocItemFall(void) {
    HSD_ObjAllocInit(&grBoxGeneInfo_alloc_data, 0x2ac, 4);
    HSD_ObjAllocInit(&grBoxGeneObj_alloc_data, 0x275, 4);
    HSD_ObjAllocInit(&legendaryPieceData_alloc_data, 0x74, 4);
    grBoxGeneInfo = 0;
    STRUCT_BYTE4_COUNT_1805DD6EC = 0;
    stc_grBoxGeneObj = 0;
    STRUCT_BYTE4_COUNT_1805DD6E4 = 0;
    legendaryPieceData = 0;
}

void CityItemSpawn_InitItemFallChances(s32 mode) {
    GrBoxGeneObj* obj;
    GrBoxGeneSpecialTable* list = grBoxGeneInfo->specials;
    s32 i;
    s16 w;
    s16 id;
    ItAttr* d;

    memset(stc_grBoxGeneObj, 0, sizeof(GrBoxGeneObj));
    obj = stc_grBoxGeneObj;
    for (i = 0; i < list->fall_num; i++) {
        w = 0;
        id = list->falls[i].id;
        d = itGetCommonAttr(id);
        if (list->falls[i].w[mode] != 0) {
            w = list->falls[i].w[mode];
        }
        if (w != 0) {
            switch (d->box_color) {
            case 0:
                stc_grBoxGeneObj->grp[0].kind[obj->grp[0].count] = id;
                stc_grBoxGeneObj->grp[0].val[obj->grp[0].count] = w;
                obj->grp[0].count++;
                break;
            case 1:
                stc_grBoxGeneObj->grp[1].kind[obj->grp[1].count] = id;
                stc_grBoxGeneObj->grp[1].val[obj->grp[1].count] = w;
                obj->grp[1].count++;
                break;
            case 2:
                stc_grBoxGeneObj->grp[2].kind[obj->grp[2].count] = id;
                stc_grBoxGeneObj->grp[2].val[obj->grp[2].count] = w;
                obj->grp[2].count++;
                break;
            }
            if (id <= 0x14 || id >= 0x3D) {
                if (obj->sp.count < 0x28) {
                    stc_grBoxGeneObj->sp.kind[obj->sp.count] = id;
                    stc_grBoxGeneObj->sp.val[obj->sp.count] = list->falls[i].subsequent_w;
                    obj->sp.count++;
                }
            }
        }
        if (list->falls[i].var_same_item_w != 0) {
            stc_grBoxGeneObj->grp[3].kind[obj->grp[3].count] = id;
            stc_grBoxGeneObj->grp[3].val[obj->grp[3].count] = list->falls[i].var_same_item_w;
            obj->grp[3].count++;
        }
    }
}

static inline s16 getFallChance(GrBoxGeneEventFall* e, s32 mode) { return e->vals[mode]; }

void CityItemSpawn_SetEventsItemFallChances(s32 idx) {
    GrBoxGeneSpecialTable* data;
    s32 i;
    s16 id;
    s32 j;
    s32 found;

    data = grBoxGeneInfo->specials;
    for (i = 0; i < data->event_fall_num; i++) {
        ItAttr* desc;
        s16 val;
        id = data->event_falls[i].id;
        desc = itGetCommonAttr(id);
        val = getFallChance(&data->event_falls[i], idx);
        if (val == -1) {
            continue;
        }
        switch (desc->box_color) {
        case 0: {
            j = 0;
            found = 0;
            for (; j < stc_grBoxGeneObj->grp[0].count; j++) {
                if (id == stc_grBoxGeneObj->grp[0].kind[j]) {
                    found = 1;
                    break;
                }
            }
            stc_grBoxGeneObj->grp[0].val[j] = val;
            if (found == 0) {
                stc_grBoxGeneObj->grp[0].kind[j] = id;
                stc_grBoxGeneObj->grp[0].count++;
            }
            break;
        }
        case 1: {
            j = 0;
            found = 0;
            for (; j < stc_grBoxGeneObj->grp[1].count; j++) {
                if (stc_grBoxGeneObj->grp[1].kind[j] == id) {
                    found = 1;
                    break;
                }
            }
            stc_grBoxGeneObj->grp[1].val[j] = val;
            if (found == 0) {
                stc_grBoxGeneObj->grp[1].kind[j] = id;
                stc_grBoxGeneObj->grp[1].count++;
            }
            break;
        }
        case 2: {
            j = 0;
            found = 0;
            for (; j < stc_grBoxGeneObj->grp[2].count; j++) {
                if (stc_grBoxGeneObj->grp[2].kind[j] == id) {
                    found = 1;
                    break;
                }
            }
            stc_grBoxGeneObj->grp[2].val[j] = val;
            if (found == 0) {
                stc_grBoxGeneObj->grp[2].kind[j] = id;
                stc_grBoxGeneObj->grp[2].count++;
            }
            break;
        }
        }
        if (id <= 0x14 || id >= 0x3d) {
            j = 0;
            found = 0;
            for (; j < stc_grBoxGeneObj->sp.count; j++) {
                if (stc_grBoxGeneObj->sp.kind[j] == id) {
                    found = 1;
                    break;
                }
            }
            stc_grBoxGeneObj->sp.val[j] = data->event_falls[i].subsequent_w;
            if (found == 0) {
                stc_grBoxGeneObj->sp.kind[j] = id;
                stc_grBoxGeneObj->sp.count++;
            }
        }
    }
}

s32 CityItemSpawn_GetRandomItemID(s32 kind, s32 match, s32 flags) {
    GrBoxGeneGroup* groups[3];
    GrBoxGeneGroup* g;
    s32 k2;
    GrBoxGeneGroup** gp;
    s32 sel;
    s32 sum;
    s32 j2;
    s32 r;
    s32 t2;
    s32 k;
    s32 sum2;
    s32 j;
    s32 t;
    s32 result = -1;
    GrBoxGeneGroup** gp2;

    if (stc_grBoxGeneObj == NULL) {
        return -1;
    }
    switch (kind) {
    case 0:
        groups[0] = &stc_grBoxGeneObj->grp[0];
        groups[2] = NULL;
        groups[1] = NULL;
        break;
    case 1:
        groups[0] = &stc_grBoxGeneObj->grp[1];
        groups[2] = NULL;
        groups[1] = NULL;
        break;
    case 2:
        groups[0] = &stc_grBoxGeneObj->grp[2];
        groups[2] = NULL;
        groups[1] = NULL;
        break;
    default:
        groups[0] = &stc_grBoxGeneObj->grp[0];
        groups[1] = &stc_grBoxGeneObj->grp[1];
        groups[2] = &stc_grBoxGeneObj->grp[2];
        break;
    }
    if ((grBoxGeneInfo->flags & 4) && (flags & 4)) {
        if (grBoxGeneInfo->fixedId != -1) {
            return grBoxGeneInfo->fixedId;
        }
        groups[0] = &stc_grBoxGeneObj->grp[3];
        groups[2] = NULL;
        groups[1] = NULL;
    }
    gp = groups;
    sel = flags & 2;
    sum = 0;
    for (k = 0; k < 3; k++) {
        g = gp[k];
        if (g != NULL) {
            for (j = 0; j < g->count; j++) {
                t = CityItem_GetItemGroup(gp[k]->kind[j]);
                if (t == 2) {
                    if ((grBoxGeneInfo->flags & 2) && sel) {
                        t = match;
                    }
                } else if (match == -1) {
                    t = match;
                }
                if (t == match) {
                    sum += gp[k]->val[j];
                }
            }
        }
    }
    r = HSD_Randi(sum);
    sum2 = 0;
    for (k2 = 0; k2 < 3; k2++, gp++) {
        if (*gp != NULL) {
            for (j2 = 0; j2 < (*gp)->count; j2++) {
                t2 = CityItem_GetItemGroup((*gp)->kind[j2]);
                if (t2 == 2) {
                    if ((grBoxGeneInfo->flags & 2) && sel) {
                        t2 = match;
                    }
                } else if (match == -1) {
                    t2 = match;
                }
                if (t2 == match) {
                    sum2 += (*gp)->val[j2];
                }
                if (r < sum2) {
                    result = (*gp)->kind[j2];
                    break;
                }
            }
        }
        if (result != -1) {
            break;
        }
    }
    if ((grBoxGeneInfo->flags & 4) && (flags & 4) && grBoxGeneInfo->fixedId == -1) {
        grBoxGeneInfo->fixedId = result;
    }
    return result;
}

s32 CityBox_DecideSubsequentPatch(s32 id, s32 flags) {
    s32 sel;
    s32 sum;
    s32 j;
    s32 r;
    GrBoxGeneSpecialGroup* sp = &stc_grBoxGeneObj->sp;
    s32 result = -1;
    s32 i;
    s32 i2;

    s32 sum2;
    s32 chance = 0;
    for (j = 0; j < sp->count; j++) {
        if (id == sp->kind[j]) {
            chance = sp->val[j];
            break;
        }
    }
    if (chance != 0 && HSD_Randi(100) < chance) {
        result = id;
    } else {
        sel = flags & 2;
        sum = 0;
        for (i = 0; i < sp->count; i++) {
            if (id != sp->kind[i]) {
                if (CityItem_GetItemGroup(sp->kind[i]) == 2) {
                    if ((grBoxGeneInfo->flags & 2) && sel) {
                        sum += sp->val[i];
                    }
                } else {
                    sum += sp->val[i];
                }
            }
        }
        if (sum != 0) {
            r = HSD_Randi(sum);
            sum2 = 0;
            for (i2 = 0; i2 < sp->count; i2++) {
                if (id != sp->kind[i2]) {
                    if (CityItem_GetItemGroup(sp->kind[i2]) == 2) {
                        if ((grBoxGeneInfo->flags & 2) && sel) {
                            sum2 += sp->val[i2];
                        }
                    } else {
                        sum2 += sp->val[i2];
                    }
                    if (r < sum2) {
                        result = sp->kind[i2];
                        break;
                    }
                }
            }
        }
    }
    return result;
}

s32 CityItemSpawn_DetermineBoxColSize(s32* col, s32* size) {
    s32 sum;
    s32 v;
    u32 i;
    GrBoxGeneRates* rt;
    s32 r;
    GrBoxGeneSpecialTable* pr = grBoxGeneInfo->specials;
    s32 ret = -1;

    if (pr != NULL) {
        rt = pr->rates;
        sum = 0;
        for (i = 0; i < 9; i++) {
            sum += rt->rate[i];
        }
        r = HSD_Randi(sum);
        sum = 0;
        for (v = 0; v < 9; v++) {
            sum += rt->rate[v];
            if (r < sum) {
                break;
            }
        }
        *col = v / 3;
        if (*col >= Gr_Box_Col_Max) {
            __assert("grboxgenerator.c", 0x3AF, "*col < Gr_Box_Col_Max");
        }
        *size = v % 3;
        if (*size >= Gr_Box_Size_Max) {
            __assert("grboxgenerator.c", 0x3B2, "*size < Gr_Box_Size_Max");
        }
        if (*col == 0) {
            ret = 0;
        } else if (*col == 1) {
            ret = 1;
        } else if (*col == 2) {
            ret = 2;
        }
    }
    return ret;
}

s32 CityItemSpawn_GetEventItem(s32 kind) {
    s32 col = -1;
    s32 result = -1;
    GrBoxGeneSpecialTable* t;
    GrBoxGeneEvent* e;
    s32 sum;
    s32 sum2;
    s32 r;
    s32 i;

    if (grBoxGeneInfo == NULL) {
        return -1;
    }
    switch (kind) {
    case 0:
        col = 0;
        break;
    case 1:
        col = 1;
        break;
    case 2:
        col = 2;
        break;
    case 3:
        col = 3;
        break;
    case 9:
        col = 4;
        break;
    case 12:
        col = 5;
        break;
    }
    if (col != -1) {
        t = grBoxGeneInfo->specials;
        sum = 0;
        for (i = 0, e = t->events; i < t->event_num; i++, e++) {
            if (e->w[col] != 0) {
                sum += e->w[col];
            }
        }
        r = HSD_Randi(sum);
        sum2 = 0;
        for (i = 0, e = t->events; i < t->event_num; i++, e++) {
            if (e->w[col] != 0) {
                sum2 += e->w[col];
                if (r < sum2) {
                    result = e->id;
                    break;
                }
            }
        }
    }
    return result;
}

void CityItemSpawn_Init(void)
{
    GrBoxGeneLevelTable* t;
    s32 mode;
    s32 total;
    s32 r;
    s32 i;

    t = grBoxGeneInfo->levels;
    mode = CityTrial_GetCurrentStadiumsGroup();
    City_GetMinSecMs(&grBoxGeneInfo->minutes, &grBoxGeneInfo->seconds, &grBoxGeneInfo->centiseconds);
    grBoxGeneInfo->time_left = (grBoxGeneInfo->minutes * 60 + grBoxGeneInfo->seconds) * 60 + (s32)(0.6f * grBoxGeneInfo->centiseconds);
    grBoxGeneInfo->time_total = grBoxGeneInfo->time_left;
    if (grBoxGeneInfo->specials != NULL) {
        CityItemSpawn_InitItemFallChances(mode);
    } else if (grBoxGeneInfo->tableA != NULL) {
        CityItemSpawn_InitPoolsA(HSD_Randi(3));
    } else if (grBoxGeneInfo->tableB != NULL) {
        CityItemSpawn_InitPoolsB(HSD_Randi(3));
    } else {
        OSReport("**** Item Lots Data Not Found!\n");
        __assert("grboxgenerator.c", 0x421, "0");
    }
    grBoxGeneInfo->position_max = grGetItemposNum();
    if (grBoxGeneInfo->position_max > t->position_num) {
        grBoxGeneInfo->position_max = t->position_num;
    }
    if (grBoxGeneInfo->position_max > 0x80) {
        grBoxGeneInfo->position_max = 0x80;
    }
    grBoxGeneInfo->area_max = grGetItemAreaposNum();
    if (grBoxGeneInfo->area_max > t->area_num) {
        grBoxGeneInfo->area_max = t->area_num;
    }
    if (grBoxGeneInfo->area_max > 0x80) {
        grBoxGeneInfo->area_max = 0x80;
    }
    total = grBoxGeneInfo->area_max + grBoxGeneInfo->position_max;
    if (total != 0) {
        grBoxGeneInfo->first_count = getCurLevel(0.0f)->count;
        if (grBoxGeneInfo->first_count > total) {
            grBoxGeneInfo->first_count = total;
        }
    } else {
        grBoxGeneInfo->first_count = 0;
    }
    r = HSD_Randi(13);
    for (i = 0; i < 0x100; i++) {
        grBoxGeneInfo->area_spot[i] = r;
        r++;
        if (r >= 13) {
            r = 0;
        }
    }
    grBoxGeneInfo->filling = 1;
    grBoxGeneInfo->seq_pos = 0;
    grBoxGeneInfo->fixedId = -1;
    CityItemSpawn_InitLegendaryPieces();
    setSpawnTimer(getCurLevel(0.0f));
}

void CityItemSpawn_InitGrBoxGeneInfo(GrGlobal* gp) {
    GrBoxGeneData* d;
    if ((d = grGetItemData(gp)) != NULL) {
        if ((grBoxGeneInfo = HSD_ObjAlloc(&grBoxGeneInfo_alloc_data)) != NULL) {
            memset(grBoxGeneInfo, 0, 0x2AC);
            grBoxGeneInfo->levels = d->levels;
            grBoxGeneInfo->specials = d->specials;
            grBoxGeneInfo->tableA = d->tableA;
            grBoxGeneInfo->tableB = d->tableB;
            grBoxGeneInfo->x4 = d->x0;
            grBoxGeneInfo->slots[0].type = 2;
            grBoxGeneInfo->slots[0].idx = -1;
            grBoxGeneInfo->slots[1].type = 2;
            grBoxGeneInfo->slots[1].idx = -1;
            grBoxGeneInfo->slots[2].type = 2;
            grBoxGeneInfo->slots[2].idx = -1;
            grBoxGeneInfo->slots[3].type = 2;
            grBoxGeneInfo->slots[3].idx = -1;
            grBoxGeneInfo->slots[4].type = 2;
            grBoxGeneInfo->slots[4].idx = -1;
            grBoxGeneInfo->slots[5].type = 2;
            grBoxGeneInfo->slots[5].idx = -1;
            grBoxGeneInfo->slots[6].type = 2;
            grBoxGeneInfo->slots[6].idx = -1;
            grBoxGeneInfo->slots[7].type = 2;
            grBoxGeneInfo->slots[7].idx = -1;
            grBoxGeneInfo->slotIdx = 0;
        } else {
            return;
        }
        memset(stc_grBoxGeneObj = HSD_ObjAlloc(&grBoxGeneObj_alloc_data), 0, 0x275);
        memset(legendaryPieceData = HSD_ObjAlloc(&legendaryPieceData_alloc_data), 0, 0x74);
    }
}

void CityItemSpawn_Create(void)
{
    if (grBoxGeneInfo == NULL || grBoxGeneInfo->levels == NULL) {
        return;
    }
    if (grBoxGeneInfo->levels != NULL) {
        CityItemSpawn_Init();
        if (grBoxGeneInfo->position_max != 0 || grBoxGeneInfo->area_max != 0) {
            grBoxGeneInfo->gobj = (void*)GObj_Create(0xA, 4, 0);
            if (grBoxGeneInfo->gobj != NULL) {
                HSD_GObj_SetupProc(grBoxGeneInfo->gobj, CityItemSpawn_Think, 0);
            }
        }
        CityItemSpawn_Start();
    }
}

void CityItemSpawn_Start(void) {
    grBoxGeneInfo->active = 1;
}

void CityItemSpawn_IncrementNum(s32 n) {
    grBoxGeneInfo->total_num += n;
    if (DbLevel >= 3 && grBoxGeneInfo->total_num < 0) {
        __assert("grboxgenerator.c", 0x506, "grBoxGeneInfo->total_num >= 0");
    }
    if (n > 0) {
        grBoxGeneInfo->spawn_count += n;
    }
}

void CityItemSpawn_IncrementPositionExist(s32 index, s32 flag) {
    if (flag == 0) {
        if (grBoxGeneInfo->position_exist[index] >= Gr_BoxGene_NullPos_Max) {
            __assert("grboxgenerator.c", 0x525, "grBoxGeneInfo->position_exist[index] < Gr_BoxGene_NullPos_Max");
        }
        grBoxGeneInfo->position_exist[index]++;
    }
}

void CityItemSpawn_DecrementNum(HSD_GObj* gobj) {
    s32 r30 = Item_GetSpawnPointKind(gobj);
    s32 index = Item_GetSpawnPoint(gobj);
    if ((DbLevel < 3 || index != -1) && r30 == 0) {
        if (grBoxGeneInfo->position_exist[index] == 0) {
            __assert("grboxgenerator.c", 0x541, "grBoxGeneInfo->position_exist[index]");
        }
        grBoxGeneInfo->position_exist[index]--;
    }
    grBoxGeneInfo->total_num += -1;
    if (DbLevel >= 3 && grBoxGeneInfo->total_num < 0) {
        __assert("grboxgenerator.c", 0x506, "grBoxGeneInfo->total_num >= 0");
    }
}

void fn_grBoxGenerator_OnItemRelease(struct HSD_GObj* gobj) {
}

void CityItemSpawn_ClearLegendaryPiece(s32 id) {
    s32 i;
    GrBoxGeneLegendData* p = legendaryPieceData;
    if (id >= 0x37 && id <= 0x39) {
        for (i = 0; i < 3; i++) {
            if (id == p->b.obj[i]) {
                p->b.area[i] = -1;
                p->b.spot[i] = -1;
                break;
            }
        }
    }
    if (id >= 0x3A && id <= 0x3C) {
        for (i = 0; i < 3; i++) {
            if (id == p->a.obj[i]) {
                p->a.area[i] = -1;
                p->a.spot[i] = -1;
                return;
            }
        }
    }
}

void CityItemSpawn_LoadAreaSpot(s32 id, Vec3* a, Vec3* b, Vec3* c, s32* out) {
    Vec3 loc;
    Vec3 o;
    Vec3 pa = {0.0f, 0.0f, -1.0f};
    Vec3 pb = {-1.0f, 0.0f, 0.0f};
    f32 dx, dy, dz;
    f32 bx, by, bz;
    f32 s1, s2;
    f32 v1, v2;
    f32 r;
    f32 sc;
    f32 len;
    s32 found;
    s32 i;
    u8 idx;
    GrBoxGeneLegendData* lg;
    f32 oy;

    grGetItemAreapos(id, a, &loc, b, c);
    {
    f32 t1[13] = {0.0f, 0.4f, 0.8f, -0.8f, -0.4f, 0.8f, -0.4f, 0.0f, 0.4f, -0.8f, 0.0f, 0.8f, -0.8f};
    f32 t2[13] = {0.0f, 0.4f, -0.8f, 0.0f, 0.4f, 0.8f, -0.4f, 0.8f, -0.4f, 0.8f, -0.8f, 0.0f, -0.8f};
    lg = legendaryPieceData;
    found = 0;
    idx = grBoxGeneInfo->area_spot[id];
    dx = loc.x - a->x;
    dy = loc.y - a->y;
    dz = loc.z - a->z;
    dx *= 0.5f;
    dy *= 0.5f;
    dz *= 0.5f;
    bx = a->x + dx;
    by = a->y + dy;
    bz = a->z + dz;
    if (lg->b.enabled) {
        for (i = 0; i < 3; i++) {
            if (lg->b.area[i] == id && lg->b.spot[i] == idx) {
                found = 1;
                break;
            }
        }
    }
    if (lg->a.enabled) {
        for (i = 0; i < 3; i++) {
            if (lg->a.area[i] == id && lg->a.spot[i] == idx) {
                found = 1;
                break;
            }
        }
    }
    if (found) {
        idx++;
        if (idx >= 13) {
            idx = 0;
        }
    }
    v1 = t1[idx];
    s1 = v1 < 0.0f ? -1.0f : 1.0f;
    v2 = t2[idx];
    s2 = v2 < 0.0f ? -1.0f : 1.0f;
    if (v1 < 0.0f) {
        v1 = -v1;
    }
    r = HSD_Randf();
    if (dx < 0.0f) {
        dx = -dx;
    }
    o.x = s1 * (dx * (0.1f * r + v1));
    if (v2 < 0.0f) {
        v2 = -v2;
    }
    r = HSD_Randf();
    if (dz < 0.0f) {
        dz = -dz;
    }
    o.z = s2 * (dz * (0.1f * r + v2));
    if (dy) {
        if (HSD_Randi(2)) {
            r = HSD_Randf();
            if (dy < 0.0f) {
                dy = -dy;
            }
            oy = (f32)HSD_Randi((s32)dy);
            oy += r;
        } else {
            r = HSD_Randf();
            if (dy < 0.0f) {
                dy = -dy;
            }
            oy = (f32)-HSD_Randi((s32)dy);
            oy += r;
        }
        o.y = oy;
    } else {
        o.y = 0.0f;
    }
    if (out != NULL) {
        *out = idx;
    }
    idx++;
    if (idx >= 13) {
        idx = 0;
    }
    grBoxGeneInfo->area_spot[id] = idx;
    sc = lbvector_AngleBetween(&pa, b);
    if (pb.x * b->x + pb.y * b->y + pb.z * b->z < 0.0f) {
        sc *= -1.0f;
    }
    if (sc) {
        len = PSVECMag(&o);
        if (len) {
            lbvector_RotateAboutAxis(&o, c, sc);
            lbvector_NormalizeWithAxisFallback(&o, &o);
            o.x *= len;
            o.y *= len;
            o.z *= len;
        }
    }
    a->x = bx + o.x;
    a->y = by + o.y;
    a->z = bz + o.z;
    *b = pa;
    }
}

HSD_GObj* CityItemSpawn_CreateItem(s32 kind, s32 gene_group, s32 drop_tier, Vec3* pos, Vec3* forward, s32 spawn_point, s32 spawn_point_kind, s32 type)
{
    ItemSpawn spawn;
    GrBoxGeneLevelTable* r;
    s32 d;
    HSD_GObj* item;

    if (kind == -1) {
        return NULL;
    }
    Item_InitDesc(&spawn, kind, 1, pos, NULL, forward, gene_group, drop_tier, 1, 0, spawn_point, spawn_point_kind, 1.0f);
    switch (type) {
    case 0:
        spawn.is_airborne = 0;
        spawn.coll_kind = 2;
        break;
    case 1:
        spawn.is_airborne = 0;
        spawn.coll_kind = 1;
        break;
    case 2:
        spawn.is_airborne = 1;
        spawn.coll_kind = 2;
        break;
    case 3:
        spawn.is_airborne = 1;
        spawn.coll_kind = 1;
        break;
    case 4:
        spawn.is_airborne = 1;
        spawn.coll_kind = 3;
        break;
    default:
        spawn.is_airborne = -1;
        spawn.coll_kind = 0;
        break;
    }
    spawn.up.z = 0.0f;
    spawn.up.x = 0.0f;
    spawn.up.y = 1.0f;
    spawn.exist_index = grBoxGeneInfo->spawn_count;
    if (grBoxGeneInfo->filling) {
        r = grBoxGeneInfo->levels;
        if (r->range != NULL && r->range->chance != 0 && HSD_Randi(r->range->chance) == 0) {
            d = r->range->max - r->range->min;
            if (d >= 0) {
            } else {
                d = -d;
            }
            d = HSD_Randi(d);
            d += r->range->min;
            spawn.lifetime += d;
        }
    }
    item = Item_Create(&spawn);
    if (item != NULL) {
        itSetCitySpawned(item);
    }
    return item;
}

static inline void setScaledRange(f32* f, f32 K, s32 r, s8 lo)
{
    *f = K * (f32)r;
    *f += K * (f32)lo;
}

void CityItemSpawn_InitLegendaryPieces(void)
{
    GrBoxGeneSpecialTable* g;
    GrBoxGeneLegendData* L;
    s8 n;
    s32 i;
    s32 k;
    s32 c;

    n = 0;
    g = grBoxGeneInfo->specials;
    for (i = 0; i < 5; i++) {
        if (gmGetPlyPKind(i) == 0) {
            n++;
        }
    }
    if (n > 4) {
        n = 4;
    }
    if (n != 0 && g != NULL && g->legends != NULL) {
    L = legendaryPieceData;
    for (i = 0; i < 3; i++) {
        L->b.area[i] = -1;
        L->b.spot[i] = -1;
        L->a.area[i] = -1;
        L->a.spot[i] = -1;
    }
    L->ent = &g->legends[(s8)(n - 1)];
    c = g->legends->c1;
    if (c != 0 && HSD_Randi(100) < c) {
        L->b.enabled = 1;
        for (i = 0; i < 3; i++) {
            s8 lo = g->legends->r1[i][0];
            setScaledRange(&L->b.threshold[i], 0.01f, HSD_Randi(iabs(g->legends->r1[i][1] - lo)), lo);
        }
        k = HSD_Randi(3);
        for (i = 0; i < 3; i++) {
            L->b.obj[k] = 0x37 + i;
            if (++k >= 3) {
                k = 0;
            }
        }
    }
    c = g->legends->c0;
    if (c != 0 && HSD_Randi(100) < c) {
        L->a.enabled = 1;
        for (i = 0; i < 3; i++) {
            s8 lo = g->legends->r0[i][0];
            setScaledRange(&L->a.threshold[i], 0.01f, HSD_Randi(iabs(g->legends->r0[i][1] - lo)), lo);
        }
        k = HSD_Randi(3);
        for (i = 0; i < 3; i++) {
            L->a.obj[k] = 0x3A + i;
            if (++k >= 3) {
                k = 0;
            }
        }
    }
    }
}

/* An item-memory debug report whose code is gone from the DOL (dead-stripped) left its format string at the
 * end of this file's pool: kept as data so the pool keeps its place. */
static char String_Debug__ItemMemory[] = "*** Item Memory = %.2f KB(%d)\n";

s32 CityItemSpawn_CheckToSpawnLegendaryPiece(f32 t)
{
    GrBoxGeneLegendData* d = legendaryPieceData;
    s32 r = 3;

    d->b.pending = 0;
    if (d->b.enabled && t > d->b.threshold[d->b.count]) {
        r = 2;
        d->b.pending = 1;
    }
    d->a.pending = 0;
    if (d->a.enabled && t > d->a.threshold[d->a.count]) {
        r = 2;
        d->a.pending = 1;
    }
    return r;
}

void CityItemSpawn_SetLegendaryPieceBox(HSD_GObj* gobj, s32 area, s32 spot)
{
    GrBoxGeneLegendData* d = legendaryPieceData;

    if (d->b.pending && d->a.pending) {
        if (HSD_Randi(2) != 0) {
            d->a.pending = 0;
        } else {
            d->b.pending = 0;
        }
    }
    if (d->a.pending) {
        Item_SetBoxContentKind(gobj, d->a.obj[d->a.count]);
        d->a.area[d->a.count] = area;
        d->a.spot[d->a.count] = spot;
        d->a.count++;
        if (d->a.count >= 3) {
            d->a.enabled = 0;
        }
        d->a.pending = 0;
    } else if (d->b.pending) {
        Item_SetBoxContentKind(gobj, d->b.obj[d->b.count]);
        d->b.area[d->b.count] = area;
        d->b.spot[d->b.count] = spot;
        d->b.count++;
        if (d->b.count >= 3) {
            d->b.enabled = 0;
        }
        d->b.pending = 0;
    }
    Item_SetInfiniteLifetime(gobj);
}

s32 CityTrial_GetCurrentStadiumsGroup(void)
{
    s32 r = -1;
    switch (gmGetCurrentStadiumKind()) {
    case 0: case 1: case 2: case 3: r = 0; break;
    case 4: r = 1; break;
    case 5: r = 2; break;
    case 6: r = 3; break;
    case 7: case 8: r = 4; break;
    case 9: case 10: case 11: case 12: case 13: r = 5; break;
    case 14: case 15: case 16: case 17: case 18: case 19: case 20: case 21: case 22: r = 6; break;
    case 23: r = 7; break;
    }
    return r;
}

/* the formats of a report function the link left out */
char String__d_d_d_1[] = "%d(%d): %d\n";
char String__Col_d_Size_d_d[] = "Col %d : Size %d : %d\n";
