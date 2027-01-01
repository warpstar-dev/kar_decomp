#ifndef _GAME_A2D_ALLITEM_H_
#define _GAME_A2D_ALLITEM_H_

/* WidgetAllItemFolder ("アイテム設定"): the debug menu's page of the item settings, a row per item kind that opens the kind's own
 * folder and holds its switch and its spawn values (game/a2d_topride.h). */

#include "game/a2d_curveedit.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_sector.h"
#include "game/a2d_topride.h"
#include "game/a2d_kirby.h"
#include "game/kar_vecops.h"

inline const u32& minu(const u32& a, const u32& b) { return (a < b) ? a : b; }

/* the row of an item kind */
template <class T>
struct WidgetItem : WidgetMenuItemBox {
    WidgetItem(s32 kind, u32* sharedRow);
    ~WidgetItem() {}
    virtual void Update(Window* window, s32 x, s32 y);

    u32* sharedRow;                         /* 0x44 WidgetAllItemFolder::sharedRow: the open row leaves its cursor there for the others */
    T kind;                                 /* 0x48 the kind's folder */
    s32 idx;                                /* the item kind */
    WidgetButtonLabel label;                /* on: the kind can appear (ItemMgr::enabledKinds) */
    kar::auto_ptr<WidgetScalePlain> rows[4];                    /* the spawn probability per race place (spawn()[0..3]) */
    kar::auto_ptr<WidgetScalePlain> kusdamaProb, maxOnCourse;   /* spawn()[4], [5] */
};

template <class T>
void WidgetItem<T>::Update(Window* window, s32 x, s32 y)
{
    WidgetMenuItemBox::Update(window, x, y);
    GetItemMgr()->enabledKinds.set(idx, label.on);
    if (selected) {
        if (dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(6)) {
            ResultRoute r(dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head)->GetPos());
            ItemMgr_Spawn(GetItemMgr(), idx, ResultRoute(r.offset, 15.0f + r.route_dist).pos + Vec(0.0f, 5.0f, 0.0f), Vec(0.0f, 0.0f, 0.0f), 0, 1);
        }
        *sharedRow = index;
    } else {
        index = *sharedRow;
    }
}

/* one spawn place: its curve and its rate */
struct WidgetProb : WidgetMenuItemBox {
    WidgetProb(char* name, s32 place, u32* sharedRow);
    ~WidgetProb() {}
    virtual void Update(Window* window, s32 x, s32 y)
    {
        WidgetMenuItemBox::Update(window, x, y);
        if (selected)
            *sharedRow = index;
        else
            index = minu(*sharedRow, last);
    }

    u32* sharedRow;                         /* 0x044 */
    WidgetConstantCurveEditFolder curve;    /* 0x048 common.placeCurve */
    WidgetScale rate;                       /* 0x3D4 common.placeRate */
    static u32 last;                        /* its last row, 1 */
};

/* A row takes the name of the value it edits. time / holdTime / stunTime / stopTime have a row per performance set (Normal, Boost,
 * HandicapNormal, HandicapBoost); the Gikonoko and Drill have one per hit on the
 * same Kirby (KirbyCrush::hitCount: First, Second, Third and later). */
struct WidgetAllItemFolder : WidgetMenuFolder {
    struct Hammer : WidgetMenuFolder {
        Hammer();
        ~Hammer() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->hammer.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, spinEase, spinDecel,
            spinMaxSpeed, hitRadius, knockSpeed, knockAngle, knockStun, hitSpinYaw, hitSpinPitch, hitStop;
    };

    struct Debron : WidgetMenuFolder {
        Debron();
        ~Debron() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->debron.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, accelScale, holdTimeNormal,
            holdTimeBoost, holdTimeHandicapNormal, holdTimeHandicapBoost, hitStop, viewScale, starTiltScale;
    };

    struct SpeedUp : WidgetMenuFolder {
        SpeedUp();
        ~SpeedUp() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->speedUp.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, accelScale;
    };

    struct SpeedDown : WidgetMenuFolder {
        SpeedDown();
        ~SpeedDown() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->speedDown.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, accelScale, passRadius,
            passTireTime;
    };

    struct Footbas : WidgetMenuFolder {
        Footbas();
        ~Footbas() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->footbas.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, radiusScale, knockScale,
            spinCharge, spinTime, invincibleStart, invincibleTime, spinCount, knockSpeed, knockStun, hitSpin, hitStop;
    };

