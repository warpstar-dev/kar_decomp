#ifndef _GAME_A2D_TOPRIDE_H_
#define _GAME_A2D_TOPRIDE_H_

#include "game/a2d_hermitcurve.h"
#include "game/a2d_linearcurve.h"

/*
 * TopRideItem_DataBase (0x804EA548, 0x868 bytes): `ItemInfo infoDesc`, the Top Ride item parameter table.  The type and
 * variable names are the original ones: the table dumper (ItemInfo_Print) prints it as C source, starting with
 * "static ItemInfo   infoDesc = {"; a2d_toprideitem.cpp defines it with its initialiser, ahead of the dumpers' strings.  The debug menus edit it
 * (WidgetAllItemFolder and its 22 WidgetAllItemFolder::<Kind> folders, SelectMode::Item*Scale / ItemRandSeed).
 * TopRideItem_GetDataBase() returns it; TopRideItem_GetDataByIndex(kind) returns kind's block (the 22 offsets in
 * its switch).  Block order = the WidgetAllItemFolder::<Kind> vtables in reverse = TOPRIDE_ITEM_* below.
 *
 * Field names translate the Shift-JIS labels of the WidgetScale rows that edit them and of the dumper (both, by
 * offset: the comments keep their units).  Every block starts with the six spawn floats
 * (scale[6]) and the item lifetime.  "Boost" = while boosting, "Handi" = with handicap, "TA" = time attack.
 * All fields are f32.
 *
 * C and C++.  Include after "types.h" (and after `#pragma cplusplus on` in a C++ unit).
 */

enum {
    TOPRIDE_ITEM_HAMMER = 0,
    TOPRIDE_ITEM_DEBRON = 1,
    TOPRIDE_ITEM_SPEEDUP = 2,
    TOPRIDE_ITEM_SPEEDDOWN = 3,
    TOPRIDE_ITEM_FOOTBAS = 4,
    TOPRIDE_ITEM_CHARGEUP = 5,
    TOPRIDE_ITEM_CANDY = 6,
    TOPRIDE_ITEM_GIKONOKO = 7,
    TOPRIDE_ITEM_DRILL = 8,
    TOPRIDE_ITEM_COOLEN = 9,
    TOPRIDE_ITEM_MISSILE = 10,
    TOPRIDE_ITEM_FIRE = 11,
    TOPRIDE_ITEM_KUSDAMA = 12,
    TOPRIDE_ITEM_BOMB = 13,
    TOPRIDE_ITEM_FUMDON = 14,
    TOPRIDE_ITEM_LANTERN = 15,
    TOPRIDE_ITEM_MIKE = 16,
    TOPRIDE_ITEM_CLACCO = 17,
    TOPRIDE_ITEM_DAREYANEN = 18,
    TOPRIDE_ITEM_SMOKE = 19,
    TOPRIDE_ITEM_PIYORIN = 20,
    TOPRIDE_ITEM_USHIROYURERUN = 21,
    TOPRIDE_ITEM_NUM = 22
};

/* Kusdama burst per Top Ride course (Grass Sand Sky Fire Light Water Metal). */
typedef struct ItemInfoKusdamaScatter {
    f32 scatterAngle; /* [deg] */
    f32 scatterSpeed; /* [km/h] */
    f32 height;       /* [m] */
} ItemInfoKusdamaScatter;

/* The common head of every kind block (what TopRideItem_GetDataByIndex callers read). */
typedef struct ItemInfoHead {
    f32 scale[6];
    f32 life;
} ItemInfoHead;

typedef struct ItemInfoHammer {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 spinEase; /* +0x2C */
    f32 spinDecel; /* +0x30 */
    f32 spinMaxSpeed; /* +0x34 [rpm] */
    f32 hitRadius; /* +0x38 [m] */
    f32 knockSpeed; /* +0x3C [km/h] */
    f32 knockAngle; /* +0x40 [deg] */
    f32 knockStun; /* +0x44 [f] */
    f32 hitSpinYaw; /* +0x48 */
    f32 hitSpinPitch; /* +0x4C */
    f32 hitStop; /* +0x50 [f] */
} ItemInfoHammer; /* 0x54 */

