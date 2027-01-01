#include "types.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/sislib.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/initialize.h"
#include "sysdolphin/baselib/video.h"
#include "game/gmglobal.h"
#include "game/lbdvd.h"
#include "game/lbhvqm.h"
#include "game/a2d_raceinfo.h"

/* the disk / network error message */

LbErrorText var_lbErrorText;

static LbErrorMessage var_lbErrorMessagesJp[12] = {
    { { "", "ディスクカバーが開いています。", "ゲームを続ける場合は、ディスクカバーを閉めてください。" } },
    { { "", "「カービィのエアライド」のディスクをセットしてください。", "" } },
    { { "", "「カービィのエアライド」のディスクをセットしてください。", "" } },
    { { "ディスクを読めませんでした。", "詳しくは本体の取扱説明書をお読みください。", "" } },
    { { "エラーが発生しました。", "本体のパワーボタンを押して電源をＯＦＦにし、", "本体の取扱説明書の指示にしたがってください。" } },
    { { "", "ディスクを読み込んでいます。", "" } },
    { { "ＬＡＮから切断しました", "ケーブルの接続やハブの電源などを", "確かめてください" } },
    { { "ＬＡＮから切断しました", "ルーターなどの設定を確かめてください", "" } },
    { { "ＬＡＮから切断しました", "ゲームキューブのみ", "ネットワークに接続してください" } },
    { { "他のゲームキューブと正しく", "通信できませんでした", "" } },
    { { "通信を中断しました", "エラーが発生しました", "" } },
    { { "", "ＬＡＮから切断しています", "" } },
};

static LbErrorMessage var_lbErrorMessagesUs[12] = {
    { { "The Disc Cover is open.", "If you want to continue the game,", "please close the Disc Cover." } },
    { { "", "Please insert the Kirby Air Ride Game Disc.", "" } },
    { { "", "Please insert the Kirby Air Ride Game Disc.", "" } },
    { { "The Game Disc could not be read.", "Please read the Nintendo GameCube", "Instruction Booklet for more information." } },
    { { "An error has occurred. Turn the power off", "and refer to the Nintendo GameCube", "Instruction Booklet for further instructions." } },
    { { "", "Reading the Game Disc...", "" } },
    { { "Disconnected from LAN.", "Please check all cable connections", "and power switches." } },
    { { "Disconnected from LAN.", "Please check all connections", "and hardware settings." } },
    { { "Could not connect to LAN.", "Connect the Nintendo GameCube", "only to the network." } },
    { { "Cannot properly connect with", "other Nintendo GameCube systems.", "" } },
    { { "Disconnected from LAN.", "An error has occurred.", "" } },
    { { "", "Disconnected from LAN.", "" } },
};

void lbErrorText_Create(s32 idx) {
    LbErrorText* g = &var_lbErrorText;
    HSD_Text* o;

    if (gmGetCurrentMinor() == 0x13 || gmGetCurrentMinor() == 0x14) {
        TopRide_PauseRumble();
    } else {
        HSD_PadRumblePauseAll();
    }
    o = HSD_SisLib_Create(0, -1);
    g->text = o;
    if (var_lbErrorText.dist == 0) {
        o->font_size.x = 0.67f;
        o->font_size.y = 0.75f;
    } else {
        o->font_size.x = 0.58f;
        o->font_size.y = 0.7f;
    }
    g->text->default_alignment = 1;
    g->text->default_kerning = 1;
    if (var_lbErrorText.dist == 0) {
        HSD_SisLib_AddSubtext(g->text, 0.0f, -68.0f, "%s", var_lbErrorMessagesJp[idx].lines[0]);
        HSD_SisLib_AddSubtext(g->text, 0.0f, -34.0f, "%s", var_lbErrorMessagesJp[idx].lines[1]);
        HSD_SisLib_AddSubtext(g->text, 0.0f, 0.0f, "%s", var_lbErrorMessagesJp[idx].lines[2]);
    } else {
        HSD_SisLib_AddSubtext(g->text, 0.0f, -68.0f, "%s", var_lbErrorMessagesUs[idx].lines[0]);
        HSD_SisLib_AddSubtext(g->text, 0.0f, -34.0f, "%s", var_lbErrorMessagesUs[idx].lines[1]);
        HSD_SisLib_AddSubtext(g->text, 0.0f, 0.0f, "%s", var_lbErrorMessagesUs[idx].lines[2]);
    }
}

void lbErrorText_Draw(s32 idx) {
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    HSD_StartRender(0);
    HSD_SisLib_GXLink(NULL, (u32)var_lbErrorText.text); /* no GObj: the second argument is the text itself */
    HSD_EndRender();
    HSD_VICopyXFBAsync(HSD_RP_SCREEN);
}

void lbErrorText_Set(s32 unused, s32 idx) {
    LbErrorText* g = &var_lbErrorText;

    if (idx == -1) {
        return;
    }
    if (var_lbErrorText.dist == 0) {
        HSD_SisLib_SetText(g->text, 0, "%s", var_lbErrorMessagesJp[idx].lines[0]);
        HSD_SisLib_SetText(g->text, 1, "%s", var_lbErrorMessagesJp[idx].lines[1]);
        HSD_SisLib_SetText(g->text, 2, "%s", var_lbErrorMessagesJp[idx].lines[2]);
    } else {
        HSD_SisLib_SetText(g->text, 0, "%s", var_lbErrorMessagesUs[idx].lines[0]);
        HSD_SisLib_SetText(g->text, 1, "%s", var_lbErrorMessagesUs[idx].lines[1]);
        HSD_SisLib_SetText(g->text, 2, "%s", var_lbErrorMessagesUs[idx].lines[2]);
    }
}

void lbErrorText_Destroy(s32 idx) {
    LbErrorText* p = &var_lbErrorText;
    if (gmGetCurrentMinor() == 0x13 || gmGetCurrentMinor() == 0x14) {
        TopRide_ResumeRumble();
    } else {
        HSD_PadRumbleUnpauseAll();
    }
    HSD_SisLib_Destroy(p->text);
}

void lbErrorText_Init(void) {
    LbErrorText* p = &var_lbErrorText;
    switch (gmGetDist()) {
    case 0:
        p->dist = 0;
        break;
    case 1:
        p->dist = 1;
        break;
    default:
        p->dist = 0;
        break;
    }
}