    struct ChargeUp : WidgetMenuFolder {
        ChargeUp();
        ~ChargeUp() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->chargeUp.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, chargeSpeedScale,
            dashAccelScale, chargeDashTime;
    };

    struct Candy : WidgetMenuFolder {
        Candy();
        ~Candy() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->candy.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, accelScale, hitRadius,
            knockSpeed, knockStun, hitSpin, hitStop;
    };

    struct Gikonoko : WidgetMenuFolder {
        Gikonoko();
        ~Gikonoko() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->gikonoko.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, cylRadius, cylLength, hitStop,
            knockSpeedFirst, knockSpeedSecond, knockSpeedThird, knockAngleFirst, knockAngleSecond, knockAngleThird,
            knockStunFirst, knockStunSecond, knockStunThird, hitSpinYawFirst, hitSpinYawSecond, hitSpinYawThird,
            hitSpinPitchFirst, hitSpinPitchSecond, hitSpinPitchThird;
    };

    struct Drill : WidgetMenuFolder {
        Drill();
        ~Drill() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->drill.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, hitTimeLoss, cylRadius,
            cylLength, hitStop, knockSpeedFirst, knockSpeedSecond, knockSpeedThird, knockAngleFirst, knockAngleSecond,
            knockAngleThird, knockStunFirst, knockStunSecond, knockStunThird, knockAngleJitterFirst,
            knockAngleJitterSecond, knockAngleJitterThird, hitSpinYawFirst, hitSpinYawSecond, hitSpinYawThird,
            hitSpinPitchFirst, hitSpinPitchSecond, hitSpinPitchThird;
    };

    struct Coolen : WidgetMenuFolder {
        Coolen();
        ~Coolen() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->coolen.scale; }

