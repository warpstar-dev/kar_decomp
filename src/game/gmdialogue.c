#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/debug.h"
#include "game/gmglobal.h"
#include "game/lbmemcard.h"
#include "game/gmscene.h"
#include "game/gmdialoguestatus.h"
#include "game/gmdialogue.h"
#include "game/lbaudio.h"
#include "game/gmmain.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"

void CardPrompt_MajorEnter(void) {
    s32 r = -1;

    if (gmResetState.reset_kind == 0) {
        r = lbMemCardTryLoad();
    } else {
        if (lbMemCardNeedsCheck() == 0 && Memcard_GetSaveStatus() == 0) {
            r = lbMemCardTryLoad();
        }
        fn_80078CB0(0);
    }
    if (r != 1) {
        gmInitSaveData();
        return;
    }
    gmLoadSavedOptions();
    switch (gmResetState.reset_kind) {
    case 0:
        TitleScreen_SetSkipOpMovieFlag(0);
        gmSetNextMajor(2);
        break;
    case 1:
        TitleScreen_SetSkipOpMovieFlag(1);
        gmSetNextMajor(2);
        break;
    case 2:
        MainMenu_InitAllVariables();
        MainMenu_SetCursorToLan();
        gmSetNextMajor(3);
        break;
    default:
        TitleScreen_SetSkipOpMovieFlag(0);
        gmSetNextMajor(2);
        break;
    }
    gmExitMajor();
}

void CardPrompt_MajorExit(void) {
    lbMemCardSetDataLoaded(1);
    switch (gmResetState.reset_kind) {
    case 0:
        TitleScreen_SetSkipOpMovieFlag(0);
        gmSetNextMajor(2);
        break;
    case 1:
        TitleScreen_SetSkipOpMovieFlag(1);
        gmSetNextMajor(2);
        break;
    case 2:
        MainMenu_InitAllVariables();
        MainMenu_SetCursorToLan();
        gmSetNextMajor(3);
        break;
    default:
        TitleScreen_SetSkipOpMovieFlag(0);
        gmSetNextMajor(2);
        break;
    }
}

GmGlobal* CardPrompt_GetGlobal(void) {
    return gmGetGlobalP();
}

void CardPrompt_SetCardUnusable(void) {
    GmGlobal* g = gmGetGlobalP();
    g->dialogue.card_unusable = 1;
}

void CardPrompt_MenuStateChange(s32 state) {
    GmGlobal* g = gmGetGlobalP();
    if (gmGetGlobalP()->dialogue.card_unusable && state == 10) {
        state = 16;
    }
    g->dialogue.state = state;
    switch (g->dialogue.state) {
    case 0:
        CardPrompt_MenuDataExistsEnter();
        break;
    case 1:
        CardPrompt_MenuReqDeleteCorruptEnter();
        break;
    case 2:
        CardPrompt_MenuDeleteCorruptEnter();
        break;
    case 3:
        CardPrompt_MenuDeleteCorruptFailEnter();
        break;
    case 4:
        CardPrompt_MenuReqCreateEnter();
        break;
    case 5:
        CardPrompt_MenuCreateSaveEnter();
        break;
    case 6:
        CardPrompt_MenuCreateSaveDoneEnter();
        break;
    case 7:
        CardPrompt_MenuCreateSaveFailEnter();
        break;
    case 8:
        CardPrompt_MenuNotEnoughBlocksEnter();
        break;
    case 9:
        CardPrompt_MenuNoFreeFileEnter();
        break;
    case 10:
        CardPrompt_MenuReqFormatEnter();
        break;
    case 11:
        CardPrompt_MenuFormatEnter();
        break;
    case 12:
        CardPrompt_MenuFormatDoneEnter();
        break;
    case 13:
        CardPrompt_MenuFormatFailEnter();
        break;
    case 14:
        CardPrompt_MenuReadFailEnter();
        break;
    case 15:
        CardPrompt_MenuUnusableEnter();
        break;
    case 16:
        CardPrompt_MenuDamagedEnter();
        break;
    case 17:
        CardPrompt_MenuNoCardEnter();
        break;
    case 18:
        fn_CardPrompt_MenuNoCardSlotBEnter();
        break;
    case 19:
        CardPrompt_MenuContinueNoSaveEnter();
        break;
    case 20:
        CardPrompt_MenuStartNoSaveEnter();
        break;
    case 21:
        CardPrompt_MenuWrongDeviceEnter();
        break;
    case 22:
        fn_CardPrompt_MenuWrongDeviceSlotBEnter();
        break;
    case 23:
        CardPrompt_MenuCorrectedEnter();
        break;
    case 24:
        fn_CardPrompt_MenuResultEnter();
        break;
    case 25:
        fn_CardPrompt_MenuLoadCheckEnter();
        break;
    case 26:
        fn_CardPrompt_MenuReqCheckEnter();
        break;
    case 27:
        fn_CardPrompt_MenuNoSaveEnter();
        break;
    case 28:
        fn_CardPrompt_MenuExitEnter();
        break;
    default:
        __assert("gmdialogue.c", 0xC5, "0");
        break;
    }
}

