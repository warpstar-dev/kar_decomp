#ifndef _GAME_A2D_BGINFO_H_
#define _GAME_A2D_BGINFO_H_

/*
 * Per-course tuning blocks ("infoDesc") of the BGxxxx course classes. Each course TU has a dumper that prints its block
 * as a C initializer ("/// BG1000情報", "static BG1000Info   infoDesc = {", one Japanese label per member), so the type
 * name, the member order and the member count come from the dumper; the member names translate its labels (the
 * originals are kept in the comments). Every block exists twice: the table picked when CourseFactory::yakumono == 1 and
 * the other one (the getters below choose by that flag, or by a NULL test of their argument).
 */

#include "types.h"

/* BG0000 (the bomb / dash-panel course): 21 f32, dumper BG0000_PrintInfo; tables BG0000_InfoNormal (yakumono == 1) /
 * BG0000_InfoIntense; edited by the GameMenu::Field::BG0000 page (__ct__Q38GameMenu5Field6BG0000Fv). */
typedef struct BG0000Info {
    f32 bombMaxCount;           /* 0x00 ボム最大発生数 */
    f32 bombGrowTime;           /* 0x04 ボムが成長しきるまでの時間[f] */
    f32 bombFuseTime;           /* 0x08 ボムが爆発するまでの時間[f] */
    f32 bombFuseJitter;         /* 0x0C ボムが爆発するまでの時間のばらつき[f] */
    f32 bombBlinkTime;          /* 0x10 ボムが点滅する時間[f] */
    f32 bombPopMinSpeed;        /* 0x14 ボムが弾ける最低スピード[km/h] */
    f32 bombPopMaxSpeed;        /* 0x18 ボムが弾ける最大スピード[km/h] */
    f32 bombExplodeTime;        /* 0x1C ボムの爆発時間[f] */
    f32 bombBlastScale;         /* 0x20 ボム爆発半径スケール */
    f32 bombBlowTime;           /* 0x24 ボムブロー時間[f] */
    f32 bombBlowRadius;         /* 0x28 ボムブロー半径[m] */
    f32 bombKnockSpeed;         /* 0x2C ボム吹き飛ばし速度[km/h] */
    f32 bombKnockStun;          /* 0x30 ボム吹き飛ばし硬直[f] */
    f32 bombKnockAngle;         /* 0x34 ボム吹き飛ばし角度[deg] */
    f32 bombHopSpeed;           /* 0x38 ボムのホップ速度[km/h] */
    f32 bombHitStop;            /* 0x3C ボムのヒットストップ[f] */
    f32 hitSpinH;               /* 0x40 やられ横回転数 */
    f32 hitSpinV;               /* 0x44 やられ縦回転数 */
    f32 dashPanelCount;         /* 0x48 ダッシュパネル数 */
    f32 dashPanelASpeed;        /* 0x4C ダッシュパネルＡ速度 */
    f32 dashPanelBSpeed;        /* 0x50 ダッシュパネルＢ速度 */
} BG0000Info;                   /* 0x54 */

/* BG1000 (the desert course): 47 f32, dumper BG1000_PrintInfo; tables BG1000_InfoNormal (yakumono == 1) /
 * BG1000_InfoIntense; edited by the GameMenu::Field::BG1000 page (__ct__Q38GameMenu5Field6BG1000Fv). */
