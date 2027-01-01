#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/gmglobal.h"
#include "game/lbmemcard.h"
#include "game/gmdialoguestatus.h"

void CardPrompt_MenuDataExistsEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    if (lbMemCardIsDataLoaded() != 0) {
        p->dialogue.cursor = 1;
        p->dialogue.msg0 = 8;
        p->dialogue.choice_kind = 1;
        return;
    }
    p->dialogue.cursor = 0;
    p->dialogue.msg0 = 9;
    p->dialogue.choice_kind = 1;
}

void CardPrompt_MenuReqDeleteCorruptEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0xA;
    p->dialogue.choice_kind = 1;
}

void CardPrompt_MenuDeleteCorruptEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0xB;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuDeleteCorruptFailEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    CardPrompt_SetCardUnusable();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0xC;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuReqCreateEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 0;
    p->dialogue.msg0 = 0xD;
    p->dialogue.choice_kind = 1;
}

void CardPrompt_MenuCreateSaveEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0xE;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuCreateSaveDoneEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0xF;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuCreateSaveFailEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    CardPrompt_SetCardUnusable();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x10;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuNotEnoughBlocksEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x11;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuNoFreeFileEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x12;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuReqFormatEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x13;
    p->dialogue.choice_kind = 1;
}

void CardPrompt_MenuFormatEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x14;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuFormatDoneEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x15;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuFormatFailEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    CardPrompt_SetCardUnusable();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x16;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuReadFailEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x17;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuUnusableEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x18;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuDamagedEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    CardPrompt_SetCardUnusable();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x19;
    p->dialogue.choice_kind = 0;
}

void CardPrompt_MenuNoCardEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x1A;
    p->dialogue.choice_kind = 0;
}

void fn_CardPrompt_MenuNoCardSlotBEnter(void) {
    __assert("gmdialoguestatus.c", 0x14F, "0");
}

void CardPrompt_MenuContinueNoSaveEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x1C;
    p->dialogue.choice_kind = 2;
}

void CardPrompt_MenuStartNoSaveEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x1D;
    p->dialogue.choice_kind = 2;
}

void CardPrompt_MenuWrongDeviceEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x1E;
    p->dialogue.choice_kind = 0;
}

void fn_CardPrompt_MenuWrongDeviceSlotBEnter(void) {
    __assert("gmdialoguestatus.c", 0x184, "0");
}

void CardPrompt_MenuCorrectedEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 1;
    p->dialogue.msg0 = 0x20;
    p->dialogue.choice_kind = 0;
}

void fn_CardPrompt_MenuResultEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 2;
}

void fn_CardPrompt_MenuLoadCheckEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 2;
}

void fn_CardPrompt_MenuReqCheckEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 2;
}

void fn_CardPrompt_MenuNoSaveEnter(void) {
    CardPrompt_GetGlobal();
}

void fn_CardPrompt_MenuExitEnter(void) {
    GmGlobal* p = CardPrompt_GetGlobal();
    p->dialogue.cursor = 2;
}