void CardPrompt_MenuThink(void) {
    switch (gmGetGlobalP()->dialogue.state) {
    case 0:
        CardPrompt_MenuDataExistsThink();
        break;
    case 1:
        CardPrompt_MenuReqDeleteCorruptThink();
        break;
    case 2:
        CardPrompt_MenuDeleteCorruptThink();
        break;
    case 3:
        CardPrompt_MenuDeleteCorruptFailThink();
        break;
    case 4:
        CardPrompt_MenuReqCreateThink();
        break;
    case 5:
        CardPrompt_MenuCreateSaveThink();
        break;
    case 6:
        CardPrompt_MenuCreateSaveDoneThink();
        break;
    case 7:
        CardPrompt_MenuCreateSaveFailThink();
        break;
    case 8:
        CardPrompt_MenuNotEnoughBlocksThink();
        break;
    case 9:
        CardPrompt_MenuNoFreeFileThink();
        break;
    case 10:
        CardPrompt_MenuReqFormatThink();
        break;
    case 11:
        CardPrompt_MenuFormatThink();
        break;
    case 12:
        CardPrompt_MenuFormatDoneThink();
        break;
    case 13:
        CardPrompt_MenuFormatFailThink();
        break;
    case 14:
        CardPrompt_MenuReadFailThink();
        break;
    case 15:
        CardPrompt_MenuUnusableThink();
        break;
    case 16:
        CardPrompt_MenuDamagedThink();
        break;
    case 17:
        CardPrompt_MenuNoCardThink();
        break;
    case 18:
        fn_CardPrompt_MenuNoCardSlotBThink();
        break;
    case 19:
        CardPrompt_MenuContinueNoSaveThink();
        break;
    case 20:
        CardPrompt_MenuStartNoSaveThink();
        break;
    case 21:
        CardPrompt_MenuWrongDeviceThink();
        break;
    case 22:
        fn_CardPrompt_MenuWrongDeviceSlotBThink();
        break;
    case 23:
        CardPrompt_MenuCorrectedThink();
        break;
    case 24:
        CardPrompt_MenuResultThink();
        break;
    case 25:
        CardPrompt_MenuLoadCheckThink();
        break;
    case 26:
        CardPrompt_MenuReqCheckThink();
        break;
    case 27:
        CardPrompt_MenuNoSaveThink();
        break;
    case 28:
        CardPrompt_MenuExitThink();
        break;
    default:
        __assert("gmdialogue.c", 0x122, "0");
        break;
    }
}

static inline s32 canPlaySound(void) {
    switch (gmGetGlobalP()->dialogue.state) {
    case 2:
    case 5:
    case 11:
    case 24:
    case 25:
    case 26:
    case 28:
        return 0;
    default:
        return 1;
    }
}

void CardPrompt_InputThink(void) {
    GmGlobal* g = gmGetGlobalP();
    u64 held;
    u64 trig;

    if (gmIsBeforeMinorFrame(g->dialogue.input_delay) != 1) {
        held = Pad_GetRepeat(0x14);
        trig = Pad_GetDown(0x14);
        if (g->dialogue.cursor != 2 && (held & 0xC0003)) {
            if (gmGetGlobalP()->dialogue.choice_kind) {
                lbaudio_PlayCursorSFX();
            }
            if (!g->dialogue.cursor) {
                g->dialogue.cursor = 1;
            } else {
                g->dialogue.cursor = 0;
            }
        }
        if (DbLevel >= 3 && (held & 0x400)) {
            g->dialogue.msg0++;
            if (g->dialogue.msg0 > 0x20) {
                g->dialogue.msg0 = 0;
            }
        }
        g->dialogue.answer = 2;
        if (trig & 0x1100) {
            if (g->dialogue.cursor == 1) {
                if (g->dialogue.choice_kind && gmGetGlobalP()->dialogue.card_unusable) {
                    lbaudio_PlayBeepSFX();
                    CardPrompt_MenuStateChange(0x10);
                    return;
                }
                if (canPlaySound()) {
                    lbaudio_PlayKetteiSFX();
                }
                g->dialogue.answer = 1;
            } else {
                if (canPlaySound()) {
                    lbaudio_PlayKetteiSFX();
                }
                g->dialogue.answer = 0;
            }
        }
    }
}