typedef struct BG1000Info {
    f32 floorReactInterval;     /* 0x00 崩れる床の反応インターバル時間[f] */
    f32 floorStartCount;        /* 0x04 崩れる床の作動開始までの反応回数 */
    f32 floorWarnCount;         /* 0x08 崩れる床の崩壊予兆までの反応回数 */
    f32 floorRiseSpeed;         /* 0x0C 崩れる床の上昇スピード[km/h] */
    f32 floorFallSpeed;         /* 0x10 崩れる床の下降スピード[km/h] */
    f32 floorRestoreWait;       /* 0x14 崩れる床が元に戻るまでの待ち時間[s] */
    f32 rockReactInterval;      /* 0x18 崩れる岩の反応インターバル時間[f] */
    f32 rockBreakCount;         /* 0x1C 崩れる岩の崩壊までの反応回数 */
    f32 rockWarnCount;          /* 0x20 崩れる岩の崩壊予兆までの反応回数 */
    f32 rockRestoreWait;        /* 0x24 崩れる岩が元に戻るまでの待ち時間[s] */
    f32 rockHitSpeed;           /* 0x28 崩れる岩あたりのスピード[km/h] */
    f32 bridgeShake;            /* 0x2C 崩れる橋の振動の大きさ[m] */
    f32 bridgeFallAccel;        /* 0x30 崩れる橋の落下加速度[km/h] */
    f32 bridgeDurability;       /* 0x34 崩れる橋の耐久カウント */
    f32 bridgeSinkWarnCount;    /* 0x38 崩れる橋の沈むまえぶれカウント */
    f32 bridgeSinkDepth;        /* 0x3C 崩れる橋の沈む深さ[m] */
    f32 bridgeSinkSpeed;        /* 0x40 崩れる橋の沈む速度[m/f] */
    f32 antlionRadius;          /* 0x44 ありじごくに捕まるエリアの半径[m] */
    f32 antlionPull;            /* 0x48 ありじごく中心部の吸引力[km/h] */
    f32 antlionPullDecay;       /* 0x4C ありじごく中心から１ｍ離れた時の吸引力の減衰率[%] */
    f32 antlionHoldTime;        /* 0x50 ありじごくに落ちたカービィの拘束時間[f] */
    f32 antlionShortcutRate;    /* 0x54 ありじごくショートカットする確立[%] */
    f32 antlionBlowbackY1;      /* 0x58 ありじごくに吹き戻される範囲の経路座標Ｙその１（乱数） */
    f32 antlionBlowbackY2;      /* 0x5C ありじごくに吹き戻される範囲の経路座標Ｙその２（乱数） */
    f32 antlionBlowbackX;       /* 0x60 ありじごくに吹き戻される範囲の経路座標Ｘ */
    f32 antlionShortcutY1;      /* 0x64 ありじごくショートカットする範囲の経路座標Ｙその１（乱数） */
    f32 antlionShortcutY2;      /* 0x68 ありじごくショートカットする範囲の経路座標Ｙその２（乱数） */
    f32 antlionShortcutX;       /* 0x6C ありじごくショートカットする範囲の経路座標Ｘ */
    f32 antlionCpuDangerRadius; /* 0x70 ありじごくCPU用危険半径[m] */
    f32 sandShotMinSpeedXZ;     /* 0x74 サンド弾の初速(x,z)最低スピード[km/h] */
    f32 sandShotMaxSpeedXZ;     /* 0x78 サンド弾の初速(x,z)最高スピード[km/h] */
    f32 sandShotMinSpeedY;      /* 0x7C サンド弾の初速ｙ最低スピード[km/h] */
    f32 sandShotMaxSpeedY;      /* 0x80 サンド弾の初速ｙ最高スピード[km/h] */
    f32 sandShotShadowRadius;   /* 0x84 サンド弾の影半径[m] */
    f32 sandShotCrashRadius;    /* 0x88 サンド弾のクラッシュ半径[m] */
    f32 sandShotCrashStun;      /* 0x8C サンド弾のクラッシュ硬直時間[f] */
    f32 sandShotCrashSpeed;     /* 0x90 サンド弾のクラッシュ速度[km/h] */
    f32 sandShotSpinCount;      /* 0x94 サンド弾のやられ回転数 */
    f32 wormBiteDist;           /* 0x98 サンドワームが噛み付く距離[m] */
    f32 wormShootDist;          /* 0x9C サンドワームが弾を撃つ距離[m] */
    f32 wormIdleMin;            /* 0xA0 サンドワームぼけっとしてる最短時間[f] */
    f32 wormIdleMax;            /* 0xA4 サンドワームぼけっとしてる最長時間[f] */
    f32 wormBurrowMin;          /* 0xA8 サンドワーム地面潜っている最短時間[f] */
    f32 wormBurrowMax;          /* 0xAC サンドワーム地面潜っている最長時間[f] */
    f32 wormSuction;            /* 0xB0 サンドワーム吸引力 */
    f32 wormSuctionRadius;      /* 0xB4 サンドワーム吸引半径 */
    f32 yakuRecoverTime;        /* 0xB8 暴走からヤクモノが復帰する時間[s] */
} BG1000Info;                   /* 0xBC */

