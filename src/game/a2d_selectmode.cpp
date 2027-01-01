/* SelectMode, the "調整用ゲーム入り口" (game entrance for tuning) scene: its ctor and per-frame step and draw, and the ctors of its pages. */
#include "types.h"
#include "msl/ansi_files.h"
#include "msl/stdio.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/state.h"
#include "game/heap.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_base.h"
#include "game/a2d_raceinfo.h"
#include "game/a2d_courseperform.h"
extern "C" {
#include "sysdolphin/baselib/initialize.h"
}
inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }
#include "game/a2d_menufolder.h"
#include "game/a2d_selectmode.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_topride.h"

static inline void place(WinTag& p, s32 x, s32 y)
{
    p.content->x = p.left() + x;
    p.content->y = p.top() + y;
}

SelectMode::SelectMode(RaceInfo* i0) : info(i0), course("コース"), entry("調整用ゲーム入り口", false), rule(i0),
      topRide("ウエライド", false), timeAttack("タイムアタック", false), freeRun("フリーラン", false), autoDemo("オートデモ", false), quit("終了", false)
{
    for (u32 i = 0; i < CourseBgDesc_GetNum(); i++)
        course.menu.AddItem(CourseBgDesc_GetName(i));
    box << entry << rule << course << topRide;
    box << *new WidgetMenuBox::Border("border0");
    box << itemScale << itemRandSeed << gimmickRandSeed << timeAttack << freeRun << autoDemo;
    box << *new WidgetMenuBox::Border("border0");
    box << quit;
    sprintf(title, "%s %s", "Aug 18 2003", "17:00:00");
    panel = kar::auto_ptr<WinTag>(new WinTag(title, &box));
    place(*panel, 0x40, 0x50);
    course.menu.SetIndex(i0->setting.course);
    panel->Open();
}

/* the menu's state back into the game setup, then into the live one; 1 when a start row or quit was pressed (info->mode) */
bool SelectMode::Update()
{
    info->setting.course = course.menu.index;
    info->setting.lapNum = rule.lapNum.plain.get();
    info->setting.var_playerNum = 0;
    for (u32 i = 0; i < 4; i++) {
        if (rule.join.checked.test(i)) {
            if (rule.cpu.checked.test(i))
                info->setting.players[i].kind = 1;
            else
                info->setting.players[i].kind = 0;
        } else {
            info->setting.players[i].kind = 2;
        }
        info->setting.players[i].radioControl = rule.radioControl.checked.test(i);
        info->setting.players[i].color = rule.color.rows.data[i]->get();
        info->setting.players[i].handicap = rule.handicap.rows.data[i]->get();
        info->setting.players[i].cpu_level = rule.cpuLevel.rows.data[i]->get();
        info->setting.players[i].rumble = rule.rumble.checked.test(i);
        if (rule.join.checked.test(i) < 2)
            info->setting.var_playerNum++;
    }
    info->setting.cameraKind = rule.cameraKind.menu.index;
    info->setting.cameraAngle = rule.cameraAngle.menu.index;
    info->setting.itemAmount = rule.itemAmount.menu.index;
    info->setting.itemKind = rule.itemKind.menu.index;
    info->setting.yakumono = rule.yakumono.menu.index;
    info->setting.boostMode = rule.boostMode.menu.index;
    info->setting.starSlip = rule.starSlip.plain.on;
    info->setting.blast = rule.blast.plain.on;
    info->setting.altBgm = rule.altBgm.plain.on;
    winMgr.Update();
    if (entry.on)
        info->setting.mode = 4;
    if (topRide.on)
        info->setting.mode = 0;
    if (timeAttack.on)
        info->setting.mode = 1;
    if (freeRun.on)
        info->setting.mode = 2;
    if (autoDemo.on)
        info->setting.mode = 3;
    if (quit.on)
        info->setting.mode = 5;
    *RaceInfo_Get() = *info;
    return entry.on || topRide.on || timeAttack.on || freeRun.on || autoDemo.on || quit.on;
}

