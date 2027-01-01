#ifndef _GAME_A2D_CPUINFO_H_
#define _GAME_A2D_CPUINFO_H_

/*
 * CpuControlInfo: the CPU rider tuning block, infoDesc (0x804D7F48, 0x1B0; static in the original, named by the dumper string), returned by
 * CpuControl_GetParam. Its dumper CpuControl_PrintInfo prints it as a C initializer ("/// CpuControl情報",
 * "static CpuControlInfo   infoDesc = {"), one Japanese label per member and "{ .. }" rows for the arrays, so the
 * member order and the array sizes come from the dumper; the names translate its labels (originals in the comments).
 * The arrays indexed by CPU type have 9 entries, those indexed by CPU level 5. GameMenu's CPU page (__ct__Q28GameMenu5EnemyFPc)
 * edits it and Update__Q28GameMenu5EnemyFP6Windowll writes the page back.
 */

#include "types.h"

typedef struct CpuControlInfo {
    f32 wallDistConst;          /* 0x000 壁判定用の一定距離を得るための定数 */
    f32 virtualPushSpeed;       /* 0x004 仮想プッシュスピード[km/h] */
    f32 itemReactDist[2];       /* 0x008 アイテム反応距離（最近、最遠）[m] */
    f32 itemReactAngle[3];      /* 0x010 アイテム反応角度（その他、好き、大好き）[deg] */
    f32 attackDist[2];          /* 0x01C 攻撃距離（最近、最遠）[m] */
    f32 attackAngle;            /* 0x024 攻撃角度[deg] */
    f32 missileAttackDist[2];   /* 0x028 ミサイル攻撃距離（最近、最遠）[m] */
    f32 missileAttackAngle;     /* 0x030 ミサイル攻撃角度[deg] */
    f32 bombAttackDist[2];      /* 0x034 ボム攻撃距離（最近、最遠）[m] */
    f32 bombAttackAngle;        /* 0x03C ボム攻撃角度[deg] */
    f32 fleeDist;               /* 0x040 攻撃カービィから逃げる反応距離[m] */
    f32 actionTimer;            /* 0x044 行動確率タイマー[f] */
    f32 cpuType[8];             /* 0x048 ＣＰＵタイプ */
    f32 typePushSpeed[9];       /* 0x068 ＣＰＵタイプ別 プッシュスピード */
    f32 typeAttack[9];          /* 0x08C ＣＰＵタイプ別 攻撃度 */
    f32 typeItem[9];            /* 0x0B0 ＣＰＵタイプ別 アイテム度 */
    f32 typeSpin[9];            /* 0x0D4 ＣＰＵタイプ別 スピン度 */
    f32 cpuLevel[4];            /* 0x0F8 ＣＰＵレベル */
    f32 dumbTime[2];            /* 0x108 バカ最低時間[f]（最低、最高） */
    f32 dumbRate[5];            /* 0x110 バカになる確率[%] */
    f32 quickSpinRate[5];       /* 0x124 クイックスピンする確率[%] */
    f32 attackRate[5];          /* 0x138 攻撃する確率[%] */
    f32 fleeRate[5];            /* 0x14C 逃げる確率[%] */
    f32 itemFocusRate[5];       /* 0x160 アイテム注目率[%] */
    f32 yakumonoFocusRate[5];   /* 0x174 ヤクモノ注目率[%] (course gimmicks) */
    f32 handicapRate[5];        /* 0x188 ハンデ率[%] */
    f32 rankDumbRate[4];        /* 0x19C 順位によるバカになる確立[%] */
    f32 debugCpuPlayer;         /* 0x1AC デバッグ表示用ＣＰＵプレイヤー番号 */
} CpuControlInfo;               /* 0x1B0 */

extern "C" {
CpuControlInfo* CpuControl_GetParam(void);     /* &infoDesc */
void CpuControl_PrintInfo(CpuControlInfo* info); /* the dumper */
}

f32 CpuControl_sin(f32 x);
f32 CpuControl_cos(f32 x);
#endif