/* BG3000 (floating islands, conveyor belts, springboards, the rotating island): 13 f32, dumper BG3000_PrintInfo; tables
 * BG3000_InfoNormal (yakumono == 1) / BG3000_InfoIntense; edited by the GameMenu::Field::BG3000 page
 * (__ct__Q38GameMenu5Field6BG3000Fv). */
typedef struct BG3000Info {
    f32 islandBobPeriod;        /* 0x00 浮島上下周期[f] */
    f32 islandShakeAmp;         /* 0x04 浮島振動振幅[m] (menu: 浮島上下振幅[m]) */
    f32 islandSwitchHeight;     /* 0x08 浮島スイッチ反応高度[m] */
    f32 islandJumpSpeed;        /* 0x0C 浮島ジャンプ上昇速度[km/h] */
    f32 conveyorSpeedCoef;      /* 0x10 ベルトコンベア速度係数 */
    f32 conveyorSlopeCoef;      /* 0x14 ベルトコンベアによる登坂影響係数 */
    f32 springboardSpring;      /* 0x18 跳ね板バネ係数 */
    f32 springboardShakeTime;   /* 0x1C 跳ね板振動時間[f] */
    f32 springboardWeight;      /* 0x20 跳ね板ウエイト */
    f32 springboardKirbyWeight; /* 0x24 跳ね板カービィウエイト */
    f32 springboardJumpSpeed;   /* 0x28 跳ね板ジャンプ上昇速度[km/h] */
    f32 spinIslandSpeed;        /* 0x2C 回転島回転速度[Deg/f] */
    f32 spinIslandReverseOk;    /* 0x30 回転島逆回転数許可 */
} BG3000Info;                   /* 0x34 */

/* BG4000 (the volcano course): 33 f32, dumper BG4000_PrintInfo; tables BG4000_InfoNormal (yakumono == 1) / BG4000_InfoIntense. */
typedef struct BG4000Info {
    f32 smallEruptWait;         /* 0x00 次の小噴火までの待ち時間[f] */
    f32 smallEruptsPerBig;      /* 0x04 大噴火までの小噴火回数 */
    f32 bigEruptBombMin;        /* 0x08 大噴火時の火山弾発生最小数 */
    f32 bigEruptBombMax;        /* 0x0C 大噴火時の火山弾発生最大数 */
    f32 bigEruptChainRate;      /* 0x10 大噴火の連動噴火確率[%] */
    f32 smallEruptShakeRate;    /* 0x14 小噴火揺れの確率[%] */
    f32 smallEruptBombRate;     /* 0x18 小噴火で火山弾が出現する確率[%] */
    f32 bombHitsToVanish;       /* 0x1C 火山弾が消滅するまでのヒット数 */
    f32 bombMinSpeedXZ;         /* 0x20 火山弾の初速(x,z)最低スピード[km/h] */
    f32 bombMaxSpeedXZ;         /* 0x24 火山弾の初速(x,z)最高スピード[km/h] */
    f32 bombMinSpeedY;          /* 0x28 火山弾の初速ｙ最低スピード[km/h] */
    f32 bombMaxSpeedY;          /* 0x2C 火山弾の初速ｙ最高スピード[km/h] */
    f32 ventRateCoef;           /* 0x30 炎／水蒸気の発生確率係数[%] */
    f32 steamVsFlameRate;       /* 0x34 炎に対する水蒸気の発生確率[%] */
    f32 steamMaxTime;           /* 0x38 水蒸気の発生最大時間[f] */
    f32 steamMinTime;           /* 0x3C 水蒸気の発生最小時間[f] */
    f32 steamPowerH;            /* 0x40 水蒸気の強さ（横） */
    f32 steamPowerV;            /* 0x44 水蒸気の強さ（縦） */
    f32 steamHitRadius;         /* 0x48 水蒸気の当り半径[m] */
    f32 steamHitHeightH;        /* 0x4C 水蒸気の当り高さ（横）[m] */
    f32 steamHitHeightV;        /* 0x50 水蒸気の当り高さ（縦）[m] */
    f32 shortcutSpeed;          /* 0x54 ショートカットの速度[f] */
    f32 flameMaxTime;           /* 0x58 炎の発生最大時間[f] */
    f32 flameMinTime;           /* 0x5C 炎の発生最小時間[f] */
    f32 flameHitRadius;         /* 0x60 炎の当り半径[m] */
    f32 flameHitHeightH;        /* 0x64 炎の当り高さ（横）[m] */
    f32 flameHitHeightV;        /* 0x68 炎の当り高さ（縦）[m] */
    f32 flameHitRiseSpeed;      /* 0x6C 炎によるやられ上昇速度[km/h] */
    f32 flameHitStun;           /* 0x70 炎によるやられ硬直時間[f] */
    f32 flameHitInvincible;     /* 0x74 炎によるやられ無敵時間[f] */
    f32 bigEruptLavaMax;        /* 0x78 大噴火時の溶岩弾発生最大数 */
    f32 bigEruptLavaMin;        /* 0x7C 大噴火時の溶岩弾発生最小数 */
    f32 lavaRate;               /* 0x80 通常時の溶岩弾発生確率[%] */
} BG4000Info;                   /* 0x84 */