typedef struct ItemInfoDebron {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 accelScale; /* +0x2C */
    f32 holdTime[4]; /* +0x30 [f] normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 hitStop; /* +0x40 [f] */
    f32 viewScale; /* +0x44 */
    f32 starTiltScale; /* +0x48 */
} ItemInfoDebron; /* 0x4C */

typedef struct ItemInfoSpeedUp {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 accelScale; /* +0x2C */
} ItemInfoSpeedUp; /* 0x30 */

typedef struct ItemInfoSpeedDown {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 accelScale; /* +0x2C */
    f32 passRadius; /* +0x30 [m] (pass it on to a rival) */
    f32 passTireTime; /* +0x34 [f] */
} ItemInfoSpeedDown; /* 0x38 */

typedef struct ItemInfoFootbas {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 radiusScale; /* +0x2C */
    f32 knockScale; /* +0x30 */
    f32 spinCharge; /* +0x34 [%] */
    f32 spinTime; /* +0x38 [f] */
    f32 invincibleStart; /* +0x3C [f] */
    f32 invincibleTime; /* +0x40 [f] */
    f32 spinCount; /* +0x44 */
    f32 knockSpeed; /* +0x48 [km/h] */
    f32 knockStun; /* +0x4C [f] */
    f32 hitSpin; /* +0x50 */
    f32 hitStop; /* +0x54 [f] */
} ItemInfoFootbas; /* 0x58 */

typedef struct ItemInfoChargeUp {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 chargeSpeedScale; /* +0x2C */
    f32 dashAccelScale; /* +0x30 */
    f32 chargeDashTime; /* +0x34 [f] */
} ItemInfoChargeUp; /* 0x38 */

typedef struct ItemInfoCandy {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 accelScale; /* +0x2C */
    f32 hitRadius; /* +0x30 [m] */
    f32 knockSpeed; /* +0x34 [km/h] */
    f32 knockStun; /* +0x38 [f] */
    f32 hitSpin; /* +0x3C */
    f32 hitStop; /* +0x40 [f] */
} ItemInfoCandy; /* 0x44 */

typedef struct ItemInfoGikonoko {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 cylRadius; /* +0x2C [m] */
    f32 cylLength; /* +0x30 [m] */
    f32 hitStop; /* +0x34 [f] */
    f32 knockSpeed[3]; /* +0x38 [km/h] */
    f32 knockAngle[3]; /* +0x44 [deg] */
    f32 knockStun[3]; /* +0x50 [f] */
    f32 hitSpinYaw[3]; /* +0x5C */
    f32 hitSpinPitch[3]; /* +0x68 */
} ItemInfoGikonoko; /* 0x74 */

typedef struct ItemInfoDrill {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 hitTimeLoss; /* +0x2C [f] */
    f32 cylRadius; /* +0x30 [m] */
    f32 cylLength; /* +0x34 [m] */
    f32 hitStop; /* +0x38 [f] */
    f32 knockSpeed[3]; /* +0x3C [km/h] */
    f32 knockAngle[3]; /* +0x48 [deg] */
    f32 knockStun[3]; /* +0x54 [f] */
    f32 knockAngleJitter[3]; /* +0x60 [deg] */
    f32 hitSpinYaw[3]; /* +0x6C */
    f32 hitSpinPitch[3]; /* +0x78 */
} ItemInfoDrill; /* 0x84 */

typedef struct ItemInfoCoolen {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time[4]; /* +0x1C [f] 有効時間 effect time: normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 stunTime[4]; /* +0x2C [f] normal, boosting, handicap, handicap + boosting (one dump row) */
    f32 cylRadius; /* +0x3C [m] */
    f32 cylLength; /* +0x40 [m] */
} ItemInfoCoolen; /* 0x44 */

