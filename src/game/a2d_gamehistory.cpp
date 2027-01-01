#include "types.h"
#include "game/heap.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_gamelists.h"
#include "game/a2d_kirbylists.h"
#include "game/a2d_gamesession.h"
#include "sysdolphin/baselib/debug.h"
#include "game/gmclearchecker.h"
#include "game/a2d_raceinfo.h"
#include "game/a2d_toprideclear.h"
#include "game/a2d_game_lib.h"
inline FreeRunResult* AsFreeRunResult(PauseBase* p) { return dynamic_cast<FreeRunResult*>(p); }
#include "game/a2d_filemenu.h"
inline WinStdBase* AsWinStdBase(Window* w) { return dynamic_cast<WinStdBase*>(w); }
#include "game/a2d_rumblemgr.h"
#include "game/a2d_gamemenu.h"
#include "game/gmglobal.h"
enum { FLAG_MAX = 0x78 };
/* a plain static: its strings stand in front of the name table; the linker drops the body */
static kar::auto_ptr<WidgetClearCheckFlags::WidgetItem>& item(WidgetClearCheckFlags* self, u32 no)
{
    if (!(no < GameHistory::FLAG_MAX)) __assert("a2d_gamehistory.cpp", 0x18, "no < GameHistory::FLAG_MAX");
    return self->items[no];
}
char* var_clearCheckFlagNames[121] = {
    "総計○回以上ゲームスタートする",
    "ウエライドでトータル○周以上走った",
    "ウエライドで○回対戦する",
    "ウエライドで○回対戦する",
    "フリーランで○周以上走る",
    "タイムアタックを○回以上ゴールする",
    "全コース１位でゴールする",
    "壁にぶつからないで１位をとる",
    "クイックスピンを○回以上して１位になる",
    "全コースで一度もアイテムをとらないで完走する",
    "全コースで一度もアイテムを取らないで１位になる",
    "トータルでアイテムを○個以上とる",
    "すべてのコースをプッシュしないで完走する",
    "すべてのコースをプッシュしないで１位をとる",
    "１ゲームで同じアイテムを○回とる",
    "スピンアタックをしながら１位でゴールする",
    "ハンマー持ったまま１位でゴールする",
    "２位に１周差つけて１位をとる",
    "２位に２周差つけて１位をとる",
    "フットバスをトータルでで○個とる",
    "キャンディをトータルで○個とる",
    "マイクをトータルで○個とる",
    "１回のファイヤーで敵○体を燃やす",
    "１回のギコノコで○体にぶつける",
    "１ゲーム中ボムをだれかにに○回あてる",
    "アイテムを○種類以上とる",
    "草：アイテムを取らないで１位になる",
    "草：プッシュしないで１位になる",
    "草：ＣＰＵを最強にして１位になる",
    "草：１位に１０回なる",
    "草：周回数おすすめを○秒より早くまわる",
    "草：トータルで○周以上まわる",
    "草：加速プレートを○回以上ふんで１位をとる",
    "草：１ゲームでボムツリーのばくだんを○個以上落とす",
    "草：２位に○秒以上差をつけてゴールする",
    "砂：アイテムを取らないで１位になる",
    "砂：プッシュしないで１位になる",
    "砂：ＣＰＵを最強にして１位になる",
    "砂：１位に○回以上なる",
    "砂：周回数おすすめを○秒より早くまわる",
    "砂：トータルで○周以上まわる",
    "砂：サンドワームに○回以上つかまり１位をとる",
    "砂：トータルで○回以上ありじごくに入る",
    "砂：１ゲームで○回以上ありじごくにはいる",
    "砂：ＣＰＵに○秒以上差をつけてゴールする",
    "空：アイテムを取らないで１位になる",
    "空：プッシュしないで１位になる",
    "空：ＣＰＵを最強にして１位になる",
    "空：１位に○回以上なる",
    "空：周回数おすすめを○秒より早くまわる",
    "空：トータルで○周以上まわる",
    "空：上下島のスイッチを○回以上おして１位をとる",
    "空：ジャンププレートを使わないで１位をとる",
    "空：ＣＰＵに○秒以上差をつけてゴールする",
    "炎：アイテムを取らないで１位になる",
    "炎：プッシュしないで１位になる",
    "炎：ＣＰＵを最強にして１位になる",
    "炎：１位に○回以上なる",
    "炎：周回数おすすめを○秒より早くまわる",
    "炎：トータルで○周以上まわる",
    "炎：１ゲームでだいふんかを○回以上起こす",
    "炎：アイテム　ファイアを持ったまま１位でゴールする",
    "炎：ＣＰＵに○秒以上差をつけてゴールする",
    "水：アイテムを取らないで１位になる",
    "水：プッシュしないで１位になる",
    "水：ＣＰＵを最強にして１位になる",
    "水：１位に○回以上なる",
    "水：周回数おすすめを○秒より早くまわる",
    "水：トータルで○周以上まわれ",
    "水：○回以上滝に入いり１位でゴールする",
    "水：ＣＰＵに○秒以上差をつけてゴールする",
    "光：アイテムを取らないで１位になる",
    "光：プッシュしないで１位になる",
    "光：ＣＰＵを最強にして１位になる",
    "光：１位に○回以上なる",
    "光：周回数おすすめを○秒より早くまわる",
    "光：トータルで○周以上まわる",
    "光：グラインドレールにトータルで○回以上のる",
    "光：１ゲームでグラインドレールに○回以上のり１位をとる",
    "光：○本以上の柱をこわして１位をとる",
    "光：ＣＰＵに○秒以上差をつけてゴールする",
    "鉄：アイテムを取らないで１位になる",
    "鉄：プッシュしないで１位になる",
    "鉄：ＣＰＵを最強にして１位になる",
    "鉄：１位に○回以上なる",
    "鉄：周回数おすすめを○秒より早くまわる",
    "鉄：トータルで○周以上まわる",
    "鉄：一度も歯車のかべをこわさないで１位をとる",
    "鉄：スイッチを○回以上おして１位をとる",
    "鉄：歯車のかべを○回以上こわして１位をとる",
    "鉄：ＣＰＵに○秒以上差をつけてゴールする",
    "タイムアタック　草：○○秒以下で走破する",
    "タイムアタック　砂：○○秒以下で走破する",
    "タイムアタック　光：○○秒以下で走破する",
    "タイムアタック　空：○○秒以下で走破する",
    "タイムアタック　水：○○秒以下で走破する",
    "タイムアタック　炎：○○秒以下で走破する",
    "タイムアタック　鉄：○○秒以下で走破する",
    "タイムアタック　草：○○秒以下で走破する",
    "タイムアタック　砂：○○秒以下で走破する",
    "タイムアタック　光：○○秒以下で走破する",
    "タイムアタック　空：○○秒以下で走破する",
    "タイムアタック　水：○○秒以下で走破する",
    "タイムアタック　炎：○○秒以下で走破する",
    "タイムアタック　鉄：○○秒以下で走破する",
    "フリーラン　草：一周○○秒以内でまわる",
    "フリーラン　砂：一周○○秒以内でまわる",
    "フリーラン　光：一周○○秒以内でまわる",
    "フリーラン　空：一周○○秒以内でまわる",
    "フリーラン　水：一周○○秒以内でまわる",
    "フリーラン　炎：一周○○秒以内でまわる",
    "フリーラン　鉄：一周○○秒以内でまわる",
    "フリーラン　草：一周○○秒以内でまわる",
    "フリーラン　砂：一周○○秒以内でまわる",
    "フリーラン　光：一周○○秒以内でまわる",
    "フリーラン　空：一周○○秒以内でまわる",
    "フリーラン　水：一周○○秒以内でまわる",
    "フリーラン　炎：一周○○秒以内でまわる",
    "フリーラン　鉄：一周○○秒以内でまわる",
    "ウエライドクリアチェッカーのマスを100うめると！",
    0,
};
WidgetClearCheckFlags::WidgetClearCheckFlags(char* name) : WidgetMenuFolder(name), all("全フラグクリア", false)
{
    *this << all;
    *this << *new WidgetMenuBox::Border("border0");
    for (u32 i = 0; i < 0x78; i++) {
        items[i] = kar::auto_ptr<WidgetItem>(new WidgetItem(i + 1, var_clearCheckFlagNames[i]));
        *this << *items[i];
    }
}
void WidgetClearCheckFlags::OnOpen()
{
    for (u32 i = 0; i < 0x78; i++) {
        kar::auto_ptr<WidgetItem>& p = item(this, i);
        u8 flags = ClearChecker_GetClearKindFlags(1, i);
        p->SetFlag((u8)(flags & 5) != 0);
    }
    WidgetMenuFolder::OnOpen();
}
WidgetPlayCount::WidgetPlayCount(char* name) : WidgetMenuFolder(name),
      normalRaceTotal("ウエライドを遊んだ回数　　　", 5, 0),
      multiRaceTotal("対戦で遊んだ回数　　　　　　", 5, 0),
      timeAttackGoalTotal("タイムアタックで遊んだ回数　", 5, 0),
      lapTotal("ウエライドの周回数　　　　　", 5, 0),
      freeLapTotal("フリーランの周回数　　　　　", 5, 0),
      winsGrass("草面で１位になった回数　　　", 5, 0),
      winsSand("砂面１位になった回数　　　　", 5, 0),
      winsSky("空面１位になった回数　　　　", 5, 0),
      winsFire("炎面１位になった回数　　　　", 5, 0),
      winsLight("光面１位になった回数　　　　", 5, 0),
      winsWater("水面１位になった回数　　　　", 5, 0),
      winsMetal("鉄面１位になった回数　　　　", 5, 0),
      lapsGrass("草面の総周回数　　　　　　　", 5, 0),
      lapsSand("砂面の総周回数　　　　　　　", 5, 0),
      lapsSky("空面の総周回数　　　　　　　", 5, 0),
      lapsFire("炎面の総周回数　　　　　　　", 5, 0),
      lapsLight("光面の総周回数　　　　　　　", 5, 0),
      lapsWater("水面の総周回数　　　　　　　", 5, 0),
      lapsMetal("鉄面の総周回数　　　　　　　", 5, 0),
      itemsHammer("ハンマー取得数　　　　　　　", 5, 0),
      itemsDebron("デブロン取得数　　　　　　　", 5, 0),
      itemsSpeedUp("スピードアップ取得数　　　　", 5, 0),
      itemsSpeedDown("スピードダウン取得数　　　　", 5, 0),
      itemsFootbas("フットバス取得数　　　　　　", 5, 0),
      itemsChargeUp("チャージアップ取得数　　　　", 5, 0),
      itemsCandy("キャンディ取得数　　　　　　", 5, 0),
      itemsGikonoko("ギコノコ取得数　　　　　　　", 5, 0),
      itemsDrill("ドリル取得数　　　　　　　　", 5, 0),
      itemsCoolen("コオルン取得数　　　　　　　", 5, 0),
      itemsMissile("ミサイル取得数　　　　　　　", 5, 0),
      itemsFire("ファイア取得数　　　　　　　", 5, 0),
      itemsKusdama("クスダマ取得数　　　　　　　", 5, 0),
      itemsBomb("ボム取得数　　　　　　　　　", 5, 0),
      itemsFumdon("フムドン取得数　　　　　　　", 5, 0),
      itemsLantern("ランタン取得数　　　　　　　", 5, 0),
      itemsMike("マイク取得数　　　　　　　　", 5, 0),
      itemsClacco("クラッコ取得数　　　　　　　", 5, 0),
      itemsDareyanen("ダレヤネン取得数　　　　　　", 5, 0),
      itemsSmoke("スモーク取得数　　　　　　　", 5, 0),
      itemsPiyorin("ピヨリン取得数　　　　　　　", 5, 0),
      itemsUshiroyurerun("ウシロユレルン取得数　　　　", 5, 0),
      noItemGrass("草面でアイテムを取らなかった", 5, 0),
      noItemSand("砂面でアイテムを取らなかった", 5, 0),
      noItemSky("空面でアイテムを取らなかった", 5, 0),
      noItemFire("炎面でアイテムを取らなかった", 5, 0),
      noItemLight("光面でアイテムを取らなかった", 5, 0),
      noItemWater("水面でアイテムを取らなかった", 5, 0),
      noItemMetal("鉄面でアイテムを取らなかった", 5, 0),
      noPushGrass("草面でプッシュしなかった　　", 5, 0),
      noPushSand("砂面でプッシュしなかった　　", 5, 0),
      noPushSky("空面でプッシュしなかった　　", 5, 0),
      noPushFire("炎面でプッシュしなかった　　", 5, 0),
      noPushLight("光面でプッシュしなかった　　", 5, 0),
      noPushWater("水面でプッシュしなかった　　", 5, 0),
      noPushMetal("鉄面でプッシュしなかった　　", 5, 0),
      noWallLapGrass("草面で壁にぶつからないで１周", 5, 0),
      noWallLapSand("砂面で壁にぶつからないで１周", 5, 0),
      noWallLapSky("空面で壁にぶつからないで１周", 5, 0),
      noWallLapFire("炎面で壁にぶつからないで１周", 5, 0),
      noWallLapLight("光面で壁にぶつからないで１周", 5, 0),
      noWallLapWater("水面で壁にぶつからないで１周", 5, 0),
      noWallLapMetal("鉄面で壁にぶつからないで１周", 5, 0),
      doodlebugTotal("ありじごくに落ちた数　　　　", 5, 0),
      grindTotal("グラインドに乗った数　　　　", 5, 0),
      courseRecord("コースレコード　　　　　　　", 5, 0)
{
    *this << normalRaceTotal << multiRaceTotal << timeAttackGoalTotal << lapTotal << freeLapTotal << winsGrass << winsSand << winsSky << winsFire << winsLight << winsWater << winsMetal << lapsGrass << lapsSand << lapsSky << lapsFire << lapsLight << lapsWater << lapsMetal << itemsHammer << itemsDebron << itemsSpeedUp << itemsSpeedDown << itemsFootbas << itemsChargeUp << itemsCandy << itemsGikonoko << itemsDrill << itemsCoolen << itemsMissile << itemsFire << itemsKusdama << itemsBomb << itemsFumdon << itemsLantern << itemsMike << itemsClacco << itemsDareyanen << itemsSmoke << itemsPiyorin << itemsUshiroyurerun << noItemGrass << noItemSand << noItemSky << noItemFire << noItemLight << noItemWater << noItemMetal << noPushGrass << noPushSand << noPushSky << noPushFire << noPushLight << noPushWater << noPushMetal << noWallLapGrass << noWallLapSand << noWallLapSky << noWallLapFire << noWallLapLight << noWallLapWater << noWallLapMetal << doodlebugTotal << grindTotal << courseRecord;
}
WidgetPlayCount::WidgetItem::WidgetItem(char* name, s16 x, s16 y) : WidgetMenuItemBox("cursor"), number(x, y), label(name)
{
    number.value = 0.0f;
    *this << label << number;
}
void WidgetPlayCount::OnOpen()
{
    GmTopRideCounters* s = TopRide_GetCounters();
    normalRaceTotal.number.value = s->normal_race_total;
    multiRaceTotal.number.value = s->multi_race_total;
    timeAttackGoalTotal.number.value = s->time_attack_goal_total;
    lapTotal.number.value = s->lap_total;
    freeLapTotal.number.value = s->free_lap_total;
    winsGrass.number.value = s->wins[0];
    winsSand.number.value = s->wins[1];
    winsSky.number.value = s->wins[2];
    winsFire.number.value = s->wins[3];
    winsLight.number.value = s->wins[4];
    winsWater.number.value = s->wins[5];
    winsMetal.number.value = s->wins[6];
    lapsGrass.number.value = s->laps[0];
    lapsSand.number.value = s->laps[1];
    lapsSky.number.value = s->laps[2];
    lapsFire.number.value = s->laps[3];
    lapsLight.number.value = s->laps[4];
    lapsWater.number.value = s->laps[5];
    lapsMetal.number.value = s->laps[6];
    itemsHammer.number.value = s->items[0];
    itemsDebron.number.value = s->items[1];
    itemsSpeedUp.number.value = s->items[2];
    itemsSpeedDown.number.value = s->items[3];
    itemsFootbas.number.value = s->items[4];
    itemsChargeUp.number.value = s->items[5];
    itemsCandy.number.value = s->items[6];
    itemsGikonoko.number.value = s->items[7];
    itemsDrill.number.value = s->items[8];
    itemsCoolen.number.value = s->items[9];
    itemsMissile.number.value = s->items[10];
    itemsFire.number.value = s->items[11];
    itemsKusdama.number.value = s->items[12];
    itemsBomb.number.value = s->items[13];
    itemsFumdon.number.value = s->items[14];
    itemsLantern.number.value = s->items[15];
    itemsMike.number.value = s->items[16];
    itemsClacco.number.value = s->items[17];
    itemsDareyanen.number.value = s->items[18];
    itemsSmoke.number.value = s->items[19];
    itemsPiyorin.number.value = s->items[20];
    itemsUshiroyurerun.number.value = s->items[21];
    noItemGrass.number.value = (s32)(s->no_item_mask & 1);
    noItemSand.number.value = (s32)((s->no_item_mask >> 1) & 1);
    noItemSky.number.value = (s32)((s->no_item_mask >> 2) & 1);
    noItemFire.number.value = (s32)((s->no_item_mask >> 3) & 1);
    noItemLight.number.value = (s32)((s->no_item_mask >> 4) & 1);
    noItemWater.number.value = (s32)((s->no_item_mask >> 5) & 1);
    noItemMetal.number.value = (s32)((s->no_item_mask >> 6) & 1);
    noPushGrass.number.value = (s32)(s->no_push_mask & 1);
    noPushSand.number.value = (s32)((s->no_push_mask >> 1) & 1);
    noPushSky.number.value = (s32)((s->no_push_mask >> 2) & 1);
    noPushFire.number.value = (s32)((s->no_push_mask >> 3) & 1);
    noPushLight.number.value = (s32)((s->no_push_mask >> 4) & 1);
    noPushWater.number.value = (s32)((s->no_push_mask >> 5) & 1);
    noPushMetal.number.value = (s32)((s->no_push_mask >> 6) & 1);
    noWallLapGrass.number.value = (s32)(s->no_wall_lap_mask & 1);
    noWallLapSand.number.value = (s32)((s->no_wall_lap_mask >> 1) & 1);
    noWallLapSky.number.value = (s32)((s->no_wall_lap_mask >> 2) & 1);
    noWallLapFire.number.value = (s32)((s->no_wall_lap_mask >> 3) & 1);
    noWallLapLight.number.value = (s32)((s->no_wall_lap_mask >> 4) & 1);
    noWallLapWater.number.value = (s32)((s->no_wall_lap_mask >> 5) & 1);
    noWallLapMetal.number.value = (s32)((s->no_wall_lap_mask >> 6) & 1);
    doodlebugTotal.number.value = s->doodlebug_total;
    grindTotal.number.value = s->grind_total;
    courseRecord.number.value = RaceInfo_Get()->result.courseRecord;
}
