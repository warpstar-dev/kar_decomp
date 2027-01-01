#ifndef _GAME_A2D_GAMEMENU_H_
#define _GAME_A2D_GAMEMENU_H_

/* GameMenu: the "ポーズメニュー" (pause menu) debug scene of GameModeTuning (game/a2d_gamemode.h), its pages, and the two lists of the game
 * history, WidgetClearCheckFlags and WidgetPlayCount. */

#include "game/a2d_allitem.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_commicsign.h"
#include "game/a2d_courseperform.h"
#include "game/a2d_curveedit.h"
#include "game/a2d_filemenu.h"
#include "game/a2d_kirbyfolder.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_gamelists.h"
#include "game/a2d_rumblemgr.h"
#include "game/a2d_sound.h"
#include "game/a2d_widgetcourse.h"
#include "game/a2d_widgetrumble.h"

struct GameHistory {
    enum { FLAG_MAX = 0x78 };
};

struct WidgetPlayCount : WidgetMenuFolder {
    struct WidgetItem : WidgetMenuItemBox {
        WidgetItem(char* name, s16 digits, s16 decimals);
        ~WidgetItem() {}
        virtual void Activate(Window* win, s32 x, s32 y) {}

        WidgetNumber number;                /* 0x44 */
        WidgetLabel label;                  /* 0x8C */
    };
    WidgetPlayCount(char* name);
    ~WidgetPlayCount() {}
    virtual void OnOpen();

    WidgetItem normalRaceTotal, multiRaceTotal, timeAttackGoalTotal, lapTotal, freeLapTotal, winsGrass, winsSand,
        winsSky, winsFire, winsLight, winsWater, winsMetal, lapsGrass, lapsSand, lapsSky, lapsFire, lapsLight,
        lapsWater, lapsMetal, itemsHammer, itemsDebron, itemsSpeedUp, itemsSpeedDown, itemsFootbas, itemsChargeUp,
        itemsCandy, itemsGikonoko, itemsDrill, itemsCoolen, itemsMissile, itemsFire, itemsKusdama, itemsBomb,
        itemsFumdon, itemsLantern, itemsMike, itemsClacco, itemsDareyanen, itemsSmoke, itemsPiyorin,
        itemsUshiroyurerun, noItemGrass, noItemSand, noItemSky, noItemFire, noItemLight, noItemWater, noItemMetal,
        noPushGrass, noPushSand, noPushSky, noPushFire, noPushLight, noPushWater, noPushMetal, noWallLapGrass,
        noWallLapSand, noWallLapSky, noWallLapFire, noWallLapLight, noWallLapWater, noWallLapMetal, doodlebugTotal,
        grindTotal, courseRecord;
};

struct WidgetClearCheckFlags : WidgetMenuFolder {
    struct WidgetItem : WidgetMenuItemBox {
        WidgetItem(u32 no, char* name) : WidgetMenuItemBox("cursor"), number(3), button(false), label(name)
        {
            number.value = no;
            number.font.scale = 0.75f;
            label.font.scale = 0.75f;
            *this << number << button << label;
        }
        ~WidgetItem() {}
        virtual bool GetFlag() { return button.on; }
        virtual void SetFlag(bool on) { button.setOn(on); }
        virtual void Activate(Window* win, s32 x, s32 y) {}

        WidgetNumber number;                /* 0x44 */
        WidgetButtonPlain button;
        WidgetLabel label;
    };
    WidgetClearCheckFlags(char* name);
    ~WidgetClearCheckFlags() {}
    virtual void OnOpen();

    WidgetButtonLabel all;                  /* 0x1AC */
    kar::auto_ptr<WidgetItem> items[GameHistory::FLAG_MAX];     /* 0x1FC */
};

struct GameMenu {
    struct TopMenu : WidgetMenuBox {
        TopMenu();
        ~TopMenu() {}
        virtual void Update(Window* window, s32 x, s32 y);
    };

    struct Camera : WidgetMenuFolder {
        Camera();
        ~Camera() {}
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetSpinBox cameraType;
        WidgetScale pitch, fov, followSpeedH, followSpeedV, zoomInFollow1P, zoomOutFollow1P, frontDist, frontDist1P,
            extraDist, extraRouteWidth;
        WidgetButton fixedCamera;
        WidgetScale targetKirby, closeupPitch, kirbyDist, azimuth, azimuthSpeed, humanExtraDist;
        WidgetScaleSet fixedCameraPos1, fixedCameraPos2;
    };