typedef struct ItemInfoMissile {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 speed; /* +0x1C [km/h] */
    f32 turnRate; /* +0x20 [deg/s] */
    f32 radius; /* +0x24 [m] */
    f32 blastRadius; /* +0x28 [m] */
    f32 noHitTime; /* +0x2C [f] */
    f32 knockSpeed; /* +0x30 [km/h] */
    f32 knockAngle; /* +0x34 [deg] */
    f32 knockStun; /* +0x38 [f] */
    f32 hitSpinYaw; /* +0x3C */
    f32 hitSpinPitch; /* +0x40 */
    f32 blastTime; /* +0x44 [f] */
    f32 knockAngleJitter; /* +0x48 [deg] */
    f32 homingLaps; /* +0x4C */
    f32 blastSlowRate; /* +0x50 [%] */
} ItemInfoMissile; /* 0x54 */

typedef struct ItemInfoFire {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 fireTime; /* +0x1C [f] */
    f32 flameLife; /* +0x20 [f] */
    f32 flameSpacing; /* +0x24 [m] */
    f32 flameRadius; /* +0x28 [m] */
    f32 speedDecay; /* +0x2C */
    f32 knockSpeed; /* +0x30 [km/h] */
    f32 knockStun; /* +0x34 [f] */
    f32 hitSpinYaw; /* +0x38 */
    f32 hitSpinPitch; /* +0x3C */
    f32 recoverInvincibleTime; /* +0x40 [f] */
} ItemInfoFire; /* 0x44 */

typedef struct ItemInfoKusdama {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 itemCount; /* +0x1C */
    ItemInfoKusdamaScatter course[7]; /* +0x20 per Top Ride course Grass Sand Sky Fire Light Water Metal */
} ItemInfoKusdama; /* 0x74 */

typedef struct ItemInfoBomb {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 count; /* +0x1C */
    f32 launchOfsY; /* +0x20 y */
    f32 launchOfsZ; /* +0x24 z */
    f32 launchSpeedMin; /* +0x28 [km/h] */
    f32 launchSpeedMax; /* +0x2C [km/h] */
    f32 launchAngle; /* +0x30 [deg] */
    f32 gravity; /* +0x34 [m/s/s] */
    f32 speedDecay; /* +0x38 */
    f32 blastRadius; /* +0x3C [m] */
    f32 knockSpeed; /* +0x40 [km/h] */
    f32 knockAngle; /* +0x44 [deg] */
    f32 knockStun; /* +0x48 [f] */
    f32 hitSpinYaw; /* +0x4C */
    f32 hitSpinPitch; /* +0x50 */
    f32 blastTime; /* +0x54 [f] */
} ItemInfoBomb; /* 0x58 */

typedef struct ItemInfoFumdon {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time; /* +0x1C [f] effect time */
    f32 senseRadius; /* +0x20 [m] */
    f32 blastRadius; /* +0x24 [m] */
    f32 noHitTime; /* +0x28 [f] */
    f32 knockSpeed; /* +0x2C [km/h] */
    f32 knockAngle; /* +0x30 [deg] */
    f32 knockStun; /* +0x34 [f] */
    f32 hitSpinYaw; /* +0x38 */
    f32 hitSpinPitch; /* +0x3C */
    f32 blastTime; /* +0x40 [f] */
} ItemInfoFumdon; /* 0x44 */

typedef struct ItemInfoLantern {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time; /* +0x1C [f] effect time */
    f32 brightness; /* +0x20 */
} ItemInfoLantern; /* 0x24 */

typedef struct ItemInfoMike {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 rippleStart; /* +0x1C [f] */
    f32 rippleTime; /* +0x20 [f] */
    f32 rippleStrength; /* +0x24 */
    f32 stopStart; /* +0x28 [f] */
    f32 stopTime[4]; /* +0x2C [f] normal, boosting, handicap, handicap + boosting (one dump row) */
} ItemInfoMike; /* 0x3C */

