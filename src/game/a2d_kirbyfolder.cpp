#include "types.h"
#include "msl/stdlib.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/kar_vec.h"
#include "game/a2d_hermitcurve.h"
#include "game/a2d_linearcurve.h"
#include "game/a2d_math.h"
#include "game/a2d_kirbyfolder.h"
#include "game/a2d_gamelists.h"
#include "game/a2d_kirbylists.h"
#include "game/a2d_autorepeat.h"
#include "game/a2d_controlpolicy.h"
#include "game/a2d_unit.h"
#include "game/a2d_sound.h"
inline TuningControl* GetTuningControl(Kirby* p) { return dynamic_cast<TuningControl*>(p->policy); }
inline AutoRepeat* GetAutoRepeat() { return dynamic_cast<AutoRepeat*>(Singleton<AutoRepeat>::instance); }
inline Stardust* GetStardust() { return dynamic_cast<Stardust*>(Singleton<Stardust>::instance); }
static inline Kirby* getP(u32 i) { return GetKirbyMgr()->players[i].get(); }
WidgetKirbyFolder::WidgetKirbyFolder() : WidgetMenuFolder("カービィ設定"),
      ignoreCamera("カメラ無視", 4),
      cpuActive("CPU作動  ", 4),
      playSE("SE再生   ", 4),
      normalSet("通常性能", 0),
      boostSet("ブースト性能", 1),
      handicapNormalSet("ハンデ通常性能", 2),
      handicapBoostSet("ハンデブースト性能", 3),
      starTilt("速度に対するスター傾き", "横軸は速度[km/h]\n縦軸は傾き修正", Kirby_GetParam()->starTilt.key, countof(Kirby_GetParam()->starTilt.key), 0.0f, 100.0f, 0.0f, 1.0f),
      starTiltFollow("スター傾き追従度", 2, &Kirby_GetParam()->starTiltFollow, 0.0f, 1.0f),
      kirbyBounce("カービィ間弾性係数", 0, &Kirby_GetParam()->kirbyBounce, 0.0f, 100.0f),
      rearSpin("速度に対する追突スピン", "横軸は追突速度[km/h]\n縦軸はスピン角度[deg]", Kirby_GetParam()->rearSpin.key, countof(Kirby_GetParam()->rearSpin.key), 0.0f, 100.0f, 0.0f, 90.0f),
      rearSpinFix("角度に対する追突スピン", "横軸は追突角度[deg]\n縦軸はスピン角度修正", Kirby_GetParam()->rearSpinFix.key, countof(Kirby_GetParam()->rearSpinFix.key), 0.0f, 180.0f, 0.0f, 1.0f),
      rearSideSpeed("追突時横方向速度[km/h]", 0, &Kirby_GetParam()->rearSideSpeed, 0.0f, 100.0f),
      topLerpNormal("通常ブースト度合い", "横軸はトップとの距離[m]\n縦軸は補間割合", Kirby_GetParam()->topLerpNormal.key, countof(Kirby_GetParam()->topLerpNormal.key), 0.0f, 500.0f, 0.0f, 1.0f),
      topLerpStrong("強めブースト度合い", "横軸はトップとの距離[m]\n縦軸は補間割合", Kirby_GetParam()->topLerpStrong.key, countof(Kirby_GetParam()->topLerpStrong.key), 0.0f, 500.0f, 0.0f, 1.0f),
      scale("カービィ基本サイズスケール", 2, &Kirby_GetParam()->scale, 0.01f, 1.0f),
      collRadius("カービィ衝突球半径", 1, &Kirby_GetParam()->collRadius, 0.1f, 5.0f),
      gravity("通常時重力加速度[m/s/s]", 1, &Kirby_GetParam()->gravity, 0.0f, 1000.0f),
      vertDamp("通常走行時垂直方向速度減衰率", 3, &Kirby_GetParam()->vertDamp, 0.0f, 1.0f),
      groundHeight("接地判定高さ[m]", 2, &Kirby_GetParam()->groundHeight, 0.0f, 1.0f),
      hitGravity("やられ時重力加速度[m/s/s]", 1, &Kirby_GetParam()->hitGravity, 0.0f, 1000.0f),
      hitDamp("やられ時速度減衰率", 3, &Kirby_GetParam()->hitDamp, 0.0f, 1.0f),
      hitGroundBounce("やられ時弾性係数", 2, &Kirby_GetParam()->hitGroundBounce, 0.0f, 2.0f),
      hitGroundFriction("やられ時摩擦係数", 2, &Kirby_GetParam()->hitGroundFriction, 0.0f, 2.0f),
      hitBounceMinSpeed("やられバウンド下限速度[km/h]", 2, &Kirby_GetParam()->hitBounceMinSpeed, 0.0f, 10.0f),
      hitSpeedLimit("やられ速度リミッタ", "横軸はやられ開始からの経過時間[f]\n縦軸は速度リミッタ[km/h]", Kirby_GetParam()->hitSpeedLimit.key, countof(Kirby_GetParam()->hitSpeedLimit.key), 0.0f, 240.0f, 0.0f, 1000.0f),
      wallReflectSpeedLimit("壁反射速度リミッタ[km/h]", 0, &Kirby_GetParam()->wallReflectSpeedLimit, 0.0f, 100.0f),
      wallHitStop("壁衝突時ヒットストップ[f]", 0, &Kirby_GetParam()->wallHitStop, 0.0f, 10.0f),
      hitStopMinWallSpeed("ヒットストップ最低壁衝突速度[km/h]", 0, &Kirby_GetParam()->hitStopMinWallSpeed, 0.0f, 100.0f),
      hitStopMinWallAngle("ヒットストップ最低壁衝突角度[deg]", 0, &Kirby_GetParam()->hitStopMinWallAngle, 0.0f, 90.0f),
      starSlip("スタースリップ", false),
      blast("ブラスト", false),
      showArrow("矢印表示", false),
      stick("スティック設定", "横軸は入力\n縦軸は出力", GetAutoRepeat()->GetStickCurveX(), countof(GetAutoRepeat()->GetStickCurveX()), 0.0f, 1.0f, 0.0f, 1.0f),
      radioControl("ラジコン操作", 4),
      kirbyPos("カービィ移動")
{
    for (u32 i = 0; i < 4; i++) {
        if (GetKirbyMgr()->players[i].get() != NULL) {
            Kirby* p = getP(i);
            TuningControl* q = GetTuningControl(p);
            ignoreCamera.set(i, p->cameraTarget);
            cpuActive.set(i, q->useCpu);
            playSE.set(i, p->work.sound.enabled);
            radioControl.set(i, p->IsRadioControl());
        }
    }
    starSlip.plain.setOn(GetStardust()->enabled);
    blast.plain.setOn(GetKirbyMgr()->blast);
    showArrow.plain.setOn(GetKirbyMgr()->showArrow);
    *this << ignoreCamera;
    *this << cpuActive;
    *this << playSE;
    *this << *new WidgetMenuBox::Border("border0");
    *this << normalSet << boostSet << handicapNormalSet << handicapBoostSet << topLerpNormal << topLerpStrong << forceBoost << forceRank;
    *this << *new WidgetMenuBox::Border("border0");
    *this << starTilt;
    *this << starTiltFollow;
    *this << *new WidgetMenuBox::Border("border0");
    *this << kirbyBounce;
    *this << rearSpin;
    *this << rearSpinFix;
    *this << rearSideSpeed;
    *this << *new WidgetMenuBox::Border("border0");
    *this << scale;
    *this << collRadius;
    *this << *new WidgetMenuBox::Border("border0");
    *this << gravity << vertDamp << groundHeight << hitGravity << hitDamp << hitGroundBounce << hitGroundFriction << hitBounceMinSpeed << hitSpeedLimit;
    *this << *new WidgetMenuBox::Border("border0");
    *this << wallReflectSpeedLimit << wallHitStop << hitStopMinWallSpeed << hitStopMinWallAngle;
    *this << *new WidgetMenuBox::Border("border0");
    *this << starSlip << blast << showArrow << stick << radioControl;
    *this << *new WidgetMenuBox::Border("border0");
    *this << kirbyPos;
}
typedef enum SndSel { SEL_A = 1, SEL_B = 2 } SndSel;
static inline void apply(WidgetKirbyFolder* p, Kirby* e, u32 i)
{
    TuningControl* k = GetTuningControl(e);
    e->cameraTarget = p->ignoreCamera.checked.test(i);
    k->useCpu = p->cpuActive.checked.test(i);
    {
        SoundPlayer* g = soundPlayer;
        SoundPlayer_SetChannelMode(g, i, p->cpuActive.checked.test(i) ? SEL_B : SEL_A);
    }
    e->work.sound.enabled = p->playSE.checked.test(i);
    e->radioControl = p->radioControl.checked.test(i);
}
void WidgetKirbyFolder::Update(Window* window, s32, s32)
{
    GetStardust()->setEnabled(starSlip.plain.on);
    GetKirbyMgr()->setBlast(blast.plain.on);
    GetKirbyMgr()->setShowArrow(showArrow.plain.on);
    for (u32 i = 0; i < 4; i++) {
        if (GetKirbyMgr()->players[i].get() != NULL) apply(this, GetKirbyMgr()->players[i].get(), i);
    }
    if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5)) KirbyPerform_Print(Kirby_GetParam());
}
WidgetKirbyFolder::Set::Set(char* name, s32 idx) : WidgetMenuFolder(name),
      basicNormal("ノーマル時設定", &Kirby_GetParam()->basic[0], idx),
      basicPush("プッシュ時設定", &Kirby_GetParam()->basic[1], idx),
      chargeSpeed("チャージ溜まり度[%/s]", "横軸は向きと速度の角度差[deg]\n縦軸はチャージ速度[%/s]", Kirby_GetParam()->chargeSpeed[idx].key, countof(Kirby_GetParam()->chargeSpeed[idx].key), 0.0f, 180.0f, 0.0f, 400.0f),
      airPushAccel("空中時プッシュ加速度[m/s/s]", 0, &Kirby_GetParam()->airPushAccel[idx], 0.0f, 1000.0f),
      dashTime("ダッシュ時間[f]", 0, &Kirby_GetParam()->dashTime[idx], 1.0f, 180.0f),
      dashAddSpeed("ダッシュ時追加速度", "横軸はチャージ率[%]\n縦軸は追加速度[km/h]", Kirby_GetParam()->dashAddSpeed[idx].key, countof(Kirby_GetParam()->dashAddSpeed[idx].key), 0.0f, 100.0f, 0.0f, 40.0f),
      dashAddSpeedFix("ダッシュ時追加速度修正", "横軸はダッシュ時速度[km/h]\n縦軸は追加速度修正", Kirby_GetParam()->dashAddSpeedFix[idx].key, countof(Kirby_GetParam()->dashAddSpeedFix[idx].key), 0.0f, 100.0f, 0.0f, 10.0f),
      dashFactor("向きと速度の差によるダッシュ係数", "横軸は向きと速度の角度差[deg]\n縦軸はダッシュ係数", Kirby_GetParam()->dashFactor[idx].key, countof(Kirby_GetParam()->dashFactor[idx].key), 0.0f, 180.0f, 0.0f, 5.0f),
      dashAngleFix("ダッシュ時角度補正", "横軸は向きと速度の角度差[deg]\n縦軸は角度補正", Kirby_GetParam()->dashAngleFix[idx].key, countof(Kirby_GetParam()->dashAngleFix[idx].key), 0.0f, 180.0f, 0.0f, 100.0f),
      pushRepeatTime("連続プッシュ時間[f]", 0, &Kirby_GetParam()->pushRepeatTime[idx], 1.0f, 120.0f),
      pushRepeatDecel("連続プッシュ減速度[km/h]", 0, &Kirby_GetParam()->pushRepeatDecel[idx], 0.0f, 100.0f),
      starSlip("スタースリップ設定", &Kirby_GetParam()->starSlip, idx),
      blast("ブラスト設定", &Kirby_GetParam()->blast, idx),
      quickSpin("クイックスピン", &Kirby_GetParam()->quickSpin, idx),
      mashRecover("レバガチャ回復率", 2, &Kirby_GetParam()->mashRecover[idx], 0.0f, 1.0f),
      hitSpeedKeep("やられ時速度引継ぎ率", 2, &Kirby_GetParam()->hitSpeedKeep[idx], 0.0f, 5.0f)
{
    *this << basicNormal;
    *this << basicPush;
    *this << *new WidgetMenuBox::Border("border0");
    *this << chargeSpeed << dashTime << airPushAccel << dashAddSpeed << dashAddSpeedFix << dashFactor << dashAngleFix;
    *this << *new WidgetMenuBox::Border("border0");
    *this << pushRepeatTime;
    *this << pushRepeatDecel;
    *this << *new WidgetMenuBox::Border("border0");
    *this << starSlip;
    *this << blast;
    *this << quickSpin;
    *this << *new WidgetMenuBox::Border("border0");
    *this << mashRecover;
    *this << hitSpeedKeep;
}
WidgetKirbyFolder::Set::Basic::Basic(char* name, KirbyPerformBasic* p, s32 idx) : WidgetMenuFolder(name), tbl(p),
      accel("\211\301\221\254\223x", "横軸は向きと速度のなす角[deg]\n縦軸は加速度[m/s/s]", p->accel[idx].key, 5, 0.0f, 180.0f, 0.0f, 200.0f),
      accelTurnFactor("加速度係数", "横軸は旋回速度[deg/s]\n縦軸は加速度係数", p->accelTurnFactor[idx].key, 5, 0.0f, 720.0f, 0.0f, 1.0f),
      dragForward("前後空気抵抗", "横軸は前後方向速度[km/h]\n縦軸は空気抵抗[m/s/s]", p->dragForward[idx].key, 5, 0.0f, 100.0f, 0.0f, 200.0f),
      dragSide("左右空気抵抗", "横軸は左右方向速度[km/h]\n縦軸は空気抵抗[m/s/s]", p->dragSide[idx].key, 5, 0.0f, 100.0f, 0.0f, 200.0f),
      speedLimit("速度リミッタ[km/h]", 0, &p->speedLimit[idx], 0.0f, 200.0f),
      turnSpeed("旋回速度", "横軸は速度[km/h]\n縦軸は旋回速度[deg/s]", p->turnSpeed[idx].key, 5, 0.0f, 50.0f, 0.0f, 480.0f),
      turnFactor("旋回速度係数", "横軸は向きと速度のなす角[deg]\n縦軸は旋回速度係数", p->turnFactor[idx].key, 5, 0.0f, 180.0f, 0.0f, 3.0f),
      turnFix("速度向き補正", "横軸は向きと速度のなす角[deg]\n縦軸は補正係数", p->turnFix[idx].key, 5, 0.0f, 180.0f, 0.0f, 1.0f),
      wallDecelTime("壁衝突時減速時間[f]", 0, &p->wallDecelTime[idx], 0.0f, 300.0f),
      wallAccelFix("壁衝突時加速修正", "横軸は向きと衝突壁とのなす角[deg]\n縦軸は加速度係数", p->wallAccelFix[idx].key, 5 , 0.0f , 180.0f , 0.0f , 1.0f),
      wallAngleFixTime("壁衝突時角度補正時間[f]", 0, &p->wallAngleFixTime[idx], 0.0f, 300.0f),
      wallAngleFix("壁衝突時角度補正", "横軸は衝突壁とのなす角[deg]\n縦軸は修正角度[deg]", p->wallAngleFix[idx].key, 5, 0.0f, 180.0f, -90.0f, 90.0f),
      wallReflect("壁衝突時反射率", "横軸は向きと衝突壁とのなす角[deg]\n縦軸は反射率", p->wallReflect[idx].key, 5, 0.0f, 180.0f, 0.0f, 3.0f)
{
    *this << accel << accelTurnFactor << dragForward << dragSide << speedLimit << turnSpeed << turnFactor << turnFix;
    *this << *new WidgetMenuBox::Border("border0");
    *this << wallDecelTime << wallAccelFix << wallAngleFixTime << wallAngleFix << wallReflect;
}
WidgetKirbyFolder::Set::StarSlip::StarSlip(char* name, KirbyPerformStarSlip* p, s32 idx) : WidgetMenuFolder(name), tbl(p),
      accel("加速度[m/s/s]", "横軸はスター経過時間[f]\n縦軸は加速度[m/s/s]", p->accel[idx].key, 5, 0.0f, 600.0f, 0.0f, 50.0f),
      activeTime("有効時間[f]", 0, &tbl->activeTime[idx], 0.0f, 1000.0f),
      suction("吸い込み引力[m*m*m/s/s]", 0, &tbl->suction[idx], 0.0f, 500.0f),
      shootSpeed("射出速度[km/h]", 0, &tbl->shootSpeed[idx], 0.0f, 300.0f),
      airDrag("空気抵抗係数[1/m]", 2, &tbl->airDrag[idx], 0.0f, 1.0f),
      life("\216\365\226\275[f]", 0, &tbl->life[idx], 0.0f, 1000.0f),
      starPerSpeed("速度に対するスター量", "横軸は速度\n縦軸はスター量[1/s]", p->starPerSpeed[idx].key, 5, 0.0f, 100.0f, -10.0f, 10.0f),
      starPerTurn("角速度に対するスター量", "横軸は角速度[deg/s]\n縦軸はスター量[1/s]", p->starPerTurn[idx].key, 5, 0.0f, 1080.0f, -20.0f, 20.0f),
      starPerDashTime("ダッシュに対するスター量", "横軸はダッシュからの時間経過[s]\n縦軸はスター量[1/s]", p->starPerDashTime[idx].key, 5, 0.0f, 10.0f, -10.0f, 10.0f),
      spreadPerDashTime("ダッシュに対する拡散角", "横軸はダッシュからの時間経過[s]\n縦軸は拡散角[deg]", p->spreadPerDashTime[idx].key, 5, 0.0f, 10.0f, 0.0f, 360.0f)
{
    *this << accel << activeTime << suction << shootSpeed << airDrag << life << starPerSpeed << starPerTurn << starPerDashTime << spreadPerDashTime;
}
WidgetKirbyFolder::Set::Blast::Blast(char* name, KirbyPerformBlast* p, s32 idx) : WidgetMenuFolder(name), tbl(p),
      radius("半径[m]", 1, &tbl->radius[idx], 0.0f, 30.0f),
      spreadTime("広がるまでの時間[f]", 0, &tbl->spreadTime[idx], 1.0f, 200.0f),
      blowForce("吹き飛ばし加速度", "横軸は広がり率[]\n縦軸は吹き飛ばし加速度[m/s/s]", p->blowForce[idx].key, 5, 0.0f, 1.0f, 0.0f, 5000.0f),
      blowAccelFix("吹き飛ばし修正", "横軸は角度[deg]\n縦軸は吹き飛ばし加速度修正[%]", p->blowAccelFix[idx].key, 5, 0.0f, 180.0f, 0.0f, 100.0f)
{
    *this << radius << spreadTime << blowForce << blowAccelFix;
}
WidgetKirbyFolder::Set::QuickSpin::QuickSpin(char* name, KirbyPerformQuickSpin* p, s32 idx) : WidgetMenuFolder(name), tbl(p),
      spinTime("スピン時間[f]", 0, &tbl->spinTime[idx], 1.0f, 600.0f),
      invincibleStart("無敵開始時間[f]", 0, &tbl->invincibleStart[idx], 0.0f, 600.0f),
      invincibleTime("無敵時間[f]", 0, &tbl->invincibleTime[idx], 0.0f, 600.0f),
      spinCount("回転数", 0, &tbl->spinCount[idx], 0.0f, 99.0f),
      attackRadius("攻撃半径[m]", 2, &tbl->attackRadius[idx], 0.1f, 5.0f),
      offsetZ("オフセットz[m]", 2, &tbl->offsetZ[idx], 0.0f, 5.0f),
      blowSpeed("吹き飛ばし速度[km/h]", 0, &tbl->blowSpeed[idx], 0.0f, 500.0f),
      blowStun("吹き飛ばし硬直[f]", 0, &tbl->blowStun[idx], 0.0f, 600.0f),
      hitSpinCount("やられ回転数", 0, &tbl->hitSpinCount[idx], 0.0f, 20.0f),
      hitStop("ヒットストップ[f]", 0, &tbl->hitStop[idx], 0.0f, 60.0f)
{
    *this << spinTime << invincibleStart << invincibleTime << spinCount;
    *this << *new WidgetMenuBox::Border("border0");
    *this << attackRadius;
    *this << offsetZ;
    *this << *new WidgetMenuBox::Border("border0");
    *this << blowSpeed << blowStun << hitSpinCount << hitStop;
}
WidgetKirbyFolder::ForceBoost::ForceBoost() : WidgetMenuItemBox("cursor"), button("強制ブースト", GetKirbyMgr()->forceBoost), scale(2, 0.0f, 1.0f)
{
    scale.put(GetKirbyMgr()->forceBoostValue);
    *this << button << scale;
}
void WidgetKirbyFolder::ForceBoost::Update(Window* window, s32 x, s32 y)
{
    GetKirbyMgr()->setForceBoost(button.plain.on);
    GetKirbyMgr()->forceBoostValue = scale.get();
    WidgetMenuItemBox::Update(window, x, y);
}
WidgetKirbyFolder::ForceRank::ForceRank() : WidgetMenuItemBox("cursor"), button("強制順位", GetKirbyMgr()->forceRank), scale(0, 1.0f, 4.0f)
{
    scale.put(GetKirbyMgr()->forceRankValue + 1);
    *this << button << scale;
}
void WidgetKirbyFolder::ForceRank::Update(Window* window, s32 x, s32 y)
{
    GetKirbyMgr()->setForceRank(button.plain.on);
    GetKirbyMgr()->forceRankValue = scale.get() - 1.0f;
    WidgetMenuItemBox::Update(window, x, y);
}
WidgetKirbyFolder::KirbyPos::KirbyPos(char* name) : WidgetMenuItemBox("cursor"), label(name, false), posX(3, -99.0f, 99.0f), posY(3, -99.0f, 99.0f), posZ(3, -99.0f, 99.0f), angle(3, -180.0f, 180.0f)
{
    *this << label << posX << posY << posZ << angle;
}
/* faces the first Kirby along v turned about axis */
static inline void setDir(Mtx m, Vec v, const Vec& axis, f32 a)
{
    PSMTXRotAxisRad(m, &axis, a);
    PSMTXMultVec(m, &v, &v);
    GetKirbyMgr()->players[0]->SetDir(v);
}

void WidgetKirbyFolder::KirbyPos::Update(Window* window, s32 x, s32 y)
{
    Mtx m;
    f32 r, k;
    WidgetMenuItemBox::Update(window, x, y);
    if (label.on) {
        label.setOn(false);
        {
            Vec s(posX.get(), posY.get(), posZ.get());
            GetKirbyMgr()->players[0]->SetPos(s);
        }
        r = angle.get();
        k = unitDeg();
        {
            f32 d = unitScalar();
            setDir(m, Vec(1.0f, 0.0f, 0.0f), Vec(0.0f, 1.0f, 0.0f), (r * k) / d);
        }
        {
            GetKirbyMgr()->players[0]->SetVel(Vec(0.0f, 0.0f, 0.0f));
        }
        GetKirbyMgr()->players[0]->ClearTurnSpeed();
    }
}
