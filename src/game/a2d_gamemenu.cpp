#include "types.h"
#include "msl/ansi_files.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "msl/string.h"
#include "msl/math.h"
#include "msl/memory_t.h"
#include "dolphin/card.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/heap.h"
#include "game/fl_card.h"
#include "game/kar_vecops.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_filemenu.h"
#include "game/a2d_gamelists.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_kirbylists.h"
#include "game/a2d_sector.h"
#include "game/a2d_cpuinfo.h"
#include "game/a2d_unit.h"
#include "game/a2d_kurakko.h"
inline WinStdBase* AsWinStdBase(Window* w) { return dynamic_cast<WinStdBase*>(w); }
#include "game/a2d_rumblemgr.h"
#include "game/a2d_gamesession.h"
inline FreeRunResult* AsFreeRunResult(PauseBase* p) { return dynamic_cast<FreeRunResult*>(p); }
#include "game/a2d_gamemenu.h"
#include "game/a2d_autorepeat.h"
#include "game/a2d_topride.h"
#include "game/kar_vector.h"

#define fabsf(x) ((f32)__fabs(x))

extern "C" {
extern HermitCurveCP RumbleHandle2_offHCurve[5], RumbleHandle2_offCurve[5], RumbleHandle2_onCurve[5];
}

static inline f32 toDeg(f32 v) { return v / unitDeg(); }
static inline f32 toPercent(f32 v) { return v / unitPercent(); }
static inline f32 roundDeg(f32 v)
{
    f32 d = unitDeg();
    return v / d * unitDeg();
}
static inline f32 roundPercent(f32 v)
{
    f32 d = unitPercent();
    return v / d * unitPercent();
}

/* the menu's rows into the camera: a unit's value is stored rounded to the row's unit */
static inline void SetPitch(GameCameraStd* c, UnitDeg v) { c->pitch = roundDeg(v.v); }
static inline void SetFov(GameCameraStd* c, UnitDeg v) { c->fov = roundDeg(v.v); }
static inline void SetFollowSpeedH(GameCameraStd* c, UnitPercent v) { c->followSpeedH = roundPercent(v.v); }
static inline void SetFollowSpeedV(GameCameraStd* c, UnitPercent v) { c->followSpeedV = roundPercent(v.v); }
static inline void SetZoomIn(GameCameraStd* c, UnitPercent v) { c->zoomInFollow1P = roundPercent(v.v); }
static inline void SetZoomOut(GameCameraStd* c, UnitPercent v) { c->zoomOutFollow1P = roundPercent(v.v); }
static inline void SetShakeRate(GameCameraStd* c, f32 shakeRate) { c->shakeRate = shakeRate; }
static inline void SetPitch(GameCameraCloseup* c, UnitDeg v) { c->pitch = v.v; }
static inline void SetAzimuth(GameCameraCloseup* c, UnitDeg v) { c->azimuth = v.v; }
static inline void SetPitch(GameCameraFPV* c, UnitDeg v) { c->pitch = v.v; }
static inline void SetShake(GameCamera* c, bool on) { c->shake = on; }
static inline void SetDrawPath(EnemyMgr* m, f32 drawPath) { m->drawPath = drawPath; }
static inline void SetDrawCursor(GameLogo* g, bool on) { g->drawCursor = on; }
static inline void SetDrawPanel(GameLogo* g, bool on) { g->drawPanel = on; }
static inline void SetDrawTimeCount(GameLogo* g, bool on) { g->drawTimeCount = on; }
static inline void SetDrawLapTime(GameLogo* g, bool on) { g->drawLapTime = on; }
static inline void SetTestCount(Quake* q, f32 testCount) { q->testCount = testCount; }
static inline void SetTestAmp(Quake* q, f32 testAmp) { q->testAmp = testAmp; }
static inline void SetTestDecay(Quake* q, f32 testDecay) { q->testDecay = testDecay; }