typedef struct ItemInfoClacco {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 billboardOfsX; /* +0x1C [Deg] */
    f32 riseFrames; /* +0x20 [f] */
    f32 moveFrames; /* +0x24 [f] */
    f32 scaleInit; /* +0x28 */
    f32 scaleAdd; /* +0x2C */
    f32 hoverHeight; /* +0x30 */
    f32 hoverOfsXMax; /* +0x34 */
    f32 hoverOfsZ; /* +0x38 */
    f32 eyeAngle; /* +0x3C [Deg] */
    f32 reattackRate; /* +0x40 [%] */
    f32 attackMax; /* +0x44 */
} ItemInfoClacco; /* 0x48 */

typedef struct ItemInfoDareyanen {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time; /* +0x1C [f] effect time */
    f32 blinkTime; /* +0x20 [f] */
    f32 red; /* +0x24 */
    f32 green; /* +0x28 */
    f32 blue; /* +0x2C */
    f32 colorMulRatio; /* +0x30 */
    f32 colorAddRatio; /* +0x34 */
} ItemInfoDareyanen; /* 0x38 */

typedef struct ItemInfoSmoke {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 smokeTime; /* +0x1C [f] */
    f32 smokeCount; /* +0x20 */
    f32 smokeSpeed; /* +0x24 [km/h] */
    f32 airDrag; /* +0x28 */
    f32 smokeAngle; /* +0x2C */
    f32 smokeLife; /* +0x30 */
    f32 smokeRadius; /* +0x34 */
    f32 stunTime; /* +0x38 [f] */
    f32 hitSpin; /* +0x3C */
} ItemInfoSmoke; /* 0x40 */

typedef struct ItemInfoPiyorin {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time; /* +0x1C [f] effect time */
    f32 chickMoveTime; /* +0x20 [f] */
} ItemInfoPiyorin; /* 0x24 */

typedef struct ItemInfoUshiroyurerun {
    f32 scale[6]; /* +0x00 [0..3] spawn probability per place (dumped as one {,,,} group), [4] Kusudama probability, [5] max on course at once; the six WidgetScalePlain rows of WidgetItem<WidgetAllItemFolder::X> */
    f32 life; /* +0x18 [f] item lifetime */
    f32 time; /* +0x1C [f] effect time */
} ItemInfoUshiroyurerun; /* 0x20 */

/* 0x624: item spawn rules and the SelectMode item options (WidgetAllItemFolder / SelectMode::Item* rows). */
typedef struct ItemInfoCommon {
    LinearCurveCP placeCurve[4][10]; /* +0x00 spawn probability over distance [m], one curve per race place (1st..4th), 10 points; WidgetConstantCurveEditFolder */
    f32 placeRate[4]; /* +0x140 average spawns per minute, per place (WidgetProb) */
    HermitCurveCP progressCurve[5]; /* +0x150 spawn count factor over race progress: Hermite curve, 5 points */
    f32 courseScale[7]; /* +0x18C per Top Ride course probability scale */
    f32 courseOptionTA[7]; /* +0x1A8 TA (time attack) per course probability scale; SelectMode::ItemCourseScale, Grass .. Metal */
    f32 amountOption[3]; /* +0x1C4 per option setting probability scale; SelectMode::ItemOptionScale: few / normal / many */
    f32 playerOption[3]; /* +0x1D0 per player count probability scale; SelectMode::ItemKirbyScale: 4 / 3 / 2 players */
    HermitCurveCP boostRadiusCurve[5]; /* +0x1DC radius [m] over boost amount: Hermite curve, 5 points */
    f32 gravity; /* +0x218 [m/s/s] */
    f32 speedDecay; /* +0x21C */
    f32 groundFriction; /* +0x220 */
    f32 groundElasticity; /* +0x224 */
    f32 randSeed[7]; /* +0x228 SelectMode::ItemRandSeed, per course Grass .. Metal */
} ItemInfoCommon; /* 0x244 */