/* BG5000 (the river / sea / waterfall course): 19 f32, dumper BG5000_PrintInfo; tables BG5000_InfoNormal (yakumono ==
 * 1) / BG5000_InfoIntense. */
typedef struct BG5000Info {
    f32 riverDragFast;          /* 0x00 通常時の川の流れ抵抗(速)[km/h] */
    f32 riverDragMid;           /* 0x04 通常時の川の流れ抵抗(中)[km/h] */
    f32 riverDragSlow;          /* 0x08 通常時の川の流れ抵抗(遅)[km/h] */
    f32 riverPushDragFast;      /* 0x0C プッシュ時の川の流れ抵抗(速)[km/h] */
    f32 riverPushDragMid;       /* 0x10 プッシュ時の川の流れ抵抗(中)[km/h] */
    f32 riverPushDragSlow;      /* 0x14 プッシュ時の川の流れ抵抗(遅)[km/h] */
    f32 seaDragSmall;           /* 0x18 海の流れ抵抗（小）[km/h] */
    f32 seaDragMid;             /* 0x1C 海の流れ抵抗（中）[km/h] */
    f32 seaDragLarge;           /* 0x20 海の流れ抵抗（大）[km/h] */
    f32 seaAccelCoef;           /* 0x24 海での加速係数 */
    f32 seaAnimRate;            /* 0x28 海のアニメーション再生レート */
    f32 seaCalmMinFrames;       /* 0x2C 海の凪状態最小フレーム数[f] */
    f32 seaCalmMaxFrames;       /* 0x30 海の凪状態最大フレーム数[f] */
    f32 waveSmallFreq;          /* 0x34 波（小）の発生頻度 */
    f32 waveMidFreq;            /* 0x38 波（中）の発生頻度 */
    f32 waveLargeFreq;          /* 0x3C 波（大）の発生頻度 */
    f32 plungePoolRadius;       /* 0x40 滝壷有効半径[m] */
    f32 plungePoolHoldTime;     /* 0x44 滝壷巻き込まれ時間[f] */
    f32 plungePoolThrowTime;    /* 0x48 滝壷飛ばされ時間[f] */
} BG5000Info;                   /* 0x4C */

/* BG8000 (the space course: grind rails 1..3, each with an A and a B rail, and breakable pillars): 49 f32, dumper
 * BG8000_PrintInfo; tables BG8000_InfoNormal (yakumono == 1) / BG8000_InfoIntense. The dumper prints every rail value
 * with its own label, so the rails are flat members. */