inline CoursePerform* GetCoursePerform() { return (GetCourse(), CoursePerform_GetDesc()); }
static inline HermitCurveCP* windCurve()
{
    BGA000_GetInfo();
    return BGA000_GetInfo()->propellerWindDir;
}
inline char* bgmName(const u32& i) { return SoundPlayer_GetBgmName(soundPlayer, i); }
static inline void place(WinTag& p, s32 x, s32 y) { p.content->x = p.left() + x; p.content->y = p.top() + y; }
inline WidgetFileFolder::WidgetFileFolder(char* name) : WidgetMenuFolder(name)
{
    *this << load << save << remove;
}
inline WidgetFileFolder::RemoveFileMenu::RemoveFileMenu() : FileMenu("削除") {}
inline WidgetFileFolder::FileMenu::FileMenu(char* name) : WidgetMenuFolder(name) {}
inline WidgetFileFolder::LoadFileMenu::LoadFileMenu() : FileMenu("ロード") {}
GameMenu::GameMenu() : open(false), visible(true), allItem("アイテム設定"), enemy("敵プレイヤー設定"), clearCheck("クリアチェッカ"), playCount("カウント集"), quit("ゲーム終了", false)
{
    file = kar::auto_ptr<WidgetFileFolder>(new WidgetFileFolder("ファイル"));
    top << camera << kirby << enemy << field << allItem << *file << clearCheck << playCount << info << sound << rumble << manpu << quake;
    top << *new WidgetMenuBox::Border("border0");
    top << quit;
    panel = kar::auto_ptr<WinTag>(new WinTag("ポーズメニュー", &top));
    place(*panel, 0x20, 0x20);
    panel->Open();
}
GameMenu::TopMenu::TopMenu() {}
inline StdWindowMgr* menuWindowMgr() { return dynamic_cast<StdWindowMgr*>(dynamic_cast<WindowMgr*>(Singleton<WindowMgr>::instance)); }
bool GameMenu::Update()
{
    if (open) {
        menuWindowMgr()->Update();
        if (HSD_PadCopyStatus[0].trigger & 0x400) visible = !visible;
        open = !(HSD_PadCopyStatus[0].trigger & 0x1000);
        if (!open) visible = true;
    } else {
        open = (HSD_PadCopyStatus[0].trigger >> 12) & 1;
        if (open) fn_SoundPlayer_StopAll(soundPlayer);
    }
    if ((HSD_PadCopyStatus[0].button & 0x1160) == 0x1160) quit.setOn(true);
    return open;
}
static inline Vec getEye(GameCamera* cam) { Vec v;HSD_CObjGetEyePosition(cam->cobj, &v); return v; }
static inline Vec getInterest(GameCamera* cam) { Vec v;HSD_CObjGetInterest(cam->cobj, &v); return v; }
static inline void setInterest(GameCamera* cam, Vec v) { HSD_CObjSetInterest(cam->cobj, &v); }
static inline Vec operator-(Vec a, const Vec& b) { PSVECSubtract(&a, &b, &a); return a; }
static inline Vec cross(Vec a, const Vec& b) { PSVECCrossProduct(&a, &b, &a); return a; }
static inline Vec operator*(Vec a, f32 s) { PSVECScale(&a, &a, s); return a; }
static inline void operator-=(Vec& a, const Vec& b) { PSVECSubtract(&a, &b, &a); }
static inline void operator+=(Vec& a, const Vec& b) { PSVECAdd(&a, &b, &a); }
static inline void normalize(Vec& a) { PSVECNormalize(&a, &a); }
static Vec yAxis() { return Vec(0.0f, 1.0f, 0.0f); }
void GameMenu::TopMenu::Update(Window* window, s32 x, s32 y)
{
    WinStdBase* pad = dynamic_cast<WinStdBase*>(window);
    if (menuWindowMgr()->visible) {
        if (pad->IsButtonTriggered(1)) { u8 on = menuWindowMgr()->visible; menuWindowMgr()->visible = !on; }
    } else {
        HermitCurve st;
        f32 sx, sy, f27, f26, f25, f24, t;
        st.key = getInstance<AutoRepeat>()->GetStickCurveX();
        st.n = 3;
        sx = st.Eval(fabsf(pad->GetStickX())) * ((pad->GetStickX() < 0.0f) ? -1.0f : 1.0f);
        sy = st.Eval(fabsf(pad->GetStickY())) * ((pad->GetStickY() < 0.0f) ? -1.0f : 1.0f);
        f27 = 0.0f;
        f26 = f27;
        f25 = f27;
        f24 = f27;
        if (pad->IsButtonHeld(9)) {
            t = pad->GetSubStickY();
            if (t >= 0.0f) f25 = t; else f24 = -t;
        } else {
            f27 = st.Eval(fabsf(pad->GetSubStickX())) * ((pad->GetSubStickX() < 0.0f) ? -1.0f : 1.0f);
            f26 = st.Eval(fabsf(pad->GetSubStickY())) * ((pad->GetSubStickY() < 0.0f) ? -1.0f : 1.0f);
            f25 = st.Eval(pad->GetAnalogL());
            f24 = st.Eval(pad->GetAnalogR());
        }
        {
            Vec eye = getEye(getInstance<GameCamera>());
            Vec dir = getInterest(getInstance<GameCamera>()) - eye;
            normalize(dir);
            Vec right = cross(yAxis(), dir);
            normalize(right);
            Vec upv = cross(dir, right);
            eye -= (right * sx - upv * sy) * 0.4f;
            dir -= (right * f27 - upv * f26) * 0.02f;
            eye += (dir * (f24 - f25)) * 1.0f;
            HSD_CObjSetEyePosition(getInstance<GameCamera>()->cobj, &eye);
            setInterest(getInstance<GameCamera>(), eye + dir);
        }
        if (pad->IsButtonTriggered(0) || pad->IsButtonTriggered(1)) { u8 on = menuWindowMgr()->visible; menuWindowMgr()->visible = !on; }
    }
    WidgetMenuBox::Update(window, x, y);
}
GameMenu::Camera::Camera() : WidgetMenuFolder("カメラ設定"),
      cameraType("カメラ種別"),
      pitch("ふ角[deg]", 0, 10.0f, 85.0f),
      fov("画角[deg]", 0, 10.0f, 90.0f),
      followSpeedH("水平追従速度[%/f]", 0, 1.0f, 100.0f),
      followSpeedV("垂直追従速度[%/f]", 0, 1.0f, 100.0f),
      zoomInFollow1P("１人プレイ拡大追従率[%]", 0, 1.0f, 100.0f),
      zoomOutFollow1P("１人プレイ縮小追従率[%]", 0, 1.0f, 100.0f),
      frontDist("前方距離[m]", 1, 0.0f, 50.0f),
      frontDist1P("１人プレイ前方距離[m]", 1, 0.0f, 50.0f),
      extraDist("余分に写す距離[m]", 1, 0.0f, 50.0f),
      extraRouteWidth("余分に写すルート幅[m]", 1, 0.0f, 20.0f),
      fixedCamera("固定カメラ", false),
      targetKirby("写すカービィ番号", 0, 0.0f, 3.0f),
      closeupPitch("ふ角[deg]", 0, -10.0f, 85.0f),
      kirbyDist("カービィ間距離[m]", 0, 1.0f, 50.0f),
      azimuth("方位角[deg]", 0, 0.0f, 360.0f),
      azimuthSpeed("方位角変化速度", 3, 0.0f, 1.0f),
      humanExtraDist("人間プレイヤ余分に写す距離[m]", 1, 0.0f, 50.0f),
      fixedCameraPos1("固定カメラ座標1[m]", 1, 3, -99.0f, 99.0f),
      fixedCameraPos2("固定カメラ座標2[m]", 1, 3, -99.0f, 99.0f)
{
    u32 i;
    cameraType.menu.AddItem("標準");
    cameraType.menu.AddItem("注目");
    cameraType.menu.AddItem("一人称");
    cameraType.menu.AddItem("固定");
    *this << cameraType;
    *this << *new WidgetMenuBox::Border("border0");
    pitch.plain.put(toDeg(getInstance<GameCameraStd>()->pitch));
    fov.plain.put(toDeg(getInstance<GameCameraStd>()->fov));
    followSpeedH.plain.put(toPercent(getInstance<GameCameraStd>()->followSpeedH));
    followSpeedV.plain.put(toPercent(getInstance<GameCameraStd>()->followSpeedV));
    zoomInFollow1P.plain.put(toPercent(getInstance<GameCameraStd>()->zoomInFollow1P));
    zoomOutFollow1P.plain.put(toPercent(getInstance<GameCameraStd>()->zoomOutFollow1P));
    frontDist.plain.put(getInstance<GameCameraStd>()->frontDist);
    frontDist1P.plain.put(getInstance<GameCameraStd>()->frontDist1P);
    extraDist.plain.put(getInstance<GameCameraStd>()->extraDist);
    extraRouteWidth.plain.put(getInstance<GameCameraStd>()->extraRouteWidth);
    if (0.0f == getInstance<GameCameraStd>()->followBlend) fixedCamera.plain.setOn(true);
    *this << fixedCamera << pitch << fov << followSpeedH << followSpeedV << zoomInFollow1P << zoomOutFollow1P << frontDist << frontDist1P << extraDist << extraRouteWidth;
    *this << *new WidgetMenuBox::Border("border0");
    targetKirby.plain.put(getInstance<GameCameraCloseup>()->targetKirby);
    closeupPitch.plain.put(toDeg(getInstance<GameCameraCloseup>()->pitch));
    kirbyDist.plain.put(getInstance<GameCameraCloseup>()->kirbyDist);
    azimuth.plain.put(toDeg(getInstance<GameCameraCloseup>()->azimuth));
    azimuthSpeed.plain.put(getInstance<GameCameraCloseup>()->azimuthSpeed);
    *this << targetKirby << closeupPitch << kirbyDist << azimuth << azimuthSpeed;
    *this << *new WidgetMenuBox::Border("border0");
    humanExtraDist.plain.put(CourseFactory_GetCurrentInfo()->humanExtraDist);
    for (i = 0; i < 3; i++) fixedCameraPos1.rows.data[i]->put(CourseFactory_GetCurrentInfo()->fixedCameraPos[i]);
    for (i = 0; i < 3; i++) fixedCameraPos2.rows.data[i]->put(CourseFactory_GetCurrentInfo()->fixedCameraPos[i + 3]);
    *this << humanExtraDist;
    *this << fixedCameraPos1;
    *this << fixedCameraPos2;
}
void GameMenu::Camera::Update(Window* window, s32, s32)
{
    u32 i;
    switch (cameraType.menu.index) {
    case 0: getInstance<GameCamera>()->policy = getInstance<GameCameraStd>(); break;
    case 1: getInstance<GameCamera>()->policy = getInstance<GameCameraCloseup>(); break;
    case 2: getInstance<GameCamera>()->policy = getInstance<GameCameraFPV>(); break;
    case 3: getInstance<GameCamera>()->policy = getInstance<GameCameraFix>(); break;
    }
    SetPitch(getInstance<GameCameraStd>(), UnitDeg(pitch.plain.get()));
    SetFov(getInstance<GameCameraStd>(), UnitDeg(fov.plain.get()));
    SetFollowSpeedH(getInstance<GameCameraStd>(), UnitPercent(followSpeedH.plain.get()));
    SetFollowSpeedV(getInstance<GameCameraStd>(), UnitPercent(followSpeedV.plain.get()));
    SetZoomIn(getInstance<GameCameraStd>(), UnitPercent(zoomInFollow1P.plain.get()));
    SetZoomOut(getInstance<GameCameraStd>(), UnitPercent(zoomOutFollow1P.plain.get()));
    getInstance<GameCameraStd>()->frontDist = frontDist.plain.get();
    getInstance<GameCameraStd>()->frontDist1P = frontDist1P.plain.get();
    getInstance<GameCameraStd>()->extraDist = extraDist.plain.get();
    getInstance<GameCameraStd>()->extraRouteWidth = extraRouteWidth.plain.get();
    getInstance<GameCameraStd>()->followBlend = fixedCamera.plain.on ? 0.0f : 1.0f;
    getInstance<GameCameraCloseup>()->targetKirby = targetKirby.plain.get();
    getInstance<GameCameraFPV>()->targetKirby = targetKirby.plain.get();
    SetPitch(getInstance<GameCameraCloseup>(), UnitDeg(closeupPitch.plain.get()));
    SetPitch(getInstance<GameCameraFPV>(), UnitDeg(closeupPitch.plain.get()));
    getInstance<GameCameraCloseup>()->kirbyDist = kirbyDist.plain.get();
    getInstance<GameCameraFPV>()->kirbyDist = kirbyDist.plain.get();
    SetAzimuth(getInstance<GameCameraCloseup>(), UnitDeg(azimuth.plain.get()));
    getInstance<GameCameraCloseup>()->azimuthSpeed = azimuthSpeed.plain.get();
    if (selected) {
        CourseFactory_GetCurrentInfo()->humanExtraDist = humanExtraDist.plain.get();
        for (i = 0; i < 3; i++) CourseFactory_GetCurrentInfo()->fixedCameraPos[i] = fixedCameraPos1.rows.data[i]->get();
        for (i = 0; i < 3; i++) CourseFactory_GetCurrentInfo()->fixedCameraPos[i + 3] = fixedCameraPos2.rows.data[i]->get();
    } else {
        humanExtraDist.plain.put(CourseFactory_GetCurrentInfo()->humanExtraDist);
        for (i = 0; i < 3; i++) fixedCameraPos1.rows.data[i]->put(CourseFactory_GetCurrentInfo()->fixedCameraPos[i]);
        for (i = 0; i < 3; i++) fixedCameraPos2.rows.data[i]->put(CourseFactory_GetCurrentInfo()->fixedCameraPos[i + 3]);
    }
    if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5)) {
        CourseFactory_GetCurrentInfo();
        CourseFactory_DumpInfo();
    }
}
GameMenu::Enemy::Enemy(char* name) : WidgetMenuFolder(name), x1AC(0),
      drawPath("コースパス表示", false),
      debugCpuPlayer("思考表示", 0, &CpuControl_GetParam()->debugCpuPlayer, 0.0f, 4.0f),
      cpuType("ＣＰＵタイプ", 0, 8, 0.0f, 99.0f),
      cpuLevel("ＣＰＵレベル", 0, 4, 0.0f, 4.0f),
      quickSpinRate("クイックスピン[%]", 0, 5, 0.0f, 100.0f),
      attackRate("攻撃確率[%]　　　", 0, 5, 0.0f, 100.0f),
      fleeRate("回避確率[%]　　　", 0, 5, 0.0f, 100.0f),
      itemFocusRate("アイテム注目率[%]", 0, 5, 0.0f, 100.0f),
      yakumonoFocusRate("ヤクモノ注目率[%]", 0, 5, 0.0f, 100.0f),
      handicapRate("ハンデ率[%]　　　", 0, 5, -999.0f, 100.0f),
      dumbRate("バカ確率[%]　　　", 0, 5, 0.0f, 100.0f),
      dumbTime("バカ時間[f]", 0, 2, 1.0f, 1000.0f),
      wallDistConst("壁判定距離係数", 1, &CpuControl_GetParam()->wallDistConst, 0.0f, 100.0f),
      virtualPushSpeed("仮想プッシュ速度[km/h]", 0, &CpuControl_GetParam()->virtualPushSpeed, 1.0f, 999.0f),
      itemReactDist("アイテム距離[m]", 0, 2, 0.0f, 100.0f),
      itemReactAngle("アイテム角度[deg]", 0, 3, 0.0f, 180.0f),
      attackDist("攻撃距離[m]", 0, 2, 0.0f, 100.0f),
      attackAngle("攻撃角度[deg]", 0, &CpuControl_GetParam()->attackAngle, 0.0f, 180.0f),
      missileAttackDist("ミサイル攻撃距離[m]", 0, 2, 0.0f, 100.0f),
      missileAttackAngle("ミサイル攻撃角度[deg]", 0, &CpuControl_GetParam()->missileAttackAngle, 0.0f, 180.0f),
      bombAttackDist("ボム攻撃距離[m]", 0, 2, 0.0f, 100.0f),
      bombAttackAngle("ボム攻撃角度[deg]", 0, &CpuControl_GetParam()->bombAttackAngle, 0.0f, 180.0f),
      fleeDist("攻撃回避距離[m]", 0, &CpuControl_GetParam()->fleeDist, 0.0f, 99.0f),
      rankDumbRate("順位毎バカ確立[%]", 0, 4, 0.0f, 100.0f),
      actionTimer("行動確率タイマー[f]", 0, &CpuControl_GetParam()->actionTimer, 0.0f, 10000.0f),
      typePushSpeed("プッシュスピード", 0, 9, 1.0f, 99.0f),
      typeAttack("攻撃フェチ　　　", 0, 9, 1.0f, 99.0f),
      typeItem("アイテムフェチ　", 0, 9, 1.0f, 99.0f),
      typeSpin("スピンフェチ　　", 0, 9, 1.0f, 99.0f)
{
    u32 i;
    f32 k;
    for (i = 0; i < 4; i++) {
        cpuLevel.rows.data[i]->put(CpuControl_GetParam()->cpuLevel[i]);
        rankDumbRate.rows.data[i]->put(CpuControl_GetParam()->rankDumbRate[i]);
    }
    for (i = 0; i < 8; i++) {
        cpuType.rows.data[i]->put(CpuControl_GetParam()->cpuType[i]);
    }
    k = 10.0f;
    for (i = 0; i < 9; i++) {
        typePushSpeed.rows.data[i]->put(CpuControl_GetParam()->typePushSpeed[i]);
        typeAttack.rows.data[i]->put(k * CpuControl_GetParam()->typeAttack[i]);
        typeItem.rows.data[i]->put(k * CpuControl_GetParam()->typeItem[i]);
        typeSpin.rows.data[i]->put(k * CpuControl_GetParam()->typeSpin[i]);
    }
    for (i = 0; i < 5; i++) {
        quickSpinRate.rows.data[i]->put(CpuControl_GetParam()->quickSpinRate[i]);
        attackRate.rows.data[i]->put(CpuControl_GetParam()->attackRate[i]);
        fleeRate.rows.data[i]->put(CpuControl_GetParam()->fleeRate[i]);
        itemFocusRate.rows.data[i]->put(CpuControl_GetParam()->itemFocusRate[i]);
        yakumonoFocusRate.rows.data[i]->put(CpuControl_GetParam()->yakumonoFocusRate[i]);
        handicapRate.rows.data[i]->put(CpuControl_GetParam()->handicapRate[i]);
        dumbRate.rows.data[i]->put(CpuControl_GetParam()->dumbRate[i]);
    }
    for (i = 0; i < 2; i++) {
        dumbTime.rows.data[i]->put(CpuControl_GetParam()->dumbTime[i]);
        itemReactDist.rows.data[i]->put(CpuControl_GetParam()->itemReactDist[i]);
        attackDist.rows.data[i]->put(CpuControl_GetParam()->attackDist[i]);
        missileAttackDist.rows.data[i]->put(CpuControl_GetParam()->missileAttackDist[i]);
        bombAttackDist.rows.data[i]->put(CpuControl_GetParam()->bombAttackDist[i]);
    }
    for (i = 0; i < 3; i++) {
        itemReactAngle.rows.data[i]->put(CpuControl_GetParam()->itemReactAngle[i]);
    }
    *this << drawPath << debugCpuPlayer << cpuLevel << cpuType;
    *this << *new WidgetMenuBox::Border("border0");
    *this << quickSpinRate << itemFocusRate << yakumonoFocusRate << attackRate << fleeRate << handicapRate << dumbRate;
    *this << *new WidgetMenuBox::Border("border0");
    *this << rankDumbRate << dumbTime << itemReactDist << itemReactAngle << attackDist << attackAngle << missileAttackDist << missileAttackAngle << bombAttackDist << bombAttackAngle << fleeDist << virtualPushSpeed << wallDistConst << actionTimer << typePushSpeed << typeAttack << typeItem << typeSpin;
}
void GameMenu::Enemy::Update(Window* window, s32, s32)
{
    u32 i;
    SetDrawPath(getInstance<EnemyMgr>(), drawPath.plain.on ? 1.0f : 0.0f);
    for (i = 0; i < 4; i++) {
        CpuControl_GetParam()->cpuLevel[i] = cpuLevel.rows.data[i]->get();
        CpuControl_GetParam()->rankDumbRate[i] = rankDumbRate.rows.data[i]->get();
    }
    for (i = 0; i < 8; i++) {
        CpuControl_GetParam()->cpuType[i] = cpuType.rows.data[i]->get();
    }
    for (i = 0; i < 9; i++) {
        CpuControl_GetParam()->typePushSpeed[i] = typePushSpeed.rows.data[i]->get();
        CpuControl_GetParam()->typeAttack[i] = typeAttack.rows.data[i]->get() / 10.0f;
        CpuControl_GetParam()->typeItem[i] = typeItem.rows.data[i]->get() / 10.0f;
        CpuControl_GetParam()->typeSpin[i] = typeSpin.rows.data[i]->get() / 10.0f;
    }
    for (i = 0; i < 5; i++) {
        CpuControl_GetParam()->quickSpinRate[i] = quickSpinRate.rows.data[i]->get();
        CpuControl_GetParam()->attackRate[i] = attackRate.rows.data[i]->get();
        CpuControl_GetParam()->fleeRate[i] = fleeRate.rows.data[i]->get();
        CpuControl_GetParam()->itemFocusRate[i] = itemFocusRate.rows.data[i]->get();
        CpuControl_GetParam()->yakumonoFocusRate[i] = yakumonoFocusRate.rows.data[i]->get();
        CpuControl_GetParam()->handicapRate[i] = handicapRate.rows.data[i]->get();
        CpuControl_GetParam()->dumbRate[i] = dumbRate.rows.data[i]->get();
    }
    for (i = 0; i < 2; i++) {
        CpuControl_GetParam()->dumbTime[i] = dumbTime.rows.data[i]->get();
        CpuControl_GetParam()->itemReactDist[i] = itemReactDist.rows.data[i]->get();
        CpuControl_GetParam()->attackDist[i] = attackDist.rows.data[i]->get();
        CpuControl_GetParam()->missileAttackDist[i] = missileAttackDist.rows.data[i]->get();
        CpuControl_GetParam()->bombAttackDist[i] = bombAttackDist.rows.data[i]->get();
    }
    for (i = 0; i < 3; i++) {
        CpuControl_GetParam()->itemReactAngle[i] = itemReactAngle.rows.data[i]->get();
    }
    if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5)) CpuControl_PrintInfo(CpuControl_GetParam());
}
GameMenu::Field::Field() : WidgetMenuFolder("コース設定"),
      drawWire("ワイヤー表示", false),
      drawRoute("経路表示", false),
      course("経路詳細"),
      gravity("重力加速度[m/s/s]", 1, &GetCoursePerform()->gravity, 0.0f, 100.0f),
      wallBounce("壁弾性係数", 2, &GetCoursePerform()->wallBounce, 0.0f, 1.0f),
      wallFriction("壁摩擦係数", 2, &GetCoursePerform()->wallFriction, 0.0f, 1.0f),
      ground(GetCoursePerform())
{
    *this << drawWire << drawRoute << course << gravity << wallBounce << wallFriction << ground;
    *this << *new WidgetMenuBox::Border("border0");
    *this << bg0 << bg1 << bg3 << bg4 << bg5 << bg8 << bgA;
}
void GameMenu::Field::Update(Window* window, s32, s32)
{
    if (selected && dynamic_cast<WinStdBase*>(window)->IsButtonTriggered(5)) CoursePerform_Print(CoursePerform_GetDesc());
}
GameMenu::Field::GroundTop::GroundTop(CoursePerform* p) : WidgetMenuFolder("地面設定")
{
    arr = new Ground*[12];
    for (u32 i = 0; i < 12; i++) {
        arr[i] = new Ground(&p->ground[i]);
        *this << *arr[i];
    }
}
GameMenu::Field::GroundTop::~GroundTop()
{
    for (u32 i = 0; i < 12; i++) delete arr[i];
    ::operator delete(arr);
}
GameMenu::Field::GroundTop::Ground::Ground(GroundPerform* p) : WidgetMenuFolder(p->name),
      frictionNormal("ノーマル時摩擦係数", 2, &p->friction[0], 0.0f, 5.0f),
      frictionPush("プッシュ時摩擦係数", 2, &p->friction[1], 0.0f, 5.0f),
      bumpPeriodNormal("ノーマル時バンプ周期[m]", 2, &p->bumpPeriod[0], 0.0f, 10.0f),
      bumpPeriodPush("プッシュ時バンプ周期[m]", 2, &p->bumpPeriod[1], 0.0f, 10.0f),
      bumpHeightNormal("ノーマル時バンプ高さ[m]", 2, &p->bumpHeight[0], 0.0f, 1.0f),
      bumpHeightPush("プッシュ時バンプ高さ[m]", 2, &p->bumpHeight[1], 0.0f, 1.0f)
{
    *this << frictionNormal << frictionPush << bumpPeriodNormal << bumpPeriodPush << bumpHeightNormal << bumpHeightPush;
}
GameMenu::Field::BG0000::BG0000() : WidgetMenuFolder("BG0000設定"),
      bombMaxCount("ボム最大発生数", 0, &BG0000_GetInfo()->bombMaxCount, 0.0f, 20.0f),
      bombGrowTime("ボム成長時間[f]", 0, &BG0000_GetInfo()->bombGrowTime, 0.0f, 1000.0f),
      bombFuseTime("ボム待機時間[f]", 0, &BG0000_GetInfo()->bombFuseTime, 0.0f, 1000.0f),
      bombFuseJitter("爆発時間ばらつき[f]", 0, &BG0000_GetInfo()->bombFuseJitter, 0.0f, 100.0f),
      bombBlinkTime("ボム点滅時間[f]", 0, &BG0000_GetInfo()->bombBlinkTime, 0.0f, 1000.0f),
      bombPopMinSpeed("弾け最低速度[km/h]", 0, &BG0000_GetInfo()->bombPopMinSpeed, 0.0f, 100.0f),
      bombPopMaxSpeed("弾け最高速度[km/h]", 0, &BG0000_GetInfo()->bombPopMaxSpeed, 0.0f, 100.0f),
      bombExplodeTime("ボム爆発時間[f]", 0, &BG0000_GetInfo()->bombExplodeTime, 0.0f, 1000.0f),
      bombBlowTime("ボム爆発時間[f]", 0, &BG0000_GetInfo()->bombBlowTime, 0.0f, 600.0f),
      bombBlowRadius("ボム爆発半径[m]", 1, &BG0000_GetInfo()->bombBlowRadius, 0.1f, 20.0f),
      bombKnockSpeed("ボム吹き飛ばし速度[km/h]", 0, &BG0000_GetInfo()->bombKnockSpeed, 0.0f, 500.0f),
      bombKnockStun("ボム吹き飛ばし硬直[f]", 0, &BG0000_GetInfo()->bombKnockStun, 0.0f, 600.0f),
      bombKnockAngle("ボム吹き飛ばし角度[deg]", 0, &BG0000_GetInfo()->bombKnockAngle, 0.0f, 600.0f),
      bombHopSpeed("ボムのホップ速度[km/h]", 0, &BG0000_GetInfo()->bombHopSpeed, 0.0f, 1000.0f),
      bombHitStop("ボムのヒットストップ[f]", 0, &BG0000_GetInfo()->bombHitStop, 0.0f, 10.0f),
      hitSpinH("やられ横回転数", 0, &BG0000_GetInfo()->hitSpinH, 0.0f, 50.0f),
      hitSpinV("やられ縦回転数", 0, &BG0000_GetInfo()->hitSpinV, 0.0f, 50.0f),
      dashPanelCount("ダッシュパネル数", 0, &BG0000_GetInfo()->dashPanelCount, 0.0f, 8.0f),
      dashPanelASpeed("ダッシュボードＡ速度[km/h]", 0, &BG0000_GetInfo()->dashPanelASpeed, 0.0f, 300.0f),
      dashPanelBSpeed("ダッシュボードＢ速度[km/h]", 0, &BG0000_GetInfo()->dashPanelBSpeed, 0.0f, 300.0f)
{
    *this << bombMaxCount << bombGrowTime << bombFuseTime << bombFuseJitter << bombBlinkTime << bombPopMinSpeed << bombPopMaxSpeed << bombExplodeTime << bombBlowTime << bombBlowRadius << bombKnockSpeed << bombKnockStun << bombKnockAngle << bombHopSpeed << bombHitStop << hitSpinH << hitSpinV << dashPanelCount << dashPanelASpeed << dashPanelBSpeed;
}
GameMenu::Field::BG1000::BG1000() : WidgetMenuFolder("BG1000設定"),
      floorReactInterval("崩れる床の反応インターバル時間[f]", 0, &BG1000_GetInfo()->floorReactInterval, 0.0f, 999.0f),
      floorStartCount("崩れる床の作動開始までの反応回数", 0, &BG1000_GetInfo()->floorStartCount, 1.0f, 99.0f),
      floorWarnCount("崩れる床の崩壊予兆までの反応回数", 0, &BG1000_GetInfo()->floorWarnCount, 1.0f, 99.0f),
      floorRiseSpeed("崩れる床の上昇スピード[km/h]", 1, &BG1000_GetInfo()->floorRiseSpeed, 0.1f, 999.9f),
      floorFallSpeed("崩れる床の下降スピード[km/h]", 1, &BG1000_GetInfo()->floorFallSpeed, 0.1f, 999.9f),
      floorRestoreWait("崩れる床が元に戻るまでの待ち時間[s]", 0, &BG1000_GetInfo()->floorRestoreWait, 0.0f, 9999.0f),
      rockReactInterval("崩れる岩の反応インターバル時間[f]", 0, &BG1000_GetInfo()->rockReactInterval, 0.0f, 999.0f),
      rockBreakCount("崩れる岩の崩壊までの反応回数", 0, &BG1000_GetInfo()->rockBreakCount, 1.0f, 99.0f),
      rockWarnCount("崩れる岩の崩壊予兆までの反応回数", 0, &BG1000_GetInfo()->rockWarnCount, 1.0f, 99.0f),
      rockRestoreWait("崩れる岩が元に戻るまでの待ち時間[s]", 0, &BG1000_GetInfo()->rockRestoreWait, 0.0f, 9999.0f),
      rockHitSpeed("崩れる岩あたりのスピード[km/h]", 1, &BG1000_GetInfo()->rockHitSpeed, 0.1f, 999.9f),
      bridgeShake("崩れる橋の振動の大きさ[m]", 2, &BG1000_GetInfo()->bridgeShake, 0.05f, 0.99f),
      bridgeFallAccel("崩れる橋の落下加速度[km/h]", 3, &BG1000_GetInfo()->bridgeFallAccel, 0.001f, 0.999f),
      bridgeDurability("崩れる橋の耐久カウント", 0, &BG1000_GetInfo()->bridgeDurability, 1.0f, 9999.0f),
      bridgeSinkWarnCount("崩れる橋のまえぶれカウント", 0, &BG1000_GetInfo()->bridgeSinkWarnCount, 1.0f, 9999.0f),
      bridgeSinkDepth("崩れる橋の沈む深さ[m]", 2, &BG1000_GetInfo()->bridgeSinkDepth, -10.0f, 0.0f),
      bridgeSinkSpeed("崩れる橋の沈む速度[m/f]", 2, &BG1000_GetInfo()->bridgeSinkSpeed, 0.0f, 1.0f),
      antlionRadius("ありじごくに捕まるエリアの半径[m]", 2, &BG1000_GetInfo()->antlionRadius, 0.01f, 10.0f),
      antlionPull("ありじごく中心部の吸引力[km/h]", 0, &BG1000_GetInfo()->antlionPull, 1.0f, 999.0f),
      antlionPullDecay("ありじごくの吸引力の減衰率[%]", 0, &BG1000_GetInfo()->antlionPullDecay, 0.0f, 100.0f),
      antlionHoldTime("ありじごくに落ちた時の拘束時間[f]", 0, &BG1000_GetInfo()->antlionHoldTime, 0.0f, 999.0f),
      antlionShortcutRate("ありじごくショートカットする確率[%]", 0, &BG1000_GetInfo()->antlionShortcutRate, 0.0f, 100.0f),
      antlionBlowbackY1("ありじごくに戻される座標Ｙ１", 1, &BG1000_GetInfo()->antlionBlowbackY1, 0.0f, 200.0f),
      antlionBlowbackY2("ありじごくに戻される座標Ｙ２", 1, &BG1000_GetInfo()->antlionBlowbackY2, 0.0f, 200.0f),
      antlionBlowbackX("ありじごくに戻される座標Ｘ", 1, &BG1000_GetInfo()->antlionBlowbackX, -20.0f, 20.0f),
      antlionShortcutY1("ありじごくショートカット座標Ｙ１", 1, &BG1000_GetInfo()->antlionShortcutY1, 0.0f, 200.0f),
      antlionShortcutY2("ありじごくショートカット座標Ｙ２", 1, &BG1000_GetInfo()->antlionShortcutY2, 0.0f, 200.0f),
      antlionShortcutX("ありじごくショートカット座標Ｘ", 1, &BG1000_GetInfo()->antlionShortcutX, -20.0f, 20.0f),
      antlionCpuDangerRadius("ありじごくCPU用危険半径[m]", 0, &BG1000_GetInfo()->antlionCpuDangerRadius, 1.0f, 99.0f),
      wormBiteDist("サンドワームが噛み付く距離[m]", 1, &BG1000_GetInfo()->wormBiteDist, 1.0f, 99.0f),
      wormShootDist("サンドワームが弾を撃つ距離[m]", 1, &BG1000_GetInfo()->wormShootDist, 1.0f, 99.0f),
      wormIdleMin("サンドワームぼけっとしてる最短時間[f]", 0, &BG1000_GetInfo()->wormIdleMin, 1.0f, 9999.0f),
      wormIdleMax("サンドワームぼけっとしてる最長時間[f]", 0, &BG1000_GetInfo()->wormIdleMax, 1.0f, 9999.0f),
      wormBurrowMin("サンドワーム地面潜っている最短時間[f]", 0, &BG1000_GetInfo()->wormBurrowMin, 1.0f, 9999.0f),
      wormBurrowMax("サンドワーム地面潜っている最長時間[f]", 0, &BG1000_GetInfo()->wormBurrowMax, 1.0f, 9999.0f),
      wormSuction("サンドワーム吸引力", 0, &BG1000_GetInfo()->wormSuction, 1.0f, 999.0f),
      wormSuctionRadius("サンドワーム吸引半径", 1, &BG1000_GetInfo()->wormSuctionRadius, 1.0f, 99.0f),
      sandShotShadowRadius("サンド弾の影半径[m]", 1, &BG1000_GetInfo()->sandShotShadowRadius, 0.1f, 10.0f),
      sandShotCrashRadius("サンド弾のクラッシュ半径[m]", 1, &BG1000_GetInfo()->sandShotCrashRadius, 0.1f, 10.0f),
      sandShotCrashStun("サンド弾のクラッシュ硬直時間[f]", 0, &BG1000_GetInfo()->sandShotCrashStun, 0.0f, 1000.0f),
      sandShotCrashSpeed("サンド弾のクラッシュ速度[km/h]", 0, &BG1000_GetInfo()->sandShotCrashSpeed, 0.0f, 1000.0f),
      sandShotSpinCount("サンド弾のやられ回転数", 0, &BG1000_GetInfo()->sandShotSpinCount, 0.0f, 100.0f),
      yakuRecoverTime("暴走からヤクモノが復帰する時間[s]", 1, &BG1000_GetInfo()->yakuRecoverTime, 0.0f, 100.0f)
{
    *this << floorReactInterval << floorStartCount << floorWarnCount << floorRiseSpeed << floorFallSpeed << floorRestoreWait << rockReactInterval << rockBreakCount << rockWarnCount << rockRestoreWait << rockHitSpeed << bridgeShake << bridgeFallAccel << bridgeDurability << bridgeSinkWarnCount << bridgeSinkDepth << bridgeSinkSpeed << antlionRadius << antlionPull << antlionPullDecay << antlionHoldTime << antlionShortcutRate << antlionBlowbackY1 << antlionBlowbackY2 << antlionBlowbackX << antlionShortcutY1 << antlionShortcutY2 << antlionShortcutX << antlionCpuDangerRadius << wormBiteDist << wormShootDist << wormIdleMin << wormIdleMax << wormBurrowMin << wormBurrowMax << wormSuction << wormSuctionRadius << sandShotShadowRadius << sandShotCrashRadius << sandShotCrashStun << sandShotCrashSpeed << sandShotSpinCount << yakuRecoverTime;
}
GameMenu::Field::BG3000::BG3000() : WidgetMenuFolder("BG3000設定"),
      islandBobPeriod("浮島上下周期[f]", 0, &BG3000_GetInfo()->islandBobPeriod, 1.0f, 999.0f),
      islandSwitchHeight("浮島スイッチ反応高さ[m]", 2, &BG3000_GetInfo()->islandSwitchHeight, 0.0f, 99.0f),
      islandShakeAmp("浮島上下振幅[m]", 2, &BG3000_GetInfo()->islandShakeAmp, 0.0f, 99.0f),
      islandJumpSpeed("浮島ジャンプ上昇速度[km/h]", 1, &BG3000_GetInfo()->islandJumpSpeed, 0.0f, 9999.0f),
      conveyorSpeedCoef("ベルトコンベア速度係数", 1, &BG3000_GetInfo()->conveyorSpeedCoef, 0.0f, 9.9f),
      conveyorSlopeCoef("ベルトコンベアによる登坂影響係数", 1, &BG3000_GetInfo()->conveyorSlopeCoef, 0.0f, 99.9f),
      springboardSpring("跳ね板バネ係数", 2, &BG3000_GetInfo()->springboardSpring, 0.0f, 99.99f),
      springboardShakeTime("跳ね板振動時間[f]", 0, &BG3000_GetInfo()->springboardShakeTime, 0.0f, 999.9f),
      springboardWeight("跳ね板ウエイト", 0, &BG3000_GetInfo()->springboardWeight, 1.0f, 999.9f),
      springboardKirbyWeight("跳ね板でのカービィウエイト", 1, &BG3000_GetInfo()->springboardKirbyWeight, 1.0f, 999.9f),
      springboardJumpSpeed("跳ね板ジャンプ上昇速度[km/h]", 1, &BG3000_GetInfo()->springboardJumpSpeed, 0.0f, 9999.0f),
      spinIslandSpeed("回転島回転数[Deg/f]", 2, &BG3000_GetInfo()->spinIslandSpeed, 0.0f, 9.99f),
      spinIslandReverseOk("回転島逆回転許可", 0, &BG3000_GetInfo()->spinIslandReverseOk, 0.0f, 1.0f)
{
    *this << islandBobPeriod << islandShakeAmp << islandSwitchHeight << islandJumpSpeed << conveyorSpeedCoef << conveyorSlopeCoef << springboardSpring << springboardShakeTime << springboardWeight << springboardKirbyWeight << springboardJumpSpeed << spinIslandSpeed << spinIslandReverseOk;
}
GameMenu::Field::BG4000::BG4000() : WidgetMenuFolder("BG4000設定"),
      smallEruptWait("次の小噴火までの時間[f]", 0, &BG4000_GetInfo()->smallEruptWait, 1.0f, 3000.0f),
      smallEruptsPerBig("大噴火までの小噴火回数", 0, &BG4000_GetInfo()->smallEruptsPerBig, 1.0f, 300.0f),
      bigEruptBombMin("大噴火時の火山弾発生最小数", 0, &BG4000_GetInfo()->bigEruptBombMin, 0.0f, 6.0f),
      bigEruptBombMax("大噴火時の火山弾発生最大数", 0, &BG4000_GetInfo()->bigEruptBombMax, 0.0f, 6.0f),
      bigEruptChainRate("大噴火の連動噴火確率[%]", 0, &BG4000_GetInfo()->bigEruptChainRate, 0.0f, 100.0f),
      smallEruptShakeRate("小噴火揺れの確立[%]", 0, &BG4000_GetInfo()->smallEruptShakeRate, 0.0f, 100.0f),
      bombHitsToVanish("火山弾消滅までのヒット数", 0, &BG4000_GetInfo()->bombHitsToVanish, 1.0f, 3000.0f),
      smallEruptBombRate("小噴火で火山弾が出現する確率[%]", 0, &BG4000_GetInfo()->smallEruptBombRate, 0.0f, 100.0f),
      bombMinSpeedXZ("火山弾最低水平初速[km/h]", 0, &BG4000_GetInfo()->bombMinSpeedXZ, 0.0f, 500.0f),
      bombMaxSpeedXZ("火山弾最高水平初速[km/h]", 0, &BG4000_GetInfo()->bombMaxSpeedXZ, 0.0f, 500.0f),
      bombMinSpeedY("火山弾最低垂直初速[km/h]", 0, &BG4000_GetInfo()->bombMinSpeedY, 0.0f, 500.0f),
      bombMaxSpeedY("火山弾最高垂直初速[km/h]", 0, &BG4000_GetInfo()->bombMaxSpeedY, 0.0f, 500.0f),
      ventRateCoef("炎／水蒸気の発生確率係数[%]", 1, &BG4000_GetInfo()->ventRateCoef, 0.0f, 999.9f),
      steamVsFlameRate("炎に対する水蒸気発生頻度[%]", 0, &BG4000_GetInfo()->steamVsFlameRate, 0.0f, 100.0f),
      steamMaxTime("水蒸気の発生最大時間[f]", 0, &BG4000_GetInfo()->steamMaxTime, 0.0f, 999.0f),
      steamMinTime("水蒸気の発生最小時間[f]", 0, &BG4000_GetInfo()->steamMinTime, 0.0f, 999.0f),
      steamPowerH("水蒸気の強さ（横）", 0, &BG4000_GetInfo()->steamPowerH, 0.0f, 999.0f),
      steamPowerV("水蒸気の強さ（縦）", 0, &BG4000_GetInfo()->steamPowerV, 0.0f, 999.0f),
      steamHitRadius("水蒸気の当り半径[m]", 1, &BG4000_GetInfo()->steamHitRadius, 0.0f, 99.9f),
      steamHitHeightH("水蒸気の当り高さ（横）[m]", 1, &BG4000_GetInfo()->steamHitHeightH, 0.0f, 99.9f),
      steamHitHeightV("水蒸気の当り高さ（縦）[m]", 1, &BG4000_GetInfo()->steamHitHeightV, 0.0f, 99.9f),
      shortcutSpeed("ショートカットの速度[f]", 0, &BG4000_GetInfo()->shortcutSpeed, 1.0f, 999.0f),
      flameMaxTime("炎の発生最大時間[f]", 0, &BG4000_GetInfo()->flameMaxTime, 0.0f, 999.0f),
      flameMinTime("炎の発生最小時間[f]", 0, &BG4000_GetInfo()->flameMinTime, 0.0f, 999.0f),
      flameHitRadius("炎の当り半径[m]", 1, &BG4000_GetInfo()->flameHitRadius, 0.0f, 99.9f),
      flameHitHeightH("炎の当り高さ（横）[m]", 1, &BG4000_GetInfo()->flameHitHeightH, 0.0f, 99.9f),
      flameHitHeightV("炎の当り高さ（縦）[m]", 1, &BG4000_GetInfo()->flameHitHeightV, 0.0f, 99.9f),
      flameHitRiseSpeed("炎によるやられ上昇速度[km/h]", 1, &BG4000_GetInfo()->flameHitRiseSpeed, 0.0f, 999.9f),
      flameHitStun("炎によるやられ硬直時間[f]", 0, &BG4000_GetInfo()->flameHitStun, 0.0f, 99.0f),
      flameHitInvincible("炎によるやられ無敵時間[f]", 0, &BG4000_GetInfo()->flameHitInvincible, 0.0f, 99.0f),
      bigEruptLavaMax("大噴火時の溶岩弾発生最大数", 0, &BG4000_GetInfo()->bigEruptLavaMax, 0.0f, 10.0f),
      bigEruptLavaMin("大噴火時の溶岩弾発生最小数", 0, &BG4000_GetInfo()->bigEruptLavaMin, 0.0f, 10.0f),
      lavaRate("通常時の溶岩弾発生確率[%]", 0, &BG4000_GetInfo()->lavaRate, 0.0f, 100.0f)
{
    *this << smallEruptWait << smallEruptsPerBig << bigEruptBombMin << bigEruptBombMax << bigEruptChainRate << smallEruptShakeRate << smallEruptBombRate << bombHitsToVanish << bombMinSpeedXZ << bombMaxSpeedXZ << bombMinSpeedY << bombMaxSpeedY << ventRateCoef << steamVsFlameRate << steamMaxTime << steamMinTime << steamPowerH << steamPowerV << steamHitRadius << steamHitHeightH << steamHitHeightV << shortcutSpeed << flameMaxTime << flameMinTime << flameHitRadius << flameHitHeightH << flameHitHeightV << flameHitRiseSpeed << flameHitStun << flameHitInvincible << bigEruptLavaMax << bigEruptLavaMin << lavaRate;
}
GameMenu::Field::BG5000::BG5000() : WidgetMenuFolder("BG5000設定"),
      riverDragFast("通常時の川の流れ抵抗(速)[km/h]", 1, &BG5000_GetInfo()->riverDragFast, 0.0f, 99.9f),
      riverDragMid("通常時の川の流れ抵抗(中)[km/h]", 1, &BG5000_GetInfo()->riverDragMid, 0.0f, 99.9f),
      riverDragSlow("通常時の川の流れ抵抗(遅)[km/h]", 1, &BG5000_GetInfo()->riverDragSlow, 0.0f, 99.9f),
      riverPushDragFast("プッシュ時の川の流れ抵抗(速)[km/h]", 1, &BG5000_GetInfo()->riverPushDragFast, 0.0f, 99.9f),
      riverPushDragMid("プッシュ時の川の流れ抵抗(中)[km/h]", 1, &BG5000_GetInfo()->riverPushDragMid, 0.0f, 99.9f),
      riverPushDragSlow("プッシュ時の川の流れ抵抗(遅)[km/h]", 1, &BG5000_GetInfo()->riverPushDragSlow, 0.0f, 99.9f),
      seaDragSmall("海の流れ抵抗（小）[km/h]", 1, &BG5000_GetInfo()->seaDragSmall, 0.0f, 999.9f),
      seaDragMid("海の流れ抵抗（中）[km/h]", 1, &BG5000_GetInfo()->seaDragMid, 0.0f, 999.9f),
      seaDragLarge("海の流れ抵抗（大）[km/h]", 1, &BG5000_GetInfo()->seaDragLarge, 0.0f, 999.9f),
      seaAccelCoef("海での加速係数", 1, &BG5000_GetInfo()->seaAccelCoef, 0.0f, 9.9f),
      seaAnimRate("海のアニメーション再生レート", 2, &BG5000_GetInfo()->seaAnimRate, 0.0f, 9.99f),
      seaCalmMinFrames("海の凪状態最小フレーム数[f]", 0, &BG5000_GetInfo()->seaCalmMinFrames, 0.0f, 999.0f),
      seaCalmMaxFrames("海の凪状態最大フレーム数[f]", 0, &BG5000_GetInfo()->seaCalmMaxFrames, 0.0f, 999.0f),
      waveSmallFreq("海の波（小）発生確率", 1, &BG5000_GetInfo()->waveSmallFreq, 0.0f, 100.0f),
      waveMidFreq("海の波（中）発生確率", 1, &BG5000_GetInfo()->waveMidFreq, 0.0f, 100.0f),
      waveLargeFreq("海の波（大）発生確率", 1, &BG5000_GetInfo()->waveLargeFreq, 0.0f, 100.0f),
      plungePoolRadius("滝壷有効半径[㍍]", 1, &BG5000_GetInfo()->plungePoolRadius, 0.0f, 9.9f),
      plungePoolHoldTime("滝壷巻き込まれ時間[f]", 0, &BG5000_GetInfo()->plungePoolHoldTime, 0.0f, 600.0f),
      plungePoolThrowTime("滝壷飛ばされ時間[f]", 0, &BG5000_GetInfo()->plungePoolThrowTime, 0.0f, 600.0f)
{
    *this << riverDragFast << riverDragMid << riverDragSlow << riverPushDragFast << riverPushDragMid << riverPushDragSlow << seaDragSmall << seaDragMid << seaDragLarge << seaAccelCoef << seaAnimRate << seaCalmMinFrames << seaCalmMaxFrames << waveSmallFreq << waveMidFreq << waveLargeFreq << plungePoolRadius << plungePoolHoldTime << plungePoolThrowTime;
}
GameMenu::Field::BG8000::BG8000() : WidgetMenuFolder("BG8000設定"),
      spaceAnimRate(" 背景の宇宙アニメーション再生レート", 3, &BG8000_GetInfo()->spaceAnimRate, 0.0f, 9.999f),
      railAvgWait("グラインドレールの平均出現待機フレーム[f]", 0, &BG8000_GetInfo()->railAvgWait, 1.0f, 999.0f),
      rail1ARate("グラインドレール１でＡが選択される確率[%]", 1, &BG8000_GetInfo()->rail1ARate, 0.0f, 100.0f),
      rail2ARate("グラインドレール２でＡが選択される確率[%]", 1, &BG8000_GetInfo()->rail2ARate, 0.0f, 100.0f),
      rail3ARate("グラインドレール３でＡが選択される確率[%]", 1, &BG8000_GetInfo()->rail3ARate, 0.0f, 100.0f),
      railMaxCount("グラインドレールの同時最大出現数", 0, &BG8000_GetInfo()->railMaxCount, 0.0f, 3.0f),
      railOpenMaxTime("グラインドレールのオープン状態最大時間[f]", 0, &BG8000_GetInfo()->railOpenMaxTime, 1.0f, 999.0f),
      railOpenMinTime("グラインドレールのオープン状態最小時間[f]", 0, &BG8000_GetInfo()->railOpenMinTime, 1.0f, 999.0f),
      rail1AMaxSpeed("グラインドレール１Ａ最高速度[km/h]", 1, &BG8000_GetInfo()->rail1AMaxSpeed, 0.0f, 999.9f),
      rail1AMinSpeed("グラインドレール１Ａ最低速度[km/h]", 1, &BG8000_GetInfo()->rail1AMinSpeed, 0.0f, 999.9f),
      rail1ADecel("グラインドレール１Ａ速度低下率[%]", 1, &BG8000_GetInfo()->rail1ADecel, 0.0f, 100.0f),
      rail1AAccel("グラインドレール１Ａ加速度[m/f/f]", 4, &BG8000_GetInfo()->rail1AAccel, 0.0f, 99.9999f),
      rail1APushAccel("グラインドレール１Ａプッシュ時加速度[m/f/f]", 4, &BG8000_GetInfo()->rail1APushAccel, 0.0f, 99.9999f),
      rail1APushSpeed("グラインドレール１Ａプッシュ増加速度[km/h]", 1, &BG8000_GetInfo()->rail1APushSpeed, 0.0f, 999.9f),
      rail1BMaxSpeed("グラインドレール１Ｂ最高速度[km/h]", 1, &BG8000_GetInfo()->rail1BMaxSpeed, 0.0f, 999.9f),
      rail1BMinSpeed("グラインドレール１Ｂ最低速度[km/h]", 1, &BG8000_GetInfo()->rail1BMinSpeed, 0.0f, 999.9f),
      rail1BDecel("グラインドレール１Ｂ速度低下率[%]", 1, &BG8000_GetInfo()->rail1BDecel, 0.0f, 100.0f),
      rail1BAccel("グラインドレール１Ｂ加速度[m/f/f]", 4, &BG8000_GetInfo()->rail1BAccel, 0.0f, 99.9999f),
      rail1BPushAccel("グラインドレール１Ｂプッシュ時加速度[m/f/f]", 4, &BG8000_GetInfo()->rail1BPushAccel, 0.0f, 99.9999f),
      rail1BPushSpeed("グラインドレール１Ｂプッシュ増加速度[km/h]", 1, &BG8000_GetInfo()->rail1BPushSpeed, 0.0f, 999.9f),
      rail2AMaxSpeed("グラインドレール２Ａ最高速度[km/h]", 1, &BG8000_GetInfo()->rail2AMaxSpeed, 0.0f, 999.9f),
      rail2AMinSpeed("グラインドレール２Ａ最低速度[km/h]", 1, &BG8000_GetInfo()->rail2AMinSpeed, 0.0f, 999.9f),
      rail2ADecel("グラインドレール２Ａ速度低下率[%]", 1, &BG8000_GetInfo()->rail2ADecel, 0.0f, 100.0f),
      rail2AAccel("グラインドレール２Ａ加速度[m/f/f]", 4, &BG8000_GetInfo()->rail2AAccel, 0.0f, 99.9999f),
      rail2APushAccel("グラインドレール２Ａプッシュ時加速度[m/f/f]", 4, &BG8000_GetInfo()->rail2APushAccel, 0.0f, 99.9999f),
      rail2APushSpeed("グラインドレール２Ａプッシュ増加速度[km/h]", 1, &BG8000_GetInfo()->rail2APushSpeed, 0.0f, 999.9f),
      rail2BMaxSpeed("グラインドレール２Ｂ最高速度[km/h]", 1, &BG8000_GetInfo()->rail2BMaxSpeed, 0.0f, 999.9f),
      rail2BMinSpeed("グラインドレール２Ｂ最低速度[km/h]", 1, &BG8000_GetInfo()->rail2BMinSpeed, 0.0f, 999.9f),
      rail2BDecel("グラインドレール２Ｂ速度低下率[%]", 1, &BG8000_GetInfo()->rail2BDecel, 0.0f, 100.0f),
      rail2BAccel("グラインドレール２Ｂ加速度[m/f/f]", 4, &BG8000_GetInfo()->rail2BAccel, 0.0f, 99.9999f),
      rail2BPushAccel("グラインドレール２Ｂプッシュ時加速度[m/f/f]", 4, &BG8000_GetInfo()->rail2BPushAccel, 0.0f, 99.9999f),
      rail2BPushSpeed("グラインドレール２Ｂプッシュ増加速度[km/h]", 1, &BG8000_GetInfo()->rail2BPushSpeed, 0.0f, 999.9f),
      rail3AMaxSpeed("グラインドレール３Ａ最高速度[km/h]", 1, &BG8000_GetInfo()->rail3AMaxSpeed, 0.0f, 999.9f),
      rail3AMinSpeed("グラインドレール３Ａ最低速度[km/h]", 1, &BG8000_GetInfo()->rail3AMinSpeed, 0.0f, 999.9f),
      rail3ADecel("グラインドレール３Ａ速度低下率[%]", 1, &BG8000_GetInfo()->rail3ADecel, 0.0f, 100.0f),
      rail3AAccel("グラインドレール３Ａ加速度[m/f/f]", 4, &BG8000_GetInfo()->rail3AAccel, 0.0f, 99.9999f),
      rail3APushAccel("グラインドレール３Ａプッシュ時加速度[m/f/f]", 4, &BG8000_GetInfo()->rail3APushAccel, 0.0f, 99.9999f),
      rail3APushSpeed("グラインドレール３Ａプッシュ増加速度[km/h]", 1, &BG8000_GetInfo()->rail3APushSpeed, 0.0f, 999.9f),
      rail3BMaxSpeed("グラインドレール３Ｂ最高速度[km/h]", 1, &BG8000_GetInfo()->rail3BMaxSpeed, 0.0f, 999.9f),
      rail3BMinSpeed("グラインドレール３Ｂ最低速度[km/h]", 1, &BG8000_GetInfo()->rail3BMinSpeed, 0.0f, 999.9f),
      rail3BDecel("グラインドレール３Ｂ速度低下率[%]", 1, &BG8000_GetInfo()->rail3BDecel, 0.0f, 100.0f),
      rail3BAccel("グラインドレール３Ｂ加速度[m/f/f]", 4, &BG8000_GetInfo()->rail3BAccel, 0.0f, 99.9999f),
      rail3BPushAccel("グラインドレール３Ｂプッシュ時加速度[m/f/f]", 4, &BG8000_GetInfo()->rail3BPushAccel, 0.0f, 99.9999f),
      rail3BPushSpeed("グラインドレール３Ｂプッシュ増加速度[km/h]", 1, &BG8000_GetInfo()->rail3BPushSpeed, 0.0f, 999.9f),
      pillarAvgWait("柱の平均待機フレーム[f]", 0, &BG8000_GetInfo()->pillarAvgWait, 0.0f, 999.0f),
      pillarMaxCount("柱の同時出現数", 0, &BG8000_GetInfo()->pillarMaxCount, 1.0f, 99.0f),
      pillarBreakSpeed("柱の破壊可能速度[km/h]", 1, &BG8000_GetInfo()->pillarBreakSpeed, 0.0f, 999.0f),
      pillarBreakHitStop("柱の破壊によるヒットストップ[f]", 0, &BG8000_GetInfo()->pillarBreakHitStop, 0.0f, 999.0f),
      pillarBreakTurnAngle("柱の破壊による方向修正角度[Deg]", 1, &BG8000_GetInfo()->pillarBreakTurnAngle, 0.0f, 180.0f)
{
    *this << spaceAnimRate << railAvgWait << rail1ARate << rail2ARate << rail3ARate << railMaxCount << railOpenMaxTime << railOpenMinTime << rail1AMaxSpeed << rail1AMinSpeed << rail1ADecel << rail1AAccel << rail1APushAccel << rail1APushSpeed << rail1BMaxSpeed << rail1BMinSpeed << rail1BDecel << rail1BAccel << rail1BPushAccel << rail1BPushSpeed << rail2AMaxSpeed << rail2AMinSpeed << rail2ADecel << rail2AAccel << rail2APushAccel << rail2APushSpeed << rail2BMaxSpeed << rail2BMinSpeed << rail2BDecel << rail2BAccel << rail2BPushAccel << rail2BPushSpeed << rail3AMaxSpeed << rail3AMinSpeed << rail3ADecel << rail3AAccel << rail3APushAccel << rail3APushSpeed << rail3BMaxSpeed << rail3BMinSpeed << rail3BDecel << rail3BAccel << rail3BPushAccel << rail3BPushSpeed << pillarAvgWait << pillarMaxCount << pillarBreakSpeed << pillarBreakHitStop << pillarBreakTurnAngle;
}
GameMenu::Field::BGA000::BGA000() : WidgetMenuFolder("BGA000設定"),
      bigGearDecel("大ギアの自動減速度", 3, &BGA000_GetInfo()->bigGearDecel, 0.0f, 10.0f),
      bigGearPushPlayerRate("大ギアのプレイヤー速度の加算率[%]", 3, &BGA000_GetInfo()->bigGearPushPlayerRate, 0.0f, 10.0f),
      bigGearPushGearRate("大ギアのプッシュ時ギア速度の乗算率[%]", 2, &BGA000_GetInfo()->bigGearPushGearRate, 0.0f, 100.0f),
      bigGearFloorSpeedCoef("ビッグギア床速度係数", 2, &BGA000_GetInfo()->bigGearFloorSpeedCoef, 0.0f, 100.0f),
      bigGearMaxSpeed("ビッグギア最高速度", 7, &BGA000_GetInfo()->bigGearMaxSpeed, 0.0f, 1.0f),
      bigSubGearRatio("大Y軸補助ギアのギア比", 7, &BGA000_GetInfo()->bigSubGearRatio, -10.0f, 10.0f),
      yGearHitSpeedRate("Y軸ギアの衝突時ギア速度の加算率[%]", 3, &BGA000_GetInfo()->yGearHitSpeedRate, 0.0f, 10.0f),
      yGearARatio("Y軸ギアA(下)のギア比", 7, &BGA000_GetInfo()->yGearARatio, -10.0f, 10.0f),
      yGearBRatio("Y軸ギアB(中)のギア比", 7, &BGA000_GetInfo()->yGearBRatio, -10.0f, 10.0f),
      yGearCRatio("Y軸ギアC(上)のギア比", 7, &BGA000_GetInfo()->yGearCRatio, -10.0f, 10.0f),
      zGearFloorSpeedCoef("Z軸ギア床速度係数", 2, &BGA000_GetInfo()->zGearFloorSpeedCoef, 0.0f, 100.0f),
      zGearAARatio("Z軸ギアAAのギア比", 7, &BGA000_GetInfo()->zGearAARatio, -10.0f, 10.0f),
      zGearABRatio("Z軸ギアABのギア比", 7, &BGA000_GetInfo()->zGearABRatio, -10.0f, 10.0f),
      zGearBARatio("Z軸ギアBAのギア比", 7, &BGA000_GetInfo()->zGearBARatio, -10.0f, 10.0f),
      zGearBBRatio("Z軸ギアBBのギア比", 7, &BGA000_GetInfo()->zGearBBRatio, -10.0f, 10.0f),
      zGearBCRatio("Z軸ギアBCのギア比", 7, &BGA000_GetInfo()->zGearBCRatio, -10.0f, 10.0f),
      propellerWind("プロペラの風力", 2, &BGA000_GetInfo()->propellerWind, 0.0f, 100.0f),
      propellerWindDir("風向き[deg]に対する補正[%]", "横軸は風向きとの角度差[deg]\n縦軸は補正速度[%]", windCurve(), 5, 0.0f, 180.0f, 0.0f, 200.0f),
      propellerARadius("プロペラA風力の半径[m]", 2, &BGA000_GetInfo()->propellerARadius, 1.0f, 100.0f),
      propellerBRadius("プロペラB風力の半径[m]", 2, &BGA000_GetInfo()->propellerBRadius, 1.0f, 100.0f),
      propellerCRadius("プロペラC風力の半径[m]", 2, &BGA000_GetInfo()->propellerCRadius, 1.0f, 100.0f),
      propellerAHeight("プロペラA風力の高さ[m]", 2, &BGA000_GetInfo()->propellerAHeight, -100.0f, 100.0f),
      propellerBHeight("プロペラB風力の高さ[m]", 2, &BGA000_GetInfo()->propellerBHeight, -100.0f, 100.0f),
      propellerCHeight("プロペラC風力の高さ[m]", 2, &BGA000_GetInfo()->propellerCHeight, -100.0f, 100.0f),
      bladeShardMinSpeedH("ハネ破片の最低水平初速度[km/h]", 0, &BGA000_GetInfo()->bladeShardMinSpeedH, 0.0f, 1000.0f),
      bladeShardMaxSpeedH("ハネ破片の最高水平初速度[km/h]", 0, &BGA000_GetInfo()->bladeShardMaxSpeedH, 0.0f, 1000.0f),
      bladeShardMinSpeedV("ハネ破片の最低垂直初速度[km/h]", 0, &BGA000_GetInfo()->bladeShardMinSpeedV, 0.0f, 1000.0f),
      bladeShardMaxSpeedV("ハネ破片の最高垂直初速度[km/h]", 0, &BGA000_GetInfo()->bladeShardMaxSpeedV, 0.0f, 1000.0f),
      bladeShardGravityScale("ハネ破片の重力加速度倍率", 1, &BGA000_GetInfo()->bladeShardGravityScale, 0.0f, 100.0f),
      bladeBreakSpeed("ハネ破壊速度[km/h]", 0, &BGA000_GetInfo()->bladeBreakSpeed, 0.0f, 1000.0f),
      bladeBreakHitStop("ハネ破壊ヒットストップ[f]", 0, &BGA000_GetInfo()->bladeBreakHitStop, 0.0f, 100.0f),
      bladeCount("ハネ出現枚数", 0, &BGA000_GetInfo()->bladeCount, 0.0f, 4.0f),
      bladeRespawnTime("次のハネが発生するまでの時間[f]", 0, &BGA000_GetInfo()->bladeRespawnTime, 0.0f, 9999.0f),
      gearSoundSpeedCoefLow("ギア駆動音 低速", 7, &BGA000_GetInfo()->gearSoundSpeedCoef[0], 0.0f, 1.0f),
      gearSoundSpeedCoefMid("ギア駆動音 中速", 7, &BGA000_GetInfo()->gearSoundSpeedCoef[1], 0.0f, 1.0f),
      gearSoundSpeedCoefHigh("ギア駆動音 高速", 7, &BGA000_GetInfo()->gearSoundSpeedCoef[2], 0.0f, 1.0f)
{
    *this << bigGearDecel << bigGearPushPlayerRate << bigGearPushGearRate << bigGearFloorSpeedCoef << bigSubGearRatio << bigGearMaxSpeed << yGearHitSpeedRate << yGearARatio << yGearBRatio << yGearCRatio << zGearFloorSpeedCoef << zGearAARatio << zGearABRatio << zGearBARatio << zGearBBRatio << zGearBCRatio << propellerWind << propellerWindDir << propellerARadius << propellerBRadius << propellerCRadius << propellerAHeight << propellerBHeight << propellerCHeight << bladeShardMinSpeedH << bladeShardMaxSpeedH << bladeShardMinSpeedV << bladeShardMaxSpeedV << bladeShardGravityScale << bladeBreakSpeed << bladeBreakHitStop << bladeCount << bladeRespawnTime << gearSoundSpeedCoefLow << gearSoundSpeedCoefMid << gearSoundSpeedCoefHigh;
}
GameMenu::Sound::Sound() : WidgetMenuFolder("サウンド"),
      bgm("BGM"),
      lastBgm(0),
      fgm("FGM"),
      lastFgm(0),
      playMode("再生方式", 4),
      engine("エンジン音設定", &KirbySound_GetTuningTable()->engine.pitchBase),
      grindEngine("グラインドレールエンジン音設定", &KirbySound_GetTuningTable()->grindEngine.pitchBase),
      running("走行音設定", &KirbySound_GetTuningTable()->running.pitchBase),
      skidNormal("ノーマル時横滑り音設定", &KirbySound_GetTuningTable()->skidNormal.pitchBase),
      skidPush("プッシュ時横滑り音設定", &KirbySound_GetTuningTable()->skidPush.pitchBase),
      rough("ラフ音設定", &KirbySound_GetTuningTable()->rough.pitchBase),
      rock("岩音設定", &KirbySound_GetTuningTable()->rock.pitchBase),
      wallHitVolume("壁ヒット増加音量", 1, &KirbySound_GetTuningTable()->wallHitVolume, 0.0f, 255.0f),
      kirbyHitVolume("カービィヒット増加音量", 1, &KirbySound_GetTuningTable()->kirbyHitVolume, 0.0f, 255.0f),
      chargeVolume("チャージ音量", 0, &KirbySound_GetTuningTable()->chargeVolume, 0.0f, 255.0f),
      spinVolumeS("スピンS音量", 0, &KirbySound_GetTuningTable()->spinVolume[0], 0.0f, 255.0f),
      spinVolumeM("スピンM音量", 0, &KirbySound_GetTuningTable()->spinVolume[1], 0.0f, 255.0f),
      spinVolumeL("スピンL音量", 0, &KirbySound_GetTuningTable()->spinVolume[2], 0.0f, 255.0f),
      dashVolumeS("ダッシュS音量", 0, &KirbySound_GetTuningTable()->dashVolume[0], 0.0f, 255.0f),
      dashVolumeM("ダッシュM音量", 0, &KirbySound_GetTuningTable()->dashVolume[1], 0.0f, 255.0f),
      dashVolumeL("ダッシュL音量", 0, &KirbySound_GetTuningTable()->dashVolume[2], 0.0f, 255.0f)
{
    u32 i;
    HeapGuard forward(1);
    for (i = 0; bgmName(i) != NULL; i++) bgm.menu.AddItem(bgmName(i));
    for (i = 0x10000; SoundPlayer_GetSfxName(soundPlayer, i) != NULL; i++) fgm.menu.AddItem(SoundPlayer_GetSfxName(soundPlayer, i));
    *this << bgm;
    *this << fgm;
    *this << *new WidgetMenuBox::Border("border0");
    *this << playMode;
    *this << *new WidgetMenuBox::Border("border0");
    *this << engine << grindEngine << running << skidNormal << skidPush << rough << rock;
    *this << *new WidgetMenuBox::Border("border0");
    *this << chargeVolume << spinVolumeS << spinVolumeM << spinVolumeL << wallHitVolume << dashVolumeS << dashVolumeM << dashVolumeL << kirbyHitVolume;
}
inline u32 selU(const WidgetSpinBox& b) { return b.menu.index; }
void GameMenu::Sound::Update(Window*, s32, s32)
{
    if (lastBgm != selU(bgm)) {
        SoundPlayer_PlayBgm(soundPlayer, selU(bgm));
        lastBgm = selU(bgm);
    }
    if (lastFgm != selU(fgm)) {
        SoundHandle_PlayIfNotPlaying(&handle, selU(fgm) + 0x10000);
        lastFgm = selU(fgm);
    }
    if (!selected) SoundHandle_Stop(&handle);
    if (playMode.checked.test(0)) soundPlayer->mute_mode = 2; else soundPlayer->mute_mode = 0;
    if (playMode.checked.test(1)) soundPlayer->quiet_mode = 2; else soundPlayer->quiet_mode = 0;
    if (playMode.checked.test(2)) soundPlayer->volume_mode = 1; else soundPlayer->volume_mode = 0;
    if (playMode.checked.test(3)) soundPlayer->pitch_mode = 3; else soundPlayer->pitch_mode = 0;
}
GameMenu::Sound::PitchVolume::PitchVolume(char* name, f32* a2) : WidgetMenuFolder(name),
      pitchBase("ピッチ基準値", 1, a2, -9999.0f, 2000.0f),
      pitchRate("ピッチ増加量[h/km]", 1, a2 + 1, 0.0f, 255.0f),
      pitchMax("ピッチ最大量", 1, a2 + 2, -9999.0f, 9999.0f),
      pitchStep("ピッチ変化最大量", 1, a2 + 3, -9999.0f, 9999.0f),
      volumeBase("音量基準値", 1, a2 + 4, 0.0f, 255.0f),
      volumeRate("音量増加量[h/km]", 1, a2 + 5, 0.0f, 255.0f),
      minSpeed("音再生最低速度[km/h]", 0, a2 + 6, 0.0f, 255.0f),
      fadeStep("音量増減値", 3, a2 + 7, 0.0f, 1.0f),
      fadeMin("音量増減の下限", 3, a2 + 8, 0.0f, 1.0f),
      volumeStep("音量変化最大量", 3, a2 + 9, 0.0f, 1.0f)
{
    *this << pitchBase << pitchRate << pitchMax << pitchStep << volumeBase << volumeRate << minSpeed << fadeStep << fadeMin << volumeStep;
}
GameMenu::Info::Info() : WidgetMenuFolder("表示類設定"),
      perfMeter("\217\210\227\235\226_", false),
      grid("グリッド", false),
      debugInfo("デバッグ用情報", false),
      drawCursor("プレーヤーカーソル表示", false),
      drawPanel("プレーヤーパネル表示", false),
      drawTimeCount("時間表示", false),
      drawLapTime("ラップタイム表示", false)
{
    perfMeter.plain.setOn(false);
    grid.plain.setOn(false);
    debugInfo.plain.setOn(true);
    *this << perfMeter;
    *this << grid;
    *this << debugInfo;
    *this << *new WidgetMenuBox::Border("border0");
    *this << drawCursor << drawPanel << drawTimeCount << drawLapTime;
}
void GameMenu::Info::Update(Window*, s32, s32)
{
    SetDrawCursor(getInstance<GameLogo>(), drawCursor.plain.on);
    SetDrawPanel(getInstance<GameLogo>(), drawPanel.plain.on);
    SetDrawTimeCount(getInstance<GameLogo>(), drawTimeCount.plain.on);
    SetDrawLapTime(getInstance<GameLogo>(), drawLapTime.plain.on);
}
GameMenu::RumbleTop::RumbleTop() : WidgetMenuFolder("振動設定"), enable("振動あり", false),
      onCurve("On時特性", "横軸は強さ\n縦軸は強さ変化量", RumbleHandle2_GetOnCurve().keys(), 5, 0.0f, 1.0f, 0.0f, 0.2f),
      offCurve("Off時特性", "横軸は強さ\n縦軸は強さ変化量", RumbleHandle2_GetOffCurve().keys(), 5, 0.0f, 1.0f, -0.2f, 0.0f),
      offHCurve("OffH時特性", "横軸は強さ\n縦軸は強さ変化量", RumbleHandle2_GetOffHCurve().keys(), 5, 0.0f, 1.0f, -1.0f, 0.0f)
{
    enable.plain.setOn(GetRumbleMgr()->enabled);
    *this << enable;
    *this << *new WidgetMenuBox::Border("border0");
    folders.reserve(RumbleInfo_GetNum(GetRumbleInfo()));
    for (u32 i = 0; i < RumbleInfo_GetNum(GetRumbleInfo()); i++) {
        folders.push_back(new WidgetRumbleFolder(RumbleInfo_GetLabel(GetRumbleInfo(), i), RumbleInfo_GetCurve(GetRumbleInfo(), i).keys(),
            RumbleInfo_GetCurve(GetRumbleInfo(), i).size()));
        *this << *folders.data[i];
    }
    *this << *new WidgetMenuBox::Border("border0");
    *this << onCurve;
    *this << offCurve;
    *this << offHCurve;
}
HermitCurve RumbleHandle2_GetOffHCurve() { return HermitCurve(RumbleHandle2_offHCurve, 5); }
HermitCurve RumbleHandle2_GetOffCurve() { return HermitCurve(RumbleHandle2_offCurve, 5); }
HermitCurve RumbleHandle2_GetOnCurve() { return HermitCurve(RumbleHandle2_onCurve, 5); }
GameMenu::Manpu::Manpu() : WidgetMenuFolder("漫符設定"),
      disable("無効[1]／有効[0]設定", 0, &CommicSign_GetParam()->disable, 0.0f, 1.0f),
      surpriseScale("表示スケール(驚き)", 1, &CommicSign_GetParam()->surpriseScale, 0.1f, 9.9f),
      surpriseOffsetX("表示Ｘオフセット(驚き)[dot]", 0, &CommicSign_GetParam()->surpriseOffsetX, -99.0f, 99.0f),
      surpriseOffsetY("表示Ｙオフセット(驚き)[dot]", 0, &CommicSign_GetParam()->surpriseOffsetY, -99.0f, 99.0f),
      surpriseTime("表示時間(驚き)[f]", 0, &CommicSign_GetParam()->surpriseTime, 0.0f, 999.0f),
      mashScale("表示スケール（レバガチャ）", 1, &CommicSign_GetParam()->mashScale, 0.1f, 9.9f),
      mashOffsetX("表示Ｘオフセット（レバガチャ）[dot]", 0, &CommicSign_GetParam()->mashOffsetX, -99.0f, 99.0f),
      mashOffsetY("表示Ｙオフセット（レバガチャ）[dot]", 0, &CommicSign_GetParam()->mashOffsetY, -99.0f, 99.0f)
{
    *this << disable << surpriseScale << surpriseOffsetX << surpriseOffsetY << surpriseTime << mashScale << mashOffsetX << mashOffsetY;
}
GameMenu::QuakeMenu::QuakeMenu() : WidgetMenuFolder("地震設定"),
      shake("カメラ振動", false),
      shakeRate("カメラ振動レート", 1, 0.0f, 10.0f),
      testCount("地震テスト：時間", 0, 1.0f, 1000.0f),
      testAmp("地震テスト：振幅", 1, 0.0f, 10.0f),
      testDecay("地震テスト：加算", 5, -10.0f, 10.0f)
{
    shake.plain.setOn(getInstance<GameCamera>()->shake);
    shakeRate.plain.put(getInstance<GameCameraStd>()->shakeRate);
    testCount.plain.put(getInstance<Quake>()->testCount);
    testAmp.plain.put(getInstance<Quake>()->testAmp);
    testDecay.plain.put(getInstance<Quake>()->testDecay);
    *this << shake << shakeRate << testCount << testAmp << testDecay;
}
void GameMenu::QuakeMenu::Update(Window*, s32, s32)
{
    if (selected) {
        SetShake(getInstance<GameCamera>(), shake.plain.on);
        SetShakeRate(getInstance<GameCameraStd>(), shakeRate.plain.get());
        SetTestCount(getInstance<Quake>(), testCount.plain.get());
        SetTestAmp(getInstance<Quake>(), testAmp.plain.get());
        SetTestDecay(getInstance<Quake>(), testDecay.plain.get());
    } else {
        shake.plain.setOn(getInstance<GameCamera>()->shake);
        shakeRate.plain.put(getInstance<GameCameraStd>()->shakeRate);
        testCount.plain.put(getInstance<Quake>()->testCount);
        testAmp.plain.put(getInstance<Quake>()->testAmp);
        testDecay.plain.put(getInstance<Quake>()->testDecay);
    }
}