/* the SelectMode's draw: its windows */
void SelectMode::Draw()
{
    HSD_StartRender(0);
    HSD_SetZSortMode(1, 0);
    winMgr.Draw();
    HSD_EndRender();
}

/* WidgetButtonSet::set with the state as a bool */
static inline void SetBox(WidgetButtonSet& set, u32 pos, bool on)
{
    set.checked.set(pos, on);
    set.boxes.data[pos].setName(on ? "toggle_on" : "toggle_off");
}

SelectMode::Rule::Rule(RaceInfo* info) : WidgetMenuFolder("ルール設定"),
      lapNum("周回数", 0, 1.0f, 100.0f),
      join("参加設定", 4),
      cpu("ＣＰＵ設定", 4),
      radioControl("スター", 4),
      handicap("ハンデ", 0, 4, 0.0f, 4.0f),
      cpuLevel("ＣＰＵ　", 0, 4, 0.0f, 4.0f),
      color("色番号", 0, 4, 0.0f, 7.0f),
      rumble("振動", 4),
      cameraKind("カメラ種別"),
      cameraAngle("カメラ角度"),
      itemAmount("アイテム発生"),
      itemKind("アイテム種別"),
      yakumono("やくもの"),
      boostMode("ブースト"),
      starSlip("スタースリップ", false),
      blast("ブラスト", false),
      altBgm("裏BGM", false)
{
    for (u32 i = 0; i < 4; i++) {
        SetBox(join, i, info->setting.players[i].kind != 2);
        SetBox(cpu, i, info->setting.players[i].kind == 1);
        SetBox(radioControl, i, info->setting.players[i].radioControl != 0);
        handicap.rows.data[i]->put(info->setting.players[i].handicap);
        cpuLevel.rows.data[i]->put(info->setting.players[i].cpu_level);
        color.rows.data[i]->put(info->setting.players[i].color);
        SetBox(rumble, i, info->setting.players[i].rumble != 0);
    }
    lapNum.plain.put(info->setting.lapNum);
    cameraKind.menu.AddItem("通常");
    cameraKind.menu.AddItem("固定");
    cameraKind.menu.SetIndex(info->setting.cameraKind);
    cameraAngle.menu.AddItem("通常");
    cameraAngle.menu.AddItem("斜め");
    cameraAngle.menu.AddItem("横");
    cameraAngle.menu.SetIndex(info->setting.cameraAngle);
    itemAmount.menu.AddItem("通常");
    itemAmount.menu.AddItem("多め");
    itemAmount.menu.AddItem("少ない");
    itemAmount.menu.AddItem("なし");
    itemAmount.menu.SetIndex(info->setting.itemAmount);
    itemKind.menu.AddItem("通常");
    itemKind.menu.AddItem("隠し");
    itemKind.menu.AddItem("攻撃");
    itemKind.menu.SetIndex(info->setting.itemKind);
    yakumono.menu.AddItem("なし");
    yakumono.menu.AddItem("通常");
    yakumono.menu.AddItem("激しい");
    yakumono.menu.SetIndex(info->setting.yakumono);
    boostMode.menu.AddItem("なし");
    boostMode.menu.AddItem("通常");
    boostMode.menu.AddItem("強め");
    boostMode.menu.SetIndex(info->setting.boostMode);
    starSlip.plain.setOn(info->setting.starSlip);
    blast.plain.setOn(info->setting.blast);
    altBgm.plain.setOn(info->setting.altBgm);
    *this << lapNum << join << cpu << radioControl << handicap << cpuLevel << color << rumble << cameraKind << cameraAngle << itemAmount << itemKind << yakumono << boostMode
          << starSlip << blast << altBgm;
}

SelectMode::ItemOptionScale::ItemOptionScale() : WidgetMenuFolder("オプション"),
      few("少ない", 2, &TopRideItem_GetDataBase()->common.amountOption[0], 0.0f, 1.0f),
      normal("普通", 2, &TopRideItem_GetDataBase()->common.amountOption[1], 0.0f, 1.0f),
      many("多い", 2, &TopRideItem_GetDataBase()->common.amountOption[2], 0.0f, 1.0f)
{
    *this << few << normal << many;
}

