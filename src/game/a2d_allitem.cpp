#include "types.h"
#include "msl/ansi_files.h"
#include "game/heap.h"
#include "game/a2d_topride.h"
#include "game/a2d_courseperform.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_base.h"
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
#include "game/a2d_allitem.h"

static inline HermitCurveCP* progressCurve() { TopRideItem_GetDataBase(); return TopRideItem_GetDataBase()->common.progressCurve; }
static inline HermitCurveCP* boostCurve() { TopRideItem_GetDataBase(); return TopRideItem_GetDataBase()->common.boostRadiusCurve; }
static inline LinearCurveCP* placeCurve(s32 n) { TopRideItem_GetDataBase(); return TopRideItem_GetDataBase()->common.placeCurve[n]; }
template <class T> inline WidgetItem<T>::WidgetItem(s32 n, u32* p) : WidgetMenuItemBox("cursor"), sharedRow(p), idx(n), label("発生", true)
{
    *this << kind;
    for (u32 i = 0; i < 4; i++) {
        rows[i] = kar::auto_ptr<WidgetScalePlain>(new WidgetScalePlain(0, &T::spawn()[i], 0.0f, 999.0f));
        *this << *rows[i];
    }
    *this << label;
    kusdamaProb = kar::auto_ptr<WidgetScalePlain>(new WidgetScalePlain(0, &T::spawn()[4], 0.0f, 999.0f));
    maxOnCourse = kar::auto_ptr<WidgetScalePlain>(new WidgetScalePlain(0, &T::spawn()[5], 0.0f, 99.0f));
    *this << *kusdamaProb << *maxOnCourse;
}
WidgetAllItemFolder::WidgetAllItemFolder(char* name) : WidgetMenuFolder(name), sharedRow(0), probScale("確率スケール値", 2, 0.0f, 1.0f),
      spawnPlaceFirst("一位発生場所", 0, &sharedRow), spawnPlaceSecond("二位発生場所", 1, &sharedRow), spawnPlaceThird("三位発生場所", 2, &sharedRow), spawnPlaceFourth("四位発生場所", 3, &sharedRow),
      progressCount("進行度合いに対する発生個数修正", "横軸は進行度合い\n縦軸は発生個数修正", progressCurve(), 5, 0.0f, 1.0f, 0.0f, 1.0f),
      courseScale("コース別スケール", 1, 7, 0.0f, 9.9f),
      boostRadius("ブーストに対する半径[m]", "横軸はブースト度合い\n縦軸は半径[m]", boostCurve(), 5, 0.0f, 1.0f, 0.0f, 5.0f),
      gravity("重力加速度[m/s/s]", 1, &TopRideItem_GetDataBase()->common.gravity, 0.0f, 100.0f),
      speedDecay("速度減衰率", 3, &TopRideItem_GetDataBase()->common.speedDecay, 0.0f, 1.0f),
      groundFriction("地面摩擦係数", 3, &TopRideItem_GetDataBase()->common.groundFriction, 0.0f, 1.0f),
      groundElasticity("地面弾性係数", 3, &TopRideItem_GetDataBase()->common.groundElasticity, 0.0f, 1.0f),
      invertAll("出現フラグ全反転", false),
      hammer(0, &sharedRow),
      debron(1, &sharedRow),
      speedUp(2, &sharedRow),
      speedDown(3, &sharedRow),
      footbas(4, &sharedRow),
      chargeUp(5, &sharedRow),
      candy(6, &sharedRow),
      gikonoko(7, &sharedRow),
      drill(8, &sharedRow),
      coolen(9, &sharedRow),
      missile(10, &sharedRow),
      fire(11, &sharedRow),
      kusdama(12, &sharedRow),
      bomb(13, &sharedRow),
      fumdon(14, &sharedRow),
      lantern(15, &sharedRow),
      mike(16, &sharedRow),
      clacco(17, &sharedRow),
      dareyanen(18, &sharedRow),
      smoke(19, &sharedRow),
      piyorin(20, &sharedRow),
      ushiroyurerun(21, &sharedRow)
{
    probScale.plain.put(dynamic_cast<ItemMgr*>(Singleton<ItemMgr>::instance)->probScale);
    *this << probScale;
    *this << spawnPlaceFirst << spawnPlaceSecond << spawnPlaceThird << spawnPlaceFourth;
    *this << progressCount;
    *this << *new WidgetMenuBox::Border("border0");
    for (u32 i = 0; i < 7; i++) courseScale.rows.data[i]->put(TopRideItem_GetDataBase()->common.courseScale[i]);
    *this << courseScale;
    *this << *new WidgetMenuBox::Border("border0");
    *this << boostRadius;
    *this << *new WidgetMenuBox::Border("border0");
    *this << gravity << speedDecay << groundFriction << groundElasticity;
    *this << *new WidgetMenuBox::Border("border0");
    *this << invertAll;
    *this << hammer << debron << speedUp << speedDown << footbas << chargeUp << candy << gikonoko << drill << coolen << missile << fire << kusdama << bomb << fumdon << lantern << mike << clacco << dareyanen << smoke << piyorin << ushiroyurerun;
}
WidgetProb::WidgetProb(char* name, s32 n, u32* p) : WidgetMenuItemBox("cursor"), sharedRow(p), curve(name, "横軸は距離[m]\n縦軸は発生確率", placeCurve(n), 10, -100.0f, 100.0f, 0.0f, 1.0f),
      rate("平均発生個数[/分]", 2, &TopRideItem_GetDataBase()->common.placeRate[n], 0.0f, 100.0f)
{
    *this << curve << rate;
}
void WidgetAllItemFolder::Update(Window* window, s32 x, s32 y)
{
    u32 i;
    if (selected) {
        dynamic_cast<ItemMgr*>(Singleton<ItemMgr>::instance)->probScale = probScale.plain.get();
        for (i = 0; i < 7; i++) TopRideItem_GetDataBase()->common.courseScale[i] = courseScale.rows.data[i]->get();
        if (invertAll.on) {
            hammer.label.toggle();
            debron.label.toggle();
            speedUp.label.toggle();
            speedDown.label.toggle();
            footbas.label.toggle();
            chargeUp.label.toggle();
            candy.label.toggle();
            gikonoko.label.toggle();
            drill.label.toggle();
            coolen.label.toggle();
            missile.label.toggle();
            fire.label.toggle();
            kusdama.label.toggle();
            bomb.label.toggle();
            fumdon.label.toggle();
            lantern.label.toggle();
            mike.label.toggle();
            clacco.label.toggle();
            dareyanen.label.toggle();
            smoke.label.toggle();
            piyorin.label.toggle();
            ushiroyurerun.label.toggle();
            invertAll.setOn(false);
        }
    } else {
        for (i = 0; i < 7; i++) courseScale.rows.data[i]->put(TopRideItem_GetDataBase()->common.courseScale[i]);
    }
    if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5)) ItemInfo_Print(TopRideItem_GetDataBase());
}
WidgetAllItemFolder::Hammer::Hammer() : WidgetMenuFolder("ハンマー　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->hammer.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->hammer.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->hammer.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->hammer.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->hammer.time[3], 0.0f, 5000.0f),
      spinEase("ハンマー回転しやすさ", 2, &TopRideItem_GetDataBase()->hammer.spinEase, 0.0f, 1.0f),
      spinDecel("ハンマー減速度", 3, &TopRideItem_GetDataBase()->hammer.spinDecel, 0.0f, 1.0f),
      spinMaxSpeed("ハンマー最高速度[rpm]", 0, &TopRideItem_GetDataBase()->hammer.spinMaxSpeed, 0.0f, 1000.0f),
      hitRadius("攻撃球半径[m]", 1, &TopRideItem_GetDataBase()->hammer.hitRadius, 0.0f, 10.0f),
      knockSpeed("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->hammer.knockSpeed, 0.0f, 500.0f),
      knockAngle("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->hammer.knockAngle, 0.0f, 180.0f),
      knockStun("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->hammer.knockStun, 0.0f, 600.0f),
      hitSpinYaw("やられ横回転数", 0, &TopRideItem_GetDataBase()->hammer.hitSpinYaw, 0.0f, 20.0f),
      hitSpinPitch("やられ縦回転数", 0, &TopRideItem_GetDataBase()->hammer.hitSpinPitch, 0.0f, 20.0f),
      hitStop("ヒットストップ[f]", 0, &TopRideItem_GetDataBase()->hammer.hitStop, 0.0f, 60.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << spinEase << spinDecel << spinMaxSpeed << hitRadius << knockSpeed << knockAngle << knockStun << hitSpinYaw << hitSpinPitch << hitStop;
}
WidgetAllItemFolder::Debron::Debron() : WidgetMenuFolder("デブロン　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->debron.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->debron.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->debron.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->debron.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->debron.time[3], 0.0f, 5000.0f),
      accelScale("加速度修正", 2, &TopRideItem_GetDataBase()->debron.accelScale, 0.0f, 5.0f),
      holdTimeNormal("通常時足止め時間[f]", 0, &TopRideItem_GetDataBase()->debron.holdTime[0], 1.0f, 600.0f),
      holdTimeBoost("ブースト時足止め時間[f]", 0, &TopRideItem_GetDataBase()->debron.holdTime[1], 1.0f, 600.0f),
      holdTimeHandicapNormal("ハンデ通常時足止め時間[f]", 0, &TopRideItem_GetDataBase()->debron.holdTime[2], 1.0f, 600.0f),
      holdTimeHandicapBoost("ハンデブースト時足止め時間[f]", 0, &TopRideItem_GetDataBase()->debron.holdTime[3], 1.0f, 600.0f),
      hitStop("ヒットストップ[f]", 0, &TopRideItem_GetDataBase()->debron.hitStop, 0.0f, 60.0f),
      viewScale("見た目スケール値", 2, &TopRideItem_GetDataBase()->debron.viewScale, 0.0f, 5.0f),
      starTiltScale("スター傾き修正値", 2, &TopRideItem_GetDataBase()->debron.starTiltScale, 0.0f, 1.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << accelScale << holdTimeNormal << holdTimeBoost << holdTimeHandicapNormal << holdTimeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << hitStop;
    *this << viewScale;
    *this << starTiltScale;
}
WidgetAllItemFolder::SpeedUp::SpeedUp() : WidgetMenuFolder("スピードアップ"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->speedUp.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->speedUp.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->speedUp.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->speedUp.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->speedUp.time[3], 0.0f, 5000.0f),
      accelScale("加速度修正", 2, &TopRideItem_GetDataBase()->speedUp.accelScale, 0.0f, 5.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << accelScale;
}
WidgetAllItemFolder::SpeedDown::SpeedDown() : WidgetMenuFolder("スピードダウン"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->speedDown.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->speedDown.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->speedDown.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->speedDown.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->speedDown.time[3], 0.0f, 5000.0f),
      accelScale("加速度修正", 2, &TopRideItem_GetDataBase()->speedDown.accelScale, 0.0f, 5.0f),
      passRadius("なすりつけ半径[m]", 1, &TopRideItem_GetDataBase()->speedDown.passRadius, 0.0f, 5.0f),
      passTireTime("なすりつけタイヤ移動時間[f]", 0, &TopRideItem_GetDataBase()->speedDown.passTireTime, 0.0f, 120.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << accelScale;
    *this << passRadius;
    *this << passTireTime;
}
WidgetAllItemFolder::Footbas::Footbas() : WidgetMenuFolder("フットバス　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->footbas.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->footbas.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->footbas.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->footbas.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->footbas.time[3], 0.0f, 5000.0f),
      radiusScale("半径修正値", 1, &TopRideItem_GetDataBase()->footbas.radiusScale, 0.0f, 10.0f),
      knockScale("吹き飛ばし修正", 2, &TopRideItem_GetDataBase()->footbas.knockScale, 0.0f, 50.0f),
      spinCharge("スピン必要チャージ[%]", 0, &TopRideItem_GetDataBase()->footbas.spinCharge, 0.0f, 100.0f),
      spinTime("スピン時間[f]", 0, &TopRideItem_GetDataBase()->footbas.spinTime, 1.0f, 600.0f),
      invincibleStart("無敵開始時間[f]", 0, &TopRideItem_GetDataBase()->footbas.invincibleStart, 0.0f, 600.0f),
      invincibleTime("無敵時間[f]", 0, &TopRideItem_GetDataBase()->footbas.invincibleTime, 0.0f, 600.0f),
      spinCount("\211\361\223]\220\224", 0, &TopRideItem_GetDataBase()->footbas.spinCount, 0.0f, 99.0f),
      knockSpeed("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->footbas.knockSpeed, 0.0f, 500.0f),
      knockStun("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->footbas.knockStun, 0.0f, 600.0f),
      hitSpin("やられ回転数", 0, &TopRideItem_GetDataBase()->footbas.hitSpin, 0.0f, 20.0f),
      hitStop("ヒットストップ[f]", 0, &TopRideItem_GetDataBase()->footbas.hitStop, 0.0f, 60.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << radiusScale;
    *this << knockScale;
    *this << *new WidgetMenuBox::Border("border0");
    *this << spinCharge << spinTime << invincibleStart << invincibleTime << spinCount << knockSpeed << knockStun << hitSpin << hitStop;
}
WidgetAllItemFolder::ChargeUp::ChargeUp() : WidgetMenuFolder("チャージアップ"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->chargeUp.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->chargeUp.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->chargeUp.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->chargeUp.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->chargeUp.time[3], 0.0f, 5000.0f),
      chargeSpeedScale("チャージ速度修正", 2, &TopRideItem_GetDataBase()->chargeUp.chargeSpeedScale, 0.0f, 30.0f),
      dashAccelScale("ダッシュ時追加加速度修正", 2, &TopRideItem_GetDataBase()->chargeUp.dashAccelScale, 0.0f, 5.0f),
      chargeDashTime("チャージダッシュ時間[f]", 0, &TopRideItem_GetDataBase()->chargeUp.chargeDashTime, 0.0f, 100.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << chargeSpeedScale;
    *this << dashAccelScale;
    *this << chargeDashTime;
}
WidgetAllItemFolder::Candy::Candy() : WidgetMenuFolder("キャンディ　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->candy.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->candy.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->candy.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->candy.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->candy.time[3], 0.0f, 5000.0f),
      accelScale("加速度修正", 2, &TopRideItem_GetDataBase()->candy.accelScale, 0.0f, 5.0f),
      hitRadius("攻撃判定半径[m]", 2, &TopRideItem_GetDataBase()->candy.hitRadius, 0.1f, 5.0f),
      knockSpeed("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->candy.knockSpeed, 0.0f, 500.0f),
      knockStun("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->candy.knockStun, 0.0f, 600.0f),
      hitSpin("やられ回転数", 0, &TopRideItem_GetDataBase()->candy.hitSpin, 0.0f, 600.0f),
      hitStop("ヒットストップ[f]", 0, &TopRideItem_GetDataBase()->candy.hitStop, 0.0f, 60.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << accelScale;
    *this << hitRadius;
    *this << *new WidgetMenuBox::Border("border0");
    *this << knockSpeed << knockStun << hitSpin << hitStop;
}
WidgetAllItemFolder::Gikonoko::Gikonoko() : WidgetMenuFolder("ギコノコ　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->gikonoko.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->gikonoko.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->gikonoko.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->gikonoko.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->gikonoko.time[3], 0.0f, 5000.0f),
      cylRadius("衝突判定円柱半径[m]", 1, &TopRideItem_GetDataBase()->gikonoko.cylRadius, 0.1f, 5.0f),
      cylLength("衝突判定円柱長さ[m]", 1, &TopRideItem_GetDataBase()->gikonoko.cylLength, 0.1f, 5.0f),
      hitStop("ヒットストップ[f]", 0, &TopRideItem_GetDataBase()->gikonoko.hitStop, 0.0f, 60.0f),
      knockSpeedFirst("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->gikonoko.knockSpeed[0], 0.0f, 500.0f),
      knockSpeedSecond("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->gikonoko.knockSpeed[1], 0.0f, 500.0f),
      knockSpeedThird("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->gikonoko.knockSpeed[2], 0.0f, 500.0f),
      knockAngleFirst("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->gikonoko.knockAngle[0], 0.0f, 90.0f),
      knockAngleSecond("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->gikonoko.knockAngle[1], 0.0f, 90.0f),
      knockAngleThird("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->gikonoko.knockAngle[2], 0.0f, 90.0f),
      knockStunFirst("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->gikonoko.knockStun[0], 0.0f, 600.0f),
      knockStunSecond("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->gikonoko.knockStun[1], 0.0f, 600.0f),
      knockStunThird("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->gikonoko.knockStun[2], 0.0f, 600.0f),
      hitSpinYawFirst("やられ横回転数", 0, &TopRideItem_GetDataBase()->gikonoko.hitSpinYaw[0], 0.0f, 10.0f),
      hitSpinYawSecond("やられ横回転数", 0, &TopRideItem_GetDataBase()->gikonoko.hitSpinYaw[1], 0.0f, 10.0f),
      hitSpinYawThird("やられ横回転数", 0, &TopRideItem_GetDataBase()->gikonoko.hitSpinYaw[2], 0.0f, 10.0f),
      hitSpinPitchFirst("やられ縦回転数", 0, &TopRideItem_GetDataBase()->gikonoko.hitSpinPitch[0], 0.0f, 10.0f),
      hitSpinPitchSecond("やられ縦回転数", 0, &TopRideItem_GetDataBase()->gikonoko.hitSpinPitch[1], 0.0f, 10.0f),
      hitSpinPitchThird("やられ縦回転数", 0, &TopRideItem_GetDataBase()->gikonoko.hitSpinPitch[2], 0.0f, 10.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << cylRadius;
    *this << cylLength;
    *this << hitStop;
    *this << *new WidgetMenuBox::Border("border0");
    *this << knockSpeedFirst << knockAngleFirst << knockStunFirst << hitSpinYawFirst << hitSpinPitchFirst;
    *this << *new WidgetMenuBox::Border("border0");
    *this << knockSpeedSecond << knockAngleSecond << knockStunSecond << hitSpinYawSecond << hitSpinPitchSecond;
    *this << *new WidgetMenuBox::Border("border0");
    *this << knockSpeedThird << knockAngleThird << knockStunThird << hitSpinYawThird << hitSpinPitchThird;
    *this << *new WidgetMenuBox::Border("border0");
}
WidgetAllItemFolder::Drill::Drill() : WidgetMenuFolder("ドリル　　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->drill.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->drill.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->drill.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->drill.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->drill.time[3], 0.0f, 5000.0f),
      hitTimeLoss("ヒット時の有効時間減少[f]", 0, &TopRideItem_GetDataBase()->drill.hitTimeLoss, 0.0f, 100.0f),
      cylRadius("衝突判定円柱半径[m]", 1, &TopRideItem_GetDataBase()->drill.cylRadius, 0.1f, 5.0f),
      cylLength("衝突判定円柱長さ[m]", 1, &TopRideItem_GetDataBase()->drill.cylLength, 0.1f, 5.0f),
      hitStop("ヒットストップ[f]", 0, &TopRideItem_GetDataBase()->drill.hitStop, 0.0f, 60.0f),
      knockSpeedFirst("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->drill.knockSpeed[0], 0.0f, 500.0f),
      knockSpeedSecond("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->drill.knockSpeed[1], 0.0f, 500.0f),
      knockSpeedThird("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->drill.knockSpeed[2], 0.0f, 500.0f),
      knockAngleFirst("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->drill.knockAngle[0], 0.0f, 90.0f),
      knockAngleSecond("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->drill.knockAngle[1], 0.0f, 90.0f),
      knockAngleThird("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->drill.knockAngle[2], 0.0f, 90.0f),
      knockStunFirst("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->drill.knockStun[0], 0.0f, 600.0f),
      knockStunSecond("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->drill.knockStun[1], 0.0f, 600.0f),
      knockStunThird("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->drill.knockStun[2], 0.0f, 600.0f),
      knockAngleJitterFirst("吹き飛ばし角度ぶれ[deg]", 0, &TopRideItem_GetDataBase()->drill.knockAngleJitter[0], 0.0f, 180.0f),
      knockAngleJitterSecond("吹き飛ばし角度ぶれ[deg]", 0, &TopRideItem_GetDataBase()->drill.knockAngleJitter[1], 0.0f, 180.0f),
      knockAngleJitterThird("吹き飛ばし角度ぶれ[deg]", 0, &TopRideItem_GetDataBase()->drill.knockAngleJitter[2], 0.0f, 180.0f),
      hitSpinYawFirst("やられ横回転数", 0, &TopRideItem_GetDataBase()->drill.hitSpinYaw[0], 0.0f, 10.0f),
      hitSpinYawSecond("やられ横回転数", 0, &TopRideItem_GetDataBase()->drill.hitSpinYaw[1], 0.0f, 10.0f),
      hitSpinYawThird("やられ横回転数", 0, &TopRideItem_GetDataBase()->drill.hitSpinYaw[2], 0.0f, 10.0f),
      hitSpinPitchFirst("やられ縦回転数", 0, &TopRideItem_GetDataBase()->drill.hitSpinPitch[0], 0.0f, 10.0f),
      hitSpinPitchSecond("やられ縦回転数", 0, &TopRideItem_GetDataBase()->drill.hitSpinPitch[1], 0.0f, 10.0f),
      hitSpinPitchThird("やられ縦回転数", 0, &TopRideItem_GetDataBase()->drill.hitSpinPitch[2], 0.0f, 10.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost << hitTimeLoss;
    *this << *new WidgetMenuBox::Border("border0");
    *this << cylRadius;
    *this << cylLength;
    *this << hitStop;
    *this << *new WidgetMenuBox::Border("border0");
    *this << knockSpeedFirst << knockAngleFirst << knockStunFirst << knockAngleJitterFirst << hitSpinYawFirst << hitSpinPitchFirst;
    *this << *new WidgetMenuBox::Border("border0");
    *this << knockSpeedSecond << knockAngleSecond << knockStunSecond << knockAngleJitterSecond << hitSpinYawSecond << hitSpinPitchSecond;
    *this << *new WidgetMenuBox::Border("border0");
    *this << knockSpeedThird << knockAngleThird << knockStunThird << knockAngleJitterThird << hitSpinYawThird << hitSpinPitchThird;
    *this << *new WidgetMenuBox::Border("border0");
}
WidgetAllItemFolder::Coolen::Coolen() : WidgetMenuFolder("コオルン　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->coolen.life, 0.0f, 5000.0f),
      timeNormal("通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->coolen.time[0], 0.0f, 5000.0f),
      timeBoost("ブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->coolen.time[1], 0.0f, 5000.0f),
      timeHandicapNormal("ハンデ通常時有効時間[f]", 0, &TopRideItem_GetDataBase()->coolen.time[2], 0.0f, 5000.0f),
      timeHandicapBoost("ハンデブースト時有効時間[f]", 0, &TopRideItem_GetDataBase()->coolen.time[3], 0.0f, 5000.0f),
      stunTimeNormal("通常時硬直[f]", 0, &TopRideItem_GetDataBase()->coolen.stunTime[0], 0.0f, 600.0f),
      stunTimeBoost("ブースト時硬直[f]", 0, &TopRideItem_GetDataBase()->coolen.stunTime[1], 0.0f, 600.0f),
      stunTimeHandicapNormal("ハンデ通常時硬直[f]", 0, &TopRideItem_GetDataBase()->coolen.stunTime[2], 0.0f, 600.0f),
      stunTimeHandicapBoost("ハンデブースト時硬直[f]", 0, &TopRideItem_GetDataBase()->coolen.stunTime[3], 0.0f, 600.0f),
      cylRadius("衝突判定円柱半径[m]", 1, &TopRideItem_GetDataBase()->coolen.cylRadius, 0.1f, 10.0f),
      cylLength("衝突判定円柱長さ[m]", 1, &TopRideItem_GetDataBase()->coolen.cylLength, 0.1f, 10.0f)
{
    *this << life << timeNormal << timeBoost << timeHandicapNormal << timeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << stunTimeNormal << stunTimeBoost << stunTimeHandicapNormal << stunTimeHandicapBoost;
    *this << *new WidgetMenuBox::Border("border0");
    *this << cylRadius;
    *this << cylLength;
}
WidgetAllItemFolder::Missile::Missile() : WidgetMenuFolder("ミサイル　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->missile.life, 0.0f, 5000.0f),
      speed("ミサイル速度[km/h]", 0, &TopRideItem_GetDataBase()->missile.speed, 0.0f, 200.0f),
      turnRate("旋回性能[deg/s]", 0, &TopRideItem_GetDataBase()->missile.turnRate, 0.0f, 1080.0f),
      radius("ミサイル半径[m]", 1, &TopRideItem_GetDataBase()->missile.radius, 0.1f, 10.0f),
      blastRadius("爆発半径[m]", 1, &TopRideItem_GetDataBase()->missile.blastRadius, 0.1f, 90.0f),
      noHitTime("発射時判定なし時間[f]", 0, &TopRideItem_GetDataBase()->missile.noHitTime, 0.0f, 600.0f),
      knockSpeed("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->missile.knockSpeed, 0.0f, 500.0f),
      knockAngle("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->missile.knockAngle, 0.0f, 90.0f),
      knockStun("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->missile.knockStun, 0.0f, 600.0f),
      hitSpinYaw("やられ横回転数", 0, &TopRideItem_GetDataBase()->missile.hitSpinYaw, 0.0f, 50.0f),
      hitSpinPitch("やられ縦回転数", 0, &TopRideItem_GetDataBase()->missile.hitSpinPitch, 0.0f, 50.0f),
      blastTime("爆発判定時間[f]", 0, &TopRideItem_GetDataBase()->missile.blastTime, 0.0f, 60.0f),
      knockAngleJitter("吹き飛ばし角度ぶれ[deg]", 0, &TopRideItem_GetDataBase()->missile.knockAngleJitter, 0.0f, 180.0f),
      homingLaps("追尾周回数", 1, &TopRideItem_GetDataBase()->missile.homingLaps, 0.1f, 100.0f),
      blastSlowRate("爆発時減速率[%]", 1, &TopRideItem_GetDataBase()->missile.blastSlowRate, 0.0f, 100.0f)
{
    *this << life << speed << turnRate << radius << blastRadius << noHitTime << knockSpeed << knockAngle << knockStun << hitSpinYaw << hitSpinPitch << blastTime << knockAngleJitter << homingLaps << blastSlowRate;
}
WidgetAllItemFolder::Fire::Fire() : WidgetMenuFolder("ファイア　　　"),
      life("アイテム寿命[f]", 0x0, &TopRideItem_GetDataBase()->fire.life, 0.0f, 500.0f),
      fireTime("炎噴出し時間[f]", 0x0, &TopRideItem_GetDataBase()->fire.fireTime, 0.0f, 1000.0f),
      flameLife("炎寿命[f]", 0x0, &TopRideItem_GetDataBase()->fire.flameLife, 1.0f, 5000.0f),
      flameSpacing("炎間隔[m]", 0x1, &TopRideItem_GetDataBase()->fire.flameSpacing, 0.1f, 10.0f),
      flameRadius("炎半径[m]", 0x1, &TopRideItem_GetDataBase()->fire.flameRadius, 0.1f, 5.0f),
      speedDecay("速度減衰率", 0x2, &TopRideItem_GetDataBase()->fire.speedDecay, 0.0f, 1.0f),
      knockSpeed("吹き飛ばし速度[km/h]", 0x0, &TopRideItem_GetDataBase()->fire.knockSpeed, 0.0f, 1000.0f),
      knockStun("吹き飛ばし硬直[f]", 0x0, &TopRideItem_GetDataBase()->fire.knockStun, 0.0f, 1000.0f),
      hitSpinYaw("やられ横回転数", 0x0, &TopRideItem_GetDataBase()->fire.hitSpinYaw, 0.0f, 30.0f),
      hitSpinPitch("やられ縦回転数", 0x0, &TopRideItem_GetDataBase()->fire.hitSpinPitch, 0.0f, 30.0f),
      recoverInvincibleTime("回復時無敵時間[f]", 0x0, &TopRideItem_GetDataBase()->fire.recoverInvincibleTime, 0.0f, 240.0f)
{
    *this << life << fireTime << flameLife << flameSpacing << flameRadius << speedDecay << knockSpeed << knockStun << hitSpinYaw << hitSpinPitch << recoverInvincibleTime;
}
WidgetAllItemFolder::Kusdama::Kusdama() : WidgetMenuFolder("クスダマ　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->kusdama.life, 0.0f, 5000.0f),
      itemCount("発生アイテム数", 0, &TopRideItem_GetDataBase()->kusdama.itemCount, 1.0f, 99.0f),
      scatterAngleGrass("「草」飛び散り角度[deg]", 0, &TopRideItem_GetDataBase()->kusdama.course[0].scatterAngle, 0.0f, 360.0f),
      scatterSpeedGrass("「草」飛び散り速度[km/h]", 0, &TopRideItem_GetDataBase()->kusdama.course[0].scatterSpeed, 0.0f, 500.0f),
      heightGrass("「草」クスダマ高さ[m]", 1, &TopRideItem_GetDataBase()->kusdama.course[0].height, 0.0f, 100.0f),
      scatterAngleSand("「砂」飛び散り角度[deg]", 0, &TopRideItem_GetDataBase()->kusdama.course[1].scatterAngle, 0.0f, 360.0f),
      scatterSpeedSand("「砂」飛び散り速度[km/h]", 0, &TopRideItem_GetDataBase()->kusdama.course[1].scatterSpeed, 0.0f, 500.0f),
      heightSand("「砂」クスダマ高さ[m]", 1, &TopRideItem_GetDataBase()->kusdama.course[1].height, 0.0f, 100.0f),
      scatterAngleSky("「空」飛び散り角度[deg]", 0, &TopRideItem_GetDataBase()->kusdama.course[2].scatterAngle, 0.0f, 360.0f),
      scatterSpeedSky("「空」飛び散り速度[km/h]", 0, &TopRideItem_GetDataBase()->kusdama.course[2].scatterSpeed, 0.0f, 500.0f),
      heightSky("「空」クスダマ高さ[m]", 1, &TopRideItem_GetDataBase()->kusdama.course[2].height, 0.0f, 100.0f),
      scatterAngleFire("「炎」飛び散り角度[deg]", 0, &TopRideItem_GetDataBase()->kusdama.course[3].scatterAngle, 0.0f, 360.0f),
      scatterSpeedFire("「炎」飛び散り速度[km/h]", 0, &TopRideItem_GetDataBase()->kusdama.course[3].scatterSpeed, 0.0f, 500.0f),
      heightFire("「炎」クスダマ高さ[m]", 1, &TopRideItem_GetDataBase()->kusdama.course[3].height, 0.0f, 100.0f),
      scatterAngleLight("「光」飛び散り角度[deg]", 0, &TopRideItem_GetDataBase()->kusdama.course[4].scatterAngle, 0.0f, 360.0f),
      scatterSpeedLight("「光」飛び散り速度[km/h]", 0, &TopRideItem_GetDataBase()->kusdama.course[4].scatterSpeed, 0.0f, 500.0f),
      heightLight("「光」クスダマ高さ[m]", 1, &TopRideItem_GetDataBase()->kusdama.course[4].height, 0.0f, 100.0f),
      scatterAngleWater("「水」飛び散り角度[deg]", 0, &TopRideItem_GetDataBase()->kusdama.course[5].scatterAngle, 0.0f, 360.0f),
      scatterSpeedWater("「水」飛び散り速度[km/h]", 0, &TopRideItem_GetDataBase()->kusdama.course[5].scatterSpeed, 0.0f, 500.0f),
      heightWater("「水」クスダマ高さ[m]", 1, &TopRideItem_GetDataBase()->kusdama.course[5].height, 0.0f, 100.0f),
      scatterAngleMetal("「鉄」飛び散り角度[deg]", 0, &TopRideItem_GetDataBase()->kusdama.course[6].scatterAngle, 0.0f, 360.0f),
      scatterSpeedMetal("「鉄」飛び散り速度[km/h]", 0, &TopRideItem_GetDataBase()->kusdama.course[6].scatterSpeed, 0.0f, 500.0f),
      heightMetal("「鉄」クスダマ高さ[m]", 1, &TopRideItem_GetDataBase()->kusdama.course[6].height, 0.0f, 100.0f)
{
    *this << life;
    *this << itemCount;
    *this << *new WidgetMenuBox::Border("border0");
    *this << scatterAngleGrass;
    *this << scatterSpeedGrass;
    *this << heightGrass;
    *this << *new WidgetMenuBox::Border("border0");
    *this << scatterAngleSand;
    *this << scatterSpeedSand;
    *this << heightSand;
    *this << *new WidgetMenuBox::Border("border0");
    *this << scatterAngleSky;
    *this << scatterSpeedSky;
    *this << heightSky;
    *this << *new WidgetMenuBox::Border("border0");
    *this << scatterAngleFire;
    *this << scatterSpeedFire;
    *this << heightFire;
    *this << *new WidgetMenuBox::Border("border0");
    *this << scatterAngleLight;
    *this << scatterSpeedLight;
    *this << heightLight;
    *this << *new WidgetMenuBox::Border("border0");
    *this << scatterAngleWater;
    *this << scatterSpeedWater;
    *this << heightWater;
    *this << *new WidgetMenuBox::Border("border0");
    *this << scatterAngleMetal;
    *this << scatterSpeedMetal;
    *this << heightMetal;
}
WidgetAllItemFolder::Bomb::Bomb() : WidgetMenuFolder("ボム　　　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->bomb.life, 0.0f, 5000.0f),
      count("爆弾個数", 0, &TopRideItem_GetDataBase()->bomb.count, 1.0f, 100.0f),
      launchOfsY("射出位置オフセットy", 2, &TopRideItem_GetDataBase()->bomb.launchOfsY, 0.0f, 5.0f),
      launchOfsZ("射出位置オフセットz", 2, &TopRideItem_GetDataBase()->bomb.launchOfsZ, 0.0f, 5.0f),
      launchSpeedMin("最低射出速度[km/h]", 0, &TopRideItem_GetDataBase()->bomb.launchSpeedMin, 0.0f, 800.0f),
      launchSpeedMax("最高射出速度[km/h]", 0, &TopRideItem_GetDataBase()->bomb.launchSpeedMax, 0.0f, 800.0f),
      launchAngle("射出角度[deg]", 0, &TopRideItem_GetDataBase()->bomb.launchAngle, 0.0f, 90.0f),
      gravity("重力加速度[m/s/s]", 1, &TopRideItem_GetDataBase()->bomb.gravity, 0.0f, 500.0f),
      speedDecay("速度減衰率", 3, &TopRideItem_GetDataBase()->bomb.speedDecay, 0.0f, 1.0f),
      blastRadius("爆発半径[m]", 1, &TopRideItem_GetDataBase()->bomb.blastRadius, 0.1f, 10.0f),
      knockSpeed("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->bomb.knockSpeed, 0.0f, 1000.0f),
      knockAngle("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->bomb.knockAngle, 0.0f, 90.0f),
      knockStun("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->bomb.knockStun, 0.0f, 600.0f),
      hitSpinYaw("やられ横回転数", 0, &TopRideItem_GetDataBase()->bomb.hitSpinYaw, 0.0f, 50.0f),
      hitSpinPitch("やられ縦回転数", 0, &TopRideItem_GetDataBase()->bomb.hitSpinPitch, 0.0f, 50.0f),
      blastTime("爆発判定時間[f]", 0, &TopRideItem_GetDataBase()->bomb.blastTime, 0.0f, 60.0f)
{
    *this << life << count << launchOfsY << launchOfsZ << launchSpeedMin << launchSpeedMax << launchAngle << gravity << speedDecay;
    *this << *new WidgetMenuBox::Border("border0");
    *this << blastRadius << knockSpeed << knockAngle << knockStun << hitSpinYaw << hitSpinPitch << blastTime;
}
WidgetAllItemFolder::Fumdon::Fumdon() : WidgetMenuFolder("フムドン　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->fumdon.life, 0.0f, 5000.0f),
      time("有効時間[f]", 0, &TopRideItem_GetDataBase()->fumdon.time, 0.0f, 5000.0f),
      senseRadius("感知半径[m]", 1, &TopRideItem_GetDataBase()->fumdon.senseRadius, 0.0f, 10.0f),
      blastRadius("爆発半径[m]", 1, &TopRideItem_GetDataBase()->fumdon.blastRadius, 0.0f, 50.0f),
      noHitTime("発射時判定なし時間[f]", 0, &TopRideItem_GetDataBase()->fumdon.noHitTime, 0.0f, 600.0f),
      knockSpeed("吹き飛ばし速度[km/h]", 0, &TopRideItem_GetDataBase()->fumdon.knockSpeed, 0.0f, 1000.0f),
      knockAngle("吹き飛ばし角度[deg]", 0, &TopRideItem_GetDataBase()->fumdon.knockAngle, 0.0f, 90.0f),
      knockStun("吹き飛ばし硬直[f]", 0, &TopRideItem_GetDataBase()->fumdon.knockStun, 0.0f, 600.0f),
      hitSpinYaw("やられ横回転数", 0, &TopRideItem_GetDataBase()->fumdon.hitSpinYaw, 0.0f, 50.0f),
      hitSpinPitch("やられ縦回転数", 0, &TopRideItem_GetDataBase()->fumdon.hitSpinPitch, 0.0f, 50.0f),
      blastTime("爆発判定時間[f]", 0, &TopRideItem_GetDataBase()->fumdon.blastTime, 0.0f, 60.0f)
{
    *this << life << time << senseRadius << blastRadius << noHitTime << knockSpeed << knockAngle << knockStun << hitSpinYaw << hitSpinPitch << blastTime;
}
WidgetAllItemFolder::Lantern::Lantern() : WidgetMenuFolder("ランタン　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->lantern.life, 0.0f, 5000.0f),
      time("有効時間[f]", 0, &TopRideItem_GetDataBase()->lantern.time, 0.0f, 5000.0f),
      brightness("\226\276\223x", 0, &TopRideItem_GetDataBase()->lantern.brightness, 0.0f, 255.0f)
{
    *this << life;
    *this << time;
    *this << brightness;
}
WidgetAllItemFolder::Mike::Mike() : WidgetMenuFolder("マイク　　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->mike.life, 0.0f, 5000.0f),
      rippleStart("波紋開始時刻[f]", 0, &TopRideItem_GetDataBase()->mike.rippleStart, 0.0f, 120.0f),
      rippleTime("波紋時間[f]", 0, &TopRideItem_GetDataBase()->mike.rippleTime, 1.0f, 999.0f),
      rippleStrength("波紋強さ", 2, &TopRideItem_GetDataBase()->mike.rippleStrength, (-1.0f), 1.0f),
      stopStart("停止開始時刻[f]", 0, &TopRideItem_GetDataBase()->mike.stopStart, 0.0f, 120.0f),
      stopTimeNormal("通常時停止時間[f]", 0, &TopRideItem_GetDataBase()->mike.stopTime[0], 1.0f, 300.0f),
      stopTimeBoost("ブースト時停止時間[f]", 0, &TopRideItem_GetDataBase()->mike.stopTime[1], 1.0f, 300.0f),
      stopTimeHandicapNormal("ハンデ通常時停止時間[f]", 0, &TopRideItem_GetDataBase()->mike.stopTime[2], 1.0f, 300.0f),
      stopTimeHandicapBoost("ハンデブースト時停止時間[f]", 0, &TopRideItem_GetDataBase()->mike.stopTime[3], 1.0f, 300.0f)
{
    *this << life << rippleStart << rippleTime << rippleStrength << stopStart;
    *this << *new WidgetMenuBox::Border("border0");
    *this << stopTimeNormal << stopTimeBoost << stopTimeHandicapNormal << stopTimeHandicapBoost;
}
WidgetAllItemFolder::Clacco::Clacco() : WidgetMenuFolder("クラッコ　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->clacco.life, 0.0f, 5000.0f),
      billboardOfsX("ビルボードＸオフセット[Deg]", 1, &TopRideItem_GetDataBase()->clacco.billboardOfsX, 0.0f, 180.0f),
      riseFrames("上昇フレーム数[f]", 0, &TopRideItem_GetDataBase()->clacco.riseFrames, 1.0f, 999.0f),
      moveFrames("移動フレーム数[f]", 0, &TopRideItem_GetDataBase()->clacco.moveFrames, 1.0f, 999.0f),
      scaleInit("初期スケール", 2, &TopRideItem_GetDataBase()->clacco.scaleInit, 0.0f, 9.99f),
      scaleAdd("増加スケール", 2, &TopRideItem_GetDataBase()->clacco.scaleAdd, 0.0f, 9.99f),
      hoverHeight("滞空高度", 1, &TopRideItem_GetDataBase()->clacco.hoverHeight, 0.0f, 99.9f),
      hoverOfsXMax("滞空最大Ｘオフセット", 1, &TopRideItem_GetDataBase()->clacco.hoverOfsXMax, 0.0f, 999.9f),
      hoverOfsZ("滞空Ｚオフセット", 1, &TopRideItem_GetDataBase()->clacco.hoverOfsZ, 0.0f, 99.9f),
      zLimit("Ｚ位置リミット", 1, &CourseFactory_GetCurrentInfo()->claccoZLimit, (-99.9f), 99.9f),
      eyeAngle("眼球可動角度[Deg]", 0, &TopRideItem_GetDataBase()->clacco.eyeAngle, 0.0f, 180.0f),
      reattackRate("再攻撃率[%]", 0, &TopRideItem_GetDataBase()->clacco.reattackRate, 0.0f, 100.0f),
      attackMax("最大攻撃回数", 0, &TopRideItem_GetDataBase()->clacco.attackMax, 0.0f, 99.0f)
{
    *this << life << billboardOfsX << riseFrames << moveFrames << scaleInit << scaleAdd << hoverHeight << hoverOfsXMax << hoverOfsZ << zLimit << eyeAngle << reattackRate << attackMax;
}
WidgetAllItemFolder::Dareyanen::Dareyanen() : WidgetMenuFolder("ダレヤネン　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->dareyanen.life, 0.0f, 5000.0f),
      time("有効時間[f]", 0, &TopRideItem_GetDataBase()->dareyanen.time, 0.0f, 5000.0f),
      blinkTime("前後点滅時間[f]", 0, &TopRideItem_GetDataBase()->dareyanen.blinkTime, 0.0f, 300.0f),
      red("\220\324\220\254\225\252", 0, &TopRideItem_GetDataBase()->dareyanen.red, 0.0f, 255.0f),
      green("\227\316\220\254\225\252", 0, &TopRideItem_GetDataBase()->dareyanen.green, 0.0f, 255.0f),
      blue("\220\302\220\254\225\252", 0, &TopRideItem_GetDataBase()->dareyanen.blue, 0.0f, 255.0f),
      colorMulRatio("カラー乗算比", 0, &TopRideItem_GetDataBase()->dareyanen.colorMulRatio, 1.0f, 100.0f),
      colorAddRatio("カラー加算比", 0, &TopRideItem_GetDataBase()->dareyanen.colorAddRatio, 1.0f, 100.0f)
{
    *this << life << time << blinkTime << red << green << blue << colorMulRatio << colorAddRatio;
}
WidgetAllItemFolder::Smoke::Smoke() : WidgetMenuFolder("スモーク　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->smoke.life, 0.0f, 5000.0f),
      smokeTime("煙吐き出し時間[f]", 0, &TopRideItem_GetDataBase()->smoke.smokeTime, 0.0f, 5000.0f),
      smokeCount("煙発生個数", 0, &TopRideItem_GetDataBase()->smoke.smokeCount, 0.0f, 100.0f),
      smokeSpeed("煙吐き出し速度[km/h]", 0, &TopRideItem_GetDataBase()->smoke.smokeSpeed, 0.0f, 500.0f),
      airDrag("空気抵抗", 3, &TopRideItem_GetDataBase()->smoke.airDrag, 0.0f, 1.0f),
      smokeAngle("煙吐き出し角度", 0, &TopRideItem_GetDataBase()->smoke.smokeAngle, 0.0f, 180.0f),
      smokeLife("\211\214\216\365\226\275", 0, &TopRideItem_GetDataBase()->smoke.smokeLife, 1.0f, 600.0f),
      smokeRadius("\211\214\224\274\214a", 1, &TopRideItem_GetDataBase()->smoke.smokeRadius, 0.0f, 10.0f),
      stunTime("\215d\222\274[f]", 0, &TopRideItem_GetDataBase()->smoke.stunTime, 0.0f, 600.0f),
      hitSpin("やられ回転数", 0, &TopRideItem_GetDataBase()->smoke.hitSpin, 0.0f, 20.0f)
{
    *this << life << smokeTime << smokeCount << smokeSpeed << airDrag << smokeAngle << smokeLife << smokeRadius;
    *this << *new WidgetMenuBox::Border("border0");
    *this << stunTime;
    *this << hitSpin;
}
WidgetAllItemFolder::Piyorin::Piyorin() : WidgetMenuFolder("ピヨリン　　　"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->piyorin.life, 0.0f, 5000.0f),
      time("有効時間[f]", 0, &TopRideItem_GetDataBase()->piyorin.time, 0.0f, 5000.0f),
      chickMoveTime("ひよこ移動時間[f]", 0, &TopRideItem_GetDataBase()->piyorin.chickMoveTime, 0.0f, 600.0f)
{
    *this << life;
    *this << time;
    *this << chickMoveTime;
}
WidgetAllItemFolder::Ushiroyurerun::Ushiroyurerun() : WidgetMenuFolder("ウシロユレルン"),
      life("アイテム寿命[f]", 0, &TopRideItem_GetDataBase()->ushiroyurerun.life, 0.0f, 5000.0f),
      time("有効時間[f]", 0, &TopRideItem_GetDataBase()->ushiroyurerun.time, 0.0f, 5000.0f)
{
    *this << life;
    *this << time;
}