typedef struct BG8000Info {
    f32 spaceAnimRate;          /* 0x00 背景の宇宙アニメーション再生レート */
    f32 railAvgWait;            /* 0x04 グラインドレールの平均出現待機フレーム[f] */
    f32 rail1ARate;             /* 0x08 グラインドレール１でＡが選択される確率[%] */
    f32 rail2ARate;             /* 0x0C グラインドレール２でＡが選択される確率[%] */
    f32 rail3ARate;             /* 0x10 グラインドレール３でＡが選択される確率[%] */
    f32 railMaxCount;           /* 0x14 グラインドレールの同時最大出現数 */
    f32 railOpenMaxTime;        /* 0x18 グラインドレールのオープン状態最大時間[f] */
    f32 railOpenMinTime;        /* 0x1C グラインドレールのオープン状態最小時間[f] */
    f32 rail1AMaxSpeed;         /* 0x20 グラインドレール１Ａでの最高速度[km/h] */
    f32 rail1AMinSpeed;         /* 0x24 グラインドレール１Ａでの最低速度[km/h] */
    f32 rail1ADecel;            /* 0x28 グラインドレール１Ａでの速度減少率[%] */
    f32 rail1AAccel;            /* 0x2C グラインドレール１Ａでの加速度[m/f/f] */
    f32 rail1APushAccel;        /* 0x30 グラインドレール１Ａでのプッシュ時加速度[m/f/f] */
    f32 rail1APushSpeed;        /* 0x34 グラインドレール１Ａプッシュ増加速度[km/h] */
    f32 rail1BMaxSpeed;         /* 0x38 グラインドレール１Ｂでの最高速度[km/h] */
    f32 rail1BMinSpeed;         /* 0x3C グラインドレール１Ｂでの最低速度[km/h] */
    f32 rail1BDecel;            /* 0x40 グラインドレール１Ｂでの速度減少率[%] */
    f32 rail1BAccel;            /* 0x44 グラインドレール１Ｂでの加速度[m/f/f] */
    f32 rail1BPushAccel;        /* 0x48 グラインドレール１Ｂでのプッシュ時加速度[m/f/f] */
    f32 rail1BPushSpeed;        /* 0x4C グラインドレール１Ｂプッシュ増加速度[km/h] */
    f32 rail2AMaxSpeed;         /* 0x50 グラインドレール２Ａでの最高速度[km/h] */
    f32 rail2AMinSpeed;         /* 0x54 グラインドレール２Ａでの最低速度[km/h] */
    f32 rail2ADecel;            /* 0x58 グラインドレール２Ａ速度減少率[%] */
    f32 rail2AAccel;            /* 0x5C グラインドレール２Ａでの加速度[m/f/f] */
    f32 rail2APushAccel;        /* 0x60 グラインドレール２Ａでのプッシュ時加速度[m/f/f] */
    f32 rail2APushSpeed;        /* 0x64 グラインドレール２Ａでのプッシュ増加速度[km/h] */
    f32 rail2BMaxSpeed;         /* 0x68 グラインドレール２Ｂでの最高速度[km/h] */
    f32 rail2BMinSpeed;         /* 0x6C グラインドレール２Ｂでの最低速度[km/h] */
    f32 rail2BDecel;            /* 0x70 グラインドレール２Ｂ速度減少率[%] */
    f32 rail2BAccel;            /* 0x74 グラインドレール２Ｂでの加速度[m/f/f] */
    f32 rail2BPushAccel;        /* 0x78 グラインドレール２Ｂでのプッシュ時加速度[m/f/f] */
    f32 rail2BPushSpeed;        /* 0x7C グラインドレール２Ｂでのプッシュ増加速度[km/h] */
    f32 rail3AMaxSpeed;         /* 0x80 グラインドレール３Ａでの最高速度[km/h] */
    f32 rail3AMinSpeed;         /* 0x84 グラインドレール３Ａでの最低速度[km/h] */
    f32 rail3ADecel;            /* 0x88 グラインドレール３Ａ速度減少率[%] */
    f32 rail3AAccel;            /* 0x8C グラインドレール３Ａでの加速度[m/f/f] */
    f32 rail3APushAccel;        /* 0x90 グラインドレール３Ａでのプッシュ時加速度[m/f/f] */
    f32 rail3APushSpeed;        /* 0x94 グラインドレール３Ａでのプッシュ増加速度[km/h] */
    f32 rail3BMaxSpeed;         /* 0x98 グラインドレール３Ｂでの最高速度[km/h] */
    f32 rail3BMinSpeed;         /* 0x9C グラインドレール３Ｂでの最低速度[km/h] */
    f32 rail3BDecel;            /* 0xA0 グラインドレール３Ｂ速度減少率[%] */
    f32 rail3BAccel;            /* 0xA4 グラインドレール３Ｂでの加速度[m/f/f] */
    f32 rail3BPushAccel;        /* 0xA8 グラインドレール３Ｂでのプッシュ時加速度[m/f/f] */
    f32 rail3BPushSpeed;        /* 0xAC グラインドレール３Ｂでのプッシュ増加速度[km/h] */
    f32 pillarAvgWait;          /* 0xB0 柱の平均待機フレーム[f] */
    f32 pillarMaxCount;         /* 0xB4 柱の同時出現数 */
    f32 pillarBreakSpeed;       /* 0xB8 柱の破壊可能速度[km/h] */
    f32 pillarBreakHitStop;     /* 0xBC 柱の破壊によるヒットストップ[f] */
    f32 pillarBreakTurnAngle;   /* 0xC0 柱の破壊による方向修正角度[Deg] */
} BG8000Info;                   /* 0xC4 */