        WidgetScale life, timeNormal, timeBoost, timeHandicapNormal, timeHandicapBoost, stunTimeNormal, stunTimeBoost,
            stunTimeHandicapNormal, stunTimeHandicapBoost, cylRadius, cylLength;
    };

    struct Missile : WidgetMenuFolder {
        Missile();
        ~Missile() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->missile.scale; }

        WidgetScale life, speed, turnRate, radius, blastRadius, noHitTime, knockSpeed, knockAngle, knockStun,
            hitSpinYaw, hitSpinPitch, blastTime, knockAngleJitter, homingLaps, blastSlowRate;
    };

    struct Fire : WidgetMenuFolder {
        Fire();
        ~Fire() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->fire.scale; }

        WidgetScale life, fireTime, flameLife, flameSpacing, flameRadius, speedDecay, knockSpeed, knockStun,
            hitSpinYaw, hitSpinPitch, recoverInvincibleTime;
    };

    struct Kusdama : WidgetMenuFolder {
        Kusdama();
        ~Kusdama() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->kusdama.scale; }

        WidgetScale life, itemCount, scatterAngleGrass, scatterSpeedGrass, heightGrass, scatterAngleSand,
            scatterSpeedSand, heightSand, scatterAngleSky, scatterSpeedSky, heightSky, scatterAngleFire,
            scatterSpeedFire, heightFire, scatterAngleLight, scatterSpeedLight, heightLight, scatterAngleWater,
            scatterSpeedWater, heightWater, scatterAngleMetal, scatterSpeedMetal, heightMetal;
    };

    struct Bomb : WidgetMenuFolder {
        Bomb();
        ~Bomb() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->bomb.scale; }

        WidgetScale life, count, launchOfsY, launchOfsZ, launchSpeedMin, launchSpeedMax, launchAngle, gravity,
            speedDecay, blastRadius, knockSpeed, knockAngle, knockStun, hitSpinYaw, hitSpinPitch, blastTime;
    };

    struct Fumdon : WidgetMenuFolder {
        Fumdon();
        ~Fumdon() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->fumdon.scale; }

        WidgetScale life, time, senseRadius, blastRadius, noHitTime, knockSpeed, knockAngle, knockStun, hitSpinYaw,
            hitSpinPitch, blastTime;
    };

    struct Lantern : WidgetMenuFolder {
        Lantern();
        ~Lantern() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->lantern.scale; }

        WidgetScale life, time, brightness;
    };

    struct Mike : WidgetMenuFolder {
        Mike();
        ~Mike() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->mike.scale; }

        WidgetScale life, rippleStart, rippleTime, rippleStrength, stopStart, stopTimeNormal, stopTimeBoost,
            stopTimeHandicapNormal, stopTimeHandicapBoost;
    };

    struct Clacco : WidgetMenuFolder {
        Clacco();
        ~Clacco() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->clacco.scale; }

        WidgetScale life, billboardOfsX, riseFrames, moveFrames, scaleInit, scaleAdd, hoverHeight, hoverOfsXMax,
            hoverOfsZ, zLimit, eyeAngle, reattackRate, attackMax;
    };

    struct Dareyanen : WidgetMenuFolder {
        Dareyanen();
        ~Dareyanen() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->dareyanen.scale; }

        WidgetScale life, time, blinkTime, red, green, blue, colorMulRatio, colorAddRatio;
    };

    struct Smoke : WidgetMenuFolder {
        Smoke();
        ~Smoke() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->smoke.scale; }

        WidgetScale life, smokeTime, smokeCount, smokeSpeed, airDrag, smokeAngle, smokeLife, smokeRadius, stunTime,
            hitSpin;
    };

    struct Piyorin : WidgetMenuFolder {
        Piyorin();
        ~Piyorin() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->piyorin.scale; }

        WidgetScale life, time, chickMoveTime;
    };

    struct Ushiroyurerun : WidgetMenuFolder {
        Ushiroyurerun();
        ~Ushiroyurerun() {}
        static f32* spawn() { return TopRideItem_GetDataBase()->ushiroyurerun.scale; }

        WidgetScale life, time;
    };

    WidgetAllItemFolder(char* name);
    ~WidgetAllItemFolder() {}
    virtual void Update(Window* window, s32 x, s32 y);

    u32 sharedRow;                              /* 0x1AC the cursor row its rows share */
    WidgetScale probScale;                      /* 0x1B0 確率スケール値 (set from ItemMgr::probScale) */
    WidgetProb spawnPlaceFirst, spawnPlaceSecond, spawnPlaceThird, spawnPlaceFourth; /* 0x2B4 一位 .. 四位発生場所 */
    WidgetHermitCurveEditFolder progressCount;  /* 0x1614 進行度合いに対する発生個数修正 (common.progressCurve) */
    WidgetScaleSet courseScale;                 /* 0x19A0 コース別スケール (common.courseScale[7]) */
    WidgetHermitCurveEditFolder boostRadius;    /* 0x1A60 ブーストに対する半径[m] (common.boostRadiusCurve) */
    WidgetScale gravity;                        /* 0x1DEC 重力加速度[m/s/s] */
    WidgetScale speedDecay;                     /* 0x1EF0 速度減衰率 */
    WidgetScale groundFriction;                 /* 0x1FF4 地面摩擦係数 */
    WidgetScale groundElasticity;               /* 0x20F8 地面弾性係数 */
    WidgetButtonLabel invertAll;                /* 0x21FC 出現フラグ全反転 */
    WidgetItem<Hammer> hammer;                  /* 0x224C */
    WidgetItem<Debron> debron;                  /* 0x33E8 */
    WidgetItem<SpeedUp> speedUp;                /* 0x437C */
    WidgetItem<SpeedDown> speedDown;            /* 0x4BF4 */
    WidgetItem<Footbas> footbas;                /* 0x5674 */
    WidgetItem<ChargeUp> chargeUp;              /* 0x6914 */
    WidgetItem<Candy> candy;                    /* 0x7394 */
    WidgetItem<Gikonoko> gikonoko;              /* 0x8120 */
    WidgetItem<Drill> drill;                    /* 0x9ADC */
    WidgetItem<Coolen> coolen;                  /* 0xB8A8 */
    WidgetItem<Missile> missile;                /* 0xC634 */
    WidgetItem<Fire> fire;                      /* 0xD7D0 */
    WidgetItem<Kusdama> kusdama;                /* 0xE55C */
    WidgetItem<Bomb> bomb;                      /* 0xFF18 */
    WidgetItem<Fumdon> fumdon;                  /* 0x111B8 */
    WidgetItem<Lantern> lantern;                /* 0x11F44 */
    WidgetItem<Mike> mike;                      /* 0x124B0 */
    WidgetItem<Clacco> clacco;                  /* 0x13034 */
    WidgetItem<Dareyanen> dareyanen;            /* 0x13FC8 */
    WidgetItem<Smoke> smoke;                    /* 0x14A48 */
    WidgetItem<Piyorin> piyorin;                /* 0x156D0 */
    WidgetItem<Ushiroyurerun> ushiroyurerun;    /* 0x15C3C */
};

#endif
