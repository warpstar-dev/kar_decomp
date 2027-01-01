#ifndef _GAME_A2D_KIRBYFOLDER_H_
#define _GAME_A2D_KIRBYFOLDER_H_

/* WidgetKirbyFolder ("カービィ設定"): the debug menu's page of the Kirby settings. A row edits the KirbyPerform value
 * (game/a2d_kirby.h) or the KirbyMgr switch of its name; the Japanese is its label. */

#include "game/a2d_curveedit.h"
#include "game/a2d_menufolder.h"

struct KirbyPerformBasic;
struct KirbyPerformStarSlip;
struct KirbyPerformBlast;
struct KirbyPerformQuickSpin;

struct WidgetKirbyFolder : WidgetMenuFolder {
    /* one of the four performance sets (idx: the element of KirbyPerform's arrays) */
    struct Set : WidgetMenuFolder {
        struct Basic : WidgetMenuFolder {
            KirbyPerformBasic* tbl;                 /* 0x1AC */
            Basic(char* name, KirbyPerformBasic* tbl, s32 idx);
            ~Basic() {}

            WidgetHermitCurveEditFolder accel, accelTurnFactor, dragForward, dragSide;
            WidgetScale speedLimit;
            WidgetHermitCurveEditFolder turnSpeed, turnFactor, turnFix;
            WidgetScale wallDecelTime;
            WidgetHermitCurveEditFolder wallAccelFix;
            WidgetScale wallAngleFixTime;
            WidgetHermitCurveEditFolder wallAngleFix, wallReflect;
        };

        struct StarSlip : WidgetMenuFolder {
            u32 x1AC;                               /* no writer or reader found */
            KirbyPerformStarSlip* tbl;              /* 0x1B0 */
            StarSlip(char* name, KirbyPerformStarSlip* tbl, s32 idx);
            ~StarSlip() {}

            WidgetHermitCurveEditFolder accel;
            WidgetScale activeTime, suction, shootSpeed, airDrag, life;
            WidgetHermitCurveEditFolder starPerSpeed, starPerTurn, starPerDashTime, spreadPerDashTime;
        };

        struct Blast : WidgetMenuFolder {
            u32 x1AC;                               /* no writer or reader found */
            KirbyPerformBlast* tbl;                 /* 0x1B0 */
            Blast(char* name, KirbyPerformBlast* tbl, s32 idx);
            ~Blast() {}

            WidgetScale radius, spreadTime;
            WidgetHermitCurveEditFolder blowForce, blowAccelFix;
        };

        struct QuickSpin : WidgetMenuFolder {       /* a row per value from spinTime on */
            u32 x1AC;                               /* no writer or reader found */
            KirbyPerformQuickSpin* tbl;             /* 0x1B0 */
            QuickSpin(char* name, KirbyPerformQuickSpin* tbl, s32 idx);
            ~QuickSpin() {}

            WidgetScale spinTime, invincibleStart, invincibleTime, spinCount, attackRadius, offsetZ, blowSpeed,
                blowStun, hitSpinCount, hitStop;
        };
        Set(char* name, s32 idx);
        ~Set() {}

        Basic basicNormal;                          /* 0x01AC ノーマル時設定 */
        Basic basicPush;                            /* 0x29E0 プッシュ時設定 */
        WidgetHermitCurveEditFolder chargeSpeed;
        WidgetScale airPushAccel, dashTime;
        WidgetHermitCurveEditFolder dashAddSpeed, dashAddSpeedFix, dashFactor, dashAngleFix;
        WidgetScale pushRepeatTime, pushRepeatDecel;
        StarSlip starSlip;
        Blast blast;
        QuickSpin quickSpin;
        WidgetScale mashRecover, hitSpeedKeep;
    };

    /* KirbyMgr::forceBoost and its value */
    struct ForceBoost : WidgetMenuItemBox {
        ForceBoost();
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetButton button;                        /* 0x044 */
        WidgetScalePlain scale;                     /* 0x104 */
    };

    /* KirbyMgr::forceRank and its value */
    struct ForceRank : WidgetMenuItemBox {
        ForceRank();
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetButton button;                        /* 0x044 */
        WidgetScalePlain scale;                     /* 0x104 */
    };