#include "game/a2d_hermitcurve.h" /* HermitCurveCP moved there */

#include "game/a2d_linearcurve.h" /* LinearCurveCP / LinearCurve and their helpers moved there */

/* One named curve of the tuning table RumbleInfo_CurveTable (a2d_rumbleinfo.cpp): its Japanese label (printed as the "/// %s" comment),
 * the C name the dump gives the table ("pushCurve", ..), the capacity in keys and the keys. */
typedef struct LinearCurveDesc {
    char* label;
    char* name;
    s32 n;
    LinearCurveCP* curve;
} LinearCurveDesc;

extern "C" LinearCurve RumbleInfo_GetByName(void* self, const char* name);  /* RumbleInfo_GetByName: RumbleInfo_CurveTable's curve by label */

/* BGA000 (the machine course): 0xC8, dumper BGA000_PrintInfo; tables BGA000_InfoNormal (yakumono == 1) / BGA000_InfoIntense. */
typedef struct BGA000Info {
    f32 bigGearDecel;           /* 0x00 ビッグギアの自動減速度 */
    f32 bigGearPushPlayerRate;  /* 0x04 ビッグギアのプッシュ時プレイヤー速度の加算率[%] */
    f32 bigGearPushGearRate;    /* 0x08 ビッグギアのプッシュ時ギア速度の乗算率[%] */
    f32 bigGearFloorSpeedCoef;  /* 0x0C ビッグギア床速度係数 */
    f32 bigGearMaxSpeed;        /* 0x10 ビッグギア最高速度 */
    f32 bigSubGearRatio;        /* 0x14 ビッグ補助ギアのギア比 */
    f32 yGearHitSpeedRate;      /* 0x18 Y軸ギアの衝突時ギア速度の加算率[%] */
    f32 yGearARatio;            /* 0x1C Y軸ギアA(下)のギア比 */
    f32 yGearBRatio;            /* 0x20 Y軸ギアB(中)のギア比 */
    f32 yGearCRatio;            /* 0x24 Y軸ギアC(上)のギア比 */
    f32 zGearFloorSpeedCoef;    /* 0x28 Z軸ギア床速度係数 */
    f32 zGearAARatio;           /* 0x2C Z軸ギアAAのギア比 */
    f32 zGearABRatio;           /* 0x30 Z軸ギアABのギア比 */
    f32 zGearBARatio;           /* 0x34 Z軸ギアBAのギア比 */
    f32 zGearBBRatio;           /* 0x38 Z軸ギアBBのギア比 */
    f32 zGearBCRatio;           /* 0x3C Z軸ギアBCのギア比 */
    f32 propellerWind;          /* 0x40 プロペラの風力[km/h] */
    HermitCurveCP propellerWindDir[5]; /* 0x44 プロペラのカービィ方向による風力補正[%] (a curve, printed point by point) */
    f32 propellerARadius;       /* 0x80 プロペラAの半径[m] */
    f32 propellerBRadius;       /* 0x84 プロペラBの半径[m] */
    f32 propellerCRadius;       /* 0x88 プロペラCの半径[m] */
    f32 propellerAHeight;       /* 0x8C プロペラA風力の高さ[m] */
    f32 propellerBHeight;       /* 0x90 プロペラB風力の高さ[m] */
    f32 propellerCHeight;       /* 0x94 プロペラC風力の高さ[m] */
    f32 bladeShardMinSpeedH;    /* 0x98 ハネ破片の最低水平初速度[km/h] */
    f32 bladeShardMaxSpeedH;    /* 0x9C ハネ破片の最高水平初速度[km/h] */
    f32 bladeShardMinSpeedV;    /* 0xA0 ハネ破片の最低垂直初速度[km/h] */
    f32 bladeShardMaxSpeedV;    /* 0xA4 ハネ破片の最高垂直初速度[km/h] */
    f32 bladeShardGravityScale; /* 0xA8 ハネ破片の重力加速度倍率 */
    f32 bladeBreakSpeed;        /* 0xAC ハネ破壊速度[km/h] */
    f32 bladeBreakHitStop;      /* 0xB0 ハネ破壊ヒットストップ[f] */
    f32 bladeCount;             /* 0xB4 ハネ出現枚数 */
    f32 bladeRespawnTime;       /* 0xB8 次のハネが発生するまでの時間[f] */
    f32 gearSoundSpeedCoef[3];  /* 0xBC ギア駆動音に対するギア速度係数 (printed as one row, the lowest speed of the low / mid / high sound) */
} BGA000Info;                   /* 0xC8 */