void CardPrompt_MinorLoad(void) {
    GmGlobal* w;

    gmGetGlobalP();
    w = gmGetGlobalP();
    memset(w, 0, 0xC);
    w->dialogue.input_delay = 0x1E;
    w->dialogue.cursor = 2;
    w->dialogue.msg0 = 0;
    w->dialogue.msg1 = 3;
    w->dialogue.msg2 = 4;
    w->dialogue.state = 0x1A;
    w->dialogue.choice_kind = 0;
    w->dialogue.answer = 2;
    w->dialogue.x8 = 0x11;
    w->dialogue.x9 = 8;
    w->dialogue.xA = 0xA;
    w->dialogue.card_unusable = 0;
    mnInitDialogue();
    mnCreateDialogue();
    mnInitDialogueSis();
    mnDeselectDialogueCursor(0);
    mnDeselectDialogueCursor(1);
    if (lbMemCardGetResult() == 0xD) {
        lbMemCardClearSlotProbeChanged();
        CardPrompt_MenuStateChange(0x10);
    }
    w = gmGetGlobalP();
    if (w->dialogue.cursor != 2) {
        if (w->dialogue.cursor == 0) {
            mnSelectDialogueCursor(0);
            mnDeselectDialogueCursor(1);
        } else {
            mnSelectDialogueCursor(1);
            mnDeselectDialogueCursor(0);
        }
    }
    switch (w->dialogue.choice_kind) {
    case 0:
        w->dialogue.msg1 = 7;
        w->dialogue.msg2 = 7;
        mnHideDialogueCursor(1);
        mnHideDialogueCursor(0);
        break;
    case 1:
        w->dialogue.msg1 = 3;
        w->dialogue.msg2 = 4;
        mnShowDialogueCursor(1);
        mnShowDialogueCursor(0);
        break;
    case 2:
        w->dialogue.msg1 = 2;
        w->dialogue.msg2 = 5;
        mnShowDialogueCursor(1);
        mnShowDialogueCursor(0);
        break;
    }
    mnSetDialogueText(w->dialogue.msg0);
    mnSetDialogueFirstChoiceText(w->dialogue.msg1);
    mnSetDialogueSecondChoiceText(w->dialogue.msg2);
}

void CardPrompt_MinorExit(void) {
    lbMemCardClearResult();
    mnExitDialogue();
}

static inline s32 isSpecial(void) {
    switch (gmGetGlobalP()->dialogue.state) {
    case 3:
    case 7:
    case 13:
        return 1;
    default:
        return 0;
    }
}

void CardPrompt_MinorThink(void) {
    GmGlobal* g;

    CardPrompt_InputThink();
    CardPrompt_MenuThink();
    gmGetGlobalP();
    if (lbMemCardGetSlotProbeChanged()) {
        lbMemCardClearSlotProbeChanged();
        g = gmGetGlobalP();
        g->dialogue.card_unusable = 0;
        if (isSpecial()) {
            lbMemCardReqCheck();
        } else {
            CardPrompt_MenuStateChange(0x1A);
        }
    }
    g = gmGetGlobalP();
    if (g->dialogue.cursor != 2) {
        if (!g->dialogue.cursor) {
            mnSelectDialogueCursor(0);
            mnDeselectDialogueCursor(1);
        } else {
            mnSelectDialogueCursor(1);
            mnDeselectDialogueCursor(0);
        }
    }
    switch (g->dialogue.choice_kind) {
    case 0:
        g->dialogue.msg1 = 7;
        g->dialogue.msg2 = 7;
        mnHideDialogueCursor(1);
        mnHideDialogueCursor(0);
        break;
    case 1:
        g->dialogue.msg1 = 3;
        g->dialogue.msg2 = 4;
        mnShowDialogueCursor(1);
        mnShowDialogueCursor(0);
        break;
    case 2:
        g->dialogue.msg1 = 2;
        g->dialogue.msg2 = 5;
        mnShowDialogueCursor(1);
        mnShowDialogueCursor(0);
        break;
    }
    mnSetDialogueText(g->dialogue.msg0);
    mnSetDialogueFirstChoiceText(g->dialogue.msg1);
    mnSetDialogueSecondChoiceText(g->dialogue.msg2);
}
