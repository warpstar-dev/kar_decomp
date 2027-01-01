#include "types.h"
#include "msl/string.h"
#include "game/grboxgenerator.h"
#include "game/greventgenerator.h"
#include "game/itwork.h"
#include "game/itdata.h"

void CityItemSpawn_SetSpecialFall(s32 kind)
{
    GrBoxGeneLevelTable* lv = grBoxGeneInfo->levels;
    GrBoxGeneSpecialTable* sps = grBoxGeneInfo->specials;
    s32 i;
    GrBoxGeneSpecial* sp = NULL;

    if (grBoxGeneInfo == NULL) {
        return;
    }
    for (i = 0; i < sps->num; i++) {
        sp = &sps->specials[i];
        if (kind == sp->kind) {
            grBoxGeneInfo->flags |= 1;
            break;
        }
    }
    for (i = 0; lv->num != 0; i++) {
        if (grBoxGeneInfo->progress < lv->levels[i].time) {
            break;
        }
    }
    if (sp != NULL && sp->count != -1) {
        s32 m = grBoxGeneInfo->area_max + grBoxGeneInfo->position_max;
        grBoxGeneInfo->level.count = sp->count;
        if (grBoxGeneInfo->level.count > m) {
            grBoxGeneInfo->level.count = m;
        }
    } else {
        grBoxGeneInfo->level.count = lv->levels[i].count;
    }
    grBoxGeneInfo->level.time = 0.0f;
    if (sp != NULL && sp->min > 0 && sp->max > 0) {
        grBoxGeneInfo->level.min = sp->min;
        grBoxGeneInfo->level.max = sp->max;
    } else {
        grBoxGeneInfo->level.min = lv->levels[i].min;
        grBoxGeneInfo->level.max = lv->levels[i].max;
    }
    CityItemSpawn_SetEventsItemFallChances(kind);
    grBoxGeneInfo->timer = 0;
}

void CityItemSpawn_ResetSpecialFall(void)
{
    if (grBoxGeneInfo != NULL) {
        memset(&grBoxGeneInfo->level, 0, 0x10);
        CityItemSpawn_InitItemFallChances(CityTrial_GetCurrentStadiumsGroup());
        if (grBoxGeneInfo->flags & 1) {
            grBoxGeneInfo->flags ^= 1;
        }
    }
}

void CityEvent_ModifyItemFallDesc(s32 kind)
{
    s32 bit;
    if (grBoxGeneInfo != NULL) {
        switch (kind) {
        case 15:
            bit = 2;
            break;
        case 7:
            bit = 4;
            break;
        default:
            bit = 0;
            break;
        }
        grBoxGeneInfo->flags |= bit;
        CityItemSpawn_SetSpecialFall(kind);
        grBoxGeneInfo->seq_pos = 0;
        grBoxGeneInfo->fixedId = -1;
    }
}

void CityEvent_ResetItemFallDesc(s32 kind)
{
    s32 bit;
    if (grBoxGeneInfo != NULL) {
        switch (kind) {
        case 15:
            bit = 2;
            break;
        case 7:
            bit = 4;
            break;
        default:
            bit = 0;
            break;
        }
        if (grBoxGeneInfo->flags & bit) {
            grBoxGeneInfo->flags ^= bit;
        }
        CityItemSpawn_ResetSpecialFall();
        grBoxGeneInfo->seq_pos = 0;
    }
}

void CityItemSpawn_InitPoolsA(s32 col)
{
    GrBoxGeneObj* o;
    GrBoxGeneItemTable* tbl;
    GrBoxGeneItem* e;
    s32 i;

    tbl = grBoxGeneInfo->tableA;
    memset(stc_grBoxGeneObj, 0, sizeof(GrBoxGeneObj));
    o = stc_grBoxGeneObj;
    e = tbl->entries;
    for (i = 0; i < tbl->num; e++, i++) {
        switch (itGetCommonAttr(e->id)->box_color) {
        case 0:
            stc_grBoxGeneObj->grp[0].kind[o->grp[0].count] = e->id;
            stc_grBoxGeneObj->grp[0].val[o->grp[0].count] = e->vals[col];
            o->grp[0].count++;
            break;
        case 1:
            stc_grBoxGeneObj->grp[1].kind[o->grp[1].count] = e->id;
            stc_grBoxGeneObj->grp[1].val[o->grp[1].count] = e->vals[col];
            o->grp[1].count++;
            break;
        case 2:
            if (i < 0x37 || i > 0x3C) {
                stc_grBoxGeneObj->grp[2].kind[o->grp[2].count] = e->id;
                stc_grBoxGeneObj->grp[2].val[o->grp[2].count] = e->vals[col];
                o->grp[2].count++;
            }
            break;
        }
    }
}

void CityItemSpawn_InitPoolsB(s32 col)
{
    GrBoxGeneObj* o;
    GrBoxGeneItemTable* tbl;
    GrBoxGeneItem* e;
    s32 i;

    tbl = grBoxGeneInfo->tableB;
    memset(stc_grBoxGeneObj, 0, sizeof(GrBoxGeneObj));
    o = stc_grBoxGeneObj;
    e = tbl->entries;
    for (i = 0; i < tbl->num; e++, i++) {
        switch (itGetCommonAttr(e->id)->box_color) {
        case 0:
            stc_grBoxGeneObj->grp[0].kind[o->grp[0].count] = e->id;
            stc_grBoxGeneObj->grp[0].val[o->grp[0].count] = e->vals[col];
            o->grp[0].count++;
            break;
        case 1:
            stc_grBoxGeneObj->grp[1].kind[o->grp[1].count] = e->id;
            stc_grBoxGeneObj->grp[1].val[o->grp[1].count] = e->vals[col];
            o->grp[1].count++;
            break;
        case 2:
            if (i < 0x37 || i > 0x3C) {
                stc_grBoxGeneObj->grp[2].kind[o->grp[2].count] = e->id;
                stc_grBoxGeneObj->grp[2].val[o->grp[2].count] = e->vals[col];
                o->grp[2].count++;
            }
            break;
        }
    }
}