typedef struct ItemInfo {
    ItemInfoHammer hammer; /* 0x000 */
    ItemInfoDebron debron; /* 0x054 */
    ItemInfoSpeedUp speedUp; /* 0x0A0 */
    ItemInfoSpeedDown speedDown; /* 0x0D0 */
    ItemInfoFootbas footbas; /* 0x108 */
    ItemInfoChargeUp chargeUp; /* 0x160 */
    ItemInfoCandy candy; /* 0x198 */
    ItemInfoGikonoko gikonoko; /* 0x1DC */
    ItemInfoDrill drill; /* 0x250 */
    ItemInfoCoolen coolen; /* 0x2D4 */
    ItemInfoMissile missile; /* 0x318 */
    ItemInfoFire fire; /* 0x36C */
    ItemInfoKusdama kusdama; /* 0x3B0 */
    ItemInfoBomb bomb; /* 0x424 */
    ItemInfoFumdon fumdon; /* 0x47C */
    ItemInfoLantern lantern; /* 0x4C0 */
    ItemInfoMike mike; /* 0x4E4 */
    ItemInfoClacco clacco; /* 0x520 */
    ItemInfoDareyanen dareyanen; /* 0x568 */
    ItemInfoSmoke smoke; /* 0x5A0 */
    ItemInfoPiyorin piyorin; /* 0x5E0 */
    ItemInfoUshiroyurerun ushiroyurerun; /* 0x604 */
    ItemInfoCommon common; /* 0x624 */
} ItemInfo; /* 0x868 */

/* The f32 index of member m in block T: the dumpers print each {..} row with an f32 cursor from the block start. */
#define ITEMINFO_ROW(T, m) ((u32)&((T*)0)->m / sizeof(f32))

extern "C" {
extern ItemInfo TopRideItem_DataBase;
ItemInfo* TopRideItem_GetDataBase(void);

/* functions defined in the a2d files of this header's classes */
void* TopRideItem_GetDataByIndex(s32 idx);
}

extern "C" {
/* functions on this header's classes */
void ItemInfo_Print(ItemInfo* p);
/* the per-kind dumpers ItemInfo_Print calls (n = indent depth) */
void ItemInfoHammer_Print(ItemInfoHammer* p, u32 n);
void ItemInfoDebron_Print(ItemInfoDebron* p, u32 n);
void ItemInfoSpeedUp_Print(ItemInfoSpeedUp* p, u32 n);
void ItemInfoSpeedDown_Print(ItemInfoSpeedDown* p, u32 n);
void ItemInfoFootbas_Print(ItemInfoFootbas* p, u32 n);
void ItemInfoChargeUp_Print(ItemInfoChargeUp* p, u32 n);
void ItemInfoCandy_Print(ItemInfoCandy* p, u32 n);
void ItemInfoGikonoko_Print(ItemInfoGikonoko* p, u32 n);
void ItemInfoDrill_Print(ItemInfoDrill* p, u32 n);
void ItemInfoCoolen_Print(ItemInfoCoolen* p, u32 n);
void ItemInfoMissile_Print(ItemInfoMissile* p, u32 n);
void ItemInfoFire_Print(ItemInfoFire* p, u32 n);
void ItemInfoKusdama_Print(ItemInfoKusdama* p, u32 n);
void ItemInfoBomb_Print(ItemInfoBomb* p, u32 n);
void ItemInfoFumdon_Print(ItemInfoFumdon* p, u32 n);
void ItemInfoLantern_Print(ItemInfoLantern* p, u32 n);
void ItemInfoMike_Print(ItemInfoMike* p, u32 n);
void ItemInfoClacco_Print(ItemInfoClacco* p, u32 n);
void ItemInfoDareyanen_Print(ItemInfoDareyanen* p, u32 n);
void ItemInfoSmoke_Print(ItemInfoSmoke* p, u32 n);
void ItemInfoPiyorin_Print(ItemInfoPiyorin* p, u32 n);
void ItemInfoUshiroyurerun_Print(ItemInfoUshiroyurerun* p, u32 n);
void LinearCurve_Print(LinearCurveCP* d, char* name, u32 n);
void ItemInfo_PrintHermitCurve(HermitCurveCP* self, char* name, u32 indent);
}

#endif