    struct Enemy : WidgetMenuFolder {
        s32 x1AC;
        Enemy(char* name);
        ~Enemy() {}
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetButton drawPath;
        WidgetScale debugCpuPlayer;
        WidgetScaleSet cpuType, cpuLevel, quickSpinRate, attackRate, fleeRate, itemFocusRate, yakumonoFocusRate,
            handicapRate, dumbRate, dumbTime;
        WidgetScale wallDistConst, virtualPushSpeed;
        WidgetScaleSet itemReactDist, itemReactAngle, attackDist;
        WidgetScale attackAngle;
        WidgetScaleSet missileAttackDist;
        WidgetScale missileAttackAngle;
        WidgetScaleSet bombAttackDist;
        WidgetScale bombAttackAngle, fleeDist;
        WidgetScaleSet rankDumbRate;
        WidgetScale actionTimer;
        WidgetScaleSet typePushSpeed, typeAttack, typeItem, typeSpin;
    };

    struct Field : WidgetMenuFolder {
        struct GroundTop : WidgetMenuFolder {
            struct Ground : WidgetMenuFolder {
                Ground(GroundPerform* perform);
                ~Ground() {}

                WidgetScale frictionNormal, frictionPush, bumpPeriodNormal, bumpPeriodPush, bumpHeightNormal,
                    bumpHeightPush;
            };
            GroundTop(CoursePerform* perform);
            ~GroundTop();

            Ground** arr;                   /* 0x1AC owned: 12 of them */
        };

        struct BG0000 : WidgetMenuFolder {
            BG0000();
            ~BG0000() {}
            virtual void Update(Window* window, s32 x, s32 y)
            {
                if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5))
                    BG0000_PrintInfo(BG0000_GetInfo());
            }

