#include "types.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbarchive.h"
#include "game/itdata.h"
#include "game/stage.h"
#include "game/gmglobal.h"
#include "game/itwork.h"
#include "game/lbdvd.h"

/* the kind descriptors, one per item kind (item.c: Item_Create, Item_InitWork, ...; itdata: the kind work
 * defaults): the first .data object of this file */
extern ItKindDesc itSpeedDown_KindDesc;
extern ItKindDesc itSpeedUp_KindDesc;
extern ItKindDesc itAllUp_KindDesc;
extern ItKindDesc itBox_KindDesc;
extern ItKindDesc itMuteki_KindDesc;
extern ItKindDesc itChargeDown_KindDesc;
extern ItKindDesc itChargeUpT_KindDesc;
extern ItKindDesc itChargeDownT_KindDesc;
extern ItKindDesc itChargeUp_KindDesc;
extern ItKindDesc itWingCopy_KindDesc;
extern ItKindDesc itBombCopy_KindDesc;
extern ItKindDesc itFireCopy_KindDesc;
extern ItKindDesc itFreezeCopy_KindDesc;
extern ItKindDesc itMikeCopy_KindDesc;
extern ItKindDesc itNeedleCopy_KindDesc;
extern ItKindDesc itPlasmaCopy_KindDesc;
extern ItKindDesc itSleepCopy_KindDesc;
extern ItKindDesc itSwordCopy_KindDesc;
extern ItKindDesc itWheelCopy_KindDesc;
extern ItKindDesc itTornadoCopy_KindDesc;
extern ItKindDesc itDefenseDown_KindDesc;
extern ItKindDesc itDefenseUpT_KindDesc;
extern ItKindDesc itDefenseUp_KindDesc;
extern ItKindDesc itDragoonParts_KindDesc;
extern ItKindDesc itHanabi_KindDesc;
extern ItKindDesc itApple_KindDesc;
extern ItKindDesc itNiku_KindDesc;
extern ItKindDesc itCurry_KindDesc;
extern ItKindDesc itDrink_KindDesc;
extern ItKindDesc itHamburger_KindDesc;
extern ItKindDesc itTenpura_KindDesc;
extern ItKindDesc itSoftcream_KindDesc;
extern ItKindDesc itTomato_KindDesc;
extern ItKindDesc itOmurice_KindDesc;
extern ItKindDesc itLamen_KindDesc;
extern ItKindDesc itOnigiri_KindDesc;
extern ItKindDesc itSushi_KindDesc;
extern ItKindDesc itFlyDown_KindDesc;
extern ItKindDesc itFlyUp_KindDesc;
extern ItKindDesc itGorusenbon_KindDesc;
extern ItKindDesc itMaxHpUp_KindDesc;
extern ItKindDesc itHydraParts_KindDesc;
extern ItKindDesc itMininado_KindDesc;
extern ItKindDesc itAttackDown_KindDesc;
extern ItKindDesc itAttackUpT_KindDesc;
extern ItKindDesc itAttackUp_KindDesc;
extern ItKindDesc itSpeedUpT_KindDesc;
extern ItKindDesc itSpeedDownT_KindDesc;
extern ItKindDesc itTikutakuBomb_KindDesc;
extern ItKindDesc itMaxSpeedDown_KindDesc;
extern ItKindDesc itMaxSpeedUp_KindDesc;
extern ItKindDesc itTurnDown_KindDesc;
extern ItKindDesc itTurnUp_KindDesc;
extern ItKindDesc itWeightDown_KindDesc;
extern ItKindDesc itWeightUp_KindDesc;

static ItCommonDataAll* stc_itCommonDataAll;