SelectMode::ItemKirbyScale::ItemKirbyScale() : WidgetMenuFolder("参加人数"),
      fourPlayers("４人参加時", 2, &TopRideItem_GetDataBase()->common.playerOption[0], 0.0f, 5.0f),
      threePlayers("３人参加時", 2, &TopRideItem_GetDataBase()->common.playerOption[1], 0.0f, 5.0f),
      twoPlayers("２人参加時", 2, &TopRideItem_GetDataBase()->common.playerOption[2], 0.0f, 5.0f)
{
    *this << fourPlayers << threePlayers << twoPlayers;
}

SelectMode::ItemCourseScale::ItemCourseScale() : WidgetMenuFolder("TA用コース別"),
      grass("The 草！", 2, &TopRideItem_GetDataBase()->common.courseOptionTA[0], 0.0f, 10.0f),
      sand("The 砂！", 2, &TopRideItem_GetDataBase()->common.courseOptionTA[1], 0.0f, 10.0f),
      sky("The 空！", 2, &TopRideItem_GetDataBase()->common.courseOptionTA[2], 0.0f, 10.0f),
      fire("The 炎！", 2, &TopRideItem_GetDataBase()->common.courseOptionTA[3], 0.0f, 10.0f),
      light("The 光！", 2, &TopRideItem_GetDataBase()->common.courseOptionTA[4], 0.0f, 10.0f),
      water("The 水！", 2, &TopRideItem_GetDataBase()->common.courseOptionTA[5], 0.0f, 10.0f),
      metal("The 鉄！", 2, &TopRideItem_GetDataBase()->common.courseOptionTA[6], 0.0f, 10.0f)
{
    *this << grass << sand << sky << fire << light << water << metal;
}

SelectMode::ItemScaleTop::ItemScaleTop() : WidgetMenuFolder("アイテム発生")
{
    *this << optionScale << kirbyScale << courseScale;
}

SelectMode::ItemRandSeed::ItemRandSeed() : WidgetMenuFolder("アイテム乱数種"),
      grass("The 草！", 0, &TopRideItem_GetDataBase()->common.randSeed[0], 0.0f, 9999.0f),
      sand("The 砂！", 0, &TopRideItem_GetDataBase()->common.randSeed[1], 0.0f, 9999.0f),
      sky("The 空！", 0, &TopRideItem_GetDataBase()->common.randSeed[2], 0.0f, 9999.0f),
      fire("The 炎！", 0, &TopRideItem_GetDataBase()->common.randSeed[3], 0.0f, 9999.0f),
      light("The 光！", 0, &TopRideItem_GetDataBase()->common.randSeed[4], 0.0f, 9999.0f),
      water("The 水！", 0, &TopRideItem_GetDataBase()->common.randSeed[5], 0.0f, 9999.0f),
      metal("The 鉄！", 0, &TopRideItem_GetDataBase()->common.randSeed[6], 0.0f, 9999.0f)
{
    *this << grass << sand << sky << fire << light << water << metal;
}

SelectMode::GimmickRandSeed::GimmickRandSeed() : WidgetMenuFolder("やくもの乱数種"),
      grass("The 草！", 0, &CoursePerform_GetDesc()->randomSeed[0], 0.0f, 9999.0f),
      sand("The 砂！", 0, &CoursePerform_GetDesc()->randomSeed[1], 0.0f, 9999.0f),
      sky("The 空！", 0, &CoursePerform_GetDesc()->randomSeed[2], 0.0f, 9999.0f),
      fire("The 炎！", 0, &CoursePerform_GetDesc()->randomSeed[3], 0.0f, 9999.0f),
      light("The 光！", 0, &CoursePerform_GetDesc()->randomSeed[4], 0.0f, 9999.0f),
      water("The 水！", 0, &CoursePerform_GetDesc()->randomSeed[5], 0.0f, 9999.0f),
      metal("The 鉄！", 0, &CoursePerform_GetDesc()->randomSeed[6], 0.0f, 9999.0f)
{
    *this << grass << sand << sky << fire << light << water << metal;
}