extern "C" {
BG0000Info* BG0000_GetInfo(void);          /* CourseFactory::yakumono == 1 ? BG0000_InfoNormal : BG0000_InfoIntense */
BG0000Info* BG0000_GetInfoByIndex(u32 i);         /* i == 0 ? BG0000_InfoNormal : BG0000_InfoIntense */
void BG0000_PrintInfo(BG0000Info* info);     /* the dumper */
BG1000Info* BG1000_GetInfo(void);          /* CourseFactory::yakumono == 1 ? BG1000_InfoNormal : BG1000_InfoIntense */
BG1000Info* BG1000_GetInfoByIndex(u32 i);         /* i == 0 ? BG1000_InfoNormal : BG1000_InfoIntense */
void BG1000_PrintInfo(BG1000Info* info);     /* the dumper */
BGA000Info* BGA000_GetInfo(void);          /* CourseFactory::yakumono == 1 ? BGA000_InfoNormal : BGA000_InfoIntense */
BGA000Info* BGA000_GetInfoByIndex(u32 i);         /* i == 0 ? BGA000_InfoNormal : BGA000_InfoIntense */
void BGA000_PrintInfo(BGA000Info* info);     /* the dumper */
BG3000Info* BG3000_GetInfo(void);          /* CourseFactory::yakumono == 1 ? BG3000_InfoNormal : BG3000_InfoIntense */
BG3000Info* BG3000_GetInfoByIndex(u32 i);         /* i == 0 ? BG3000_InfoNormal : BG3000_InfoIntense */
void BG3000_PrintInfo(BG3000Info* info);     /* the dumper */
BG4000Info* BG4000_GetInfo(void);          /* CourseFactory::yakumono == 1 ? BG4000_InfoNormal : BG4000_InfoIntense */
BG4000Info* BG4000_GetInfoByIndex(u32 i);         /* i == 0 ? BG4000_InfoNormal : BG4000_InfoIntense */
void BG4000_PrintInfo(BG4000Info* info);     /* the dumper */
BG5000Info* BG5000_GetInfo(void);          /* CourseFactory::yakumono == 1 ? BG5000_InfoNormal : BG5000_InfoIntense */
BG5000Info* BG5000_GetInfoByIndex(u32 i);         /* i == 0 ? BG5000_InfoNormal : BG5000_InfoIntense */
void BG5000_PrintInfo(BG5000Info* info);     /* the dumper */
BG8000Info* BG8000_GetInfo(void);          /* CourseFactory::yakumono == 1 ? BG8000_InfoNormal : BG8000_InfoIntense */
BG8000Info* BG8000_GetInfoByIndex(u32 i);         /* i == 0 ? BG8000_InfoNormal : BG8000_InfoIntense */
void BG8000_PrintInfo(BG8000Info* info);     /* the dumper */
extern LinearCurveDesc RumbleInfo_CurveTable[23];   /* a2d_rumbleinfo.cpp; the last row is {0} */
char* RumbleInfo_GetLabel(struct RumbleInfo* self, s32 i);  /* RumbleInfo_CurveTable[i].label */
}

#endif