            WidgetScale bombMaxCount, bombGrowTime, bombFuseTime, bombFuseJitter, bombBlinkTime, bombPopMinSpeed,
                bombPopMaxSpeed, bombExplodeTime, bombBlowTime, bombBlowRadius, bombKnockSpeed, bombKnockStun,
                bombKnockAngle, bombHopSpeed, bombHitStop, hitSpinH, hitSpinV, dashPanelCount, dashPanelASpeed,
                dashPanelBSpeed;
        };

        struct BG1000 : WidgetMenuFolder {
            BG1000();
            ~BG1000() {}
            virtual void Update(Window* window, s32 x, s32 y)
            {
                if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5))
                    BG1000_PrintInfo(BG1000_GetInfo());
            }

            WidgetScale floorReactInterval, floorStartCount, floorWarnCount, floorRiseSpeed, floorFallSpeed,
                floorRestoreWait, rockReactInterval, rockBreakCount, rockWarnCount, rockRestoreWait, rockHitSpeed,
                bridgeShake, bridgeFallAccel, bridgeDurability, bridgeSinkWarnCount, bridgeSinkDepth, bridgeSinkSpeed,
                antlionRadius, antlionPull, antlionPullDecay, antlionHoldTime, antlionShortcutRate, antlionBlowbackY1,
                antlionBlowbackY2, antlionBlowbackX, antlionShortcutY1, antlionShortcutY2, antlionShortcutX,
                antlionCpuDangerRadius, wormBiteDist, wormShootDist, wormIdleMin, wormIdleMax, wormBurrowMin,
                wormBurrowMax, wormSuction, wormSuctionRadius, sandShotShadowRadius, sandShotCrashRadius,
                sandShotCrashStun, sandShotCrashSpeed, sandShotSpinCount, yakuRecoverTime;
        };

        struct BG3000 : WidgetMenuFolder {
            BG3000();
            ~BG3000() {}
            virtual void Update(Window* window, s32 x, s32 y)
            {
                if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5))
                    BG3000_PrintInfo(BG3000_GetInfo());
            }

            WidgetScale islandBobPeriod, islandSwitchHeight, islandShakeAmp, islandJumpSpeed, conveyorSpeedCoef,
                conveyorSlopeCoef, springboardSpring, springboardShakeTime, springboardWeight, springboardKirbyWeight,
                springboardJumpSpeed, spinIslandSpeed, spinIslandReverseOk;
        };

        struct BG4000 : WidgetMenuFolder {
            BG4000();
            ~BG4000() {}
            virtual void Update(Window* window, s32 x, s32 y)
            {
                if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5))
                    BG4000_PrintInfo(BG4000_GetInfo());
            }

            WidgetScale smallEruptWait, smallEruptsPerBig, bigEruptBombMin, bigEruptBombMax, bigEruptChainRate,
                smallEruptShakeRate, bombHitsToVanish, smallEruptBombRate, bombMinSpeedXZ, bombMaxSpeedXZ,
                bombMinSpeedY, bombMaxSpeedY, ventRateCoef, steamVsFlameRate, steamMaxTime, steamMinTime, steamPowerH,
                steamPowerV, steamHitRadius, steamHitHeightH, steamHitHeightV, shortcutSpeed, flameMaxTime,
                flameMinTime, flameHitRadius, flameHitHeightH, flameHitHeightV, flameHitRiseSpeed, flameHitStun,
                flameHitInvincible, bigEruptLavaMax, bigEruptLavaMin, lavaRate;
        };

        struct BG5000 : WidgetMenuFolder {
            BG5000();
            ~BG5000() {}
            virtual void Update(Window* window, s32 x, s32 y)
            {
                if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5))
                    BG5000_PrintInfo(BG5000_GetInfo());
            }

            WidgetScale riverDragFast, riverDragMid, riverDragSlow, riverPushDragFast, riverPushDragMid,
                riverPushDragSlow, seaDragSmall, seaDragMid, seaDragLarge, seaAccelCoef, seaAnimRate,
                seaCalmMinFrames, seaCalmMaxFrames, waveSmallFreq, waveMidFreq, waveLargeFreq, plungePoolRadius,
                plungePoolHoldTime, plungePoolThrowTime;
        };

        struct BG8000 : WidgetMenuFolder {
            BG8000();
            ~BG8000() {}
            virtual void Update(Window* window, s32 x, s32 y)
            {
                if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5))
                    BG8000_PrintInfo(BG8000_GetInfo());
            }

            WidgetScale spaceAnimRate, railAvgWait, rail1ARate, rail2ARate, rail3ARate, railMaxCount, railOpenMaxTime,
                railOpenMinTime, rail1AMaxSpeed, rail1AMinSpeed, rail1ADecel, rail1AAccel, rail1APushAccel,
                rail1APushSpeed, rail1BMaxSpeed, rail1BMinSpeed, rail1BDecel, rail1BAccel, rail1BPushAccel,
                rail1BPushSpeed, rail2AMaxSpeed, rail2AMinSpeed, rail2ADecel, rail2AAccel, rail2APushAccel,
                rail2APushSpeed, rail2BMaxSpeed, rail2BMinSpeed, rail2BDecel, rail2BAccel, rail2BPushAccel,
                rail2BPushSpeed, rail3AMaxSpeed, rail3AMinSpeed, rail3ADecel, rail3AAccel, rail3APushAccel,
                rail3APushSpeed, rail3BMaxSpeed, rail3BMinSpeed, rail3BDecel, rail3BAccel, rail3BPushAccel,
                rail3BPushSpeed, pillarAvgWait, pillarMaxCount, pillarBreakSpeed, pillarBreakHitStop,
                pillarBreakTurnAngle;
        };

        struct BGA000 : WidgetMenuFolder {
            BGA000();
            ~BGA000() {}
            virtual void Update(Window* window, s32 x, s32 y)
            {
                if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5))
                    BGA000_PrintInfo(BGA000_GetInfo());
            }

            WidgetScale bigGearDecel, bigGearPushPlayerRate, bigGearPushGearRate, bigGearFloorSpeedCoef,
                bigGearMaxSpeed, bigSubGearRatio, yGearHitSpeedRate, yGearARatio, yGearBRatio, yGearCRatio,
                zGearFloorSpeedCoef, zGearAARatio, zGearABRatio, zGearBARatio, zGearBBRatio, zGearBCRatio,
                propellerWind;
            WidgetHermitCurveEditFolder propellerWindDir;
            WidgetScale propellerARadius, propellerBRadius, propellerCRadius, propellerAHeight, propellerBHeight,
                propellerCHeight, bladeShardMinSpeedH, bladeShardMaxSpeedH, bladeShardMinSpeedV, bladeShardMaxSpeedV,
                bladeShardGravityScale, bladeBreakSpeed, bladeBreakHitStop, bladeCount, bladeRespawnTime,
                gearSoundSpeedCoefLow, gearSoundSpeedCoefMid, gearSoundSpeedCoefHigh;
        };
        Field();
        ~Field() {}
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetButton drawWire, drawRoute;
        WidgetCourseFolder course;          /* 0x032C */
        WidgetScale gravity, wallBounce, wallFriction;
        GroundTop ground;                   /* 0x0800 */
        BG0000 bg0;
        BG1000 bg1;
        BG3000 bg3;
        BG4000 bg4;
        BG5000 bg5;
        BG8000 bg8;
        BGA000 bgA;
    };

    struct Info : WidgetMenuFolder {
        Info();
        ~Info() {}
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetButton perfMeter, grid, debugInfo, drawCursor, drawPanel, drawTimeCount, drawLapTime;
    };

    struct Sound : WidgetMenuFolder {
        struct PitchVolume : WidgetMenuFolder {
            PitchVolume(char* name, f32* values);
            ~PitchVolume() {}

            WidgetScale pitchBase, pitchRate, pitchMax, pitchStep, volumeBase, volumeRate, minSpeed, fadeStep,
                fadeMin, volumeStep;
        };
        Sound();
        ~Sound() {}
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetSpinBox bgm;                  /* 0x01AC "BGM" */
        u32 lastBgm;                        /* 0x0340 the choice played last */
        WidgetSpinBox fgm;                  /* 0x0344 "FGM" */
        u32 lastFgm;                        /* 0x04D8 the choice played last */
        SoundHandle handle;                 /* 0x04DC plays it */
        WidgetButtonSet playMode;
        PitchVolume engine, grindEngine, running, skidNormal, skidPush, rough, rock;
        WidgetScale wallHitVolume, kirbyHitVolume, chargeVolume, spinVolumeS, spinVolumeM, spinVolumeL, dashVolumeS,
            dashVolumeM, dashVolumeL;
    };

    struct RumbleTop : WidgetMenuFolder {
        RumbleTop();
        ~RumbleTop()
        {
            for (u32 i = 0; i < folders.size; i++)
                delete folders.data[i];
        }
        virtual void Update(Window* window, s32 x, s32 y)
        {
            GetRumbleMgr()->setEnabled(enable.plain.isOn());
            if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5))
                RumbleInfo_Print(GetRumbleInfo());
        }

        WidgetButton enable;                /* 0x1AC RumbleMgr::enabled */
        Vector<WidgetRumbleFolder*> folders;    /* 0x26C owned: one per curve of RumbleInfo */
        WidgetHermitCurveEditFolder onCurve, offCurve, offHCurve;
    };

    struct Manpu : WidgetMenuFolder {
        Manpu();
        ~Manpu() {}
        virtual void Update(Window* window, s32 x, s32 y)
        {
            if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5))
                CommicSignInfo_Print(CommicSign_GetParam());
        }

        WidgetScale disable, surpriseScale, surpriseOffsetX, surpriseOffsetY, surpriseTime, mashScale, mashOffsetX,
            mashOffsetY;
    };

    struct QuakeMenu : WidgetMenuFolder {
        QuakeMenu();
        ~QuakeMenu() {}
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetButton shake;
        WidgetScale shakeRate, testCount, testAmp, testDecay;
    };
    GameMenu();
    virtual ~GameMenu() {}
    bool Update();

    bool open;                              /* 0x00004 START opens and closes it; the race runs only while it is closed */
    bool visible;                           /* 0x00005 X hides it while it is open */
    TopMenu top;                            /* 0x00008 */
    kar::auto_ptr<WinTag> panel;            /* 0x0009C the window around top */
    StdWindowMgr winMgr;                    /* 0x000A0 */
    Camera camera;                          /* 0x001A4 */
    WidgetKirbyFolder kirby;                /* 0x01764 */
    Enemy enemy;                            /* 0x2B204 敵プレイヤー設定 */
    Field field;                            /* 0x2CB94 */
    WidgetAllItemFolder allItem;            /* 0x3BBD4 アイテム設定 */
    kar::auto_ptr<WidgetFileFolder> file;   /* 0x51C78 ファイル */
    WidgetClearCheckFlags clearCheck;       /* 0x51C7C クリアチェッカ */
    WidgetPlayCount playCount;              /* 0x52058 カウント集 */
    Info info;                              /* 0x556D4 */
    Sound sound;                            /* 0x55DC0 */
    RumbleTop rumble;                       /* 0x5BF60 */
    Manpu manpu;                            /* 0x5CC7C */
    QuakeMenu quake;                        /* 0x5D648 */
    WidgetButtonLabel quit;                 /* 0x5DCC4 ゲーム終了 */
};

#endif