    /* moves the first player's Kirby while its button is on */
    struct KirbyPos : WidgetMenuItemBox {
        KirbyPos(char* name);
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetButtonLabel label;                    /* 0x044 */
        WidgetScalePlain posX, posY, posZ;          /* 0x094 */
        WidgetScalePlain angle;                     /* 0x22C degrees about the y axis */
    };
    WidgetKirbyFolder();
    ~WidgetKirbyFolder() {}
    virtual void Update(Window* window, s32 x, s32 y);

    WidgetButtonSet ignoreCamera;           /* 0x1AC カメラ無視 (per player) */
    WidgetButtonSet cpuActive;              /* 0x244 CPU作動 (per player) */
    WidgetButtonSet playSE;                 /* 0x2DC SE再生 (per player) */
    Set normalSet, boostSet;                /* 0x374 通常性能, ブースト性能 */
    Set handicapNormalSet, handicapBoostSet; /* ハンデ通常性能, ハンデブースト性能 */
    WidgetHermitCurveEditFolder starTilt;   /* 0x267E4 速度に対するスター傾き */
    WidgetScale starTiltFollow;             /* 0x26B70 スター傾き追従度 */
    WidgetScale kirbyBounce;                /* 0x26C74 カービィ間弾性係数 */
    WidgetHermitCurveEditFolder rearSpin;   /* 0x26D78 速度に対する追突スピン */
    WidgetHermitCurveEditFolder rearSpinFix; /* 0x27104 角度に対する追突スピン */
    WidgetScale rearSideSpeed;              /* 0x27490 追突時横方向速度[km/h] */
    WidgetHermitCurveEditFolder topLerpNormal; /* 0x27594 通常ブースト度合い */
    WidgetHermitCurveEditFolder topLerpStrong; /* 0x27920 強めブースト度合い */
    ForceBoost forceBoost;                  /* 0x27CAC */
    ForceRank forceRank;                    /* 0x27E38 */
    WidgetScale scale;                      /* 0x27FC4 カービィ基本サイズスケール */
    WidgetScale collRadius;                 /* 0x280C8 カービィ衝突球半径 */
    WidgetScale gravity;                    /* 0x281CC 通常時重力加速度[m/s/s] */
    WidgetScale vertDamp;                   /* 0x282D0 通常走行時垂直方向速度減衰率 */
    WidgetScale groundHeight;               /* 0x283D4 接地判定高さ[m] */
    WidgetScale hitGravity;                 /* 0x284D8 やられ時重力加速度[m/s/s] */
    WidgetScale hitDamp;                    /* 0x285DC やられ時速度減衰率 */
    WidgetScale hitGroundBounce;            /* 0x286E0 やられ時弾性係数 */
    WidgetScale hitGroundFriction;          /* 0x287E4 やられ時摩擦係数 */
    WidgetScale hitBounceMinSpeed;          /* 0x288E8 やられバウンド下限速度[km/h] */
    WidgetHermitCurveEditFolder hitSpeedLimit; /* 0x289EC やられ速度リミッタ */
    WidgetScale wallReflectSpeedLimit;      /* 0x28D78 壁反射速度リミッタ[km/h] */
    WidgetScale wallHitStop;                /* 0x28E7C 壁衝突時ヒットストップ[f] */
    WidgetScale hitStopMinWallSpeed;        /* 0x28F80 ヒットストップ最低壁衝突速度[km/h] */
    WidgetScale hitStopMinWallAngle;        /* 0x29084 ヒットストップ最低壁衝突角度[deg] */
    WidgetButton starSlip;                  /* 0x29188 スタースリップ (on/off) */
    WidgetButton blast;                     /* 0x29248 ブラスト (on/off) */
    WidgetButton showArrow;                 /* 0x29308 矢印表示 */
    WidgetHermitCurveEditFolder stick;      /* 0x293C8 スティック設定 (the AutoRepeat stick curve, 3 keys) */
    WidgetButtonSet radioControl;           /* 0x29754 ラジコン操作 (per player) */
    KirbyPos kirbyPos;                      /* 0x297EC カービィ移動 */
};

#endif