ItKindDesc* itKindDescTable[0x45] = {
    &itBox_KindDesc,
    &itBox_KindDesc,
    &itBox_KindDesc,
    &itSpeedUp_KindDesc,
    &itSpeedDown_KindDesc,
    &itMaxSpeedUp_KindDesc,
    &itMaxSpeedDown_KindDesc,
    &itAttackUp_KindDesc,
    &itAttackDown_KindDesc,
    &itDefenseUp_KindDesc,
    &itDefenseDown_KindDesc,
    &itTurnUp_KindDesc,
    &itTurnDown_KindDesc,
    &itFlyUp_KindDesc,
    &itFlyDown_KindDesc,
    &itChargeUp_KindDesc,
    &itChargeDown_KindDesc,
    &itWeightUp_KindDesc,
    &itWeightDown_KindDesc,
    &itMaxHpUp_KindDesc,
    &itAllUp_KindDesc,
    &itSpeedUpT_KindDesc,
    &itSpeedDownT_KindDesc,
    &itAttackUpT_KindDesc,
    &itDefenseUpT_KindDesc,
    &itChargeUpT_KindDesc,
    &itChargeDownT_KindDesc,
    &itMuteki_KindDesc,
    &itBombCopy_KindDesc,
    &itFireCopy_KindDesc,
    &itFreezeCopy_KindDesc,
    &itSleepCopy_KindDesc,
    &itWheelCopy_KindDesc,
    &itWingCopy_KindDesc,
    &itPlasmaCopy_KindDesc,
    &itTornadoCopy_KindDesc,
    &itSwordCopy_KindDesc,
    &itNeedleCopy_KindDesc,
    &itMikeCopy_KindDesc,
    &itTomato_KindDesc,
    &itDrink_KindDesc,
    &itSoftcream_KindDesc,
    &itOnigiri_KindDesc,
    &itNiku_KindDesc,
    &itCurry_KindDesc,
    &itLamen_KindDesc,
    &itOmurice_KindDesc,
    &itHamburger_KindDesc,
    &itSushi_KindDesc,
    &itTenpura_KindDesc,
    &itApple_KindDesc,
    &itHanabi_KindDesc,
    &itMininado_KindDesc,
    &itTikutakuBomb_KindDesc,
    &itGorusenbon_KindDesc,
    &itHydraParts_KindDesc,
    &itHydraParts_KindDesc,
    &itHydraParts_KindDesc,
    &itDragoonParts_KindDesc,
    &itDragoonParts_KindDesc,
    &itDragoonParts_KindDesc,
    &itSpeedUp_KindDesc,
    &itMaxSpeedUp_KindDesc,
    &itAttackUp_KindDesc,
    &itDefenseUp_KindDesc,
    &itTurnUp_KindDesc,
    &itFlyUp_KindDesc,
    &itChargeUp_KindDesc,
    &itWeightUp_KindDesc,
};

void ParseDatStructure_ItCommon(void) {
    lbLoadArchive(0, "ItCommon.dat", &stc_itCommonDataAll, "itCommonDataAll", 0);
    itCommonParam = stc_itCommonDataAll->param;
}

void LoadItCommonInCTMode(void) {
    if (stGetItem(stGetCurrentStageKind()) != 0 && gmGetItemReq() != 0) {
        lbLoadArchive(0, "Item.dat", &stc_itCommonDataAll->data, "itData", 0);
    }
}

/* kind: the stage kind Preload_StageFiles hands every preload, passed straight on */
void itPreloadCommon(s32 kind) {
    if (stGetItem(kind) != 0) {
        lbDvd_CreatePreloadEntry(2, "Item.dat", 4, 4, 0, 1, 5, 0x20, 0);
    }
}

void Item_LoadDataIfNeeded(void) {
    if (Item_CheckIsLoaded() == 0) {
        lbLoadArchive(0, "Item.dat", &stc_itCommonDataAll->data, "itData", 0);
    }
}

static inline ItData* itGetCommonEntry(s32 i) {
    ItData* tbl = stc_itCommonDataAll->data;
    if (tbl != NULL) {
        return &tbl[i];
    }
    OSReport("*** Item data not loaded!\n");
    __assert("itdata.c", 0xE3, "0");
    return NULL;
}

ItData* itdata_GetKindDataEntry(s32 kind) {
    return itGetCommonEntry(kind);
}

BOOL Item_CheckIsLoaded(void) {
    return stc_itCommonDataAll->data != NULL;
}

ItAttr* itGetCommonAttr(s32 i) {
    return itGetCommonEntry(i)->attr;
}

struct ItKindPairs* itdata_GetKindPairs(s32 i) {
    return itGetCommonEntry(i)->attr->kind_pairs;
}

f32 itdata_GetGravity(ItWork* p) {
    if (itIsEventActive(4) != 0 && (p->flags & 4)) {
        return itdataManager->gravity;
    }
    return itCommonParam->gravity;
}

f32 itdata_GetMaxFallSpeed(ItWork* p) {
    if (itIsEventActive(4) != 0 && (p->flags & 4)) {
        return itdataManager->max_fall_speed;
    }
    return itCommonParam->max_fall_speed;
}

f32 itdata_GetBounceNormalScale(ItWork* p) {
    if (itIsEventActive(4) != 0 && (p->flags & 4)) {
        return itdataManager->bounce_normal_scale;
    }
    return itCommonParam->bounce_normal_scale;
}

f32 itdata_GetBounceMinSpeed(ItWork* p) {
    if (itIsEventActive(4) != 0 && (p->flags & 4)) {
        return itdataManager->bounce_min_speed;
    }
    return itCommonParam->bounce_min_speed;
}

f32 itdata_GetBounceDirShare(ItWork* p) {
    if (itIsEventActive(4) != 0 && (p->flags & 4)) {
        return itdataManager->bounce_dir_share;
    }
    return itCommonParam->bounce_dir_share;
}

f32 fn_itGetBoxSpinSpeedMin(ItWork* it) {
    return itCommonParam->var_box_spin_speed_min;
}
